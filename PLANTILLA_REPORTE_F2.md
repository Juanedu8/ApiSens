# ApiSens F2 — Reporte del nodo de peso

> Copia esta plantilla a `entrega/REPORTE_F2.md` y llénala. Cada dato con su evidencia (archivo en `entrega/evidence/F2/`). Lo que no se pudo verificar: PENDIENTE o POR CONFIRMAR, nunca un valor inventado.

## 1. Quién, cuándo, con qué

| Campo | Valor |
| --- | --- |
| Persona que hizo las pruebas | |
| Fechas | |
| Agente usado (y modelo) | |
| PC / SO / WSL | |
| Zephyr / SDK / West (versiones reales) | |
| Placa (chip, revisión, MAC, flash) | |
| HX711 (modelo, pad RATE) | |
| Celda | |
| Referencia de masas (balanza o masas patrón, resolución) | |

## 2. Cableado

Tabla de `CONTEXTO_F2.md` §3 llenada, con fotos (archivos).

## 3. Excitación

| Medida | Valor | Evidencia |
| --- | --- | --- |
| VCC–GND del HX711 | | |
| E+–E− | | |
| ¿AVDD ≥ 100 mV por debajo de VSUP? | sí / no | |
| `avdd` usado en el overlay | | |

## 4. Funcionamiento básico

Primera lectura, respuesta a carga, ruido en vacío (desviación del crudo en µV y equivalente en kg tras calibrar).

## 5. Calibración

| Paso | Valor |
| --- | --- |
| R0 (tara) | µV |
| Masa de calibración | kg |
| R_ref | µV |
| k | µV/kg |

## 6. I-02 (3 masas × 5 repeticiones)

Tabla del `_resumen.csv`: masa, n, media, error medio, error máximo absoluto, repetibilidad, error relativo. Vuelta a cero.

## 7. Propuesta de TBD-01

Valor propuesto (kg y %), cómo se obtuvo (peor error de I-02 + margen + resolución de la referencia) y límites de validez (rango de masas probado, temperatura ambiente).

## 8. Tara tras reinicio

Antes / después del reinicio (r0, k y una masa medida).

## 9. Detección de sensor ausente (hallazgo §7)

Qué pasaba, qué se cambió, prueba de que detecta DT/VCC desconectados y de que no da falsos positivos.

## 10. SCK en reposo

Medición.

## 11. U-04 y pruebas nuevas

Resultado final.

## 12. Problemas encontrados y cómo se resolvieron

## 13. Pendientes y recomendaciones para la integración

## 14. ¿Se cumple la compuerta F2?

Error ≤ TBD-01 propuesto: sí/no. Tara y factor persisten: sí/no.
