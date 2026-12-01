# Declaración de uso de inteligencia artificial

Durante el desarrollo de ApiSens se utilizó IA como herramienta de apoyo. El registro más detallado que tenemos es el de la fase F2 (nodo de peso).

## Uso documentado en F2

Se usó **Claude Code** para apoyar la compilación del firmware, la revisión de errores del HX711, la calibración y los scripts de prueba, la comunicación con la Raspberry, modificaciones de la interfaz web y la documentación.

**Cómo se verificó:** no se aceptaron los cambios únicamente porque la IA los propusiera. En el registro original aparecen compilaciones, flasheos, pruebas unitarias, mediciones físicas, comparación de resultados, registros de errores y capturas. Algunas propuestas se corrigieron después de probarlas (por ejemplo, el ajuste de tiempos de consulta al nodo).


**Cómo se revisó:** se compararon las afirmaciones con los archivos `REPORTE_F2.md`, `RESUMEN_ESTADO_F2.md`, `REGISTRO_IA.md` y los logs de pruebas. Las funciones sin evidencia suficiente quedaron como **por confirmar**. Aun así, falta que el equipo revise los borradores antes de entregarlos y complete las partes que solo conocen los integrantes.



## Qué verificamos nosotros

Lo que propone la IA siempre se compara con el código o con pruebas reales del sistema. Si un resultado solo aparece en una conversación, sin código ni evidencia, no lo contamos como prueba aprobada.
