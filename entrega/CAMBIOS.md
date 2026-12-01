# Cambios de código y configuración

Uno por bloque. El equipo los va a integrar a mano en su versión, así que cada cambio debe entenderse solo.

## Cambio 1: SCK del HX711 en reposo bajo (`line-idle-low` en SPI2)

- **Archivo(s):** `firmware/node_weight/sensors/hx711.overlay`
- **Qué cambia:** se agrega la propiedad `line-idle-low;` al nodo `&spi2`.
- **Por qué** (problema observado, con evidencia): con el overlay original, en la ESP32-C6 de Phillip (rev v0.1, 16 MB), el firmware arrancaba pero `hx711@0 not ready` y todas las lecturas daban `Read failed (-19)` (`2026-11-29_arranque.log`, `2026-11-29_primera_lectura.log`: 151 de 151 fallidas). El cableado y el HX711 estaban bien: la app de referencia `firmware/hx711` (bit-bang por GPIO) compilada con un overlay temporal en GPIO19/20 leyó valores estables (~-23400 cuentas). Causa: el controlador SPI de Espressif (`drivers/spi/spi_esp32_spim.c`) pone `d_pol = 1` (MOSI en alto en reposo) salvo que el nodo tenga `line-idle-low`; el `output-low` del pinctrl no lo cambia porque la línea la maneja el periférico. MOSI es PD_SCK del HX711: en alto más de 60 µs el HX711 entra en apagado, DOUT nunca baja y `hx711_init` termina con -ENODEV. Es también la advertencia de `CONTEXTO_F2.md` §8.
- **Cómo se probó** (comando y resultado, archivo de evidencia): recompilado con el mismo comando de §3.5 (`2026-11-29_build_etapa2.log`, 0 advertencias de compilador, FLASH 8,58 %), flasheado (`2026-11-29_flash_etapa2.log`, `Hash of data verified`), arranque sin error y `reads: 4 in 3 s: 0 failed` (`2026-11-29_arranque_etapa2.log`); series de `apisens raw` en vacío y con 0,9 kg en `2026-11-29_respuesta_carga.csv`.
- **¿Afecta algo fuera del peso?** No. Solo cambia el nivel en reposo de las líneas de datos del SPI2, que solo usa el HX711. No toca red, CoAP ni `api.md`.
- **Diff:**

```diff
 &spi2 {
 	status = "okay";
 	pinctrl-0 = <&spim2_hx711>;
 	pinctrl-names = "default";
+	/* Etapa 2 (2026-11-29): sin esto el controlador SPI de la ESP32 deja MOSI
+	 * (= PD_SCK) en alto entre transferencias (d_pol = 1 por defecto), el HX711
+	 * se apaga tras 60 us y DOUT nunca baja: init falla con -ENODEV.
+	 */
+	line-idle-low;
```

## Cambio 2: clave DTLS del equipo en el nodo de peso (configuración, sin código)

- **Archivo(s):** `firmware/node_weight/secrets.conf` (no se entrega; lo excluye §5 de LEEME_AGENTE.md).
- **Qué cambia:** la clave de prueba generada en la Etapa 1 se reemplazó por la PSK del kit (`apisens-kit`), copiada por Phillip desde la Raspberry sin mostrarla. La clave de prueba quedó respaldada fuera del proyecto, en el home de WSL (`~/secrets_prueba.bak`).
- **Por qué:** `apisensd` usa una sola PSK para los dos nodos (`/etc/apisens/psk`); con la clave de prueba el nodo rechazaba cada handshake (`hsfail` 9106) y el servicio marcaba `weight unreachable`. Cambiar la clave de la Raspberry habría roto el nodo de temperatura.
- **Cómo se probó:** recompilado y flasheado con el comando de §3.5; `Calibration loaded: r0 42.0 uV, k 333.747 uV/kg` (calibración intacta); `hsfail: 0`; `apisensd` → `EVENTO weight node_state: ok`; prueba de tres estados en `2026-12-01_E4_tres_estados.csv`.
- **¿Afecta algo fuera del peso?** No cambia código ni comportamiento de red; el nodo queda con la misma clave que el resto del kit.

## Cambio 3: «Ajustar cero» en el nodo de peso (firmware, E5)

