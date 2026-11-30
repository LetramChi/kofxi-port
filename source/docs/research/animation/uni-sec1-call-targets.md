# Callers estáticos de Sec1 y rutas de parámetros

Barrido directo sobre la imagen SH-4 descifrada. Se resuelven pools de `mov.l @(disp,PC),Rn` y ramas `bsr`.

| Símbolo | Dirección | Clasificación | `mov.l` literal | `jsr` adyacente | `bsr` directo |
|---|---:|---|---:|---:|---:|
| sec1_getter | `0x8c0bce94` | confirmed-uni-sec1 | 5 | 5 | 0 |
| sec1_base_getter | `0x8c0bce5c` | confirmed-uni-sec1 | 0 | 0 | 1 |
| runtime_parameter_table_selector | `0x8c0bcee8` | runtime-parameter-route; not-direct-sec3-proof | 0 | 0 | 2 |
| d114_parser | `0x8c07d114` | confirmed-sec1-consumer | 4 | 4 | 1 |
| runtime_parameter_6byte_record | `0x8c0bd30e` | runtime-helper; dynamic-sec3-subtable3-4-edges-confirmed | 3 | 3 | 0 |

## Resultado relevante

`0x8C07D114` tiene cuatro cargas literales seguidas de `jsr` y un `bsr` directo en `0x8C07CE94`: cinco sitios estáticos en total. Las cuatro cargas corresponden a `0x8C080EC6`, `0x8C08143E`, `0x8C0BB0B6` y `0x8C0BB1C0`.

`0x8C0BCE94` tiene cinco cargas literales seguidas de `jsr`; una es la llamada interna de D114 y cuatro son las ramas del wrapper `0x8C07D494`. Su getter base `0x8C0BCE5C` tiene un `bsr` directo en `0x8C0BCEAA`.
`0x8C0BCEE8` y `0x8C0BD30E` se conservan en este barrido como rutas de parámetros runtime. La decompilación Ghidra actual no demuestra que sean getters directos de Sec3; los resultados históricos que los etiquetan así requieren revalidación.

## Límite

mov.l literal loads and direct bsr targets are statically resolved; indirect calls through tables or computed addresses are not attributed.
