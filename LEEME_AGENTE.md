# ApiSens — Fase F2 (peso): instrucciones para el agente

Este paquete es para que un compañero del equipo, con su propio PC y su propio agente (Claude Code u otro), termine **todo lo pendiente de la fase F2 (nodo de peso: celda de carga + HX711)** de ApiSens. Léelo completo antes de empezar, y luego `CONTEXTO_F2.md`.

**La carpeta entera (`compa/`) es lo que se entrega de vuelta.** Todo lo que hagas, cambies, midas o documentes queda **dentro de esta carpeta**. Nada se sube a GitHub ni se hace commit.

## 1. Qué es ApiSens en una línea y qué parte te toca

ApiSens mide temperatura y peso de una colmena con nodos ESP32-C6 en una red Thread, y una Raspberry Pi guarda el historial y alerta. El resto del sistema (nodo de temperatura, red Thread, Raspberry, servicio `apisensd`) ya funciona en el PC del equipo. **A ti te toca solo el nodo de peso en la mesa de trabajo**: que la celda y el HX711 midan bien, calibrar, medir el error con masas patrón y dejarlo documentado. No necesitas Raspberry, ni red Thread, ni el nodo de temperatura: todo se hace por el cable USB de la ESP32 y su consola.

## 2. Reglas de trabajo (obligatorias)

1. **No inventes mediciones ni resultados.** Si algo no se pudo verificar, escríbelo como PENDIENTE o POR CONFIRMAR. Estados que se usan: VERIFICADO (hay salida, log, foto o CSV), REPORTADO (la persona lo dijo, sin evidencia), DISEÑO (decidido, sin probar), PENDIENTE.
2. **Lo físico lo hace la persona**: cablear (siempre **sin energía**), medir con multímetro, poner y quitar masas, presionar botones, `usbipd attach`. Tú le das la instrucción exacta, explicas en lenguaje sencillo qué hace y por qué, y **esperas su respuesta o la salida** antes de seguir.
3. Cada comando dice en qué terminal va: **PowerShell de Windows** o **Ubuntu WSL** (o lo que use el compañero; adapta y dilo).
4. **Una cosa a la vez.** Sigue el orden de §4. No pases al siguiente paso si el actual no tiene evidencia guardada.
5. **Si una indicación de este paquete no funciona, no te detengas**: investiga (lee el código, el datasheet, el binding de Zephyr, los logs), prueba alternativas razonables y **sigue hasta resolverlo**. Documenta en `entrega/BITACORA_F2.md` qué falló, por qué y cómo lo resolviste. Solo si algo es imposible sin el equipo original, márcalo PENDIENTE con la razón.
6. **Secretos fuera de todo**: el firmware exige un `secrets.conf` con una clave DTLS. Crea una **clave de prueba propia** (§3.4). No la escribas en ningún documento ni la incluyas en la entrega. El equipo la reemplaza por la clave real del kit al integrar.
7. **No cambies el comportamiento de red del firmware** (DTLS, Thread, CoAP, `/sys/health`). Si hace falta tocar algo fuera de la medición de peso, documéntalo y justifícalo en `entrega/CAMBIOS.md`.
8. **Si cambias `src/weight.c` o `src/weight.h`, la prueba U-04 debe seguir pasando** y, si cambias el cálculo, agrega pruebas que lo cubran.
9. Registra el uso de IA (lo exige la materia de Linux): al terminar, **exporta el chat completo** con el agente a `entrega/ai-usage/`, y llena `entrega/ai-usage/REGISTRO_IA.md` (§6).

## 3. Preparar el entorno

### 3.1 Hardware que necesitas

- Una ESP32-C6 (DevKitC-1 de MUSE LAB u otra C6). Si tu placa **no** es una ESP32-C6, lee §3.6.
- Módulo HX711 (el del equipo es un XFW-HX711: E+, E−, A−, A+, B−, B+ / GND, DT, SCK, VCC; pads de RATE 10/80 Hz).
- Celda genérica de 10 kg tipo barra, 4 hilos (rojo, negro, verde, blanco), con flecha de carga, sin datasheet.
- Una plataforma o maqueta sobre la celda (montaje en voladizo según la flecha).
- **Masas patrón**: al menos 3 masas distintas y conocidas dentro de 0,2–5 kg (ideal: pesadas antes en una balanza de referencia; anota su valor y de dónde sale). Si no hay masas «patrón», usa objetos pesados con una balanza de cocina o de laboratorio como referencia y **declara esa referencia y su resolución**.
- Multímetro.
- Cable USB al puerto **USB nativo** de la placa (en la DevKitC es el que dice «USB», 303a:1001; **no** el CH343).

