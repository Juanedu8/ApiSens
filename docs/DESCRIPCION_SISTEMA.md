# Descripción del sistema ApiSens

## ¿Qué es ApiSens?

ApiSens es nuestro proyecto para monitorear una colmena sin tener que abrirla cada vez que queramos consultar sus condiciones. Las variables principales son la **temperatura** y el **peso**.

## Componentes

- **Sensor DS18B20:** se usa para medir la temperatura.
- **Celda de carga con HX711:** se usa para medir el peso.
- **ESP32-C6:** los nodos reciben las lecturas de los sensores y las envían al resto del sistema.
- **Raspberry Pi Zero 2 W:** funciona con Linux y se encarga de recibir las mediciones y mostrar la información.

## ¿Cómo funciona?

1. Los sensores toman las mediciones.
2. Las ESP32-C6 procesan las lecturas.
3. Los datos llegan a la Raspberry Pi mediante Thread y CoAPS.
4. En Linux se ejecuta el servicio `apisensd`, que consulta los nodos y atiende la página web.
5. El usuario revisa las mediciones en el navegador y puede utilizar las opciones de calibración disponibles.

En esta materia nos enfocamos especialmente en la parte de Linux: comunicación con los nodos, servicio, interfaz web, configuración y pruebas.

## Papel de Linux

Linux permite utilizar la Raspberry Pi como equipo central del sistema. Allí se ejecuta el servicio `apisensd`, se reciben las mediciones y se ofrece la página web. También permite revisar recursos como CPU y memoria.

## Pruebas realizadas

En `entrega/REPORTE_F2.md` están los resultados de las mediciones de peso, la calibración, la comunicación con la Raspberry Pi, el dashboard y la detección de fallas del HX711.

Los registros, fotografías y archivos CSV se encuentran en `entrega/evidence/F2/`.

Esta entrega se concentra principalmente en el nodo de peso (F2) y las modificaciones E5 y E6 de la Raspberry Pi. Las funciones que no se probaron completamente quedan indicadas en el reporte.