# ApiSens F2 — nodo de peso: estado y guía para continuar

Actualizado: 2026-12-01. Autor del trabajo de campo: Phillip, con un agente (Claude Code) en su PC.
Bitácora detallada paso a paso: [`BITACORA_F2.md`](BITACORA_F2.md). Cambios de código y configuración: [`CAMBIOS.md`](CAMBIOS.md).
Todas las evidencias están en [`evidence/F2/`](evidence/F2/) (los nombres de archivo abajo son relativos a esa carpeta).

Estados: **VERIFICADO** (con evidencia), **REPORTADO** (dicho por la persona), **PENDIENTE**.

## Estado en una tabla

| Etapa | Qué se buscaba | Estado |
| --- | --- | --- |
| 1 | Importar F2, compilar `node_weight` con HX711, U-04 | VERIFICADO (U-04 9/9) |
| 2 | Flashear y ver respuesta del HX711 a la carga | VERIFICADO, tras corregir `line-idle-low` |
| 3 | Tara y calibración persistentes; I-02 (3 masas × 5) | VERIFICADO; TBD-01 propuesto, falta ratificar y confirmar la balanza de referencia |
| 4 | Raspberry Pi (OTBR) consulta `/env/weight` por CoAPS sobre Thread; dashboard | VERIFICADO (CoAPS directo, `apisensd`, `/api/status` y capturas del dashboard en E5) |
| 5 | «Ajustar cero» desde el dashboard | VERIFICADO de extremo a extremo e instalado (8080); 4.29 explicado en E6 |
| 7 | Cierre F2: reporte, RF-12 y TBD-01 | **CERRADO en banco** (TBD-01 = ±50 g aprobado; RF-12 verificado); multímetro PENDIENTE |
| 6 | Modo Usuario, Modo Desarrollador, referencia y alertas | Modo Usuario VERIFICADO; Modo Desarrollador VERIFICADO con 11/15 ciclos válidos; referencia y alertas PENDIENTES de hardware; **servicio del 8080 detenido hasta instalar** |

## Datos que cambian entre equipos

| Dato | Valor en el PC de Phillip | Cómo obtenerlo en otro equipo |
| --- | --- | --- |
| Puerto del nodo de peso (WSL) | `/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_F0:F5:BD:0E:E3:08-if00` (ttyACM0 o ttyACM3 según el orden de conexión) | `ls -l /dev/serial/by-id/`; usar siempre la ruta by-id |
| BUSID / COM del nodo de peso (Windows) | 1-4 / COM8 | `usbipd list`; para saber qué MAC es cada COM: `Get-PnpDevice` y la propiedad `DEVPKEY_Device_Parent` del COM (el padre trae la MAC) |
| Raspberry Pi | `<usuario-rpi>@<ip-rpi>` (hostname `Bernando`, IP por DHCP del hotspot) | En la Raspberry: `whoami; hostname -I`; desde Windows: `arp -a` buscando su MAC |
| Dirección Thread del nodo (ML-EID) | `fd6a:f7a3:45ff:3c65:ac08:dcf0:c656:2513` | En la consola del nodo: `ot ipaddr mleid` |
| Red Thread | `OpenThread-adf4`, canal 14, PAN 0xadf4 | `ot networkname`, `ot channel` (nunca copiar el dataset completo a documentos) |
| Workspace Zephyr | `~/zephyrproject` (venv `~/zephyrproject/.venv`) | — |

Credenciales: la PSK DTLS se escribe siempre como `<PSK>`; la contraseña de la Raspberry no se documenta (el acceso es con llave SSH).

## Etapa 1 — Importar F2 y compilar

