# ApiSens F2 — Reporte del nodo de peso

Hecho a partir de `PLANTILLA_REPORTE_F2.md`. Cada dato lleva su evidencia, guardada en `entrega/evidence/F2/` (en las tablas se cita solo el nombre del archivo). Lo que no se pudo verificar aparece como **PENDIENTE** o **POR CONFIRMAR**. Estados: VERIFICADO, REPORTADO, DISEÑO, PENDIENTE. Detalle paso a paso en `BITACORA_F2.md` y guía para continuar en `RESUMEN_ESTADO_F2.md`.

Actualizado: 2026-12-01.

## 1. Quién, cuándo, con qué

| Campo | Valor | Estado / evidencia |
| --- | --- | --- |
| Persona que hizo las pruebas | Phillip (montaje y acciones físicas), con un agente que ejecutó los comandos | — |
| Fechas | 29 nov – 1 dic 2026 | BITACORA_F2.md |
| Agente usado (y modelo) | Claude Code (modelo Claude Opus 5.5), en la app de escritorio, con acceso a la PC de Phillip | ai-usage/REGISTRO_IA.md |
| PC / SO / WSL | Windows 11 Home 10.0.26200; WSL2 Ubuntu (usuario `santiadar`) | — |
| Zephyr / SDK / West | Zephyr `v4.4.0-14909-g3da09b481f0e` (contiene el commit del equipo `bf226c62`); Zephyr SDK 1.0.1; west 1.5.0. Módulos: openthread `e4d97681`, mbedtls `c43f34b9`, zcbor `9164bd18` (iguales al equipo); hal_espressif `049f33f9` (el equipo usa `3d4d922a`) | VERIFICADO: 2026-11-29_build.log |
| Placa | ESP32-C6 (QFN40) rev v0.1, MAC f0:f5:bd:0e:e3:08, flash 16 MB; BUSID 1-4 / COM8 en el PC | VERIFICADO: 2026-11-29_flash_id.log |
| HX711 (modelo, pad RATE) | Módulo HX711 del kit. Pad RATE **10 Hz** por medición indirecta: 73–93 ms entre muestras (a 80 Hz serían ~12,5 ms). Foto PENDIENTE | VERIFICADO (indirecto): 2026-12-01_RF12_sensor_ausente.log |
| Celda | Genérica de barra, 10 kg, 4 hilos, sin datasheet. Primero estuvo suelta dentro de una caja; desde el 30 nov está fijada sobre una base | REPORTADO; efecto medido en E3 |
| Referencia de masas | Masas de 546, 687 y 806 g pesadas en una balanza digital **WeiHeng WH-B23 (modelo probable)**, de 3/5/10 kg según la versión y resolución de **0,1 g o 1 g** (por confirmar cuál; para TBD-01 se usa 1 g, el caso conservador) | REPORTADO (imagen de especificaciones enviada por Phillip, 1 dic) |

## 2. Cableado

| Señal | Desde | Hacia | Estado / evidencia |
| --- | --- | --- | --- |
| HX711 VCC | módulo | ESP32 3V3 (cable café) | VERIFICADO (foto): 2026-12-01_cableado_hx711_lado_modulo.png, …_lado_esp32.png |
| HX711 GND | módulo | ESP32 GND (cable blanco) | VERIFICADO (foto): ídem |
| HX711 DT (DOUT) | módulo | **GPIO19** (MISO de SPI2), cable rojo | REPORTADO por Phillip y VERIFICADO por lectura: la app de referencia leyó en GPIO19/20 y F2 lee desde la corrección `line-idle-low` (2026-11-29_arranque_etapa2.log) |
| HX711 SCK (PD_SCK) | módulo | **GPIO20** (MOSI de SPI2), cable naranja | Igual que la fila anterior |
| Celda → HX711 | celda (por cables de extensión) | E+ rojo, E− negro, A− amarillo, A+ verde; B− y B+ libres | VERIFICADO (foto): 2026-12-01_cableado_hx711_celda.png. A− tiene su propio cable (no está en E−, el error del equipo). Los colores son de las extensiones; falta ver a qué hilo de la celda llega el amarillo (debería ser el blanco). La lectura sube con carga, así que A+/A− no están invertidos |
| GPIO21, GPIO22 | — | sin conectar (SCLK y CS internos del SPI2) | POR CONFIRMAR (foto) |

