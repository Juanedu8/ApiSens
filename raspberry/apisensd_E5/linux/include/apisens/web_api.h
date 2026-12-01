/* web_api (RF-07, RF-13): what the web page reads.
 *   GET /                 index.html from the web folder
 *   GET /<file>           static file (plain name only)
 *   GET /api/status       live state: apiary, nodes, last values, freshness, alerts
 *   GET /api/readings?kind=temp|weight&limit=N   history, oldest first (N <= 2000)
 *   GET /api/events?limit=N                      newest events first (N <= 200)
 *   GET /api/metrics      CPU, memory, disk, network RX/TX, ports, OTBR/RCP, node health (F7)
 *   GET  /api/setup       bring-up state and the user's settings (F8)
 *   POST /api/setup       save apiary, hive and thresholds (form) -> user.conf
 *   POST /api/time        ms=<phone clock>: set the Pi's clock if it has no better source
 *   GET  /api/selftest    checks with a hint for each failure
 *   POST /api/setup/finish  create the "configured" flag if the self-test passes
 *   GET  /api/alerts      recent alerts only, for the beekeeper's page (F8, S-01)
 *   GET  /api/wifi        name of the device's own Wi-Fi network
 *   POST /api/wifi/key    key=<new key>: ask the root helper to change the AP key
 *   GET  /api/tech        is the technician area open, is this browser logged in
 *   POST /api/tech/login  pin=<PIN> -> session cookie; POST /api/tech/logout
 *   POST /api/reset       confirm=BORRAR: factory reset (F9, RF-10); the poll loop
 *                         deletes the user's data and exits, systemd restarts it
 *                         in installation mode
 *   GET  /api/tare        «Ajustar cero» (E5): what the weight node last said
 *   POST /api/tare/start  confirm=VACIA: ask the node for a new zero (it checks
 *                         the readings are steady before saving; k is kept)
 *   POST /api/tare/cancel cancel it before the node saves
 * Technician only (cookie): /api/events, /api/metrics and the "raw" detail of
 * the self-test. Captive portal: a request whose Host is a name (a phone's
 * connectivity check, redirected from port 80 on the AP) gets a 302 to the page.
 * The poll loop writes struct ap_live under its mutex; the web thread only reads
 * it, and opens its own read connection to the SQLite database.
 */
#ifndef APISENS_WEB_API_H_
#define APISENS_WEB_API_H_

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

#include "apisens/auth.h"
#include "apisens/config.h"
#include "apisens/http.h"
#include "apisens/metrics.h"
#include "apisens/store.h"
#include "apisens/validate.h"

#define AP_LIVE_NODES 2
#define AP_LIVE_RULES 2

struct ap_live_node {
	char kind[16];     /* "temp" | "weight" */
	char unit[8];      /* "C" | "kg" */
	char addr[46];     /* "" = not installed */
	enum ap_node_state state;
	bool have_value;
	double value;
	int64_t value_wall_ms;
	double value_mono_s;
	uint32_t max_age_s;
	int n_rules;
	char rule_name[AP_LIVE_RULES][32];
	bool alert_active[AP_LIVE_RULES];
	bool led_alert_confirmed; /* the node's LED shows the alert (PUT /act/alert acked) */
	char last_problem[96];
	int64_t problem_wall_ms;
	/* /sys/health of the node (F7) */
	bool have_health;
	double batt_mv, rssi_dbm, up_s, hsfail;
	char ver[16];
	unsigned reboots;          /* uptime went backwards since apisensd started */
	int64_t health_wall_ms;
};

/* «Ajustar cero» (E5): the web asks, the poll loop talks to the weight node's
 * /cal/zero over CoAPS and leaves here what the node last said.
 */
enum ap_tare_req { AP_TARE_REQ_NONE = 0, AP_TARE_REQ_START, AP_TARE_REQ_CANCEL };

struct ap_live_tare {
	enum ap_tare_req request; /* web -> poll loop, cleared when sent */
	bool following;           /* a job was started: keep asking until it ends */
	bool unconfirmed;         /* the last exchange got no answer: ask again */
	bool have;                /* at least one status from the node */
	int st;                   /* node state: 0 idle, 1 measuring, 2 saved, 3 unstable,
				   * 4 cancelled, 5 failed; -1 = none yet */
	unsigned id, n, need, max;
	double sd, tr, sdx, trx;  /* uV */
	double r0, prev, nw, k;   /* tare in use, before, measured; factor (uV, uV/kg) */
	char note[128];           /* what the loop last did, for the page */
	int64_t wall_ms;          /* when the node last answered */
};

struct ap_live {
	pthread_mutex_t mu;
	char apiary[48], hive[48];
	unsigned poll_s;
	char boot_id[40];
	double started_mono_s;
	int n_nodes;
	struct ap_live_node nodes[AP_LIVE_NODES];
	bool metrics_enabled;
	struct ap_metrics metrics;   /* last sample (F7) */
	uint64_t cycles;
	double max_cycle_ms;         /* slowest poll cycle so far */
	/* bring-up (F8) */
	bool configured;             /* the "configured" flag exists */
	bool reload;                 /* the web saved user.conf: the poll loop re-applies cfg */
	struct ap_config cfg;        /* kit + user configuration in force */
	/* factory reset (F9) */
	bool reset;                  /* the web asked for it: the poll loop wipes and exits */
	/* zero adjustment of the scale (E5) */
	struct ap_live_tare tare;
};

struct ap_web {
	struct ap_live *live;
	const char *db_path;
	const char *docroot;
	const char *user_conf;       /* /var/lib/apisens/user.conf */
	const char *flag_path;       /* /var/lib/apisens/configured */
	struct ap_store *db; /* opened lazily by the web thread */
	struct ap_auth auth;         /* technician PIN and sessions (web thread only) */
	const char *wifi_request;    /* file the root helper watches for a new AP key */
	const char *wifi_ifaddr;     /* /sys/class/net/wlan0/address: the SSID comes from it */
};

/* ap_http_handler for struct ap_web */
void ap_web_handle(const struct ap_http_req *req, struct ap_http_resp *resp, void *ctx);

/* Captive portal: Host is a DNS name that is not ours (tests: U-10) */
bool ap_web_host_is_foreign(const char *host);
/* New Wi-Fi key acceptable for WPA2-PSK: 8-63 printable ASCII */
bool ap_web_wifi_key_ok(const char *key);

/* Monotonic seconds (same clock as the ap_live times) */
double ap_web_now_mono_s(void);

#endif