- **Objetivo:** dejar `firmware/node_weight` compilando con el HX711 y comprobar la lógica de peso con U-04.
- **Qué se importó** desde `F2.rar` (`compa/`) a `/mnt/c/ApiSens`: `firmware/node_weight/`, `tests/unit/weight/`, `tools/`, `entorno/`, `entrega/`, `docs/api.md`, `CLAUDE.md`, `LEEME_AGENTE.md`, `CONTEXTO_F2.md`, `PLANTILLA_REPORTE_F2.md`. 37 archivos comparados byte a byte: sin diferencias ni conflictos. `firmware/hx711` (app de caracterización de Phillip, GPIO4/5, bit-bang) se conservó aparte.
- **Entorno:** Zephyr `v4.4.0-14909-g3da09b481f0e` (contiene el commit del equipo `bf226c62`), Zephyr SDK 1.0.1, west 1.5.0. Target `esp32c6_devkitc/esp32c6/hpcore`. El parche `entorno/zephyr_esp32c6_devkitc_hpcore.patch` **no** se aplicó: la consola USB la da `usb_console.overlay` y la placa tiene 16 MB (el build de 8 MB sirve).
- **Clave:** el firmware exige `firmware/node_weight/secrets.conf` (no se entrega). Ver Etapa 4 para la clave actual.
- **Compilar** (Ubuntu WSL, entorno activo con `source ~/zephyrproject/.venv/bin/activate && export ZEPHYR_BASE=~/zephyrproject/zephyr`):

  ```bash
  cd /mnt/c/ApiSens/firmware/node_weight
  west build -p always -b esp32c6_devkitc/esp32c6/hpcore -d build . -- \
    "-DEXTRA_DTC_OVERLAY_FILE=sensors/hx711.overlay;usb_console.overlay" \
    "-DEXTRA_CONF_FILE=usb_console.conf;secrets.conf"
  ```

  Binario: `firmware/node_weight/build/zephyr/zephyr.bin` (y `zephyr.elf`). FLASH 8,58 %, 0 advertencias del compilador. El DTS generado tiene `spi2` en `okay` con `hx711@0` (`avia,hx711-spi`, gain 128, avdd 3300) y `.config` tiene `CONFIG_HX711_SPI=y`. Evidencia: `2026-11-29_build.log`.
- **U-04:**

  ```bash
  cd /mnt/c/ApiSens/tests/unit/weight
  west build -p always -b native_sim/native/64 -d build . && ./build/zephyr/zephyr.exe
  ```

  Resultado: `SUITE PASS - 100.00% [weight]: pass = 9, fail = 0`. Evidencia: `2026-11-29_U-04.log`. **PENDIENTE:** repetir U-04 al final (paso 15 de LEEME_AGENTE); `weight.c`/`weight.h` no se tocaron.

## Etapa 2 — Flasheo y respuesta del HX711

- **Cableado final (REPORTADO por Phillip, confirmado por lectura):** HX711 VCC → 3V3, GND → GND, DT → GPIO19, SCK → GPIO20. GPIO21 y GPIO22 sin conectar (reloj y CS internos del SPI2).
- **Placa:** ESP32-C6 (QFN40) rev v0.1, MAC f0:f5:bd:0e:e3:08, flash 16 MB (`2026-11-29_flash_id.log`).
- **Flasheo:**

  ```bash
  west flash -d build --esp-device /dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_F0:F5:BD:0E:E3:08-if00
  ```

  Debe terminar en `Hash of data verified`.
- **Fallo inicial:** con el overlay original, `hx711@0 not ready` y `Read failed (-19)` en el 100 % de las lecturas (`2026-11-29_arranque.log`). La app `firmware/hx711` compilada con un overlay temporal en GPIO19/20 sí leía, así que el cableado estaba bien.
- **Corrección:** `line-idle-low;` en `&spi2` de `sensors/hx711.overlay`. Sin eso el SPI de la ESP32 deja MOSI (= PD_SCK) en alto entre transferencias y el HX711 se apaga. Detalle y diff en `CAMBIOS.md`, cambio 1. Tras corregir: 0 lecturas fallidas (`2026-11-29_arranque_etapa2.log`).
- **Pruebas físicas:** series de `apisens raw` en vacío y con carga (`2026-11-29_respuesta_carga.csv`): ruido en vacío 0,3–1,1 µV; la carga se distingue más de 300 veces por encima del ruido.
- **Lección:** el driver entrega µV enteros, así que la resolución por muestra es ~1 µV ≈ 3 g.

## Etapa 3 — Tara, calibración, persistencia e I-02

