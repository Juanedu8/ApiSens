/* apisensd: the ApiSens service on the Raspberry Pi (MASTER §6, F5-F6).
 * Every poll_s seconds it GETs /env/temp and /env/weight from the nodes over
 * CoAPS (acq), decodes (cbor) and checks (validate) the value, stores it
 * (store), runs the alert rules (rules), records node-state changes and alerts
 * as events, and mirrors each node's alert onto that node's RGB LED with
 * PUT /act/alert (ADR-013). A second thread serves the web page and its JSON
 * API (http, web_api) from the live state below, so the web keeps answering
 * while a node times out. SIGTERM/SIGINT stop it cleanly. Logs go to stdout
 * (journald under systemd).
 *
 *   apisensd [-c config] [-d database] [-k psk_file] [-i identity] [-n cycles]
 *            [-p http_port] [-w web_dir] [-M] [-u user.conf] [-f configured_flag]
 *            [-t technician_pin_file] [-W wifi_key_request_file] [-R reset_request_file]
 * After S-01: -t opens the technician area (no file = closed); -W is where the
 * web leaves a new Wi-Fi key for the root helper ("" = no key change).
 * F8: without the "configured" flag the web opens the bring-up wizard; the
 * wizard's settings go to user.conf (on top of the kit's config) and apply at
 * the next cycle.
 */
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "apisens/acq.h"
#include "apisens/cbor.h"
#include "apisens/config.h"
#include "apisens/http.h"
#include "apisens/notify.h"
#include "apisens/rules.h"
#include "apisens/store.h"
#include "apisens/validate.h"
#include "apisens/web_api.h"

#define TIMEOUT_MS     4000
#define LED_REFRESH_S  60.0 /* the node's alert expires after 300 s without a refresh */

static volatile sig_atomic_t stop;
/* F10: one line per reading filled the Pi's small journal in ~30 min and
 * pushed out boot and failure messages. Now: events (state changes, alerts,
 * LED, reboots) always, a summary every SUMMARY_S, every reading only with -v.
 */
static bool verbose;
#define SUMMARY_S 600.0

static void on_signal(int sig)
{
	(void)sig;
	stop = 1;
}

struct node {
	const char *kind;      /* "temp" | "weight" */
	const char *path;      /* CoAP path */
	const char *key;       /* CBOR key */
	const char *unit;
	const char *addr;      /* from the config */
	struct ap_range range;
	struct ap_node_health health;
	struct ap_rule rules[AP_LIVE_RULES];
	struct ap_rule_state rstate[AP_LIVE_RULES];
	const char *rule_name[AP_LIVE_RULES];
	int n_rules;
	/* LED mirror of the alert */
	bool led_confirmed;    /* what the node last acknowledged */
	double led_sent_s;     /* monotonic time of the last acknowledged PUT */
	bool led_known;        /* false until the first PUT succeeds */
	/* /sys/health (F7) */
	double health_next_s;
	double last_up_s;
};

#define HEALTH_PERIOD_S 60.0

static char boot_id[40] = "unknown";
static struct ap_live live = { .mu = PTHREAD_MUTEX_INITIALIZER };

static int64_t mono_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static int64_t wall_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_REALTIME, &ts);
	return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void read_boot_id(void)
{
	FILE *f = fopen("/proc/sys/kernel/random/boot_id", "r");

	if (f) {
		if (fgets(boot_id, sizeof(boot_id), f) != NULL) {
			boot_id[strcspn(boot_id, "\n")] = '\0';
		}
		fclose(f);
	}
}

static void event(struct ap_store *db, const char *node, const char *kind, const char *detail)
{
	struct ap_event_row e = { 0 };

	snprintf(e.node, sizeof(e.node), "%s", node);
	snprintf(e.kind, sizeof(e.kind), "%s", kind);
	snprintf(e.detail, sizeof(e.detail), "%s", detail);
	snprintf(e.boot_id, sizeof(e.boot_id), "%s", boot_id);
	e.mono_ms = mono_ms();
	e.wall_ms = ap_store_next_wall_ms(db, wall_ms());
	if (ap_store_add_event(db, &e) != 0) {
		printf("ERROR no se pudo guardar el evento %s %s\n", kind, detail);
	}
	printf("EVENTO %s %s: %s\n", node, kind, detail);
}