- **Archivo(s):** `firmware/node_weight/src/weight.c`, `weight.h` (cálculo puro), `src/reading.c` (trabajo de ajuste en el muestreador y comando `apisens zero`), `src/app.h`, `src/cal_zero.c` (nuevo recurso CoAP), `CMakeLists.txt`; pruebas en `tests/unit/weight/src/main.c`; contrato en `docs/api.md` (`/cal/zero`).
- **Qué cambia:** el recurso CoAPS `/cal/zero` (PUT `{"op":1}` inicia, `{"op":0}` cancela, GET da el estado). El nodo agrupa una lectura por segundo en ventanas de 10 s. Guarda la nueva tara (`apisens/r0`, un registro atómico de settings) solo si las 3 últimas ventanas tienen desviación ≤ 2,0 µV (≈ 6 g) **y** sus medias difieren ≤ 1,5 µV (≈ 4,5 g). Si no se estabiliza en 90 s, se cancela o falla una lectura, conserva la tara anterior. El factor `k` nunca se toca. El trabajo sigue en el nodo aunque se corte la red.
- **Por qué:** la deriva y el desplazamiento del cero (de -15 a -42 g durante I-02; -207 g entre las Etapas 3 y 4) eran la principal fuente de error, con la escala intacta. Phillip pidió el primer paso de la «Calibración de la báscula».
- **Cómo se probó:** U-04, 14/14 (5 pruebas nuevas de `weight_zero_stable` y `weight_window_stats`): `2026-12-01_E5_U-04.log`. Build sin advertencias (`2026-12-01_E5_build.log`); flasheo con hash verificado y calibración conservada (`2026-12-01_E5_flash.log`). Pruebas reales en la bitácora (E5): ajuste guardado, persistencia tras reinicio, cancelación, inestable y corte de comunicación.
- **¿Afecta algo fuera del peso?** Agrega un recurso al servicio CoAPS, con la misma PSK y el mismo límite de peticiones. `/env/weight` y `/sys/health` no cambian.

## Cambio 4: «Ajustar cero» en el dashboard (apisensd de la Raspberry, E5)

- **Archivo(s):** en la Raspberry, `apisens/linux/src/apisensd.c`, `src/web_api.c`, `include/apisens/web_api.h`, `tests/test_web.c` (U-10) y `web/index.html`, `web/app.js`, `web/style.css`. Copia y parche en `raspberry/apisensd_E5/` de este proyecto (`apisensd_E5_ajustar_cero.patch` contra el código del equipo del 27 nov).
- **Qué cambia:**
  - Rutas `GET /api/tare`, `POST /api/tare/start` (exige `confirm=VACIA`) y `POST /api/tare/cancel`. La web solo deja el pedido; el lazo de lectura lo envía al nodo por CoAPS (`PUT /cal/zero`) y luego pregunta `GET /cal/zero` cada 10 s.
  - Si una consulta no tiene respuesta, el estado queda «sin confirmar» y se sigue preguntando hasta que el nodo responde qué tara quedó. Al arrancar, `apisensd` pregunta una vez.
  - Cada pedido y cada resultado quedan como evento `weight tare`.
  - En la página principal, la sección «Calibración de la báscula» tiene el botón «Ajustar cero», la confirmación de plataforma vacía, una barra de progreso con fluctuación y deriva en gramos, el botón «Cancelar» y el resultado.
- **Por qué:** es el pedido de E5. La operación pasa por la sesión DTLS-PSK de la Raspberry, así que solo el equipo con la clave del kit puede cambiar la tara.
- **Cómo se probó:** `make test` (U-01, 02, 03, 05, 07, 08, 09 y 11) y `make test-web` (U-10, 8/8, con la prueba nueva `tare_request`), compilando con `-Werror`. Pruebas reales primero en una copia en el puerto 8081 y luego en el servicio instalado (8080). Instalación con `sudo sh ~/apisens_e5/instalar_e5.sh`, que respalda en `/usr/local/sbin/apisensd.antes_E5` y `/usr/share/apisens/web.antes_E5`; se revierte con el argumento `revertir`.
- **¿Afecta algo fuera del peso?** No cambia la lectura de temperatura ni el resto de la API. Ajuste tras las pruebas: consultar `/cal/zero` cada 10 s y no cada 5 s, porque con el LED y `/env/weight` el nodo respondía 4.29 (límite de 8 peticiones por 10 s).

## Cambio 5: tara y factor juntos (firmware, E6)

- **Archivo(s):** `firmware/node_weight/src/reading.c`, `src/cal_zero.c`, `src/app.h`; contrato en `docs/api.md` (`/cal/set` y la clave `cs` en el estado de `/cal/zero`).
- **Qué cambia:**
  - Nuevo registro de settings `apisens/cal` = {r0, k}, escrito en un solo `settings_save_one` (atómico). Al arrancar tiene prioridad sobre los registros antiguos `apisens/r0` y `apisens/k`, que se siguen leyendo.
  - «Ajustar cero» y los comandos `apisens tare` y `apisens cal` ahora escriben el registro combinado.
  - Nuevo recurso CoAPS `PUT /cal/set {"r0": f64, "k": f64}`, que responde 2.04 con el estado, 4.00, 4.09 o 5.00.