- **Montaje:** la celda estaba suelta dentro de una caja; con eso el cero se corría hasta 150 g en cada ciclo (`2026-11-30_calibracion.log`, `2026-11-30_calibracion_retorno.csv`). **Hay que fijar la celda** (extremo fijo atornillado, plataforma en el otro, barra al aire). Tras fijarla el ciclo fue repetible (`2026-11-30_en_vivo.csv`).
- **Procedimiento:** con la plataforma vacía y la lectura estable (sin tendencia), `apisens tare`. Con la masa de 806 g estable, `apisens cal 0.806`. Retirar la masa y comprobar que vuelve a ~0. Reiniciar y comprobar que `apisens stats` y el arranque muestran la misma calibración.
- **Parámetros guardados:** `r0 = 42,0 µV`, `k = 333,747 µV/kg` (a 1 % de la caracterización previa, 330,7 µV/kg). Al retirar la masa: -1,4 g. Evidencia: `2026-11-30_tara_final.log`, `2026-11-30_calibracion_final.log`.
- **Persistencia:** tras reiniciar, `Calibration loaded: r0 42.0 uV, k 333.747 uV/kg` y lectura válida sin volver a calibrar (`2026-11-30_tara_tras_reinicio.log`). También sobrevivió al reflasheo de la Etapa 4.
- **I-02** (`2026-11-30_I-02.csv`, resumen en `2026-11-30_I-02_resumen.csv`): 546, 687 y 806 g (806 = masa de calibración), 5 colocaciones independientes cada una, lectura ~20 s después de colocar, misma tara y factor:

  | Masa | Promedio | Error abs. medio | Dispersión | Error máx. |
  | --- | --- | --- | --- | --- |
  | 546 g | 532,2 g | 13,8 g | 6,1 g | 20,8 g |
  | 687 g | 665,2 g | 21,8 g | 2,2 g | 25,0 g |
  | 806 g | 773,2 g | 32,8 g | 2,6 g | 36,0 g |

  **Peor error de las 15 mediciones: 36,0 g (4,5 %).** El error lo domina la deriva del cero: en vacío bajó de -15 a -42 g durante la serie (~1 g/min). Restando el cero previo a cada colocación, ningún error pasa de 12,2 g.
- **TBD-01 (propuesta, la ratifica el equipo):** ±50 g con una sola tara; ±15 g si el nodo corrige el cero con la plataforma vacía antes de medir.
- **PENDIENTE:** confirmar con qué balanza y con qué resolución se pesaron las masas (los valores 546/687/806 g son REPORTADOS). En la Etapa 4 el cero en vacío ya estaba en -0,207 kg: hay que volver a tarar antes de usar la báscula (ver «Calibración de la báscula»).

## Etapa 4 — Raspberry Pi (OTBR) ↔ nodo de peso

- **Acceso:** por SSH con una llave dedicada generada en WSL (`~/.ssh/apisens_rpi_ed25519`; la parte pública está en `~/.ssh/authorized_keys` de la Raspberry):

  ```bash
  ssh -i ~/.ssh/apisens_rpi_ed25519 <usuario-rpi>@<ip-rpi>
  ```

  Para un equipo nuevo: `ssh-keygen -t ed25519 -f ~/.ssh/apisens_rpi_ed25519` y luego `ssh-copy-id -i ~/.ssh/apisens_rpi_ed25519.pub <usuario-rpi>@<ip-rpi>` (pide la contraseña una sola vez).
- **OTBR y RCP:** `otbr-agent` (servicio systemd) usa un RCP conectado **por UART a los pines de la Raspberry**: `spinel+hdlc+uart:///dev/ttyAMA0?uart-baudrate=460800`, interfaz `wpan0`. La ESP32 de reserva por USB (BUSID 3-2 / COM16, MAC E8:F6:0A:FB:7F:F4) **no se usó** ni se flasheó. Evidencia: `2026-12-01_E4_otbr_rpi.log`.
- **Nodo de peso en la red:** ya estaba unido a `OpenThread-adf4` (rol `leader`; la Raspberry es el router 0x1800). `ping -6` desde la Raspberry: 5/5, ~21 ms. No se tocó su configuración Thread. Evidencia: `2026-12-01_E4_nodo_thread.log`.
- **Cómo identificar el nodo:** en Windows, `usbipd list` muestra el COM; el COM se asocia a la MAC con `Get-PnpDevice`. En WSL, la ruta `/dev/serial/by-id/...<MAC>-if00`. En la consola, `apisens stats` responde solo en el nodo de peso. La dirección que usa la Raspberry está en `/etc/apisens/apisens.conf` (`node_weight = …`) y debe coincidir con `ot ipaddr mleid` del nodo.
- **Consulta directa (cliente usado):** `coap-client-openssl` (libcoap 4.3.4, ya instalado en la Raspberry), envuelto en `tools/agente/rpi/get_weight.sh` (copiar a `~/apisens_e4/` en la Raspberry):

  ```bash
  coap-client-openssl -m get -u apisens-kit -k "<PSK>" -B 20 -o salida.bin "coaps://[<ML-EID nodo>]/env/weight"
  ```

  El script lee la PSK del archivo local de la Raspberry `~/apisens/conf/psk` (permisos 600) y decodifica el CBOR `A1 61 77 FA <float32 BE>` a kg según `docs/api.md`. El cliente del propio equipo es `apisensd` (C, libcoap); su herramienta `apisens-get` está en `~/apisens/linux/src/apisens_get.c`, pero no estaba instalada.
