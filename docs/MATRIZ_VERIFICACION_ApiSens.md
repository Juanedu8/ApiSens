# Matriz de verificación de ApiSens

Estas son las pruebas sencillas que aparecen en los registros del proyecto. Los archivos de evidencia están en `entrega/evidence/F2/`.

| ID | Tipo | Qué se comprobó | Resultado registrado | Evidencia | Implementación | Verificación |
| --- | --- | --- | --- | --- | --- | --- |
| P01 | Unitaria | Que los cálculos de peso funcionen. | 16 pruebas correctas de 16. | [Prueba de peso U-04](../entrega/evidence/F2/2026-12-01_RF12_U-04.log) | Equipo ApiSens | Phillip, con apoyo del agente |
| P02 | Integración | Que la celda de carga y el HX711 midan el peso con la ESP32. | Se midieron tres masas, cinco veces cada una. El error mayor registrado fue de 36 g. | [Mediciones I-02](../entrega/evidence/F2/2026-11-30_I-02.csv) y [reporte](../entrega/REPORTE_F2.md) | Equipo ApiSens | Phillip |
| P03 | Integración | Qué sucede al desconectar el sensor de peso. | El sistema detectó la falta del HX711 y dejó de aceptar las lecturas como válidas. | [Prueba de desconexión](../entrega/evidence/F2/2026-12-01_RF12_sensor_ausente.log) | Equipo ApiSens | Phillip |
| P04 | Integración | Que la Raspberry reciba temperatura y peso y los muestre en la página web. | El registro de arranque muestra las dos lecturas válidas y los datos del dashboard. | [Arranque del sistema](../entrega/evidence/F2/2026-12-01_E6_arranque_en_frio.log) | Equipo ApiSens | Phillip |
| P05 | Unitaria | Que el programa reconozca si ya se hizo la configuración inicial (*bring-up*). | Prueba `configured_flag` correcta. | [Pruebas del programa U-05](../entrega/evidence/F2/2026-12-01_E6_pruebas_unitarias_apisensd.log) | Equipo ApiSens | Phillip, con apoyo del agente |
| P06 | Unitaria | Que el *factory reset* borre la configuración guardada. | Prueba `factory_reset_wipes_everything` correcta. | [Pruebas del programa U-05](../entrega/evidence/F2/2026-12-01_E6_pruebas_unitarias_apisensd.log) | Equipo ApiSens | Phillip, con apoyo del agente |
| P07 | Integración | Que el programa de Linux arranque al encender la Raspberry. | `apisensd` inició automáticamente y quedó activo; luego se recibieron lecturas de los sensores. | [Arranque en frío](../entrega/evidence/F2/2026-12-01_E6_arranque_en_frio.log) | Equipo ApiSens | Phillip |
| P08 | Unitaria | Que Linux permita consultar CPU, RAM y conexiones. | Seis pruebas correctas de seis. | [Prueba de recursos U-08](../entrega/evidence/F2/2026-12-01_E6_pruebas_unitarias_apisensd.log) | Equipo ApiSens | Phillip, con apoyo del agente |
| P09 | Unitaria | Que funcionen las rutas de la página web. | Ocho pruebas correctas de ocho (U-10). | [Pruebas web U-10](../entrega/evidence/F2/2026-12-01_E6_pruebas_unitarias_apisensd.log) | Equipo ApiSens | Phillip, con apoyo del agente |


**Alcance de configuración y reinicio:** las pruebas P05 y P06 comprueban esas funciones en el código (U-05). No equivalen a una demostración completa de *bring-up* y *factory reset* realizada en el equipo físico.
