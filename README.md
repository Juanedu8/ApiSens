# ApiSens

**Proyecto de Linux Embebido — monitoreo de colmenas**

ApiSens es un prototipo para consultar la temperatura y el peso de una colmena. Usamos nodos ESP32-C6 con sensores y una Raspberry Pi Zero 2 W con Linux para recibir los datos y mostrarlos en una página web.

## ¿Qué hace cada parte?

- **ESP32-C6:** obtiene las mediciones de los sensores. Para el peso usamos una celda de carga y el módulo HX711.
- **Raspberry Pi:** se comunica con los nodos mediante Thread y CoAPS, y ejecuta el servicio `apisensd`.
- **Página web:** muestra las mediciones y permite realizar algunas operaciones de calibración y configuración.

## Contenido del repositorio

| Carpeta | Contenido |
|---|---|
| `firmware/node_weight/` | Firmware del nodo de peso. |
| `firmware/hx711/` | Pruebas realizadas con el HX711. |
| `raspberry/` | Cambios y parches del programa de la Raspberry Pi. |
| `tests/` | Pruebas del código. |
| `entrega/` | Bitácora, reporte, resultados y evidencias. |
| `docs/` | Documentación del proyecto. |
| `tools/` | Scripts utilizados durante las pruebas. |

Los archivos de configuración con claves y otros datos sensibles no deben subirse al repositorio. Se excluyen mediante `.gitignore`.

## Documentación

- [Descripción del sistema](docs/DESCRIPCION_SISTEMA.md)
- [Requerimientos](docs/REQUERIMIENTOS.md)
- [Matriz de verificación](docs/MATRIZ_VERIFICACION_ApiSens.md)
- [Roles y aportes](docs/ROLES_Y_APORTES.md)
- [Uso de inteligencia artificial](docs/USO_IA.md)
- [Manual de usuario](docs/MANUAL_USUARIO.md)
- [API de comunicación](docs/api.md)

## Pruebas y resultados

Las pruebas del nodo de peso se encuentran en:

- [Bitácora](entrega/BITACORA_F2.md)
- [Reporte F2](entrega/REPORTE_F2.md)
- [Cambios realizados](entrega/CAMBIOS.md)
- [Registro de uso de IA](entrega/ai-usage/REGISTRO_IA.md)

Los logs, archivos CSV y capturas están en `entrega/evidence/F2/`.

Las pruebas pendientes o que no se completaron están indicadas en el reporte.