- **Clave DTLS:** al principio el nodo tenía la clave de prueba de la Etapa 1 y `apisensd` (que usa `/etc/apisens/psk` para los dos nodos) fallaba con `weight unreachable`. El nodo registró 9106 handshakes fallidos, todos de `apisensd`. Phillip copió la PSK del equipo a `secrets.conf` sin mostrarla:

  ```bash
  cp /mnt/c/ApiSens/firmware/node_weight/secrets.conf ~/secrets_prueba.bak && (umask 077; printf 'CONFIG_LAB_PSK="%s"\n' "$(ssh -i ~/.ssh/apisens_rpi_ed25519 <usuario-rpi>@<ip-rpi> cat apisens/conf/psk | tr -d '\r\n')" > /mnt/c/ApiSens/firmware/node_weight/secrets.conf)
  ```

  Luego: recompilar, flashear, y comprobar `Calibration loaded` y `hsfail: 0` (`2026-12-01_E4_*_cambio_clave.log`, `CAMBIOS.md` cambio 2).
- **Prueba de tres estados** (`2026-12-01_E4_tres_estados.csv`; script `tools/agente/tri.sh`): en cada fila, lectura local (`apisens stats`), CoAPS directo desde la Raspberry y dashboard (`GET http://127.0.0.1:8080/api/status` en la Raspberry), tomadas en unos 5 s:

  | Condición | Local | CoAPS directo | Dashboard | Temperatura en el dashboard |
  | --- | --- | --- | --- | --- |
  | Vacía | -0,204 a -0,207 kg | -0,2049 a -0,2067 kg | -0,204 a -0,207 kg | 18,44 °C (edad ≤ 4 s) |
  | 806 g | 0,602 kg | 0,6023 kg | 0,602 kg | 18,44 °C |
  | Vacía | -0,207 kg | -0,2067 kg | -0,207 kg | 18,44 °C |

  El valor remoto y el del dashboard siguen al local (diferencia ≤ 1,7 g). El cambio con carga es +0,807 kg. El cero en vacío está desplazado -207 g respecto a la tara de la Etapa 3 (se registró tal cual, sin nueva tara). `apisensd` registró `alert_raised: cambio +0.810 kg` y `-0.810 kg` (`2026-12-01_E4_apisensd_dashboard.log`). Las consultas iniciales con la clave de prueba están en `2026-12-01_E4_local_vs_remoto.csv`.
- **PENDIENTE:**
  1. Captura de pantalla del dashboard (`http://<ip-rpi>:8080`) actualizándose al poner y quitar la masa. La API ya se verificó; el HTML responde HTTP 200 desde el PC.
  2. `apisensd` manda `PUT /act/alert` al nodo de peso, que no tiene ese recurso; hay que quitarlo del servicio o agregar el recurso al nodo (decisión del equipo).
  3. Hallazgo abierto de F2 (paso 7 de LEEME_AGENTE): detectar HX711 desconectado. No se trabajó.

## Etapa 5 — «Ajustar cero» (primer paso de «Calibración de la báscula»)