### 3.2 Software: mismas versiones que el equipo

El firmware usa un commit de Zephyr posterior a la v4.4.0 (el driver del HX711 por SPI y lo demás dependen de él):

| Pieza | Versión |
| --- | --- |
| Zephyr | commit `bf226c622b16cfc2fdae854e42435e0fb2c08398` (`v4.4.0-13197-gbf226c622b1`) |
| Zephyr SDK | 1.0.1 |
| West | 1.5.0 (en un venv de Python, con `pyserial`) |
| Módulos (`west list`) | `openthread` `e4d97681c53e`, `hal_espressif` `3d4d922a4d29`, `mbedtls` `c43f34b93797`, `zcbor` `9164bd18dcd8` |

Pasos (Ubuntu WSL; adapta las rutas a tu PC y dile a la persona dónde quedará cada cosa antes de hacerlo):

1. Si no hay Zephyr: instalarlo según la guía oficial de Zephyr (*Getting Started*) en un venv, con `west init` y luego fijar el commit: `cd ~/zephyrproject/zephyr && git fetch && git checkout bf226c622b16cfc2fdae854e42435e0fb2c08398 && west update`. Si ya hay Zephyr en otra versión, decide con la persona si se cambia a ese commit o se usa otro espacio de trabajo.
2. Blobs de Espressif: `west blobs fetch hal_espressif`.
3. Parche de placa (flash de 4 MB y consola en el USB nativo): `cd ~/zephyrproject/zephyr && git apply <ruta>/compa/entorno/zephyr_esp32c6_devkitc_hpcore.patch`. Comprobar con `git diff --stat`. Funciona igual en placas con 8 o 16 MB (usa 4).
4. Cada terminal nueva: `source ~/zephyrproject/.venv/bin/activate && export ZEPHYR_BASE=~/zephyrproject/zephyr`.
5. **Comprobación del entorno**: la prueba U-04 debe dar 9 de 9 (§4, paso 0).

### 3.3 Pasar la placa a WSL (PowerShell de Windows)

Con una ventana de Ubuntu abierta: `usbipd list` → buscar `303a:1001 ... USB JTAG/serial debug unit`. La primera vez, en PowerShell **como administrador**: `usbipd bind --busid <BUSID>`. Cada vez que se conecta: `usbipd attach --wsl --busid <BUSID>`. En Ubuntu: `ls -l /dev/serial/by-id/` → usar siempre esa ruta (`usb-Espressif_USB_JTAG_serial_debug_unit_<MAC>-if00`), nunca `ttyACM0`.

Problemas ya vistos: `usbipd: error: There is no WSL 2 distribution running` → abrir Ubuntu primero. `WSL usbip: error: no free port` → `wsl --shutdown`, abrir Ubuntu y volver a hacer `attach`. Si la consola deja de responder tras desenchufar y conectar, `esptool --port <ruta> chip-id` reinicia la placa por USB.

### 3.4 Clave de prueba (obligatoria para compilar)

El firmware no compila sin `secrets.conf` (lo exige un `BUILD_ASSERT`). En Ubuntu WSL, dentro de `compa/firmware/node_weight/`:

```bash
umask 077; printf 'CONFIG_LAB_PSK="%s"\n' "$(openssl rand -hex 12)" > secrets.conf
```

Nunca la muestres ni la copies a la entrega (§5 excluye `secrets.conf`).

### 3.5 Compilar, flashear y abrir la consola

```bash
cd <ruta>/compa/firmware/node_weight
west build -p always -b esp32c6_devkitc/esp32c6/hpcore -d build . -- \
  "-DEXTRA_DTC_OVERLAY_FILE=sensors/hx711.overlay;usb_console.overlay" \
  "-DEXTRA_CONF_FILE=usb_console.conf;secrets.conf"
west flash -d build --esp-device /dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_<MAC>-if00
```

En el PC del equipo compila sin advertencias (FLASH ≈ 17,15 %). Consola: `python ../../tools/node_console.py --port <ruta by-id> "apisens stats"` (cierra cualquier monitor antes; solo un programa puede tener el puerto). Monitor interactivo: `west espressif monitor -p <ruta by-id>` (Enter para ver `uart:~$`; salir con Ctrl+]).