Fotos del 1 dic: lado del módulo HX711 (etiquetas GND, DT, SCK y VCC con los cables blanco, rojo, naranja y café) y lado de la ESP32 (naranjas hacia la fila de GPIO 19/20, café hacia 3V3). En la foto de la ESP32 los pines exactos se leen solo en parte; la conexión a GPIO19/20 queda VERIFICADA además por la lectura. Foto del bloque E+/E−/A−/A+ también del 1 dic. **Falta** la foto del pad RATE: no se ve en las fotos y puede que este módulo no tenga puente (RATE fijo); la medición indica 10 Hz.

## 3. Excitación

| Medida | Valor | Evidencia |
| --- | --- | --- |
| VCC–GND del HX711 | PENDIENTE (multímetro) | — |
| E+–E− | PENDIENTE (multímetro) | — |
| ¿AVDD ≥ 100 mV por debajo de VSUP? | PENDIENTE | — |
| `avdd` usado en el overlay | 3300 mV (solo escala el crudo a µV; no cambia la masa) | `firmware/node_weight/sensors/hx711.overlay` |

## 4. Funcionamiento básico

- **Primer arranque de F2:** `hx711@0 not ready` y `Read failed (-19)` en el 100 % de las lecturas. La causa era que el SPI de la ESP32 deja MOSI (= PD_SCK) en alto en reposo y el HX711 se apaga. Se corrigió con `line-idle-low;` en `&spi2` (CAMBIOS.md, cambio 1). Después: 0 lecturas fallidas. Evidencia: 2026-11-29_arranque.log, 2026-11-29_arranque_etapa2.log.
- **Respuesta a la carga:** 0,9 kg → +389 µV contra un ruido de 0,3–1,1 µV (2026-11-29_respuesta_carga.csv). Con la celda fija, la respuesta es repetible: 806 g → 313–314 µV, y el cero vuelve al mismo valor (2026-11-30_en_vivo.csv).
- **Ruido en vacío:** desviación del crudo de 0,3–0,9 µV por ventana. Con k ≈ 335 µV/kg equivale a 1–3 g. El driver entrega µV enteros (resolución por muestra de 1 µV ≈ 3 g). Evidencia: 2026-11-29_respuesta_carga.csv (incluye la serie `vacio_estabilizacion`), 2026-12-01_E6_desarrollador_precision.csv (`variacion_senal_uV` ≤ 0,49).
- **Deriva del cero:** de -15 a -42 g en 30 min durante I-02 (E3). Entre E3 y E4, -207 g. En la serie E6 fueron 3,2 g. Motivó «Ajustar cero» (E5).

## 5. Calibración

| Paso | Calibración usada en I-02 (E3, 30 nov) | Calibración vigente (E6, 1 dic, Modo Usuario) |
| --- | --- | --- |
| R0 (tara) | 42,0 µV | -25,33 µV |
| Masa de calibración | 0,806 kg | 0,806 kg |
| R_ref | 311,0 µV | ≈ 244,7 µV (deducida: R0 + k·m) |
| k | 333,747 µV/kg | 335,054 µV/kg |
| Evidencia | 2026-11-30_tara_final.log, 2026-11-30_calibracion_final.log | 2026-12-01_E6_usuario_recorrido2_seguimiento.log, 2026-12-01_E6_arranque_en_frio.log |

La calibración de E6 se calculó en la Raspberry (asistente) y se guardó en el nodo, tara y factor juntos, por CoAPS (`/cal/set`; CAMBIOS.md, cambio 5).

## 6. I-02 (3 masas × 5 repeticiones)

**Serie válida para el reporte (E3, 30 nov, celda recién fijada).** Masa de calibración: 806 g. Lectura a ~20 s de cada colocación, misma tara y factor:

