# Auditoría estructural de Sec17

La auditoría separa el directorio externo de Sec17 y sus spans internos.
Los nombres `principal`, `metadatos` y `cola` describen posición
observada, no semántica de gameplay.

## 0004_0000.UNI

Tamaño: **2656** bytes; tabla externa: `0x8` bytes; entradas: 4; sentinelas: 0.

| Span | Offset | Tamaño | Primer u16 | Tabla anidada |
|---|---:|---:|---:|---|
| principal-1 | `0x8` | 1302 | `0x0010` | sí (`0x10`) |
| metadatos | `0x51E` | 14 | `0x4748` | no |
| principal-2 | `0x52C` | 1302 | `0x0010` | sí (`0x10`) |
| cola | `0xA42` | 30 | `0x0000` | no |

### Capacidades del lector Sec17

`object+0xEC` se pasa como desplazamiento de byte al lector. La tabla siguiente describe sólo límites estructurales; no prueba que una acción concreta alcance cada fila.

| Fila | Span | Máximo ruta directa | Máximo ruta alternativa |
|---:|---:|---:|---:|
| 0 | `1302` B | 642 | 1301 |
| 1 | `14` B | — | 13 |
| 2 | `1302` B | 642 | 1301 |
| 3 | `30` B | — | 29 |

## Corpus

Analizados: **41** de **43** archivos.

| Tamaños de los tres primeros spans | Archivos |
|---|---:|
| `(659, 1, 659)` | 6 |
| `(659, 3, 659)` | 3 |
| `(659, 5, 659)` | 2 |
| `(659, 7, 659)` | 3 |
| `(659, 9, 659)` | 2 |
| `(659, 11, 659)` | 3 |
| `(659, 13, 659)` | 1 |
| `(659, 15, 659)` | 4 |
| `(659, 17, 659)` | 1 |
| `(659, 19, 659)` | 2 |
| `(659, 21, 659)` | 3 |
| `(659, 23, 659)` | 2 |
| `(659, 25, 659)` | 1 |
| `(659, 33, 659)` | 1 |
| `(659, 37, 659)` | 1 |
| `(660, 676)` | 4 |
| `(1302, 14, 1302)` | 1 |
| `(1945, 23, 1945)` | 1 |

La captura de Ash documenta una lectura de `Sec17_base+8`, que es
el inicio del primer span de esta auditoría. El inventario no asigna
los spans a estados, frames o registros de gameplay sin otro consumidor.