Si la placa se usó antes en otra cosa, **antes de calibrar** ejecuta una vez `ot factoryreset` en la consola (borra datasets Thread y ajustes viejos; también borraría una tara previa, por eso se hace antes).

### 3.6 Si tu placa no es una ESP32-C6

El firmware y el overlay son para `esp32c6_devkitc/esp32c6/hpcore`. Con otra placa: busca su nombre de placa en Zephyr, adapta `sensors/hx711.overlay` (el driver `avia,hx711-spi` usa un periférico SPI: MISO = DT, MOSI = SCK; el reloj y el chip-select del SPI van a pines **libres sin conectar**), la consola USB y el overlay del LED (`boards/`). Documenta en `entrega/CAMBIOS.md` todo lo que cambiaste y por qué. El equipo usará una ESP32-C6 al integrar, así que mantén separado lo que sea solo para tu placa (por ejemplo `boards/<tu_placa>.overlay` y un overlay de sensor aparte), sin romper el de la C6.

## 4. Qué tienes que hacer (en este orden)

Detalle técnico, conexiones y fórmulas: `CONTEXTO_F2.md`. Guarda cada evidencia en `entrega/evidence/F2/` con nombre `AAAA-MM-DD_<qué>.<ext>` y anota cada paso en `entrega/BITACORA_F2.md`.

| # | Paso | Cómo | Se aprueba cuando | Evidencia |
| --- | --- | --- | --- | --- |
| 0 | Entorno equivalente | Correr U-04 (`CONTEXTO_F2.md` §6) | `SUITE PASS ... pass = 9, fail = 0` | `..._U-04.log` |
| 1 | Inventario de la placa | `esptool --port <ruta> flash-id` | Chip, revisión, MAC y tamaño de flash anotados | `..._flash_id.log` |
| 2 | Cableado (sin energía) | Tabla de `CONTEXTO_F2.md` §3. **El hilo blanco va en A−** (en la placa del equipo quedó soldado en E−, error conocido) | Foto clara de cada extremo + tabla llenada por la persona | fotos `..._cableado_*.jpg` |
| 3 | Pad RATE del HX711 | Mirar qué pad está puenteado (10 Hz o 80 Hz). Se quiere **10 Hz** | Anotado con foto; si está en 80 Hz, documentar y decidir con la persona | foto |
| 4 | Excitación | Con todo energizado, medir con multímetro **E+ a E−** y **VCC a GND** del HX711 | Valores anotados. Si E+−E− no queda ~100 mV por debajo de VCC, el HX711 no regula a 3,3 V: declararlo como limitación (`CONTEXTO_F2.md` §4) | foto del multímetro + valor |
| 5 | Compilar y flashear `node_weight` | §3.4 y §3.5 | `Hash of data verified` | `..._build.log`, `..._flash.log` |
| 6 | El HX711 responde | `apisens stats`, `apisens raw`; poner y quitar peso a mano | `last raw` cambia de forma clara al poner peso; `failed` en 0 | `..._primera_lectura.log` |
| 7 | **Hallazgo abierto: HX711 ausente no se detecta** | Con la placa del equipo **sin** HX711, el firmware leyó `0.0 uV` con **0 lecturas fallidas** (solo «rechazadas» por falta de calibración). Prueba: desconectar DT (y luego VCC) con todo encendido y ver qué pasa en `apisens stats` y en el log | Entender qué devuelve el driver sin módulo y **proponer e implementar** una detección (por ejemplo: N muestras crudas idénticas a 0 o a un valor fijo seguidas → «sensor perdido», contar como `failed`, como hace el nodo de temperatura) que no dé falsos positivos con la celda bien conectada. Ver `CONTEXTO_F2.md` §7 | log antes/después + `CAMBIOS.md` |
| 8 | Ruido y estabilidad en vacío | `tools/weight_logger.py 300 2 <csv> --port ...` con la plataforma vacía | CSV guardado; anotar desviación estándar del `raw_uV` | `..._ruido_vacio.csv` |
| 9 | Tara y calibración | Plataforma vacía → `apisens tare`; una masa conocida (la más pesada razonable) → `apisens cal <kg>`; `apisens stats` debe mostrar esa masa | Salida de los 3 comandos guardada | `..._calibracion.log` |
| 10 | **I-02**: 3 masas × 5 repeticiones | `tools/i02_masas.py --masas <m1> <m2> <m3> --reps 5 --out entrega/evidence/F2/<fecha>_I-02.csv --port ...` (pide a la persona poner y quitar cada masa) | CSV y `_resumen.csv` guardados; error máximo, error medio y repetibilidad por masa calculados | `..._I-02.csv`, `..._I-02_resumen.csv` |
| 11 | **TBD-01**: error máximo de peso | Con el resultado de I-02 y la resolución de la referencia, **proponer** el valor de TBD-01 (peor error con margen, en kg y en %), con la justificación | Valor propuesto y justificado en el reporte (lo ratifica el equipo) | `REPORTE_F2.md` |
| 12 | Tara y factor sobreviven al reinicio | Reiniciar la placa (botón RST o desenchufar), `apisens stats`: debe decir `calibration: r0 ..., k ...` igual que antes y medir bien una masa | Valores iguales antes/después y una masa medida dentro del error de I-02 | `..._tara_tras_reinicio.log` |
| 13 | SCK en reposo | Verificar que la línea SCK (GPIO20) queda en **bajo** entre lecturas (si queda en alto > 60 µs el HX711 se apaga). Con multímetro (debe leer ~0 V) u osciloscopio si hay | Medición anotada | foto o captura |
| 14 | `/env/weight` con calibración | En la consola: confirmar que con calibración `apisens stats` da `last good` fresco (el recurso CoAP deja de dar 5.03). No hace falta red | Salida guardada | `..._stats_calibrado.log` |
| 15 | U-04 al final | Repetir el paso 0 (y las pruebas nuevas, si agregaste) | 9/9 o más, todas pasan | `..._U-04_final.log` |