| Masa | n | Media | Error medio | Error abs. máx. | Repetibilidad (desv.) | Error relativo máx. |
| --- | --- | --- | --- | --- | --- | --- |
| 546 g | 5 | 532,2 g | -13,8 g | 20,8 g | 6,1 g | 3,81 % |
| 687 g | 5 | 665,2 g | -21,8 g | 25,0 g | 2,2 g | 3,64 % |
| 806 g (calibración) | 5 | 773,2 g | -32,8 g | **36,0 g** | 2,6 g | 4,47 % |
| Vuelta a cero | 15 | — | -29,9 g | 42,4 g | — | — |

Peor error de las 15 colocaciones: **36,0 g (4,5 %)**. Lo dominó la deriva del cero: restando el cero medido antes de cada colocación, el error es ≤ 12,2 g. Evidencia: 2026-11-30_I-02.csv, 2026-11-30_I-02_resumen.csv.

**Serie complementaria (E6, 1 dic, Modo Desarrollador, calibración vigente; la masa de calibración fue 806 g).** De 15 colocaciones registradas, 11 son válidas. Los ciclos 1 a 4 de «546 g» se hicieron con la masa de 687 g (marcaron 693 g). Además, en el informe quedó marcada 687 g como masa de calibración por el valor que se escribió en el formulario; la real fue 806 g.

| Masa | Ciclos válidos | Media | Error abs. medio | Error abs. máx. | Dispersión |
| --- | --- | --- | --- | --- | --- |
| 546 g | 1 de 5 | 548,9 g | 2,9 g | 2,9 g | — |
| 687 g | 5 | 692,4 g | 5,4 g | 6,6 g | 1,5 g |
| 806 g (calibración) | 5 | 806,5 g | 0,6 g | 0,8 g | 0,4 g |

Deriva del cero en la serie: 3,2 g; retorno a cero ≤ 3,0 g. Evidencia: 2026-12-01_E6_desarrollador_precision.csv, 2026-12-01_E6_desarrollador_tabla.jpg. **PENDIENTE:** 4 ciclos de 546 g, si se quiere usar E6 como serie final.

## 7. TBD-01 (error máximo de peso)

**TBD-01 = ±50 g en 0,5–0,8 kg: APROBADO** (Phillip lo comunicó en el chat el 1 dic 2026 a las 09:39, hora de Colombia, como aprobado por el equipo; REPORTADO). Cómo se obtuvo:

- **Referencia:** masas pesadas en una balanza WeiHeng WH-B23 (modelo probable), con resolución de 0,1 g o 1 g; se toma el caso conservador, **1 g** (incertidumbre de la referencia ≈ ±1 g).
- **Base:** el peor error de la serie válida de I-02 (E3, 15 colocaciones) fue **36,0 g (4,5 % a 806 g)**, en el rango de 546–806 g, con una sola tara y una deriva del cero de ~1 g/min.
- **Propuesta:** **TBD-01 = ±50 g**, que equivale a ≈ 6,2 % a 806 g y ≈ 9,2 % a 546 g. Lo más simple para el equipo es expresarlo como «±50 g en 0,5–0,8 kg».
- **Criterio del margen:** peor error medido (36 g) + resolución de la referencia (1 g) + ~13 g para la deriva del cero entre la tara y la lectura en una serie de ~30 min (la deriva medida fue 27 g en E3 y 3 g en E6), redondeado a la decena.
- **Variante con ajuste de cero:** si se usa «Ajustar cero» antes de medir, el error medido fue ≤ 12,2 g (E3, corregido por el cero) y ≤ 6,6 g (E6), así que ±15 g sería alcanzable.
- **Límites de validez:** de 0,5 a 0,8 kg, base de banco, temperatura ambiente de laboratorio (~18–21 °C). Falta repetir con la base definitiva y la colmena.

## 8. Tara tras reinicio