/* One request to one node: returns what validate needs and, if OK, the value */
static enum ap_resp poll_node(struct ap_acq *acq, struct node *n, double *value,
			      uint32_t *max_age, char *why, size_t why_len)
{
	struct ap_acq_result r;
	struct ap_cbor_item items[4];
	size_t cnt;
	int e;

	if (ap_acq_get(acq, n->addr, AP_ACQ_PORT_COAPS, n->path, TIMEOUT_MS, &r) != 0 ||
	    r.status != AP_ACQ_RESPONSE) {
		snprintf(why, why_len, "%s", ap_acq_status_str(r.status));
		return AP_RESP_TIMEOUT;
	}
	if (r.code_class == 5 && r.code_detail == 3) {
		snprintf(why, why_len, "5.03 %.*s", (int)r.len, (const char *)r.payload);
		return AP_RESP_UNAVAILABLE;
	}
	if (r.code_class != 2 || r.code_detail != 5 || r.content_format != 60) {
		snprintf(why, why_len, "%d.%02d cf=%d", r.code_class, r.code_detail, r.content_format);
		return AP_RESP_BAD;
	}
	e = ap_cbor_decode_map(r.payload, r.len, items, 4, &cnt);
	if (e != AP_CBOR_OK || ap_cbor_get_number(items, cnt, n->key, value) != 0) {
		snprintf(why, why_len, "CBOR %s", ap_cbor_strerror(e));
		return AP_RESP_BAD;
	}
	if (ap_validate_value(*value, n->range) != AP_VALID) {
		snprintf(why, why_len, "valor fuera de rango %g", *value);
		return AP_RESP_BAD;
	}
	*max_age = r.max_age_s;
	return AP_RESP_OK;
}

/* Keep the node's LED in step with its alerts: send on a change, and refresh
 * while the alert lasts. A failed PUT is retried next cycle.
 */
static void sync_led(struct ap_acq *acq, struct ap_store *db, struct node *n, double now_s)
{
	bool want = false;
	const uint8_t on[] = { 0xA1, 0x61, 'a', 0x01 }, off[] = { 0xA1, 0x61, 'a', 0x00 };
	struct ap_acq_result r;

	for (int k = 0; k < n->n_rules; k++) {
		want |= n->rstate[k].active;
	}
	if (n->led_known && want == n->led_confirmed &&
	    (!want || now_s - n->led_sent_s < LED_REFRESH_S)) {
		return;
	}
	if (ap_acq_put_cbor(acq, n->addr, AP_ACQ_PORT_COAPS, "act/alert", want ? on : off, 4,
			    TIMEOUT_MS, &r) != 0 ||
	    r.status != AP_ACQ_RESPONSE || r.code_class != 2 || r.code_detail != 4) {
		printf("%s LED: PUT /act/alert %s sin confirmar (%s)\n", n->kind, want ? "1" : "0",
		       ap_acq_status_str(r.status));
		return;
	}
	if (!n->led_known || n->led_confirmed != want) {
		event(db, n->kind, "led", want ? "LED del nodo en alerta (rojo intermitente)"
					       : "LED del nodo sin alerta");
	}
	n->led_known = true;
	n->led_confirmed = want;
	n->led_sent_s = now_s;
}

/* Every HEALTH_PERIOD_S: GET /sys/health (batt, rssi, up, hsfail, ver). An
 * uptime lower than the last one means the node rebooted: count it and log it.
 */