- **Por qué:** en el Modo Usuario hay que guardar la tara y el factor juntos, sin estados intermedios, y solo por el canal autenticado.
- **Cómo se probó:**
  - U-04 14/14 (`2026-12-01_E6_U-04.log`); build sin advertencias (`2026-12-01_E6_build.log`); flasheo con calibración conservada (`2026-12-01_E6_flash.log`).
  - Un PUT con 25 bytes (error del cliente) fue rechazado con 4.00 y la calibración activa se conservó.
  - Guardado real desde el Modo Usuario y persistencia tras reiniciar: `2026-12-01_E6_usuario_persistencia_reinicio.log`.
- **¿Afecta algo fuera del peso?** No. Agrega un recurso con la misma PSK y el mismo límite de peticiones.

## Cambio 6: calibración de la báscula en el dashboard (apisensd, E6)

- **Archivo(s):** en la Raspberry, `~/apisens_e6/linux/`: `src/scale.c` y `include/apisens/scale.h` (nuevos, lógica pura), `src/apisensd.c`, `src/web_api.c`, `include/apisens/web_api.h`, `tests/test_scale.c` (U-12, nueva), `tests/test_web.c`, `Makefile`, `web/index.html`, `web/app.js`, `web/style.css`. Parche contra el código del equipo: `raspberry/apisensd_E6/apisensd_E6_calibracion_bascula.patch`; instalador `raspberry/apisensd_E6/instalar_e6.sh`.
- **Qué cambia:**
  - **Lazo de lectura:** pasa a un tic de 1 s con un turno por nodo. Mientras un asistente mide, el peso se pide cada 2 s y no se envía nada más al nodo (ni LED ni `/sys/health`): son 5 peticiones por 10 s, contra un límite de 8.
  - **Asistentes:** corren en `apisensd` (`GET/POST /api/scale`, `GET /api/scale/report.csv`), así que sobreviven a una recarga de la página y a un segundo teléfono. Solo usan lecturas nuevas (Max-Age ≥ 59) y el criterio de estabilidad de E5: ventanas de 5 lecturas (10 s), las 3 últimas con variación ≤ 2,0 µV y deriva ≤ 1,5 µV. El Modo Usuario y el Modo Desarrollador se rinden a los 90 s; la referencia, a los 3 min.
  - **Modo Usuario:**
    - Pasos: vacío → masa con «Peso conocido (g)», que empieza vacío y admite de 1 a 12000 g → guardar, o comprobar con más masas (hasta 2 ciclos por masa) → revisar → `PUT /cal/set`. Al final confirma con `GET /cal/zero` qué calibración quedó activa, también si se perdió la respuesta.
    - La pantalla solo muestra gramos y mensajes simples.
  - **Modo Desarrollador:**
    - Masas libres, 5 ciclos por masa (vacío, carga, retorno) con la misma tara y el mismo factor.
    - Por ciclo muestra µV, tara, factor, variación, deriva, peso, error y retorno a cero.
    - El CSV trae las mismas columnas y la hora de cada lectura. Al final da un resumen por masa y la deriva del cero.
  - **Validaciones:**
    - Un vacío por encima de 100 g pausa y pide retirar todo.
    - Para la masa de calibración, si se aleja más del 50 % del valor escrito, pausa y pide revisar la masa. En las comprobaciones y el Modo Desarrollador el margen es del 15 %, ajuste posterior a la prueba.
    - Si no llegan lecturas en 20 s, pausa por pérdida de comunicación.
    - «Intentar de nuevo» repite el paso, o el ciclo completo en el Modo Desarrollador.
  - **Referencia de la colmena (bloque 3):**
    - Al pulsar «Establecer nueva referencia», confirmas que la colmena está colocada; luego viene el aprendizaje y la confirmación antes de guardar.
    - La referencia se guarda en `/var/lib/apisens/reference.conf` y se recupera al arrancar.
    - Sin referencia, un aumento sostenido de 0,5 kg durante 20 s muestra una sola vez «Colmena colocada».
    - Con referencia, el aviso «cambio de peso» usa la diferencia respecto a ella: se dispara con más de `weight_rate_kg` (0,5 kg) durante `weight_window_s` (60 s) y se rearma por debajo del 80 % de ese umbral.
    - Sin referencia, y durante los asistentes y «Ajustar cero», no hay alertas de peso. Los umbrales son **provisionales**.
