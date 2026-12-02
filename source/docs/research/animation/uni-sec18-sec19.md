# Comparación estructural Sec18.6 y Sec19

La comparación usa el mismo índice de actionID cuando ambas tablas
lo permiten. Una coincidencia en un registro `FF` vacío no cuenta
como evidencia de que las tablas compartan semántica.

## 0004_0000.UNI

Se compararon 256 actionID: Sec18.6 tiene 256 registros y Sec19 256.
Registros no vacíos: Sec18.6=110, Sec19=192.
Coincidencias exactas totales: 61; coincidencias exactas no vacías: 0.
Coincidencias de primer byte entre registros no vacíos: 0.

| Tabla | Histograma de longitudes |
|---|---|
| Sec18.6 | `{1: 146, 2: 33, 3: 34, 4: 33, 5: 10}` |
| Sec19 | `{1: 64, 2: 104, 3: 23, 4: 15, 5: 50}` |

## Corpus

Archivos comparables: 40 de 43.
La ausencia de coincidencias no prueba por sí sola qué representa
Sec18.6; sí impide reutilizar el parser de categorías Sec19 como si
fuera suficiente. Queda pendiente validar sus consumidores runtime.
