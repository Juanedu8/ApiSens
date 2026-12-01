# Descripción del sistema ApiSens

## ¿Qué es ApiSens?

ApiSens es nuestro proyecto para monitorear una colmena sin tener que abrirla cada vez que queramos consultar sus condiciones. Las variables principales son la **temperatura** y el **peso**.

## Componentes

- **Sensor DS18B20:** se usa para medir la temperatura.
- **Celda de carga con HX711:** se usa para medir el peso.
- **ESP32-C6:** reciben las lecturas de los sensores y permiten enviarlas al resto del sistema.
- **Raspberry Pi Zero 2 W:** funciona con Linux y sirve para recibir las mediciones y mostrar la información.

## ¿Cómo funciona?

1. Los sensores toman una medición.
2. Las ESP32-C6 procesan la lectura.
3. Los datos llegan a la Raspberry Pi mediante la comunicación de los nodos con el sistema.
4. En Linux se ejecuta el servicio `apisensd`, que consulta los nodos y atiende la página web.
5. El usuario revisa el estado en el navegador y puede usar las opciones de calibración disponibles.

En la documentación técnica del paquete se utiliza **Thread** para la red y **CoAPS** para consultar los datos. En esta materia nos enfocamos especialmente en la parte de Linux: comunicación con el microcontrolador, servicio, interfaz, configuración y pruebas.

## Papel de Linux

Linux es importante porque permite usar la Raspberry como un equipo que recibe información y ejecuta el programa de supervisión. Allí se puede iniciar el servicio, consultar la información por la página web y revisar recursos como CPU y memoria.

## Qué se comprobó en los archivos entregados

En `entrega/REPORTE_F2.md` hay resultados y evidencias de las mediciones de peso, la calibración, la comunicación con la Raspberry, el dashboard y la detección de fallas del HX711. Esas pruebas están acompañadas por logs, fotografías y CSV en `entrega/evidence/F2/`.

Este paquete se concentra especialmente en la fase del **nodo de peso (F2)** y las modificaciones E5/E6 de la Raspberry. No damos por probadas las partes para las que no se adjunta evidencia en esta entrega.
