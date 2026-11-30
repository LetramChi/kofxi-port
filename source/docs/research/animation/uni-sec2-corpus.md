# Auditoría de variantes de Sec2

Inventario estructural del tamaño de Sec2 y comparación de la variante de 320 bytes.
Los offsets son relativos a Sec2 y no se convierten en nombres físicos.

## Corpus

| Tamaño | Archivos |
|---:|---:|
| 256 | 40 |
| 320 | 1 |

Archivos con Sec2: **41**.
Excluidos por parseo o ausencia: **2**.

## Regiones observadas

La muestra normal usa `0x08/0x68/0xC8/0xD8` como fronteras. La última fila es la cola desde `0xD8`.

| Archivo | Tamaño | Cabecera | Cola desde `0xD8` | No-cero | No-cero distinto de `0xFF` | `0xFF` |
|---|---:|---|---:|---:|---:|---:|
| `0004_0000.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0006_0001.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0008_0002.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0010_0003.UNI` | 256 | sí | 40 | 29 | 5 | 24 |
| `0012_0004.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0014_0005.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0016_0006.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0018_0007.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0020_0008.UNI` | 256 | sí | 40 | 29 | 5 | 24 |
| `0022_0009.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0024_000A.UNI` | 256 | sí | 40 | 29 | 5 | 24 |
| `0026_000B.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0028_000C.UNI` | 256 | sí | 40 | 28 | 4 | 24 |
| `0030_000D.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0032_000E.UNI` | 256 | sí | 40 | 34 | 10 | 24 |
| `0034_000F.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0036_0010.UNI` | 256 | sí | 40 | 39 | 15 | 24 |
| `0038_0011.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0040_0012.UNI` | 256 | sí | 40 | 29 | 5 | 24 |
| `0042_0013.UNI` | 256 | sí | 40 | 28 | 4 | 24 |
| `0044_0014.UNI` | 256 | sí | 40 | 28 | 4 | 24 |
| `0046_0015.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0048_0016.UNI` | 256 | sí | 40 | 36 | 12 | 24 |
| `0050_0017.UNI` | 256 | sí | 40 | 33 | 9 | 24 |
| `0052_0018.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0054_0019.UNI` | 256 | sí | 40 | 32 | 8 | 24 |
| `0056_001A.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0058_001B.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0060_001C.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0062_001D.UNI` | 256 | sí | 40 | 31 | 7 | 24 |
| `0064_001E.UNI` | 256 | sí | 40 | 28 | 4 | 24 |
| `0066_001F.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0068_0020.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0070_0021.UNI` | 256 | sí | 40 | 27 | 3 | 24 |
| `0072_0022.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0074_0023.UNI` | 256 | sí | 40 | 28 | 4 | 24 |
| `0076_0024.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0078_0025.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0080_0026.UNI` | 256 | sí | 40 | 26 | 2 | 24 |
| `0082_0027.UNI` | 256 | sí | 40 | 28 | 4 | 24 |
| `0083_0028.UNI` | 320 | sí | 104 | 28 | 0 | 28 |

## Lectura conservadora

Los 40 archivos de 256 bytes comparten las cuatro fronteras observadas y una cola de 40 bytes.
`0083_0028.UNI` conserva esas fronteras, pero tiene una cola de 104 bytes: es una variante estructural aislada y pertenece al grupo reducido sin Sec1, Sec6–9, Sec13–16, Sec18–20.
En esa cola no hay bytes distintos de `0x00`/`0xFF`; esto la hace compatible con extensión de relleno o reserva, pero no lo demuestra. No se incorpora al modelo de registros de 96/96 bytes ni se interpreta como parámetros físicos hasta encontrar un consumidor o una segunda muestra.

## Cruce con los consumidores conocidos

El getter `0x8C0BC7F0` devuelve `Sec2_base + u16[índice]`. La ruta de D114
que sí tiene llamada directa al consumidor `0x8C0BC848` fija `r5 = 1` en
`0x8C07D448` y, por tanto, resuelve el bloque que comienza en `+0x68`; después
lee registros de seis bytes dentro de ese bloque. Esa ruta no selecciona la
entrada 3 (`+0xD8`) donde empieza la cola extendida de la variante de 320 bytes.
El barrido lineal tampoco encontró una llamada directa ni un pool que apunte
a `0x8C0BC890`, pero las llamadas indirectas no quedan descartadas.

Los 64 bytes adicionales de `0083_0028.UNI` no participan en la cadena
D114→BC848 demostrada; no se puede afirmar todavía que sean globalmente no
usados sin resolver los callers indirectos o capturarlos en runtime.

## Exclusiones

- `0087_0030.UNI`: missing Sec2
- `0089_0031.UNI`: missing Sec2
