# Manual de usuario de ApiSens

## 1. Encendido del sistema

1. Verificar que los sensores y los demás componentes estén conectados.
2. Encender los nodos ESP32-C6 y la Raspberry Pi.
3. Esperar a que la Raspberry Pi termine de iniciar Linux.
4. Comprobar que esté conectada a la red.
5. Abrir el dashboard desde un computador o celular conectado a la misma red.

Para ingresar, utilizar la dirección IP de la Raspberry Pi y el puerto **8080**:

`http://IP_DE_LA_RASPBERRY:8080`

## 2. Visualización de las mediciones

En el dashboard se pueden consultar las mediciones de temperatura y peso, además de revisar el estado de los sensores.

Si hay problemas de comunicación o alguna lectura deja de ser válida, el sistema puede indicar que el dato no está disponible.

## 3. Ajustar cero de la báscula

Esta opción permite ajustar el punto de referencia del sensor de peso.

1. Retirar cualquier objeto de la plataforma.
2. Abrir el dashboard y seleccionar **Ajustar cero**.
3. Confirmar que la plataforma está vacía.
4. Esperar a que la lectura se estabilice y termine el proceso.
5. Comprobar que el peso esté cerca de cero.

Si el procedimiento falla o se cancela, se conserva la calibración anterior.

## 4. Configuración inicial (*bring-up*)

El programa incluye funciones para comprobar si el sistema ya tiene una configuración guardada y permitir su configuración inicial.

Estas funciones cuentan con pruebas unitarias, pero no se documentó una prueba completa del procedimiento en el equipo físico.

## 5. Restablecimiento de fábrica (*factory reset*)

El programa también incluye una función para borrar la configuración guardada y volver al estado inicial.

Esta función se comprobó mediante pruebas unitarias. No se documentó un restablecimiento completo realizado en la Raspberry Pi.

## 6. ¿Qué hacer si no aparecen las mediciones?

1. Comprobar que la Raspberry Pi y los nodos estén encendidos.
2. Revisar las conexiones y la alimentación de los sensores.
3. Verificar la conexión de red de la Raspberry Pi.
4. Actualizar la página del dashboard.
5. Comprobar que el servicio `apisensd` esté funcionando.

Si el problema continúa, revisar las conexiones físicas y reiniciar el sistema cuando sea necesario.