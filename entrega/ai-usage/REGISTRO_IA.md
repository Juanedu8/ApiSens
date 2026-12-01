# Registro de uso de IA (F2)

Requisito de la materia de Linux: por cada uso, qué se pidió, qué se generó, qué se aceptó o rechazó y cómo se verificó. El chat completo está exportado en esta carpeta (ver «Chat exportado» al final).

Herramienta: **Claude Code** (agente de Anthropic, modelo Claude Opus 5.5), en la app de escritorio, con acceso a la PC de Phillip (Windows 11 + WSL Ubuntu) y por SSH, con llave dedicada, a la Raspberry Pi. Phillip hizo todas las acciones físicas y los pasos con `sudo`. El agente no escribió contraseñas ni mostró claves.

| Fecha | Actividad | Herramienta / modelo | Qué generó | Aceptado / rechazado | Cómo se verificó | Evidencia |
| --- | --- | --- | --- | --- | --- | --- |
| 29 nov | Etapa 1: importar F2, compilar `node_weight`, U-04 | Claude Code / Claude Opus 5.5 | Copia de F2 a `/mnt/c/ApiSens`, build para `esp32c6_devkitc/esp32c6/hpcore`, `secrets.conf` de prueba (sin mostrar la clave) | Aceptado; el parche de placa del paquete no se aplicó (no era necesario, justificado en CAMBIOS) | Build sin advertencias; DTS y `.config` revisados; U-04 9/9 | 2026-11-29_build.log, 2026-11-29_U-04.log |
| 29 nov | Etapa 2: flasheo y respuesta del HX711 | ídem | Diagnóstico de `Read failed (-19)` con la app de referencia; corrección `line-idle-low` | Aceptado (cambio 1) | Lecturas sin fallas; respuesta a 0,9 kg | 2026-11-29_arranque_etapa2.log, 2026-11-29_respuesta_carga.csv |
| 30 nov | Etapa 3: deriva, montaje, tara, calibración, persistencia, I-02 | ídem | Scripts de consola, ventana en vivo, guía paso a paso de I-02, cálculos de error | Aceptado. El agente detectó que la celda estaba suelta y Phillip la fijó. Una colocación con la masa equivocada se descartó | Logs y CSV por paso; reinicio con `Calibration loaded` | 2026-11-30_I-02.csv, 2026-11-30_tara_tras_reinicio.log |
| 1 dic | Etapa 4: Raspberry (OTBR) ↔ nodo por CoAPS | ídem | Identificación de placas por MAC, acceso SSH con llave, cliente `coap-client-openssl` con decodificación CBOR, prueba de tres estados | Aceptado. Phillip copió la PSK del equipo sin que el agente la viera (cambio 2) | Local, CoAPS y dashboard coinciden (≤ 1,7 g) | 2026-12-01_E4_tres_estados.csv |
| 1 dic | Etapa 5: «Ajustar cero» | ídem | Recurso `/cal/zero` (firmware), rutas y página de `apisensd`, instalador | Aceptado (cambios 3 y 4); corregido después: consulta cada 10 s por el 4.29 | U-04 14/14, U-10 8/8; ajuste real, cancelación, inestable y corte de red | 2026-12-01_E5_*.log/jpg |
| 1 dic | Etapa 6: Modo Usuario, Modo Desarrollador, referencia de la colmena | ídem | `/cal/set` (firmware), `scale.c` y asistentes en `apisensd`, U-12, CSV | Aceptado con cambios pedidos por Phillip: pantalla en gramos, campo vacío y µV solo en Desarrollador. Errores propios corregidos: payload de 25 bytes, validaciones de vacío y masa | U-01…U-12 OK; recorridos reales; arranque en frío | 2026-12-01_E6_*.log/csv/jpg |
| 1 dic | RF-12: sensor ausente | ídem | Guía de prueba, análisis del driver `hx711_spi`, detección por tiempo entre muestras | Aceptado (cambio 7) | Falla reproducida antes (0,096 kg publicado); después 100 % fallidas sin DT o VCC y sin falsos positivos; U-04 16/16 | 2026-12-01_RF12_sensor_ausente.log |
| 1 dic | Documentación | ídem | BITACORA, CAMBIOS, RESUMEN_ESTADO, REPORTE_F2, `docs/api.md` | Revisado por Phillip a lo largo del chat | Cada dato con su archivo de evidencia | `entrega/` |

## Decisiones humanas importantes

- Phillip eligió no repetir algunas pruebas (546 g en E6) y dejarlas para la base definitiva.
- Phillip autorizó la llave SSH dedicada y la copia de la PSK del equipo, e hizo él mismo todos los pasos con `sudo` en la Raspberry.
- TBD-01 = ±50 g lo propuso el agente con los datos de I-02 y lo **aprobó** el equipo (comunicado por Phillip el 1 dic).

## Chat exportado

`chat_F2_2026-12-01_redactado.zip`: exportación del chat completo con el agente. En la copia de la entrega **se redactaron** las credenciales que aparecieron en la conversación (la contraseña de la Raspberry que se escribió en el chat y la clave DTLS de prueba). El archivo original sin redactar no se incluye en la entrega.
