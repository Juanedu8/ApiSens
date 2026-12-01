# ApiSens CoAP API

Contracts the ApiSens nodes serve. Based on the course's `docs/api.md` (SoilSense);
if the firmware changes, this file changes first. Plain CoAP on UDP 5683 until F5,
CoAPS (DTLS-PSK) on UDP 5684 from F5.

**Transport from F5** (`firmware/node_temp`, from `lab8_golden`): DTLS 1.2,
`TLS_PSK_WITH_AES_128_CCM_8`, PSK identity `apisens-kit`, the key in
`secrets.conf` (never in git). Each client may send 8 requests per 10 s; more
get `4.29 Too Many Requests` with Max-Age = seconds until it may retry.

## `/sys/health` — node health (from F5, unchanged from `lab8_golden`)

`GET` and Observe (CON notification every 60 s), Content-Format 60, payload
`{"batt": uint mV (simulated, the boards run from USB), "rssi": int dBm of the
parent or best router link (-127 = no link), "up": uint s since boot,
"hsfail": uint failed DTLS handshakes since boot, "ver": text firmware
version}`, Max-Age = report period. Real example (27 nov):
`A5 64 batt 19 0CE3 64 rssi 38 34 62 up 18 76 66 hsfail 00 63 ver 65 "1.0.0"`
= `{"batt": 3299, "rssi": -53, "up": 118, "hsfail": 0, "ver": "1.0.0"}`.

## `/env/temp` — hive temperature (temperature node, `firmware/node_env`)

Unchanged from the course contract (Lab 4): `GET` and Observe, Content-Format 60,
payload `{"t": float16}` in °C (6 bytes, `A1 61 74 F9 hh ll`), DS18B20 accuracy
±0.5 °C, Max-Age = 60 s minus the reading's age, `5.03 Service Unavailable` with
text `no fresh reading` and Max-Age 10 when no accepted reading is younger than 60 s.

## `/env/weight` — mass on the platform (weight node, `firmware/node_weight`)

| | |
|---|---|
| **Methods** | `GET`, `GET` + Observe (RFC 7641) |
| **Content-Format** | `60` (`application/cbor`) |
| **Payload** | `{"w": float32}`, kg, always 8 bytes |
| **Max-Age** | 60 s minus the reading's age |
| **Observe policy** | NON notification when the value moved > 0.05 kg since the last one; CON heartbeat after 45 s without one |
| **Accuracy** | ≤ TBD-01 after tare and calibration (MASTER §3) |
| **Plausibility** | values outside −1 to 12 kg are rejected and never served |
| **Not calibrated** | no reading is served until `apisens tare` and `apisens cal <kg>` have been run once; GET answers 5.03 |
| **No fresh reading** | when no accepted reading is younger than 60 s: `5.03 Service Unavailable`, Max-Age 10, text payload `no fresh reading` |

```
A1            map, 1 pair
61 77         text, 1 byte: "w"
FA xx xx xx xx  single-precision float (IEEE 754), big-endian
```

| `w` (kg) | Wire bytes |
|---|---|
| 0.0 | `A1 61 77 FA 00 00 00 00` |
| 1.0 | `A1 61 77 FA 3F 80 00 00` |
| 2.5 | `A1 61 77 FA 40 20 00 00` |

## `/cal/zero` — «Ajustar cero» of the scale (weight node, from E5, 1 dic 2026)

New tare (zero) measured by the node and saved only if the readings are steady; the
factor `k` is never changed. CoAPS only (same DTLS-PSK as the other resources), so only
a holder of the kit key (apisensd on the Raspberry) can change the tare. Counts against
the same request budget (8 per 10 s).

| | |
|---|---|
| **Methods** | `PUT` (start / cancel), `GET` (status) |
| **Request (PUT)** | Content-Format 60, exactly `{"op": 1}` = start (`A1 62 6F 70 01`) or `{"op": 0}` = cancel (`A1 62 6F 70 00`); anything else → `4.00` |
| **Response** | PUT → `2.04 Changed`, GET → `2.05 Content`; both Content-Format 60 with the status map below |
| **Start while running** | the running job continues and is reported (idempotent: a retransmitted start does not restart it) |
| **Procedure** | one reading per second (mean of 5 HX711 samples) into 10-s windows. After each window the last 3 windows are checked: each standard deviation ≤ `sdx` (2.0 µV ≈ 6 g) **and** spread of their means ≤ `trx` (1.5 µV ≈ 4.5 g). Stable → `r0` = mean of those 3 means, saved to flash (`apisens/r0`, one atomic settings record) and used at once. Not stable after 9 windows (90 s) → `unstable`, previous tare kept. A failed read → `failed`. Cancel before the save → `cancelled`. |
| **After a lost reply** | the node finishes the job on its own; `GET` tells which tare is in use (`r0`) and how the last job ended (`st`, `id`) |

Status map (all numbers; floats are float32, `NaN` when not measured yet):

| Key | Meaning |
|---|---|
| `st` | 0 idle (no job since boot), 1 measuring, 2 saved, 3 unstable, 4 cancelled, 5 failed |
| `id` | job number since the node booted (0 = none) |
| `n`, `need`, `max` | windows measured, quiet windows needed (3), windows before giving up (9) |
| `sd`, `tr` | worst standard deviation of the last windows and spread of their means, µV |
| `sdx`, `trx` | their limits, µV |
| `r0` | tare in use now, µV |
| `prev`, `new` | tare when the job started; tare the job measured (in use only if `st` = 2) |
| `k` | factor in use, µV/kg (unchanged) |

Since E6 the status map has 14 pairs: also `cs` (uint), the number of calibration
changes since the node booted.

## `/cal/set` — tare and factor together (weight node, from E6, 1 dic 2026)

| | |
|---|---|
| **Methods** | `PUT` only, CoAPS |
| **Request** | exactly `{"r0": float64, "k": float64}` = `A2 62 72 30 FB <8 B> 61 6B FB <8 B>` (24 bytes); r0 in µV, k in µV/kg |
| **Effect** | both written in one settings record (`apisens/cal`, two doubles: atomic) and used at once; on boot `apisens/cal` wins over the older `apisens/r0` and `apisens/k` |
| **Responses** | `2.04` + the `/cal/zero` status map (new `r0`, `k`, `cs`); `4.00` other payload or unusable pair (k ≈ 0, not finite); `4.09` while a zero adjustment runs; `5.00` flash write failed (previous pair kept) |
| **After a lost reply** | `GET /cal/zero` tells which `r0`/`k` are in use |

The Modo Usuario of the dashboard (E6) measures the candidate on the Raspberry and sends
it here; «Ajustar cero» also writes the combined record (k unchanged).

On the Raspberry, `apisensd` drives it from the web: `POST /api/tare/start` (form
`confirm=VACIA`), `POST /api/tare/cancel`, `GET /api/tare` (what the node last said; see
`apisensd`'s `web_api.h`).

## CDDL

```
env-reading   = { t: float16 }   ; °C
weight-reading = { w: float32 }  ; kg
zero-request   = { op: 0 / 1 }   ; 0 cancel, 1 start
zero-status    = { st: uint, id: uint, n: uint, need: uint, max: uint,
                   sd: float32, tr: float32, sdx: float32, trx: float32,
                   r0: float32, prev: float32, new: float32, k: float32, cs: uint }
cal-set        = { r0: float64, k: float64 }   ; uV, uV/kg
```