static void poll_health(struct ap_acq *acq, struct ap_store *db, int i, struct node *n,
			double now_s)
{
	struct ap_acq_result r;
	struct ap_cbor_item it[8];
	size_t cnt;
	double batt = NAN, rssi = NAN, up = NAN, hs = NAN;
	const char *ver = "";
	bool rebooted;

	if (now_s < n->health_next_s) {
		return;
	}
	n->health_next_s = now_s + HEALTH_PERIOD_S;
	if (ap_acq_get(acq, n->addr, AP_ACQ_PORT_COAPS, "sys/health", TIMEOUT_MS, &r) != 0 ||
	    r.status != AP_ACQ_RESPONSE || r.code_class != 2 ||
	    ap_cbor_decode_map(r.payload, r.len, it, 8, &cnt) != AP_CBOR_OK) {
		n->health_next_s = now_s + HEALTH_PERIOD_S / 4; /* try again sooner */
		return;
	}
	(void)ap_cbor_get_number(it, cnt, "batt", &batt);
	(void)ap_cbor_get_number(it, cnt, "rssi", &rssi);
	(void)ap_cbor_get_number(it, cnt, "up", &up);
	(void)ap_cbor_get_number(it, cnt, "hsfail", &hs);
	for (size_t k = 0; k < cnt; k++) {
		if (it[k].type == AP_CBOR_TEXT && strcmp(it[k].key, "ver") == 0) {
			ver = it[k].text;
		}
	}
	rebooted = isfinite(up) && n->last_up_s > 0 && up < n->last_up_s;
	if (isfinite(up)) {
		n->last_up_s = up;
	}
	if (rebooted) {
		char d[96];

		snprintf(d, sizeof(d), "el nodo se reinicio (uptime %.0f s)", up);
		event(db, n->kind, "node_reboot", d);
	}

	struct ap_live_node *l = &live.nodes[i];

	pthread_mutex_lock(&live.mu);
	l->have_health = true;
	l->batt_mv = batt;
	l->rssi_dbm = rssi;
	l->up_s = up;
	l->hsfail = hs;
	snprintf(l->ver, sizeof(l->ver), "%s", ver);
	l->reboots += rebooted;
	l->health_wall_ms = wall_ms();
	pthread_mutex_unlock(&live.mu);
}

static void publish(int i, const struct node *n, bool have, double v, uint32_t max_age,
		    double now_s, const char *problem)
{
	struct ap_live_node *l = &live.nodes[i];

	pthread_mutex_lock(&live.mu);
	l->state = n->health.state;
	if (have) {
		l->have_value = true;
		l->value = v;
		l->value_mono_s = now_s;
		l->value_wall_ms = wall_ms();
		l->max_age_s = max_age;
	}
	if (problem) {
		snprintf(l->last_problem, sizeof(l->last_problem), "%s", problem);
		l->problem_wall_ms = wall_ms();
	} else {
		l->last_problem[0] = '\0';
	}
	for (int k = 0; k < n->n_rules; k++) {
		l->alert_active[k] = n->rstate[k].active;
	}
	l->led_alert_confirmed = n->led_known && n->led_confirmed;
	pthread_mutex_unlock(&live.mu);
}

static void cycle(struct ap_acq *acq, struct ap_store *db, struct node *nodes, size_t nn,
		  const struct ap_config *cfg)
{
	for (size_t i = 0; i < nn && !stop; i++) {
		struct node *n = &nodes[i];
		double v = NAN;
		uint32_t max_age = 0;
		char why[96] = "";
		double now_s = mono_ms() / 1000.0;
		enum ap_resp resp;

		if (n->addr[0] == '\0') {
			continue;
		}
		resp = poll_node(acq, n, &v, &max_age, why, sizeof(why));
		if (ap_node_update(&n->health, resp, now_s, cfg->timeout_limit)) {
			char d[128];

			snprintf(d, sizeof(d), "%s (%s)", ap_node_state_str(n->health.state),
				 resp == AP_RESP_OK ? "dato valido" : why);
			event(db, n->kind, "node_state", d);
		}
		if (resp != AP_RESP_OK) {
			if (verbose) {
				printf("%s sin dato: %s\n", n->kind, why);
			}
			publish((int)i, n, false, 0, 0, now_s, why);
			if (resp != AP_RESP_TIMEOUT) {
				sync_led(acq, db, n, now_s); /* reachable: keep its LED right */
				poll_health(acq, db, (int)i, n, now_s);
			}
			continue;
		}

		struct ap_reading_row row = { 0 };

		snprintf(row.node, sizeof(row.node), "%s", n->addr);
		snprintf(row.kind, sizeof(row.kind), "%s", n->kind);
		snprintf(row.boot_id, sizeof(row.boot_id), "%s", boot_id);
		row.value = v;
		row.max_age_s = max_age;
		row.mono_ms = mono_ms();
		row.wall_ms = ap_store_next_wall_ms(db, wall_ms());
		if (ap_store_add_reading(db, &row) != 0) {
			printf("ERROR no se pudo guardar la lectura de %s\n", n->kind);
		}
		if (verbose) {
			printf("%s %.3f %s (Max-Age %u s)\n", n->kind, v, n->unit, max_age);
		}

		for (int k = 0; k < n->n_rules; k++) {
			enum ap_rule_change chg;
			char d[128];

			if (ap_rule_eval(&n->rules[k], &n->rstate[k], now_s, v, &chg) != 0 ||
			    chg == AP_ALERT_NONE) {
				continue;
			}
			if (n->rules[k].type == AP_RULE_RATE) {
				snprintf(d, sizeof(d), "%s: cambio %+.3f %s en %.0f s (limite %.3f)",
					 n->rule_name[k], n->rstate[k].last_change, n->unit,
					 n->rules[k].window_s, n->rules[k].limit);
			} else {
				snprintf(d, sizeof(d), "%s: %.3f %s (limite %.3f)", n->rule_name[k], v,
					 n->unit, n->rules[k].limit);
			}
			event(db, n->kind, chg == AP_ALERT_RAISED ? "alert_raised" : "alert_cleared", d);
		}
		sync_led(acq, db, n, now_s);
		publish((int)i, n, true, v, max_age, now_s, NULL);
		poll_health(acq, db, (int)i, n, now_s);
	}
}