- **Por qué:** pedido de Phillip (E6, bloques 1 a 4).
- **Cómo se probó:**
  - `make test` y `make test-web`: U-01 a U-12, todas OK (`2026-12-01_E6_pruebas_unitarias_apisensd.log`).
  - Bloques 1 y 2 con la báscula real en la copia del 8081 (bitácora E6).
  - El bloque 3 no se probó con hardware (decisión de Phillip): queda PENDIENTE.
- **¿Afecta algo fuera del peso?** La temperatura se sigue leyendo cada 5 s. El aviso de peso por tasa (regla RATE) quedó reemplazado por el aviso relativo a la referencia.

## Cambio 7: detección de HX711 ausente (RF-12, hallazgo §7)

- **Archivo(s):** `firmware/node_weight/src/weight.c` y `weight.h` (`weight_samples_too_fast`, `WEIGHT_MIN_GAP_US` = 3000), `src/reading.c` (`read_raw`, mensaje del sampler, línea `sample gap` en `apisens stats`); pruebas nuevas en `tests/unit/weight/src/main.c`.
- **Qué cambia:** `read_raw` mide el tiempo entre la primera y la última muestra de cada lectura. Si llegan a menos de 3 ms entre sí (con al menos 3 muestras), la lectura cuenta como **fallida** (`-EIO`) y el nodo registra `hx711@0 not responding: samples only N us apart (DOUT stuck low)`. A partir de ahí sigue el comportamiento que ya existía: 3 fallas seguidas → «Sensor lost»; sin lectura aceptada en 60 s, `/env/weight` responde 5.03; al volver, «Sensor back».
- **Por qué (evidencia del problema):** el driver `avia,hx711-spi` (`drivers/sensor/hx711_spi/hx711_spi.c`) toma DOUT en bajo como «dato listo» y nunca falla. Con DT desconectado o el HX711 sin alimentación, la línea se lee en bajo y devuelve ceros de inmediato. Probado el 1 dic:
  - DT desconectado con el nodo funcionando: 0,0 µV, 0 fallas → **0,096 kg publicado como válido** («ok» en el dashboard).
  - Al arrancar sin DT: igual.
  - Sin VCC: 0,1–0,6 µV → 0,097 kg.

  Un HX711 real tarda un periodo de conversión entre muestras: 100 ms a 10 Hz o 12,5 ms a 80 Hz, y el driver además duerme 6 ms entre sondeos. El criterio es de tiempo, no de valor, así que una lectura estable o cercana a cero no da un falso positivo.
- **Cómo se probó:**
  - U-04: **16/16**, con `test_samples_too_fast_detects_missing_sensor` y `…accepts_real_sensor` (`2026-12-01_RF12_U-04.log`). Build sin advertencias (`2026-12-01_RF12_build.log`). Flasheo con la calibración conservada (`2026-12-01_RF12_flash.log`).
  - Con el hardware (`2026-12-01_RF12_sensor_ausente.log`, secciones CORREGIDO 1–5):

    | Caso | Resultado |
    | --- | --- |
    | Normal, vacío | 0,003 kg, 0 fallas, 73–93 ms entre muestras |
    | Normal, 806 g | 0,809 kg, 0 fallas, 93 ms |
    | Arranque sin DT | 100 % fallidas, `Read failed (-5)`, 112 µs entre muestras; nada publicado; dashboard «—, falta un dato válido» (`2026-12-01_RF12_dashboard_sin_DT_corregido.jpg`) |
    | Arranque sin VCC | 100 % fallidas, 1,8 ms entre muestras (margen menor: probable alimentación parcial por SCK) |
    | Restaurado | 0,006 kg, 0 fallas |
    | DT desconectado con todo encendido | desde la desconexión, todas fallidas (112 µs); sin peso nuevo; el dashboard pasa a 5.03 a los 60 s |
- **Pendiente:**
  - Medir con multímetro si el HX711 se alimenta por SCK cuando falta VCC.
- **¿Afecta algo fuera del peso?** No. Solo cambia qué cuenta como lectura fallida.

Nota de entorno (no es cambio de código): el parche `entorno/zephyr_esp32c6_devkitc_hpcore.patch` no se aplicó. La consola USB la da `usb_console.overlay` y la placa tiene 16 MB, así que el build de 8 MB del árbol sin parchear es válido.
