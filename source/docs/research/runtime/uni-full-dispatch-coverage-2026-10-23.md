# Cobertura de las dos tablas UNI completas

Se extrajeron de la ROM original los 16 slots de `8c12a7e0` y los 16 de
`8c12a850`: 29 destinos únicos. El replay Duck/Gato de 3651 frames solicita
explícitamente todos esos destinos, con hooks de llamadas directas e indirectas
y sin observadores de RAM del probe completo.

La instrumentación conserva todos los frames y 20 archivos binarios contra
un control del mismo ejecutable: snapshots RAM/CPU, incluidos los finales,
audio, flash de consola y flash AMD inicial/final. El candidato es headless y
el control tiene ventana; no se compara render en este pase.

## Destinos observados

| Tabla | Slot | Llamadas |
|---|---|---:|
| Baja | 0 | 4146 |
| Baja | 1 | 5228 |
| Baja | 2 | 24 |
| Baja | 3 | 71 |
| Baja | 4 | 89 |
| Baja | 5 | 13 |
| Baja | 6 | 45 |
| Baja | 7 | 28 |
| Baja | C | 8728 |
| Baja | D | 464 |
| Primaria | 0/D, destino compartido | 4111 |
| Primaria | 1/E, destino compartido | 5286 |
| Primaria | 3 | 52 |
| Primaria | 6 | 75 |
| Primaria | 9 | 357 |

Son **15 destinos observados**. El resto tiene cero llamadas en este corpus;
no se deduce que sea inalcanzable. Cada fila de alias cuenta una dirección
una sola vez: la traza no permite repartir las llamadas entre sus slots.
El valor de r6 se publica como histograma de argumento, sin atribuirle una
semántica común a ambas tablas. Los datos incluyen callers y primer/último frame.

Esta cobertura no acepta automáticamente las funciones C existentes ni prueba
equivalencia independiente de CPU. Sirve para elegir próximos contratos y
separar las rutas naturales disponibles de las que requieren casos dirigidos.

[Resultado y hashes](uni-full-dispatch-coverage-2026-10-23.json).
[Analizador](../../../scripts/analyze_uni_dispatch_coverage.py).