/* ---------- «Ajustar cero» (E5) ----------
 * The web leaves a request in live.tare; here it goes to the weight node as
 * PUT /cal/zero {"op": 1|0} over the same DTLS-PSK session as the readings (only
 * a holder of the kit key can change the tare). While a job runs, every cycle
 * asks GET /cal/zero. If an exchange gets no answer the job is "unconfirmed"
 * and the next cycles keep asking: the node finishes the job on its own, so the
 * answer after reconnecting says which tare is really in use.
 */
static const char *const tare_names[] = { "sin ajuste", "midiendo", "guardada", "inestable",
					  "cancelada", "fallida" };

/* Status map from the node into live.tare (mutex held by the caller) */
static int tare_parse(const struct ap_acq_result *r, struct ap_live_tare *t)
{
	struct ap_cbor_item it[16];
	size_t cnt;
	double v;

	if (r->status != AP_ACQ_RESPONSE || r->code_class != 2 ||
	    ap_cbor_decode_map(r->payload, r->len, it, 16, &cnt) != AP_CBOR_OK ||
	    ap_cbor_get_number(it, cnt, "st", &v) != 0) {
		return -1;
	}
	t->st = (int)v;
	t->id = ap_cbor_get_number(it, cnt, "id", &v) == 0 ? (unsigned)v : 0;
	t->n = ap_cbor_get_number(it, cnt, "n", &v) == 0 ? (unsigned)v : 0;
	t->need = ap_cbor_get_number(it, cnt, "need", &v) == 0 ? (unsigned)v : 0;
	t->max = ap_cbor_get_number(it, cnt, "max", &v) == 0 ? (unsigned)v : 0;
	t->sd = ap_cbor_get_number(it, cnt, "sd", &v) == 0 ? v : NAN;
	t->tr = ap_cbor_get_number(it, cnt, "tr", &v) == 0 ? v : NAN;
	t->sdx = ap_cbor_get_number(it, cnt, "sdx", &v) == 0 ? v : NAN;
	t->trx = ap_cbor_get_number(it, cnt, "trx", &v) == 0 ? v : NAN;
	t->r0 = ap_cbor_get_number(it, cnt, "r0", &v) == 0 ? v : NAN;
	t->prev = ap_cbor_get_number(it, cnt, "prev", &v) == 0 ? v : NAN;
	t->nw = ap_cbor_get_number(it, cnt, "new", &v) == 0 ? v : NAN;
	t->k = ap_cbor_get_number(it, cnt, "k", &v) == 0 ? v : NAN;
	t->have = true;
	t->wall_ms = wall_ms();
	return 0;
}