- **Objetivo:** que desde el dashboard se pueda volver a poner la báscula en cero cuando el cero se corre, sin tocar el factor, guardando solo si la lectura está estable.
- **Cómo funciona:** página → `POST /api/tare/start` (confirm=VACIA) → `apisensd` → `PUT coaps://[nodo]/cal/zero {"op":1}` con la PSK del kit → el nodo mide ventanas de 10 s y guarda r0 solo si las 3 últimas tienen ruido ≤ 2,0 µV y deriva ≤ 1,5 µV (máx. 90 s). `apisensd` pregunta `GET /cal/zero` cada 10 s; si pierde la comunicación lo marca «sin confirmar» y, al reconectar, confirma qué tara quedó. Contrato: `docs/api.md` (`/cal/zero`). Código: CAMBIOS.md, cambios 3 y 4; parche de la Raspberry en `raspberry/apisensd_E5/`.
- **Resultados** (bitácora, filas E5):

  | Prueba | Resultado | Evidencia |
  | --- | --- | --- |
  | Dashboard antes del cambio (vacío / 806 g / vacío) | -0,21 → 0,60 → -0,20 kg, temperatura al día | `2026-12-01_E5_dashboard_*.jpg` |
  | Ajuste con la plataforma vacía | -0,20 → 0,00 kg; r0 42,00 → -26,74 µV; k sin cambio | `2026-12-01_E5_cero_guardado.jpg` |
  | Persistencia tras reiniciar el nodo | `Calibration loaded: r0 -26.7 uV, k 333.747` | `2026-12-01_E5_persistencia_reinicio.log` |
  | Cancelar | Se conserva la tara | `2026-12-01_E5_cancelado.jpg` |
  | Corte de comunicación a mitad del ajuste | El nodo guardó solo; `apisensd` lo confirmó al reconectar | `2026-12-01_E5_corte_comunicacion.log` |
  | Lectura inestable (plataforma empujada) | `inestable`, se conserva r0 -26,13 µV | `2026-12-01_E5_inestable.log` |
  | Instalado en el servicio (8080) | Botón visible, peso 0,00 kg, temperatura al día | `2026-12-01_E5_instalacion.log`, `2026-12-01_E5_dashboard_8080_instalado.jpg` |

- **Reproducir:**
  1. Nodo: compilar y flashear `firmware/node_weight` como en la Etapa 1 (incluye `src/cal_zero.c`). Prueba local sin Raspberry: en la consola, `apisens zero start` y luego `apisens zero` para ver el estado.
  2. Raspberry: copiar `raspberry/apisensd_E5/linux/*` sobre una copia del código del equipo (o aplicar el parche con `patch -p1`), y luego `make build/apisensd && make test && make test-web`.
  3. Probar sin tocar el servicio: `./build/apisensd -c <copia de apisens.conf> -d prueba.db -k <archivo PSK> -p 8081 -w ./web -u user.conf -f configured` y abrir `http://<ip-rpi>:8081`. No dejar las dos instancias corriendo mucho tiempo: entre las dos superan el límite de peticiones del nodo.
  4. Instalar: `sudo sh ~/apisens_e5/instalar_e5.sh` (revertir: `… revertir`).
  5. En la página, «Calibración de la báscula» → «Ajustar cero» → «Sí, está vacía»; no tocar la plataforma unos 30 a 90 s.
- **PENDIENTE:**
  - **4.29 esporádico:** reinstalado con la consulta cada 10 s, en el ajuste final todavía apareció un `4.29` aislado (el peso faltó 5 s y volvió solo). Solo `/env/weight`, `/sys/health` y `/cal/zero` cuentan para el límite, así que lo más probable es que cuenten las retransmisiones CoAP (CON) de libcoap. Opciones para el equipo: no contar dos veces el mismo Message ID en `rate_limit.c`, o subir `CONFIG_LAB_RATE_LIMIT_MAX`.
  - **Modos de calibración:** faltan los modos «Usuario» (hasta 2 ciclos por masa) y «Prueba» (5 ciclos por masa) para calibrar el factor.

## Etapa 6 — Modo Usuario, Modo Desarrollador y referencia de la colmena

- **Objetivo:** completar «Calibración de la báscula» en el dashboard: calibrar (tara y factor) desde la página, medir la precisión con 5 ciclos por masa y vigilar la colmena contra una referencia.
- **Código:** nodo, `/cal/set` (CAMBIOS.md, cambio 5); Raspberry, `apisensd` E6 (cambio 6), con el parche en `raspberry/apisensd_E6/`; contrato en `docs/api.md`.
- **Compilar y desplegar:**
  1. Nodo: el comando de la Etapa 1 y luego `west flash -d build --esp-device <by-id>`.
  2. Raspberry: aplicar el parche sobre una copia del código del equipo (`patch -p1`, o copiar `raspberry/apisensd_E6/linux/*`) en `~/apisens_e6/linux`, y luego `make build/apisensd && make test && make test-web`.
  3. Prueba sin tocar el servicio (con el servicio detenido, para no superar el límite de peticiones del nodo): `cd ~/apisens_e6 && ./linux/build/apisensd -c test.conf -d test.db -k <archivo PSK> -p 8081 -w ~/apisens_e6/linux/web -u user.conf -f configured -M`.
  4. Instalar: `sudo sh ~/apisens_e6/instalar_e6.sh`. Respalda en `*.antes_E6`, detiene las copias de prueba y reinicia `apisensd`. Para revertir: `… revertir`.
