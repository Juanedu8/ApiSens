# Estado del nodo de peso - ApiSens

En este archivo resumimos el estado del nodo de peso después de las pruebas realizadas entre el 29 de noviembre y el 1 de diciembre de 2026.

## Pruebas realizadas

| Actividad | Resultado |
|---|---|
| Compilación del firmware para la ESP32-C6 | Correcta |
| Comunicación con el HX711 | Funcionando después de corregir la configuración SPI |
| Tara y calibración | Se comprobó que los valores se conservan al reiniciar |
| Prueba I-02 con tres masas | 15 mediciones válidas, error máximo de 36 g |
| Comunicación con la Raspberry Pi | Se recibieron mediciones mediante Thread y CoAPS |
| Dashboard | Se visualizaron peso y temperatura |
| Arranque en frío | `apisensd` y `otbr-agent` iniciaron automáticamente |
| Desconexión del HX711 | El sistema detectó las lecturas inválidas |
| Pruebas unitarias U-04 | 16 de 16 correctas |
| Alertas de peso E8 | Se probaron cambios bruscos y exceso de peso |

## Ajustes realizados

Durante las pruebas corregimos problemas de comunicación con el HX711, estabilidad de la celda de carga y configuración DTLS.

También agregamos las opciones de ajustar cero, calibrar desde el dashboard y establecer una referencia de peso para la colmena.

## Pruebas pendientes

Quedaron pendientes algunas mediciones eléctricas del HX711 que requerían multímetro y la validación completa con una colmena real y el montaje definitivo.

Las pruebas de banco utilizaron una tolerancia de ±50 g. El mayor error registrado fue de 36 g.

## Documentos relacionados

- `entrega/BITACORA_F2.md`: actividades y pruebas realizadas.
- `entrega/CAMBIOS.md`: modificaciones del código.
- `entrega/REPORTE_F2.md`: resultados de las mediciones.
- `entrega/evidence/F2/`: registros, fotografías y archivos de pruebas.