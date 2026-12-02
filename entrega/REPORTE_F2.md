# Reporte de pruebas del nodo de peso - ApiSens

Entre el 29 de noviembre y el 1 de diciembre de 2026 se realizaron pruebas al nodo de peso de ApiSens, utilizando una ESP32-C6, una celda de carga de 10 kg y el módulo HX711.

Se comprobó la lectura de peso, la calibración, la comunicación con la Raspberry Pi y el funcionamiento del dashboard.

## 1. Pruebas de peso

Después de corregir un problema de comunicación con el HX711 y mejorar la fijación de la celda de carga, se realizó la prueba I-02 con tres masas. Cada una se colocó cinco veces sobre la plataforma.

| Masa utilizada | Promedio medido | Error promedio | Error máximo |
|---|---|---|---|
| 546 g | 532,2 g | -13,8 g | 20,8 g |
| 687 g | 665,2 g | -21,8 g | 25,0 g |
| 806 g | 773,2 g | -32,8 g | 36,0 g |

El error máximo fue de **36 g**, dentro de la tolerancia de ±50 g establecida para estas pruebas de banco.

Se observó que las mediciones variaban cuando el cero de la báscula se desplazaba. Por eso se mejoró el montaje y se agregó la opción de ajustar cero.

**Evidencia:** `2026-11-30_I-02.csv`

## 2. Calibración

La calibración inicial se realizó con una masa de 806 g, obteniendo un factor de 333,747 µV/kg.

Posteriormente, desde el dashboard, se realizó otra calibración con un factor de 335,054 µV/kg. Se comprobó que los parámetros quedaban guardados después de reiniciar el nodo.

En las pruebas adicionales de E6 se registraron 15 ciclos, pero solo 11 fueron válidos porque en cuatro se utilizó una masa diferente a la indicada.

**Evidencias:** `2026-11-30_calibracion_final.log`, `2026-12-01_E6_desarrollador_precision.csv`

## 3. Comunicación con la Raspberry Pi

Se comprobó la comunicación entre la ESP32-C6 y la Raspberry Pi mediante Thread y CoAPS.

Se compararon las lecturas directas del nodo con las recibidas por la Raspberry y las mostradas en el dashboard. Las diferencias entre la lectura local y la consulta CoAPS fueron de hasta 1,7 g.

También se realizó una prueba de arranque en frío. Los servicios `apisensd` y `otbr-agent` iniciaron automáticamente y se recuperaron las mediciones de peso y temperatura.

**Evidencias:** `2026-12-01_E4_tres_estados.csv`, `2026-12-01_E6_arranque_en_frio.log`

## 4. Pruebas del programa

| Prueba | Resultado |
|---|---|
| U-04: cálculos y funciones del nodo de peso | 16/16 correctas |
| Pruebas de `apisensd` (E6) | U-01 a U-12 registradas como satisfactorias |
| Desconexión del HX711 (RF-12) | El sistema dejó de aceptar lecturas inválidas al desconectar el sensor |
| Ajustar cero desde el dashboard | Se comprobó el ajuste, la cancelación y el guardado |
| Alertas de peso (E8) | Se detectaron cambios bruscos y exceso de peso en las pruebas realizadas |

**Evidencias:** `2026-12-01_RF12_U-04.log`, `2026-12-01_RF12_sensor_ausente.log`, `2026-12-01_E6_pruebas_unitarias_apisensd.log`, `2026-12-01_E8_eventos.log`

## 5. Observaciones

Quedaron algunas comprobaciones pendientes, principalmente las mediciones eléctricas del HX711 con multímetro y las pruebas de precisión con la colmena y el montaje definitivo.

Tampoco se confirmó completamente la resolución de la balanza utilizada para las masas de referencia.

Con las pruebas realizadas se comprobó que el nodo de peso podía medir, conservar su calibración y enviar información a la Raspberry Pi para mostrarla en la página web.

Los registros completos están en `entrega/evidence/F2/` y las actividades realizadas en `entrega/BITACORA_F2.md`.