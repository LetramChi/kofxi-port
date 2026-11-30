# Auditoría de subtablas 1–5 de Sec18

La auditoría valida límites, tamaños y patrones simples. Conserva los registros como bytes y no les asigna función de gameplay.

## 0004_0000.UNI

| Subtabla | Offset | Tamaño | `0xFF` | `0x00` | Bytes distintos | u16 únicos | Rango u16 |
|---:|---:|---:|---:|---:|---:|---:|---|
| 1 | `0x1C` | 2880 | 0 | 1200 | 5 | 4 | `0..61600` |
| 2 | `0xB5C` | 48 | 0 | 15 | 31 | 18 | `0..32768` |
| 3 | `0xB8C` | 128 | 0 | 48 | 19 | 16 | `64..7734` |
| 4 | `0xC0C` | 6146 | 5692 | 1 | 41 | 61 | `256..65535` |
| 5 | `0x240E` | 2042 | 638 | 1 | 27 | 60 | `255..65535` |

Forma de stride 6 observada: Sec18.1=480 registros, Sec18.2=8 registros.
Sec18.1 por columna de stride 6 (offset, valores únicos, frecuencias principales): `[(0, 1, [(44, 480)]), (1, 2, [(72, 400), (0, 80)]), (2, 2, [(160, 400), (0, 80)]), (3, 2, [(240, 400), (0, 80)]), (4, 1, [(0, 480)]), (5, 1, [(0, 480)])]`.

## Corpus

Sec18.1 cardinalidades de columnas de stride 6: `{(1, 2, 2, 2, 1, 1): 19, (2, 2, 2, 2, 1, 1): 5, (5, 4, 4, 4, 1, 1): 4, (5, 3, 3, 3, 1, 1): 1, (4, 3, 4, 2, 2, 2): 1, (1, 2, 2, 3, 1, 1): 1, (9, 5, 4, 4, 1, 1): 1, (4, 3, 4, 2, 1, 1): 1, (2, 3, 2, 2, 2, 2): 1, (4, 2, 3, 2, 1, 1): 1, (3, 2, 2, 2, 1, 1): 1, (8, 8, 7, 8, 1, 1): 1, (6, 4, 4, 4, 1, 1): 1, (4, 4, 5, 4, 1, 1): 1, (3, 2, 2, 2, 2, 2): 1}`.

Sec18.1: `{2880: 40}`
Sec18.2: `{48: 40}`
Sec18.3: `{128: 40}`
Sec18.4: `{6122: 2, 6146: 37, 6218: 1}`
Sec18.5: `{2042: 40}`

En los 40 archivos analizados, Sec18.1, .2, .3 y .5 mantienen tamaños constantes; Sec18.4 presenta tres tamaños observados. Esto cierra la segmentación, pero no los campos internos ni sus consumidores.
