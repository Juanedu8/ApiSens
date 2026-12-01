# ApiSens F2 — contexto técnico del nodo de peso

Extracto del documento maestro del equipo (MASTER v2.2 y su registro hasta el 27 nov 2026), solo con lo que hace falta para F2. Lo que aquí dice «VERIFICADO» se verificó en el PC y el hardware del equipo; en tu hardware hay que volver a comprobarlo.

## 1. Requisitos y pruebas de F2

| ID | Qué dice | Criterio |
| --- | --- | --- |
| RF-02 | El sistema debe leer peso con la celda de 10 kg + HX711 sobre la maqueta | Error frente a 3 masas patrón ≤ **TBD-01**, tras tara y calibración |
| TBD-01 | Error máximo de peso (valor pendiente) | Se cierra con el datasheet del HX711 + medición con masas patrón (la celda es genérica, sin datasheet). **Tú propones el valor con la evidencia de I-02**; el equipo lo ratifica |
| RF-12 | Detectar fallas sin bloquearse | Distinguir dato inválido, obsoleto y sensor/nodo caído (ver hallazgo §7) |
| U-04 | Peso desde cuentas crudas y factor (unitaria) | ztest en `native_sim`, 9/9 hoy |
| I-02 | HX711 → nodo con masas patrón | **3 masas × 5 repeticiones**, con log |
| Compuerta F2 | — | Error ≤ TBD-01 **y** tara/factor persisten tras reinicio |

## 2. Hardware

| Pieza | Detalle |
| --- | --- |
| ESP32-C6 | Las del equipo son DevKitC de MUSE LAB (rev v0.1/v0.2, 4–16 MB). Flashear y consola por el **USB nativo** (303a:1001) |
| HX711 | Módulo XFW-HX711: E+, E−, A−, A+, B−, B+ / GND, DT, SCK, VCC; pads RATE 10/80 Hz. Datasheet (Avia): https://e2e.ti.com/cfs-file/__key/communityserver-discussions-components-files/73/HX711.pdf |
| Celda | Genérica tipo barra 10 kg, 4 hilos (rojo, negro, verde, blanco), flecha de carga, **sin datasheet** |

Reglas de montaje:

- Cablear siempre **sin energía**. Sensores a **3V3**, nunca a 5 V. Nunca unir 5 V ni 3V3 entre placas.
- ESP32-C6: no usar GPIO 8, 9, 15 (arranque; 9 es BOOT) ni 12, 13 (USB).
- HX711 a 3,3 V para que DT quede a nivel seguro para la ESP32 (ADR-010).
- HX711 a **10 Hz** (pad RATE): menos ruido; el peso cambia lento.
- Celda en voladizo según la flecha; carga muy por debajo de 10 kg.

## 3. Conexiones (tabla a llenar por la persona, con fotos)

| Señal | Desde | Hacia | Nota |
| --- | --- | --- | --- |
| HX711 VCC | módulo | ESP32 **3V3** | |
| HX711 GND | módulo | ESP32 GND | masa común |
| HX711 DT (DOUT) | módulo | ESP32 **GPIO19** | MISO del SPI2 |
| HX711 SCK (PD_SCK) | módulo | ESP32 **GPIO20** | MOSI del SPI2 |
| Celda rojo | celda | HX711 **E+** | |
| Celda negro | celda | HX711 **E−** | |
| Celda verde | celda | HX711 **A+** | |
| Celda blanco | celda | HX711 **A−** | En la placa del equipo quedó en E− por error: así A− queda al aire y no hay señal válida. **Confírmalo en la tuya** |
| Canal B (B+, B−) | — | sin conectar | |
| GPIO21, GPIO22 | — | **sin conectar** | el firmware los usa como reloj y chip-select internos del SPI2 |

Si el peso sale negativo al cargar, es por A+/A− invertidos: no hay que recablear, el factor `k` sale negativo y la masa se calcula bien.

## 4. Excitación del HX711 (paso 4)

El datasheet pide que AVDD = VBG·(R1+R2)/R2 (VBG = 1,25 V) quede **al menos 100 mV por debajo de VSUP**. Muchos módulos fijan AVDD ≈ 4,3 V pensando en 5 V; alimentado a 3,3 V el regulador no regula y AVDD ≈ VSUP. Mide **E+ a E−** (excitación de la celda) y **VCC a GND**, anótalos y, si no hay los 100 mV de diferencia, decláralo como limitación en el reporte (la calibración con masas compensa la escala, pero la excitación sigue la alimentación). El valor de `avdd` del overlay (3300 mV) **solo escala** el número crudo a µV; no cambia la masa calculada (la masa sale de la tara y el factor). Si mides otra cosa, puedes poner tu valor en `sensors/hx711.overlay` para que los µV sean reales: anótalo en `CAMBIOS.md`.

## 5. Firmware `firmware/node_weight`

Estructura de `lab8_golden` del curso (red Thread, CoAP con DTLS-PSK en UDP 5684, `/sys/health`, límite de peticiones, watchdog, arranque automático en la red guardada) con el peso. **Para F2 solo importa la parte del peso**; la red no se usa.