| Caso | Antes | Después | Evidencia |
| --- | --- | --- | --- |
| Reinicio del nodo (E3) | r0 42,0 µV, k 333,747 | `Calibration loaded: r0 42.0 uV, k 333.747 uV/kg`; -0,003 kg en vacío; la primera masa de I-02 se midió dentro del error | 2026-11-30_tara_tras_reinicio.log |
| Reflasheo del firmware (E4, E5, E6) | — | Calibración conservada en cada flasheo | 2026-12-01_E4_despues_cambio_clave.log, 2026-12-01_E5_flash.log, 2026-12-01_E6_flash.log |
| Reinicio tras «Ajustar cero» (E5) | r0 -26,74 µV | `Calibration loaded: r0 -26.7 uV` | 2026-12-01_E5_persistencia_reinicio.log |
| Reinicio tras el Modo Usuario (E6) | r0 -25,55, k 335,749 | `Calibration loaded: r0 -25.5 uV, k 335.749 uV/kg` | 2026-12-01_E6_usuario_persistencia_reinicio.log |
| **Arranque en frío** de todo el sistema (E6) | r0 -25,33, k 335,054 | Servicios arriba solos, peso y temperatura válidos a los 20 s, calibración conservada | 2026-12-01_E6_arranque_en_frio.log |

## 9. Detección de sensor ausente (hallazgo §7, RF-12)

**Qué pasaba (VERIFICADO el 1 dic):** el driver `avia,hx711-spi` toma DOUT en bajo como «dato listo». Con DT desconectado o el HX711 sin alimentación, la línea se lee en bajo y el driver entrega ceros sin error. El nodo los aceptaba y publicaba un peso que parecía válido:

| Condición (firmware sin corregir) | Crudo | Fallidas | Peso publicado | Dashboard |
| --- | --- | --- | --- | --- |
| Control: HX711 conectado | -32 / 239 / -31 µV | 0 | 0,000 / 0,809 / 0,003 kg (vacío / 806 g / vacío) | ok, correcto |
| DT desconectado durante el funcionamiento | 0,0 µV | 0 | **0,096 kg** | «ok», fresco |
| Arranque sin DT | 0,0 µV | 0 | **0,096 kg** | «ok», fresco |
| Arranque sin VCC | 0,1–0,6 µV | 0 | **0,097 kg** | «ok», fresco |

**Qué se cambió (CAMBIOS.md, cambio 7):** un HX711 real tarda un periodo de conversión entre muestras. El firmware ahora mide ese tiempo y, si las muestras llegan a menos de 3 ms entre sí, cuenta la lectura como fallida. A partir de ahí: «Sensor lost» con 3 fallas seguidas, `/env/weight` 5.03 a los 60 s y «Sensor back» al recuperarse.

**Prueba de la corrección:**

| Condición (firmware corregido) | Tiempo entre muestras | Fallidas | Peso publicado | Dashboard |
| --- | --- | --- | --- | --- |
| Normal, vacío | 73–93 ms | 0 | 0,003 kg | ok |
| Normal, 806 g | 93 ms | 0 | 0,809 kg | ok |
| Arranque sin DT | 0,112 ms | 100 % (`Read failed (-5)`) | ninguno | «—, falta un dato válido» (5.03) |
| Arranque sin VCC | 1,8 ms | 100 % | ninguno | no_data (5.03) |
| Restaurado | 92 ms | 0 | 0,006 kg | ok |
| **DT desconectado con todo encendido** (sin reinicio: 607 lecturas en 606 s) | 0,112 ms | desde la desconexión, todas (69 seguidas) | ninguno nuevo; el último bueno (0,006 kg) se sirve hasta cumplir 60 s, según el contrato | ok mientras el dato tiene < 60 s; luego **no_data (5.03)** |

Sin falsos positivos con la plataforma vacía ni con carga, porque el criterio es de tiempo y no de valor. Evidencia: 2026-12-01_RF12_sensor_ausente.log, 2026-12-01_RF12_dashboard_sin_DT_corregido.jpg.

**PENDIENTE:**
- Con multímetro, comprobar si sin VCC el HX711 se alimenta a medias por SCK. Eso explicaría que el margen sea menor (1,8 ms frente al límite de 3 ms).

