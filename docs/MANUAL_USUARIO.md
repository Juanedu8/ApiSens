# Manual de usuario de ApiSens

## 1. Encendido del sistema

1. Verificar que los sensores y los demás componentes estén correctamente conectados.
2. Encender los nodos ESP32-C6 y la Raspberry Pi.
3. Esperar a que la Raspberry Pi termine de iniciar Linux.
4. Comprobar que la Raspberry Pi esté conectada a la red.
5. Abrir el dashboard de ApiSens desde un computador o celular conectado a la misma red.

Para ingresar al dashboard, utilizar la dirección IP de la Raspberry Pi y el puerto **8080**.

Por ejemplo:

`http://IP_DE_LA_RASPBERRY:8080`

## 2. Visualización de las mediciones

En el dashboard se pueden consultar las mediciones de los sensores y revisar el estado del sistema.

La información permite observar las condiciones de la colmena sin necesidad de realizar una inspección física constantemente.

Si un sensor presenta problemas de conexión, el sistema puede informar que la lectura no está disponible.

## 3. Ajustar cero de la báscula

Esta opción permite ajustar el punto de referencia del sensor de peso.

Para realizar el ajuste:

1. Retirar cualquier objeto de la plataforma de pesaje.
2. Abrir el dashboard de ApiSens.
3. Seleccionar la opción **Ajustar cero**.
4. Esperar a que el sistema estabilice la lectura y termine el proceso.
5. Comprobar que la medición corresponda a la plataforma vacía.

Si el ajuste falla o se cancela, se conserva el valor de calibración anterior.

## 4. Configuración inicial (*bring-up*)

La configuración inicial permite preparar ApiSens para su uso.

Al iniciar, el programa comprueba si el sistema cuenta con una configuración guardada. Esta configuración permite establecer los datos y parámetros necesarios para el funcionamiento del dispositivo.

Una vez guardados los ajustes, el sistema registra que ya fue configurado y puede continuar con su funcionamiento normal.

## 5. Restablecimiento de fábrica (*factory reset*)

El restablecimiento de fábrica permite eliminar la configuración guardada y regresar el sistema a su estado inicial.

Esta función es útil cuando se necesita configurar nuevamente el dispositivo.

Antes de realizar el restablecimiento, se recomienda guardar cualquier información importante.

Después del restablecimiento, es necesario repetir la configuración inicial para volver a utilizar el sistema.

## 6. ¿Qué hacer si no aparecen las mediciones?

Si el dashboard no muestra los datos correctamente, se recomienda:

1. Comprobar que la Raspberry Pi y los nodos ESP32-C6 estén encendidos.
2. Revisar las conexiones y la alimentación de los sensores.
3. Verificar que la Raspberry Pi tenga conexión de red.
4. Actualizar la página del dashboard.
5. Comprobar que el programa de ApiSens esté funcionando en Linux.

Si el problema continúa, revisar las conexiones físicas y reiniciar el sistema cuando sea necesario.
