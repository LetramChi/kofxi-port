# Auditoría de campos de Sec1

Caracterización de los 11 `u16` de los registros de 22 bytes.

Archivos: **40**; registros Sec1: **1453**; registros dentro de la ruta Sec1→Sec3→Sec2: **173**.

## Estadística del corpus

| Word | Distintos | Cero | `0xFFFF` | Mínimo | Máximo |
|---:|---:|---:|---:|---:|---:|
| 0 | 79 | 82 | 0 | `0x0000` | `0x00FF` |
| 1 | 70 | 136 | 0 | `0x0000` | `0x0097` |
| 2 | 33 | 1001 | 0 | `0x0000` | `0x2100` |
| 3 | 6 | 1210 | 0 | `0x0000` | `0x4000` |
| 4 | 24 | 882 | 0 | `0x0000` | `0x4000` |
| 5 | 34 | 42 | 0 | `0x0000` | `0x2020` |
| 6 | 7 | 1391 | 0 | `0x0000` | `0xC000` |
| 7 | 25 | 2 | 0 | `0x0000` | `0xAD00` |
| 8 | 5 | 1445 | 0 | `0x0000` | `0x6000` |
| 9 | 7 | 1370 | 0 | `0x0000` | `0x1006` |
| 10 | 2 | 1448 | 0 | `0x0000` | `0x0040` |

`word[0]`, `word[2]` y `word[5]` son los campos con uso directo ya documentado por la ruta estática. La tabla muestra que los demás words sí varían en el corpus, pero la variación por sí sola no demuestra su consumidor.

## Ash

| Word | Distintos | Cero | Mínimo | Máximo |
|---:|---:|---:|---:|---:|
| 0 | 26 | 2 | `0x0000` | `0x00D0` |
| 1 | 9 | 0 | `0x0004` | `0x0051` |
| 2 | 7 | 7 | `0x0000` | `0x0C00` |
| 3 | 3 | 25 | `0x0000` | `0x0900` |
| 4 | 5 | 12 | `0x0000` | `0x0401` |
| 5 | 7 | 0 | `0x0101` | `0x1010` |
| 6 | 3 | 27 | `0x0000` | `0x4000` |
| 7 | 1 | 0 | `0x2D00` | `0x2D00` |
| 8 | 1 | 30 | `0x0000` | `0x0000` |
| 9 | 2 | 27 | `0x0000` | `0x0004` |
| 10 | 1 | 30 | `0x0000` | `0x0000` |

En Ash, `word[3]`, `word[6]`, `word[8]`, `word[9]` y `word[10]` son cero en los 30 registros; esto es una propiedad de esta muestra y no se generaliza al corpus.

## Límite

Las cardinalidades, rangos y ceros describen el layout observado; no asignan unidades ni significado de gameplay a ningún word.