static void tare_step(struct ap_acq *acq, struct ap_store *db, const struct node *n)
{
	static const uint8_t start[] = { 0xA1, 0x62, 'o', 'p', 0x01 }, cancel[] = { 0xA1, 0x62, 'o', 'p', 0x00 };
	struct ap_live_tare *t = &live.tare;
	struct ap_acq_result r;
	enum ap_tare_req req;
	bool follow, asked, ok;
	int st_before, rc;

	if (n->addr[0] == '\0') {
		return;
	}
	pthread_mutex_lock(&live.mu);
	req = t->request;
	t->request = AP_TARE_REQ_NONE;
	follow = t->following;
	st_before = t->have ? t->st : -1;
	pthread_mutex_unlock(&live.mu);

	if (req == AP_TARE_REQ_NONE && !follow) {
		return;
	}
	/* While following, ask every other cycle (~10 s, one window on the node):
	 * at every cycle, with /env/weight and the LED, the node's budget of 8
	 * requests per 10 s answered 4.29 in the E5 tests.
	 */
	static unsigned skip;

	if (req == AP_TARE_REQ_NONE && st_before != -1 && (skip++ % 2) != 0) {
		return;
	}
	if (req != AP_TARE_REQ_NONE) {
		rc = ap_acq_put_cbor(acq, n->addr, AP_ACQ_PORT_COAPS, "cal/zero",
				     req == AP_TARE_REQ_START ? start : cancel, sizeof(start), TIMEOUT_MS, &r);
		asked = true;
		event(db, "weight", "tare", req == AP_TARE_REQ_START ? "ajuste de cero pedido desde la web"
								  : "cancelacion del ajuste de cero pedida");
	} else {
		rc = ap_acq_get(acq, n->addr, AP_ACQ_PORT_COAPS, "cal/zero", TIMEOUT_MS, &r);
		asked = false;
	}

	pthread_mutex_lock(&live.mu);
	ok = rc == 0 && tare_parse(&r, t) == 0;
	if (!ok) {
		/* PUT sent but no answer: the node may have started; keep asking */
		t->unconfirmed = true;
		t->following = follow || req == AP_TARE_REQ_START;
		snprintf(t->note, sizeof(t->note), "sin respuesta de la báscula (%s): se confirmará al reconectar",
			 rc == 0 ? ap_acq_status_str(r.status) : "error local");
	} else {
		bool was_unconfirmed = t->unconfirmed;

		t->unconfirmed = false;
		t->following = t->st == 1;
		snprintf(t->note, sizeof(t->note), "%s%s", was_unconfirmed ? "reconectado: " : "",
			 t->st == 1 ? "la báscula está midiendo" : "respuesta de la báscula");
	}
	struct ap_live_tare now = *t;
	pthread_mutex_unlock(&live.mu);

	if (!ok) {
		printf("weight tare: %s /cal/zero sin respuesta (%s)\n", asked ? "PUT" : "GET",
		       rc == 0 ? ap_acq_status_str(r.status) : "error local");
		return;
	}
	/* the first answer after apisensd starts only learns the tare in use: no event */
	if (now.st >= 2 && (follow || asked) && now.st != st_before && st_before != -1) {
		char d[160];

		if (now.st == 2) {
			snprintf(d, sizeof(d), "cero #%u guardado: r0 %.2f -> %.2f uV (k %.3f sin cambio)", now.id,
				 now.prev, now.nw, now.k);
		} else {
			snprintf(d, sizeof(d), "cero #%u %s: se conserva r0 %.2f uV (ruido %.2f uV, tendencia %.2f uV)",
				 now.id, now.st >= 0 && now.st < 6 ? tare_names[now.st] : "?", now.r0, now.sd, now.tr);
		}
		event(db, "weight", "tare", d);
	}
}

/* One log line every SUMMARY_S with what the readings used to say (F10) */
static void summary(double last_cycle_ms)
{
	char s[256];
	size_t o = 0;

	pthread_mutex_lock(&live.mu);
	for (int i = 0; i < live.n_nodes && o < sizeof(s); i++) {
		const struct ap_live_node *l = &live.nodes[i];

		if (!l->addr[0]) {
			continue;
		}
		if (l->state == AP_NODE_OK && l->have_value) {
			o += (size_t)snprintf(s + o, sizeof(s) - o, "%s %.2f %s; ", l->kind, l->value, l->unit);
		} else {
			o += (size_t)snprintf(s + o, sizeof(s) - o, "%s %s; ", l->kind, ap_node_state_str(l->state));
		}
	}
	if (o < sizeof(s)) {
		snprintf(s + o, sizeof(s) - o, "%llu ciclos, el mas lento %.0f ms, ultimo %.0f ms",
			 (unsigned long long)live.cycles, live.max_cycle_ms, last_cycle_ms);
	}
	pthread_mutex_unlock(&live.mu);
	printf("RESUMEN %s\n", s);
}

