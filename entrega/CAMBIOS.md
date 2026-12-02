# Cambios realizados en ApiSens

Durante las pruebas del nodo de peso y su conexión con la Raspberry Pi encontramos algunos problemas que tuvimos que corregir. Estos fueron los principales cambios.

## 1. Comunicación con el HX711

**Archivo:** `firmware/node_weight/sensors/hx711.overlay`

Al principio el HX711 no respondía y aparecía el error `Read failed (-19)`. Se corrigió la configuración SPI agregando `line-idle-low`.

Después de recompilar el firmware, el sensor comenzó a entregar lecturas correctamente.

**Evidencia:** `2026-11-29_arranque_etapa2.log`

## 2. Configuración de la comunicación DTLS

El nodo de peso tenía una clave de prueba diferente a la utilizada por la Raspberry Pi, por lo que no se podían consultar sus datos.

Se corrigió la configuración y se comprobó que `apisensd` recibía las mediciones. El archivo `secrets.conf` no se incluye en GitHub porque contiene información privada.

**Evidencia:** `2026-12-01_E4_tres_estados.csv`

## 3. Ajustar cero desde el nodo (E5)

**Archivos:** `firmware/node_weight/src/` y `tests/unit/weight/`

Se agregó la función `/cal/zero` para ajustar la tara de la báscula sin cambiar el factor de calibración.

El programa revisa que las lecturas sean estables antes de guardar el nuevo cero. Si el ajuste falla o se cancela, mantiene el valor anterior.

**Resultado:** 14 de 14 pruebas unitarias U-04 correctas.

**Evidencia:** `2026-12-01_E5_U-04.log`

## 4. Ajustar cero desde la página web (E5)

**Carpeta:** `raspberry/apisensd_E5/`

Se agregó al dashboard un botón para ajustar el cero de la báscula sin usar la consola de la ESP32-C6.

También se incluyeron las opciones de confirmar que la plataforma está vacía, cancelar y consultar el estado del ajuste.

Durante las pruebas tuvimos que reducir la frecuencia de consultas al nodo porque aparecían respuestas `4.29`.

**Evidencia:** `2026-12-01_E5_cero_guardado.jpg`

## 5. Guardado de la calibración (E6)

**Archivos:** `firmware/node_weight/src/`

Se modificó el firmware para guardar juntos la tara (`r0`) y el factor de calibración (`k`). También se agregó el recurso `/cal/set` para recibir estos valores desde la Raspberry Pi.

Se comprobó que la calibración se conservaba al reiniciar y que los datos incorrectos no reemplazaban los valores guardados.

**Evidencia:** `2026-12-01_E6_usuario_persistencia_reinicio.log`

## 6. Mejoras del dashboard (E6)

**Carpeta:** `raspberry/apisensd_E6/`

Se agregaron dos opciones de calibración:

- **Modo Usuario:** permite calibrar la báscula utilizando una masa conocida.
- **Modo Desarrollador:** permite hacer varias mediciones y descargar los resultados en CSV.

También se agregó la opción de establecer un peso de referencia para la colmena y generar alertas cuando cambie.

Durante las pruebas se corrigieron errores al ingresar las masas y al guardar los parámetros.

**Evidencia:** `2026-12-01_E6_pruebas_unitarias_apisensd.log`

## 7. Detección del HX711 desconectado (RF-12)

**Archivos:** `firmware/node_weight/src/` y `tests/unit/weight/`

Encontramos que el sistema podía mostrar un peso válido aunque el HX711 estuviera desconectado.

Se corrigió el firmware para detectar lecturas anormales según el tiempo entre muestras. Después del cambio, el sistema dejó de aceptar esos datos como mediciones válidas.

**Resultado:** 16 de 16 pruebas unitarias U-04 correctas. También se comprobó la desconexión del sensor con el hardware.

**Evidencia:** `2026-12-01_RF12_sensor_ausente.log`

Los resultados más detallados de estas pruebas están en `entrega/BITACORA_F2.md` y en la carpeta `entrega/evidence/F2/`.