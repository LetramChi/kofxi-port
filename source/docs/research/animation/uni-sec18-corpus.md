# Auditoría estructural de Sec18

La auditoría valida el directorio de seis sub-tablas y el índice
de registros de la sub-tabla 6. No asigna significado a sus bytes.

## 0004_0000.UNI

Sec18: 12288 bytes; subtabla 6: 256 entradas; offsets válidos: True; registros con `0xFF`: 250.

| Subtabla | Offset | Tamaño |
|---:|---:|---:|
| 1 | `0x1C` | `0xB40` (2880) |
| 2 | `0xB5C` | `0x30` (48) |
| 3 | `0xB8C` | `0x80` (128) |
| 4 | `0xC0C` | `0x1802` (6146) |
| 5 | `0x240E` | `0x7FA` (2042) |
| 6 | `0x2C08` | `0x3F8` (1016) |

Longitudes de registros de subtabla 6:

`{1: 145, 2: 33, 3: 34, 4: 33, 5: 10, 7: 1}

## Corpus

Sec18 válida: 40 de 43 archivos; subtabla 6 con offsets válidos: 40.

Las diferencias de tamaño y de contador de subtabla 6 son datos
para seleccionar capturas runtime. La relación con `player+0x208`
y `player+0x250` sigue necesitando evidencia de consumo.
