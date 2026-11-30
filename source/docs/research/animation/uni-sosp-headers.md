# Campos observables de encabezados SOSP

La auditoría compara bytes de los encabezados de 64 bytes de las páginas
SOSP en Sec13 y Sec15. Los nombres `u16`/`u32` indican solo el tamaño
de lectura observado en el parser; los offsets no tienen todavía una
semántica de renderer asignada.

## 0004_0000.UNI

| Contenedor | Páginas | Campo | Valores únicos | Rango |
|---|---:|---|---:|---|
| Sec13 | 32 | `+0x04 u16` | 4 | `256..259` |
| Sec13 | 32 | `+0x06 u16` | 32 | `864..62368` |
| Sec13 | 32 | `+0x08 u32` | 31 | `214171648..3011051520` |
| Sec13 | 32 | `+0x14 u16` | 2 | `0..128` |
| Sec15 | 10 | `+0x04 u16` | 2 | `256..257` |
| Sec15 | 10 | `+0x06 u16` | 8 | `696..51252` |
| Sec15 | 10 | `+0x08 u32` | 8 | `331153408..2949382144` |
| Sec15 | 10 | `+0x14 u16` | 1 | `0..0` |

En Ash, `+0x04`, `+0x06` y `+0x08` presentan variación entre páginas.
`+0x14` tiene variación limitada en Sec13. Esto demuestra que
los encabezados transportan metadatos por página, pero no dice
qué consumidor usa cada campo.

## Corpus

Analizados: 40 de 43 archivos.

Sec13: presente en 40 archivos; conteos de páginas observados: [19, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 38, 40].
Sec15: presente en 40 archivos; conteos de páginas observados: [3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 21, 22].

Este inventario cubre la variación estructural de los encabezados.
La relación Sec11→página SOSP y la lectura runtime de Sec13/15/16
siguen abiertas.