## 10. SCK en reposo

**PENDIENTE (multímetro u osciloscopio).** Por diseño, la línea queda en bajo con `line-idle-low` (CAMBIOS.md, cambio 1). El síntoma contrario (HX711 apagado por SCK en alto) desapareció con esa corrección.

## 11. U-04 y pruebas nuevas

- U-04: **16/16** (9 originales, 5 de estabilidad del ajuste de cero y 2 de la detección de HX711 ausente). Evidencia: 2026-12-01_RF12_U-04.log (antes 14/14 en 2026-12-01_E6_U-04.log).
- apisensd (Raspberry): U-01…U-12 OK, incluidas U-10 (rutas web) y U-12 (estabilidad, calibración y referencia). Evidencia: 2026-12-01_E6_pruebas_unitarias_apisensd.log.

## 12. Problemas encontrados y cómo se resolvieron

| Problema | Causa | Solución | Evidencia |
| --- | --- | --- | --- |
| `Read failed (-19)` en todas las lecturas | MOSI del SPI en alto en reposo, y el HX711 se apaga | `line-idle-low` en `&spi2` | CAMBIOS.md, cambio 1 |
| Deriva grande y cero que no vuelve | Celda suelta dentro de una caja | Celda fijada a una base | 2026-11-30_en_vivo.csv |
| `weight unreachable` en `apisensd` | El nodo tenía la PSK de prueba | PSK del equipo en `secrets.conf` | CAMBIOS.md, cambio 2 |
| Cero desplazado entre días | Deriva y asentamiento del montaje | «Ajustar cero» con criterio de estabilidad | CAMBIOS.md, cambios 3 y 4 |
| HX711 ausente publicado como 0,096 kg válido (RF-12) | El driver toma DOUT en bajo como «dato listo» | Lectura fallida si las muestras llegan a menos de 3 ms entre sí | CAMBIOS.md, cambio 7 |
| `4.29` (límite de peticiones) | Copias de prueba de `apisensd` que seguían consultando el nodo, y repeticiones de libcoap | Instalador que las detiene; consultas espaciadas | BITACORA E5/E6 |
| La página decía «La luz del sensor parpadea» | Frase del nodo de temperatura; el nodo de peso no tiene LED | Solo se muestra si un nodo confirma su LED | BITACORA E6 |
| Consola USB del nodo muda tras desconectar y reconectar | Estado del USB-Serial-JTAG tras volver a enchufar (con usbipd) | `esptool chip-id` (reinicio por USB) la recupera | 2026-12-01_RF12_sensor_ausente.log |

## 13. Pendientes y recomendaciones para la integración

1. **Excitación y SCK en reposo** (secciones 3 y 10): hace falta un multímetro para VCC–GND, E+–E− (diferencia de 100 mV pedida en F2) y el nivel de SCK (GPIO20) entre lecturas. Con el mismo multímetro, comprobar si sin VCC el HX711 se alimenta por SCK (RF-12).
3. **Foto del pad RATE** (la medición indica 10 Hz) y comprobar que el cable amarillo de A− llega al hilo blanco de la celda.
5. **Base definitiva y colmena:** repetir calibración (Modo Usuario), I-02 (Modo Desarrollador, 3 masas × 5, incluidos los 546 g que faltan en E6), la referencia de la colmena con su aviso «Colmena colocada» (no probado) y la alerta por aumento de carga aislada (no probada); revisar los umbrales provisionales.
6. `apisensd` envía `PUT /act/alert` al nodo de peso, que no tiene LED: quitar esa llamada o agregar el recurso.
7. Llevar al repositorio del equipo los cambios 1 a 7 (firmware en `firmware/node_weight`, parches de `apisensd` en `raspberry/`).

## 14. ¿Se cumple la compuerta F2?

| Criterio | Resultado |
| --- | --- |
| Error ≤ TBD-01 | **Sí**: peor error medido en I-02 36,0 g ≤ TBD-01 = ±50 g (aprobado el 1 dic) |
| Tara y factor persisten | **Sí**: reinicios del nodo, reflasheos y arranque en frío (sección 8) |