- **Resultados con la báscula real (copia en el 8081):**

  | Prueba | Resultado | Evidencia |
  | --- | --- | --- |
  | Modo Usuario, una masa (806 g) | Guardado; con la calibración anterior la masa marcaba 810,8 g | `2026-12-01_E6_usuario_recorrido1b_seguimiento.log` |
  | Fallo seguro al guardar | Un mensaje mal formado → 4.00 → «No se guardó», calibración activa intacta | `…_recorrido1_seguimiento.log` |
  | Persistencia tras reiniciar el nodo | Tara y factor recuperados (r0 -25,5 µV, k 335,749 µV/kg) | `2026-12-01_E6_usuario_persistencia_reinicio.log` |
  | Modo Usuario con comprobaciones | Guardado r0 -25,33 µV, k 335,054 µV/kg; 687 g → +6,4 g; «506 g» (escrito por error, era 546) → 549,3 g | `…_recorrido2_seguimiento.log` |
  | Cancelar | Conserva la calibración activa | `…_cancelar_seguimiento.log` |
  | Modo Desarrollador (546/687/806 × 5) | 806 g: error medio 0,6 g (máx. 0,8); 687 g: 5,4 g (máx. 6,6); 546 g: 1 ciclo válido (+2,9 g), 4 hechos con la masa de 687 g; deriva del cero 3,2 g | `2026-12-01_E6_desarrollador_precision.csv`, `…_tabla.jpg` |

  **Comparación con el banco de E3 (I-02, mismas masas):** el error medio bajó de 32,8 a 0,6 g en 806 g y de 21,8 a 5,4 g en 687 g. La mejora viene de la nueva calibración y de que esta serie fue corta (la deriva del cero fue de 3,2 g, frente a ~27 g en E3). En 546 g solo hay un ciclo válido (+2,9 g, frente a un error medio de 13,8 g en E3).
- **4.29:** la causa principal fueron dos copias de prueba de E5 que siguieron consultando el nodo después de instalar (corregido en el instalador E6). Además, en la consola del nodo se ve que libcoap repite una consulta 2 o 3 veces en un segundo cuando la sesión DTLS se rehace (por ejemplo, tras reiniciar el nodo), y el nodo cuenta cada repetición. Durante los asistentes, `apisensd` solo pide el peso cada 2 s. En los registros de las pruebas de E6 no aparecieron eventos `4.29` mientras había una sola instancia.
- **PENDIENTE (las pruebas se detuvieron por decisión de Phillip):**
  1. **El servicio del 8080 está detenido.** Para volver a ponerlo en marcha: `sudo sh ~/apisens_e6/instalar_e6.sh` (recomendado, instala E6) o `sudo systemctl start apisensd` (vuelve a E5). Después, comprobar en el 8080 que peso y temperatura se actualizan.
  2. **Bloque 3 sin probar con hardware:** «Colmena colocada», aprendizaje de la referencia, persistencia al reiniciar `apisensd` y alertas al agregar y retirar carga. Solo lo cubre U-12.
  3. Repetir 4 ciclos de 546 g en el Modo Desarrollador para tener las 15 colocaciones válidas.
  4. Probar el segundo ciclo por masa en el Modo Usuario y el margen del 15 %.
- **Repetir con la base definitiva y la colmena:**
  - Modo Usuario (calibración) y Modo Desarrollador (3 masas × 5) sobre la base definitiva.
  - Revisar los límites de estabilidad (2,0 y 1,5 µV, ventanas de 10 s, 90 s) con la colmena real, que tendrá más movimiento.
  - Ajustar los umbrales provisionales de la referencia y su aviso: 0,5 kg y 20 s para «Colmena colocada»; `weight_rate_kg` (0,5 kg) durante `weight_window_s` (60 s) para el aviso; rearme al 80 %; aprendizaje de hasta 3 min.
  - Prueba completa del bloque 3: colocación, aprendizaje, reinicio de `apisensd`, alerta al agregar o retirar y conservación de la referencia.

