# Análisis de requerimientos

Estos son los requerimientos que tomamos para presentar ApiSens. La forma de comprobarlos aparece en la [matriz de verificación](MATRIZ_VERIFICACION.md).

| ID | Requerimiento | Cómo se comprueba |
| --- | --- | --- |
| R1 | El sistema debe medir temperatura y peso. | Lecturas con los sensores y comparación con una referencia. |
| R2 | La Raspberry Pi debe comunicarse con al menos una ESP32-C6. | Consultar una lectura desde la Raspberry. |
| R3 | Linux debe recibir y guardar las mediciones. | Consultar el historial o la base de datos después de tomar lecturas. |
| R4 | El usuario debe poder ver las mediciones desde una página web. | Abrir el dashboard y comprobar que aparecen los datos. |
| R5 | El equipo debe permitir una configuración inicial (*bring-up*). | Configurar el sistema desde un estado inicial. |
| R6 | Debe existir un restablecimiento de fábrica (*factory reset*). | Restablecer y comprobar que vuelve al estado de configuración. |
| R7 | El servicio debe arrancar al encender la Raspberry. | Reiniciar la Raspberry y comprobar el inicio del servicio. |
| R8 | Se deben poder revisar recursos de Linux como CPU, RAM y conexiones. | Consultar las métricas desde el sistema. |
| R9 | Los componentes deben quedar protegidos en una carcasa de prototipo. | Inspección del montaje final y fotografías. |

