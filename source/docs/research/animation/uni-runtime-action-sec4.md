# Acciones runtime documentadas → Sec4 de Ash

El vínculo estático identifica la entrada Sec4 asociada al actionID.
`positive` significa que la captura alcanzó la ruta descrita;
`negative` conserva el intento documentado sin convertirlo en ejecución confirmada.

| actionID | Acción | Estado runtime | Sec4 | A001 / animID | Familias opcode | Evidencia |
|---:|---|---|---:|---|---|---|
| 11 | salto normal | positive | 10 | `[4, 5]` | `['0xA001', '0xA01C', '0xA028', '0xA029', '0xA02C', '0xA05C']` | `docs/research/runtime/ash-sec10-8000-reader.md` |
| 20 | high jump | positive | 10 | `[4, 5]` | `['0xA001', '0xA01C', '0xA028', '0xA029', '0xA02C', '0xA05C']` | `docs/research/runtime/ash-sec10-8000-reader.md` |
| 35 | backdash | positive | 22 | `[39, 40, 41]` | `['0xA001', '0xA010', '0xA015', '0xA01A', '0xA01C', '0xA028', '0xA029', '0xA05C']` | `docs/research/runtime/ash-sec10-8064-reader.md` |
| 89 | standing LP | positive | 61 | `[81]` | `['0xA001', '0xA010', '0xA015', '0xA01A', '0xA028', '0xA029', '0xA05C']` | `docs/research/runtime/ash-sec10-8011-reader.md` |
| 95 | standing HP | positive | 67 | `[93]` | `['0xA001', '0xA010', '0xA015', '0xA01A', '0xA028', '0xA029', '0xA05C']` | `docs/research/runtime/ash-sec10-8000-long-reader.md` |
| 160 | standing E / Blow-Off | positive | 96 | `[116]` | `['0xA001', '0xA010', '0xA015', '0xA01A', '0xA028', '0xA029', '0xA05C']` | `docs/research/runtime/ash-sec10-0020-reader.md` |
| 208 | Germinal | negative | 134 | `[185]` | `['0xA001', '0xA006', '0xA010', '0xA01A', '0xA028', '0xA029', '0xA05C', '0xA089']` | `docs/research/runtime/ash-sec10-03c4-negative.md` |

La presencia de un opcode en esta tabla prueba que pertenece a la entrada
estáticamente enlazada con una acción observada; no prueba por sí sola
la semántica de cada opcode ni la ejecución de todos los pasos de la entrada.