## Cierre de F2 (1 dic): reporte y RF-12

- **Reporte final:** [`REPORTE_F2.md`](REPORTE_F2.md), hecho desde la plantilla. La sección 15 tiene la tabla de requisitos (verificado, pendiente y evidencia) y la respuesta sobre el cierre de F2.
- **RF-12 (sensor ausente):** se reprodujo la falla (sin DT o sin VCC se publicaba 0,096 kg como válido) y se corrigió en el firmware (CAMBIOS.md, cambio 7). Ahora esas lecturas cuentan como fallidas, el dashboard muestra «Falta un dato válido» y no hay falsos positivos. U-04: 16/16. Evidencia: `2026-12-01_RF12_sensor_ausente.log`.
- **Cableado** verificado con fotos (`2026-12-01_cableado_hx711_*.png`); pad RATE en 10 Hz por medición indirecta.
- **TBD-01 aprobado:** ±50 g en 0,5–0,8 kg (referencia WeiHeng WH-B23, 0,1 o 1 g). La compuerta F2 se cumple: el peor error de I-02 fue 36,0 g.
- **RF-12** también verificado al perder DT con todo encendido.
- **F2 cerrado en banco**, con una salvedad: faltan las mediciones con multímetro (VCC–GND, E+–E− y SCK en reposo) y la foto del pad RATE. No bloquean la compuerta, pero hay que hacerlas cuando haya un multímetro.
- **Uso de IA:** `ai-usage/REGISTRO_IA.md` y el chat exportado con las credenciales redactadas (`ai-usage/chat_F2_2026-12-01_redactado.zip`).

## Herramientas del agente (`tools/agente/`)

Copias de los scripts usados, con la Raspberry como variable de entorno: `export RPI=<usuario-rpi>@<ip-rpi>`. El puerto del nodo está fijo por MAC dentro de cada script; cámbialo si usas otra placa.

| Script | Para qué |
| --- | --- |
| `live2.sh` / `live2.py` | Ventana en vivo con `apisens raw` cada ~2 s. Es dueña del puerto y acepta comandos que llegan por `send.sh` |
| `send.sh <id> "cmd" …` | Envía comandos al nodo a través de la ventana en vivo |
| `node.py` | Comandos directos al nodo, cuando no hay ventana en vivo abierta |
| `raw.py` | Series de `apisens raw` con resumen estadístico |
| `step.sh`, `i02g.sh`, `summary.py` | Una colocación de I-02 (5 × `apisens stats`) y su resumen |
| `tri.sh <condición> <n>` | Local + CoAPS + dashboard, para la Etapa 4 |
| `rpi/get_weight.sh`, `rpi/dash.sh` | Van en la Raspberry (`~/apisens_e4/`): GET CoAPS decodificado y lectura de `/api/status` |

## Siguiente trabajo: «Calibración de la báscula» (en el dashboard)

**Paso 1, «Ajustar cero»: implementado y probado en la Etapa 5** (cubre los puntos 1, 4 y 5 para la tara). Lo que sigue es la propuesta original para el factor. Debe poder iniciarse cuando cambie el montaje o se desplace el cero:

1. Pedir confirmación de **plataforma vacía**. Antes de guardar la tara, comprobar que las lecturas **dejaron de fluctuar** (por ejemplo, desviación ≤ 1 µV en una ventana de 20 lecturas) y que **no hay tendencia sostenida** (pendiente ≈ 0). Si no se cumple, avisar y no guardar.
2. Permitir que la persona **ingrese cualquier masa conocida en gramos**; esperar la misma condición de estabilidad y calcular el factor.
3. **Modos acordados:**
   - **Usuario:** hasta **2 ciclos por masa** (poner y quitar), para recalibrar rápido en campo.
   - **Prueba:** **5 ciclos por masa**, como I-02, con registro por ciclo y resumen de error y dispersión.
4. Si la calibración **se interrumpe** o las lecturas siguen derivando, **conservar los parámetros anteriores** (escribir tara y factor solo al final, de forma atómica).
5. Al arrancar normalmente, **recuperar la calibración guardada** (ya ocurre hoy con `apisens/r0` y `apisens/k` en flash).
6. Contexto medido que justifica el diseño: deriva del cero de ~1 g/min durante I-02 y un desplazamiento de -207 g entre la Etapa 3 y la 4, con la escala intacta (Δ 0,807 kg para 806 g).