int main(int argc, char **argv)
{
	const char *conf = "/etc/apisens/apisens.conf", *dbpath = "/var/lib/apisens/apisens.db";
	const char *keyfile = "/etc/apisens/psk", *identity = "apisens-kit";
	const char *webdir = "/usr/share/apisens/web";
	const char *user_conf = "/var/lib/apisens/user.conf", *flag = "/var/lib/apisens/configured";
	const char *pin_file = NULL, *wifi_req = NULL; /* both from the unit (F8) */
	const char *reset_req = NULL;                  /* F9: label key back after a reset */
	bool do_reset = false;
	long cycles = -1;
	unsigned port = 8080;
	bool metrics_on = true;
	struct ap_metrics prev = { 0 };
	struct ap_config cfg;
	struct ap_store *db = NULL;
	struct ap_acq *acq = NULL;
	struct ap_http_server *http = NULL;
	struct ap_web web = { 0 };
	uint8_t key[64];
	size_t key_len;
	int opt, bad;
	struct sigaction sa = { .sa_handler = on_signal };

	setvbuf(stdout, NULL, _IOLBF, 0); /* one log line at a time into journald */
	while ((opt = getopt(argc, argv, "c:d:k:i:n:p:w:Mu:f:t:W:R:v")) != -1) {
		switch (opt) {
		case 'v': verbose = true; break; /* every reading in the log */
		case 'R': reset_req = optarg[0] ? optarg : NULL; break;
		case 't': pin_file = optarg; break;
		case 'W': wifi_req = optarg[0] ? optarg : NULL; break;
		case 'u': user_conf = optarg; break;
		case 'f': flag = optarg; break;
		case 'M': metrics_on = false; break; /* no resource sampling (to measure TBD-06) */
		case 'c': conf = optarg; break;
		case 'd': dbpath = optarg; break;
		case 'k': keyfile = optarg; break;
		case 'i': identity = optarg; break;
		case 'n': cycles = atol(optarg); break;
		case 'p': port = (unsigned)atoi(optarg); break;
		case 'w': webdir = optarg; break;
		default:
			fprintf(stderr, "Uso: %s [-c conf] [-d db] [-k psk] [-i identidad] [-n ciclos] "
					"[-p puerto_web] [-w carpeta_web] [-M sin metricas] [-u user.conf] "
					"[-f bandera_configured] [-t pin_tecnico] [-W pedido_clave_wifi] "
					"[-R pedido_clave_etiqueta] [-v cada lectura en el log]\n", argv[0]);
			return 2;
		}
	}

	ap_config_defaults(&cfg);
	if (ap_config_load(conf, &cfg, &bad) != 0) {
		fprintf(stderr, "Configuracion %s invalida o ausente (linea %d)\n", conf, bad);
		return 1;
	}
	/* the user's part (F8): a missing file is normal before the bring-up */
	if (access(user_conf, F_OK) == 0 && ap_config_load_user(user_conf, &cfg, &bad) != 0) {
		printf("AVISO %s invalido (linea %d): se usan los valores del kit\n", user_conf, bad);
	}
	if (ap_acq_read_key(keyfile, key, sizeof(key), &key_len) != 0) {
		fprintf(stderr, "No se pudo leer la clave %s\n", keyfile);
		return 1;
	}
	if (ap_acq_open(&acq, identity, key, key_len) != 0) {
		memset(key, 0, sizeof(key));
		fprintf(stderr, "No se pudo iniciar libcoap con DTLS\n");
		return 1;
	}
	memset(key, 0, sizeof(key));
	if (ap_store_open(dbpath, &db) != 0) {
		fprintf(stderr, "No se pudo abrir la base %s\n", dbpath);
		ap_acq_close(acq);
		return 1;
	}
	read_boot_id();
	sigaction(SIGTERM, &sa, NULL);
	sigaction(SIGINT, &sa, NULL);

	struct node nodes[AP_LIVE_NODES] = {
		{ .kind = "temp", .path = "env/temp", .key = "t", .unit = "C", .addr = cfg.node_temp,
		  .range = AP_RANGE_TEMP, .n_rules = 2,
		  .rules = { { .type = AP_RULE_ABOVE, .limit = cfg.temp_max_c, .hysteresis = cfg.temp_hyst_c },
			     { .type = AP_RULE_BELOW, .limit = cfg.temp_min_c, .hysteresis = cfg.temp_hyst_c } },
		  .rule_name = { "temperatura alta", "temperatura baja" } },
		{ .kind = "weight", .path = "env/weight", .key = "w", .unit = "kg", .addr = cfg.node_weight,
		  .range = AP_RANGE_WEIGHT, .n_rules = 1,
		  .rules = { { .type = AP_RULE_RATE, .limit = cfg.weight_rate_kg, .window_s = cfg.weight_window_s } },
		  .rule_name = { "cambio de peso" } },
	};

	/* live state the web reads */
	snprintf(live.apiary, sizeof(live.apiary), "%s", cfg.apiary);
	snprintf(live.hive, sizeof(live.hive), "%s", cfg.hive);
	snprintf(live.boot_id, sizeof(live.boot_id), "%s", boot_id);
	live.poll_s = cfg.poll_s;
	live.started_mono_s = ap_web_now_mono_s();
	live.metrics_enabled = metrics_on;
	live.n_nodes = AP_LIVE_NODES;
	for (int i = 0; i < AP_LIVE_NODES; i++) {
		struct ap_live_node *l = &live.nodes[i];

		snprintf(l->kind, sizeof(l->kind), "%s", nodes[i].kind);
		snprintf(l->unit, sizeof(l->unit), "%s", nodes[i].unit);
		snprintf(l->addr, sizeof(l->addr), "%s", nodes[i].addr);
		l->n_rules = nodes[i].n_rules;
		for (int k = 0; k < nodes[i].n_rules; k++) {
			snprintf(l->rule_name[k], sizeof(l->rule_name[k]), "%s", nodes[i].rule_name[k]);
		}
	}
	live.cfg = cfg;
	live.configured = ap_is_configured(flag);
	live.tare.st = -1;
	live.tare.following = true; /* ask once at start: which tare is in use, a job left running? */
	live.tare.sd = live.tare.tr = live.tare.sdx = live.tare.trx = NAN;
	live.tare.r0 = live.tare.prev = live.tare.nw = live.tare.k = NAN;
	web.live = &live;
	web.db_path = dbpath;
	web.docroot = webdir;
	web.user_conf = user_conf;
	web.flag_path = flag;
	web.wifi_request = wifi_req;
	web.wifi_ifaddr = "/sys/class/net/wlan0/address";
	if (pin_file && ap_auth_load(&web.auth, pin_file) != 0) {
		printf("AVISO PIN de tecnico %s ausente o invalido: area tecnica cerrada\n", pin_file);
	}
	if (port > 0 && port < 65536 && ap_http_start((uint16_t)port, ap_web_handle, &web, &http) != 0) {
		printf("ERROR web no iniciada en el puerto %u (%s); el servicio sigue sin web\n", port,
		       strerror(errno));
		http = NULL;
	}

	printf("apisensd iniciado: %s / %s, cada %u s, nodos temp=[%s] peso=[%s], web :%u (%s), %s, boot %s\n",
	       cfg.apiary, cfg.hive, cfg.poll_s, cfg.node_temp, cfg.node_weight, port, webdir,
	       live.configured ? "configurado" : "MODO INSTALACION (sin configurar)", boot_id);
	event(db, "apisensd", "service", "iniciado");
	/* F10: tell systemd we run (Type=notify); then WATCHDOG=1 every cycle */
	(void)ap_notify(live.configured ? "READY=1\nSTATUS=Leyendo los sensores"
					: "READY=1\nSTATUS=Modo instalacion: esperando el asistente");
	double next_summary_s = ap_web_now_mono_s() + SUMMARY_S;

	struct timespec next;

	clock_gettime(CLOCK_MONOTONIC, &next);
	while (!stop && cycles != 0) {
		double c0 = ap_web_now_mono_s(), cms;
		bool reload;

		/* settings saved from the web: new names and thresholds take effect now */
		pthread_mutex_lock(&live.mu);
		do_reset = live.reset; /* F9: the web asked for a factory reset */
		reload = live.reload;
		if (reload) {
			live.reload = false;
			snprintf(cfg.apiary, sizeof(cfg.apiary), "%s", live.cfg.apiary);
			snprintf(cfg.hive, sizeof(cfg.hive), "%s", live.cfg.hive);
			cfg.temp_max_c = live.cfg.temp_max_c;
			cfg.temp_min_c = live.cfg.temp_min_c;
			cfg.temp_hyst_c = live.cfg.temp_hyst_c;
			cfg.weight_rate_kg = live.cfg.weight_rate_kg;
			cfg.weight_window_s = live.cfg.weight_window_s;
		}
		pthread_mutex_unlock(&live.mu);
		if (do_reset) {
			printf("Restablecimiento de fabrica pedido desde la web\n");
			break;
		}
		if (reload) {
			char d[256]; /* the event keeps the first 127 characters */

			nodes[0].rules[0].limit = cfg.temp_max_c;
			nodes[0].rules[0].hysteresis = cfg.temp_hyst_c;
			nodes[0].rules[1].limit = cfg.temp_min_c;
			nodes[0].rules[1].hysteresis = cfg.temp_hyst_c;
			nodes[1].rules[0].limit = cfg.weight_rate_kg;
			nodes[1].rules[0].window_s = cfg.weight_window_s;
			snprintf(d, sizeof(d), "ajustes desde la web: %s / %s, temp %.1f-%.1f C, peso %.2f kg en %.0f s",
				 cfg.apiary, cfg.hive, cfg.temp_min_c, cfg.temp_max_c, cfg.weight_rate_kg,
				 cfg.weight_window_s);
			event(db, "apisensd", "config", d);
		}

		cycle(acq, db, nodes, AP_LIVE_NODES, &cfg);
		if (!stop) {
			tare_step(acq, db, &nodes[1]);
		}
		cms = (ap_web_now_mono_s() - c0) * 1000.0;
		if (metrics_on) {
			struct ap_metrics m;

			ap_metrics_sample(&m, &prev, dbpath);
			prev = m;
			pthread_mutex_lock(&live.mu);
			live.metrics = m;
			pthread_mutex_unlock(&live.mu);
		}
		pthread_mutex_lock(&live.mu);
		live.cycles++;
		if (cms > live.max_cycle_ms) {
			live.max_cycle_ms = cms;
		}
		pthread_mutex_unlock(&live.mu);
		(void)ap_notify("WATCHDOG=1"); /* the loop is alive (F10) */
		if (ap_web_now_mono_s() >= next_summary_s) {
			summary(cms);
			next_summary_s += SUMMARY_S;
		}
		if (cycles > 0) {
			cycles--;
		}
		next.tv_sec += cfg.poll_s;
		while (!stop && cycles != 0 &&
		       clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL) == EINTR) {
		}
		struct timespec now;

		clock_gettime(CLOCK_MONOTONIC, &now);
		if (now.tv_sec > next.tv_sec + (time_t)cfg.poll_s) { /* fell behind: don't burst */
			next = now;
		}
	}

	(void)ap_notify("STOPPING=1");
	ap_http_stop(http);
	ap_store_close(web.db);
	if (do_reset) {
		/* F9, RF-10, ADR-006: the user's data goes (history, settings, the
		 * "configured" flag, a pending Wi-Fi key); the kit stays (config,
		 * PSK, Thread network, firmware). systemd starts us again
		 * (Restart=always) in installation mode with an empty base.
		 */
		char wal[512], shm[512];
		const char *wipe[] = { dbpath, wal, shm, user_conf, flag, wifi_req };
		size_t left = 0;

		ap_store_close(db);
		snprintf(wal, sizeof(wal), "%s-wal", dbpath);
		snprintf(shm, sizeof(shm), "%s-shm", dbpath);
		(void)ap_factory_reset(wipe, sizeof(wipe) / sizeof(wipe[0]), &left);
		if (reset_req) { /* ask the root helper to put the label's Wi-Fi key back */
			FILE *f = fopen(reset_req, "w");

			if (f == NULL || fputs("reset\n", f) < 0 || fclose(f) != 0) {
				printf("ERROR no se pudo pedir la clave Wi-Fi de la etiqueta (%s)\n", reset_req);
			}
		}
		ap_acq_close(acq);
		printf("RESTABLECIDO DE FABRICA: historial, ajustes y bandera borrados (%zu sin borrar); "
		       "el servicio se reinicia en modo instalacion\n", left);
		return left ? 1 : 0;
	}
	event(db, "apisensd", "service", stop ? "detenido por senal" : "fin de ciclos");
	ap_store_close(db);
	ap_acq_close(acq);
	printf("apisensd detenido\n");
	return 0;
}