| Archivo | Qué hace |
| --- | --- |
| `src/weight.c`, `src/weight.h` | Cálculo puro: media, factor k, masa. Sin Zephyr (lo prueba U-04) |
| `src/reading.c` | Hilo que cada 1 s promedia 5 muestras del HX711 (≈0,5 s a 10 Hz), convierte a kg, rechaza fuera de −1 a 12 kg; guarda tara y factor en flash (settings `apisens/r0`, `apisens/k`, doubles); comandos `apisens`; alimenta el watchdog |
| `src/env_weight.c` | Recurso CoAP `/env/weight` (GET y Observe), CBOR `{"w": float32}` kg; 5.03 sin dato fresco (60 s) o sin calibrar. Contrato en `docs/api.md` |
| `sensors/hx711.overlay` | Driver de Zephyr `avia,hx711-spi` en SPI2: MISO = GPIO19 = DT, MOSI = GPIO20 = SCK, SCLK = GPIO21 y CS = GPIO22 internos; `gain = <128>`, `avdd = <3300>`, `spi-max-frequency = 1 MHz`; MOSI con `output-low` (SCK en reposo bajo) |
| `src/main.c`, `health.c`, `coaps_client.c`, `dtls_stats.c`, `rate_limit.c`, `watchdog.c` | Red y operación (no tocar para F2) |

El driver está en el árbol de Zephyr: `drivers/sensor/hx711_spi/` y su binding `dts/bindings/sensor/avia,hx711-spi.yaml`. Léelos si algo no cuadra (qué devuelve, cómo espera a que DOUT baje, qué propiedades acepta: ganancia, tasa, etc.).

Comandos de la consola del nodo:

| Comando | Qué hace |
| --- | --- |
| `apisens stats` | Último peso válido y su edad, último crudo (µV), calibración guardada, contadores (lecturas, fallidas, rechazadas) |
| `apisens raw` | Promedio de 20 muestras crudas (µV) |
| `apisens tare` | Plataforma vacía: guarda R0 en flash |
| `apisens cal <kg>` | Masa conocida encima: calcula y guarda k = (R − R0) / m |
| `apisens log on` / `off` | Imprime cada lectura / deja de hacerlo |
| `apisens reset` | Contadores a cero |
| `health` | Salud del nodo (uptime, etc.) |

Fórmulas (MASTER §5):

```text
k = (R_ref − R0) / m_ref        m = (R − R0) / k
```

Sin calibración el nodo no sirve peso (`/env/weight` responde 5.03).

## 6. Prueba U-04 (Ubuntu WSL, entorno activo)

```bash
cd <ruta>/compa/tests/unit/weight
west build -p always -b native_sim/native/64 -d build .
./build/zephyr/zephyr.exe
```

Esperado: `SUITE PASS - 100.00% [weight]: pass = 9, fail = 0` y `PROJECT EXECUTION SUCCESSFUL`. La prueba compila `../../../firmware/node_weight/src/weight.c`: no muevas las carpetas.

## 7. Hallazgo abierto (27 nov): HX711 ausente no se detecta

En la placa del equipo, **sin nada conectado**, `apisens stats` mostró `last raw: 0.0 uV` y `958 reads ... 0 failed ... 958 rejected` (rechazadas solo porque no había calibración). Es decir: el driver entrega 0 sin error cuando el módulo no está. Con calibración, ese 0 se convertiría en un peso «válido» = −R0/k, y el sistema no sabría que el sensor se perdió (incumple RF-12).

Qué se espera de ti (paso 7 de la tabla):

1. Reproducir: con el HX711 conectado y funcionando, desconectar (sin apagar, con cuidado) **DT**, luego **VCC**; anotar qué muestra `apisens stats`/`apisens raw` en cada caso.
2. Leer el driver `hx711_spi` para entender por qué no da error (por ejemplo: si no espera a que DOUT baje, o si con MISO al aire lee 0x000000).
3. Implementar una detección robusta en `src/reading.c` (o donde corresponda), por ejemplo:
   - pull-up en DT (`bias-pull-up` en el pin MISO del overlay) para que un módulo ausente lea 0xFFFFFF en vez de 0, y/o
   - tratar como **lectura fallida** una serie de N muestras crudas exactamente iguales (un HX711 real con celda siempre tiene ruido en los bits bajos), y
   - mantener la lógica del nodo de temperatura: 1 fallo → aviso, 3 seguidos → «Sensor lost», al volver → «Sensor back», y sin datos frescos 60 s → 5.03.
4. Probar que **no** da falsos positivos con la celda bien conectada (correr `weight_logger.py` 5 min sin que aparezcan fallas) y que **sí** detecta DT/VCC desconectados.
5. Documentarlo en `CAMBIOS.md` con el antes y el después.

## 8. Otras notas del equipo

- Si al arrancar todas las lecturas dan −19 (ENODEV), revisar primero el cableado y luego cómo deja el SPI de la C6 la línea SCK en reposo (si queda en alto más de 60 µs el HX711 se apaga).
- El nodo de temperatura del equipo es la referencia de comportamiento ante fallas (`Read failed`, `Sensor lost`, `Sensor back`, 5.03 a los 60 s).
- Contrato CoAP de `/env/weight`: `docs/api.md`. Si cambias algo que afecte lo que el nodo sirve, cambia primero `api.md` y avísalo en `CAMBIOS.md`.