Si algo de esta tabla no aplica a tu hardware o encuentras un problema distinto (por ejemplo, el peso sale negativo: es normal si A+/A− quedaron invertidos, `k` sale negativo y la masa se calcula bien igual), documenta y sigue.

## 5. Qué entregar (todo dentro de `compa/`)

Al terminar, la carpeta debe quedar así (comprímela entera como `compa_F2_entrega.zip` **sin** `build/` ni `secrets.conf`):

```text
compa/
├── LEEME_AGENTE.md, CONTEXTO_F2.md      (no los borres; puedes agregar notas al final de CONTEXTO_F2)
├── firmware/node_weight/                (con tus cambios, sin build/ ni secrets.conf)
├── tests/unit/weight/                   (con tus pruebas nuevas si las hay)
├── tools/                               (con tus herramientas nuevas si las hay)
└── entrega/
    ├── REPORTE_F2.md                    (de PLANTILLA_REPORTE_F2.md, completo)
    ├── BITACORA_F2.md                   (paso a paso, con fecha y estado)
    ├── CAMBIOS.md                       (cada cambio de código: archivo, qué, por qué, cómo se probó; diff si es corto)
    ├── evidence/F2/                     (logs, CSV, fotos)
    └── ai-usage/                        (chat exportado + REGISTRO_IA.md)
```

Comando para empaquetar (Ubuntu WSL, desde la carpeta que contiene `compa`):

```bash
zip -r compa_F2_entrega.zip compa -x '*/build/*' '*/secrets.conf' '*/__pycache__/*'
```

Antes de comprimir, comprueba que no quedó ninguna clave: `grep -rn 'CONFIG_LAB_PSK="' compa | grep -v example` no debe mostrar nada.

## 6. Registro de uso de IA (`entrega/ai-usage/REGISTRO_IA.md`)

Por cada actividad importante: fecha, qué se le pidió al agente, qué generó, qué se aceptó o rechazó, **cómo se verificó** (compilación, prueba, medición, revisión) y la evidencia. Y el chat exportado completo en la misma carpeta.

## 7. Cómo empezar (mensaje sugerido para el agente)

```text
Vamos a terminar la fase F2 (peso) de ApiSens. Lee completo LEEME_AGENTE.md y
CONTEXTO_F2.md de esta carpeta y sigue sus reglas. Primero dime qué tengo que
tener instalado y dónde vas a poner cada cosa, ayúdame a dejar el entorno y a
comprobarlo con U-04; luego sigue la tabla de §4 en orden. Guíame paso a paso,
dime en qué terminal va cada comando, pídeme la salida de lo que no puedas
correr tú, documenta todo en entrega/ y no hagas commits.
```
