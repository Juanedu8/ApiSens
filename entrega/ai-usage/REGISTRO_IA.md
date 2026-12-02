# Registro de uso de IA - ApiSens

Durante el desarrollo de ApiSens utilizamos **Claude Code** (Claude Opus 5.5) como apoyo en la programación, revisión de errores y realización de pruebas. También usamos ChatGPT para organizar y revisar la documentación de entrega.

Claude Code tuvo acceso al entorno de desarrollo y a la Raspberry Pi mediante SSH. Las conexiones físicas, colocación de masas y otras acciones sobre el hardware fueron realizadas por una persona del equipo.

## Actividades realizadas con IA

| Fecha | Uso de IA | Cómo se comprobó |
|---|---|---|
| 29 nov | Apoyo para compilar el firmware, ejecutar U-04 y corregir un problema de comunicación con el HX711. | Compilación correcta, 9/9 pruebas iniciales y lecturas del sensor después de la corrección. |
| 30 nov | Apoyo con scripts de medición, calibración y cálculos de error. | Mediciones con tres masas, registros CSV y comprobación de la calibración después de reiniciar. |
| 1 dic | Apoyo para revisar la comunicación entre la ESP32-C6 y la Raspberry Pi mediante CoAPS. | Comparación entre las lecturas locales, la Raspberry y el dashboard. |
| 1 dic | Apoyo para desarrollar la opción «Ajustar cero» desde la página web. | Pruebas de ajuste, cancelación, reinicio y desconexión. Se corrigió la frecuencia de consultas por errores `4.29`. |
| 1 dic | Apoyo en las funciones de calibración y referencia de peso. | Pruebas unitarias y mediciones con masas reales. Se corrigieron errores en el envío y validación de datos. |
| 1 dic | Apoyo para corregir la detección del HX711 desconectado. | Se reprodujo el problema, se corrigió y se repitieron las pruebas. U-04 terminó con 16/16 correctas. |
| 1 dic | Apoyo para elaborar y organizar la documentación del proyecto. | Se contrastaron los resultados escritos con los registros de pruebas y los archivos de evidencia. |

## Verificación de los resultados

No se dieron por correctas todas las respuestas de la IA. Los cambios de código se comprobaron mediante compilaciones, pruebas unitarias y pruebas con el hardware.

Durante el trabajo también hubo propuestas que se modificaron o descartaron. Por ejemplo, no se aplicó un parche de configuración que no era necesario, se corrigieron errores en el envío de datos de calibración y se descartaron mediciones realizadas con una masa equivocada.

Las pruebas que no se completaron quedaron indicadas como pendientes.

Las evidencias están en `entrega/evidence/F2/`, y los resultados se resumen en `BITACORA_F2.md` y `REPORTE_F2.md`.

## Conversaciones con IA

El archivo `chat_F2_2026-12-01_redactado.zip` contiene la conversación exportada de Claude Code utilizada durante esta fase.

Por seguridad, se ocultaron las contraseñas y claves que aparecían en la conversación. La versión original con esos datos no se incluyó en el repositorio.