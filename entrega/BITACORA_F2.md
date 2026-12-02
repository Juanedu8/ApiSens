# Bitácora de pruebas - ApiSens

En esta bitácora registramos las principales pruebas y ajustes realizados al nodo de peso de ApiSens entre el 29 de noviembre y el 1 de diciembre de 2026.

Los registros y capturas se encuentran en `entrega/evidence/F2/`.

## 29 de noviembre

| Actividad | Resultado | Evidencia |
|---|---|---|
| Compilación del firmware para la ESP32-C6 y ejecución de U-04. | El programa compiló y pasaron las 9 pruebas iniciales. | `2026-11-29_build.log`, `2026-11-29_U-04.log` |
| Primera prueba del HX711. | El sensor no respondía y aparecía `Read failed (-19)`. | `2026-11-29_arranque.log` |
| Corrección de la configuración SPI. | Se agregó `line-idle-low` y el HX711 empezó a entregar lecturas correctamente. | `2026-11-29_arranque_etapa2.log` |
| Mediciones con diferentes cargas. | Se detectaron variaciones del cero al poner y retirar peso. | `2026-11-29_respuesta_carga.csv` |

## 30 de noviembre

| Actividad | Resultado | Evidencia |
|---|---|---|
| Ajuste del montaje de la celda de carga. | Se fijó mejor la celda porque las lecturas cambiaban demasiado. | `2026-11-30_en_vivo.csv` |
| Tara y calibración con 806 g. | Se obtuvo un factor de 333,747 µV/kg. La calibración se conservó al reiniciar. | `2026-11-30_calibracion_final.log`, `2026-11-30_tara_tras_reinicio.log` |
| Prueba I-02 con masas de 546, 687 y 806 g. | Se hicieron 5 repeticiones por masa. El error máximo fue de 36 g. | `2026-11-30_I-02.csv` |

## 1 de diciembre

| Actividad | Resultado | Evidencia |
|---|---|---|
| Comunicación entre el nodo y la Raspberry Pi. | Se corrigió la configuración DTLS y se pudieron consultar las lecturas mediante CoAPS. | `2026-12-01_E4_tres_estados.csv` |
| Función «Ajustar cero» desde el dashboard (E5). | Se probó el ajuste, la cancelación y la conservación de la tara después del reinicio. | `2026-12-01_E5_cero_guardado.jpg`, `2026-12-01_E5_persistencia_reinicio.log` |
| Mejoras de calibración (E6). | Se probaron los modos Usuario y Desarrollador y el guardado de los parámetros. | `2026-12-01_E6_usuario_persistencia_reinicio.log` |
| Pruebas con masas desde el dashboard. | De 15 ciclos registrados, 11 fueron válidos. Los otros 4 se descartaron porque se utilizó una masa incorrecta. | `2026-12-01_E6_desarrollador_precision.csv` |
| Arranque en frío de la Raspberry Pi. | `apisensd` y `otbr-agent` iniciaron automáticamente. Se recibieron datos de peso y temperatura. | `2026-12-01_E6_arranque_en_frio.log` |
| Prueba de desconexión del HX711 (RF-12). | Se corrigió un error que permitía mostrar peso válido con el sensor desconectado. U-04 terminó con 16/16 pruebas correctas. | `2026-12-01_RF12_sensor_ausente.log`, `2026-12-01_RF12_U-04.log` |
| Pruebas de alertas de peso (E8). | Se comprobaron avisos por cambios bruscos y exceso de peso. Las pruebas U-12 terminaron con 13/13 correctas. | `2026-12-01_E8_pruebas_unitarias_apisensd.log`, `2026-12-01_E8_eventos.log` |

## Observaciones

Durante las pruebas tuvimos que corregir problemas con la comunicación del HX711, la fijación de la celda, la calibración y algunas consultas entre el nodo y la Raspberry.

Quedaron sin comprobar directamente algunas mediciones eléctricas que requerían un multímetro. Tampoco se realizó una validación completa de las mediciones con la colmena y el montaje definitivo.

Los resultados más detallados están en `entrega/REPORTE_F2.md`.