## 15. Requisitos de F2: verificado, pendiente y evidencia

| Requisito (LEEME_AGENTE §4 / CONTEXTO_F2) | Estado | Evidencia |
| --- | --- | --- |
| 0. Entorno equivalente (U-04) | VERIFICADO: 9/9 al inicio; 16/16 al final | 2026-11-29_U-04.log, 2026-12-01_RF12_U-04.log |
| 1. Inventario de la placa | VERIFICADO | 2026-11-29_flash_id.log |
| 2. Cableado con fotos | VERIFICADO (señales y celda); falta ver a qué hilo de la celda llega el amarillo | 2026-12-01_cableado_hx711_*.png |
| 3. Pad RATE | VERIFICADO indirecto (10 Hz por tiempo entre muestras); foto PENDIENTE | 2026-12-01_RF12_sensor_ausente.log |
| 4. Excitación (VCC–GND, E+–E−) | PENDIENTE (sin multímetro) | — |
| 5. Compilar y flashear | VERIFICADO | 2026-11-29_build.log, 2026-12-01_RF12_flash.log |
| 6. El HX711 responde | VERIFICADO | 2026-11-29_respuesta_carga.csv, 2026-12-01_RF12_sensor_ausente.log (controles) |
| 7. HX711 ausente (RF-12) | VERIFICADO al arrancar sin DT, al arrancar sin VCC y al perder DT en funcionamiento, con corrección y sin falsos positivos | 2026-12-01_RF12_sensor_ausente.log, CAMBIOS.md (cambio 7) |
| 8. Ruido en vacío | VERIFICADO: 0,3–0,9 µV (1–3 g) | 2026-11-29_respuesta_carga.csv, E6 CSV |
| 9. Tara y calibración | VERIFICADO | 2026-11-30_tara_final.log, 2026-11-30_calibracion_final.log, E6 (Modo Usuario) |
| 10. I-02 (3 masas × 5) | VERIFICADO: serie E3, 15/15 válidas, peor error 36,0 g. E6 complementaria: 11/15 válidas, 806 g fue la masa de calibración | 2026-11-30_I-02.csv, 2026-12-01_E6_desarrollador_precision.csv |
| 11. TBD-01 | APROBADO: ±50 g en 0,5–0,8 kg (REPORTADO por Phillip) | sección 7 |
| 12. Tara y factor tras reinicio | VERIFICADO (incluido el arranque en frío) | sección 8 |
| 13. SCK en reposo | PENDIENTE (multímetro u osciloscopio); por diseño queda en bajo (`line-idle-low`) | — |
| 14. `/env/weight` con calibración | VERIFICADO: CoAPS desde la Raspberry y el dashboard con peso fresco | 2026-12-01_E4_tres_estados.csv, 2026-12-01_E6_arranque_en_frio.log |
| 15. U-04 al final | VERIFICADO 16/16 | 2026-12-01_RF12_U-04.log |
| Registro de uso de IA y chat exportado | VERIFICADO (registro); chat exportado y redactado en `ai-usage/` | ai-usage/REGISTRO_IA.md |

**¿Se puede dar F2 por cerrado?** **Sí, en banco, con una salvedad documentada.** La compuerta F2 se cumple: el error es ≤ TBD-01 (36,0 g ≤ ±50 g, aprobado) y la tara y el factor persisten. También quedan verificados RF-12 (sensor ausente, en los tres casos), la calibración, I-02, la comunicación con la Raspberry y el arranque en frío.

**Salvedad:** las mediciones eléctricas con multímetro (VCC–GND, E+–E− con la diferencia de 100 mV, y SCK en reposo) no se hicieron por falta del instrumento. Quedan PENDIENTES y no bloquean la compuerta, pero hay que hacerlas cuando haya un multímetro; con ellas se cerraría también el pendiente de la foto del pad RATE.

La base definitiva y la colmena (repetir la calibración, I-02 y la referencia, y ajustar los umbrales provisionales) corresponden a la integración.