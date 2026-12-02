# Matriz de verificación de ApiSens

En esta tabla reunimos las principales pruebas realizadas al sistema y sus resultados. Las evidencias están guardadas en `entrega/evidence/F2/`.

| ID | Tipo | Prueba realizada | Resultado | Evidencia |
|---|---|---|---|---|
| P01 | Unitaria | Cálculos del nodo de peso. | 16/16 pruebas correctas. | [U-04](../entrega/evidence/F2/2026-12-01_RF12_U-04.log) |
| P02 | Integración | Medición de peso con la ESP32-C6 y el HX711. | 3 masas, 5 repeticiones por masa. Error máximo de 36 g. | [I-02](../entrega/evidence/F2/2026-11-30_I-02.csv) |
| P03 | Integración | Desconexión del HX711. | El sistema detectó la falla y dejó de aceptar lecturas inválidas. | [Prueba de desconexión](../entrega/evidence/F2/2026-12-01_RF12_sensor_ausente.log) |
| P04 | Integración | Comunicación con la Raspberry y visualización web. | Se recibieron mediciones válidas de peso y temperatura. | [Arranque del sistema](../entrega/evidence/F2/2026-12-01_E6_arranque_en_frio.log) |
| P05 | Unitaria | Detección de configuración inicial (*bring-up*). | Prueba `configured_flag` correcta. | [U-05](../entrega/evidence/F2/2026-12-01_E6_pruebas_unitarias_apisensd.log) |
| P06 | Unitaria | Restablecimiento de fábrica (*factory reset*). | Prueba `factory_reset_wipes_everything` correcta. | [U-05](../entrega/evidence/F2/2026-12-01_E6_pruebas_unitarias_apisensd.log) |
| P07 | Integración | Arranque automático del servicio en Linux. | `apisensd` inició y volvió a recibir mediciones. | [Arranque en frío](../entrega/evidence/F2/2026-12-01_E6_arranque_en_frio.log) |
| P08 | Unitaria | Consulta de recursos de Linux (CPU, RAM y conexiones). | 6/6 pruebas correctas. | [U-08](../entrega/evidence/F2/2026-12-01_E6_pruebas_unitarias_apisensd.log) |
| P09 | Unitaria | Funcionamiento de las rutas web. | 8/8 pruebas correctas. | [U-10](../entrega/evidence/F2/2026-12-01_E6_pruebas_unitarias_apisensd.log) |

Las verificaciones fueron realizadas por Phillip Santiago Adarmes Aldana, con apoyo de Claude Code para ejecutar y revisar pruebas automatizadas. La implementación corresponde al equipo ApiSens.

**Nota:** Las pruebas P05 y P06 corresponden a pruebas unitarias del programa. No se realizó una demostración completa de *bring-up* y *factory reset* con el equipo físico.