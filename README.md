# ApiSens

**Proyecto de Linux Embebido — monitoreo de colmenas**

ApiSens es un prototipo para consultar la temperatura y el peso de una colmena. Usamos nodos ESP32-C6 con sensores, y una Raspberry Pi Zero 2 W con Linux para recibir información, trabajar con los datos y mostrarlos en una página web.

## ¿Qué hace cada parte?

- **ESP32-C6:** trabaja con los sensores de temperatura y peso. Para el peso usamos una celda de carga y el módulo HX711.
- **Raspberry Pi con Linux:** se comunica con los nodos, ejecuta el servicio `apisensd` y ofrece la interfaz web.
- **Página web:** permite ver las mediciones y realizar algunas operaciones de configuración y calibración.

## ¿Qué hay en esta entrega?

| Carpeta o archivo | Contenido |
| --- | --- |
| `firmware/node_weight/` | Código y compilaciones del nodo de peso. |
| `firmware/hx711/` | Pruebas y archivos de trabajo con el HX711. |
| `raspberry/` | Archivos, modificaciones y parches del programa de la Raspberry (E5 y E6). |
| `tests/` | Pruebas incluidas en el paquete original. |
| `entrega/` | Bitácora, reporte, capturas, CSV, logs y registro de IA. |
| `docs/` | Documentos del proyecto y contrato de comunicación (`api.md`). |
| `tools/` | Herramientas de apoyo usadas en las pruebas. |

**Nota:** Conservamos las carpetas de compilación del paquete recibido. Algunos archivos generados contienen una clave de comunicación y, por seguridad, Git los deja fuera del repositorio mediante `.gitignore`. Esos archivos siguen dentro del ZIP original. La copia de `raspberry/` contiene los cambios E5 y E6; para entender su relación con el programa base, consultar `entrega/CAMBIOS.md`.

## Entregables de Linux Embebido

- [Descripción del sistema](docs/DESCRIPCION_SISTEMA.md)
- [Análisis de requerimientos](docs/REQUERIMIENTOS.md)
- [Matriz de verificación](docs/MATRIZ_VERIFICACION.md)
- [Roles y aportes](docs/ROLES_Y_APORTES.md)
- [Uso de inteligencia artificial](docs/USO_IA.md)
- [Manual básico](docs/MANUAL_USUARIO.md)
- [Video de demostración](docs/VIDEO.md)

## Pruebas y evidencias

Los resultados del nodo de peso están documentados en [REPORTE_F2.md](entrega/REPORTE_F2.md). Sus evidencias se encuentran en [`entrega/evidence/F2/`](entrega/evidence/F2/). También está el [registro original de IA](entrega/ai-usage/REGISTRO_IA.md).

Los documentos de `docs/` están escritos para la entrega. Cuando no existe una evidencia de una prueba completa, queda indicado **por confirmar** en lugar de darla por aprobada.

## Subir a GitHub

Seguir [COMO_SUBIR_GITHUB.md](COMO_SUBIR_GITHUB.md). Es importante utilizar Git y Git LFS, y crear el repositorio como **privado** mientras se revisan las claves.
