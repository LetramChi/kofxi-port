# Auditoría de secuencias de Sec3

Inventario de la tabla u16 de offsets y de los payloads que apunta.
Los payloads se conservan como bytes candidatos; la comparación con Sec10 es numérica. El subíndice 4 se muestra además como posible tabla de registros de 6 bytes por la evidencia de su consumidor.

| Archivo | Bytes Sec3 | Sec10 | Secuencias | Terminador | Offsets válidos | Monótonos | Bytes candidatos < Sec10 |
|---|---:|---:|---:|---|---|---|---:|
| `0004_0000.UNI` | 1440 | 581 | 12 | sí | sí | sí | 1414 |
| `0006_0001.UNI` | 1408 | 636 | 12 | sí | sí | sí | 1382 |
| `0008_0002.UNI` | 1440 | 574 | 12 | sí | sí | sí | 1414 |
| `0010_0003.UNI` | 1408 | 576 | 12 | sí | sí | sí | 1382 |
| `0012_0004.UNI` | 1408 | 571 | 12 | sí | sí | sí | 1382 |
| `0014_0005.UNI` | 1440 | 599 | 12 | sí | sí | sí | 1414 |
| `0016_0006.UNI` | 1408 | 577 | 12 | sí | sí | sí | 1382 |
| `0018_0007.UNI` | 1440 | 595 | 12 | sí | sí | sí | 1414 |
| `0020_0008.UNI` | 1408 | 606 | 12 | sí | sí | sí | 1382 |
| `0022_0009.UNI` | 1408 | 593 | 12 | sí | sí | sí | 1382 |
| `0024_000A.UNI` | 1408 | 604 | 12 | sí | sí | sí | 1382 |
| `0026_000B.UNI` | 1408 | 592 | 12 | sí | sí | sí | 1382 |
| `0028_000C.UNI` | 1408 | 599 | 12 | sí | sí | sí | 1382 |
| `0030_000D.UNI` | 1408 | 586 | 12 | sí | sí | sí | 1382 |
| `0032_000E.UNI` | 1408 | 586 | 12 | sí | sí | sí | 1382 |
| `0034_000F.UNI` | 1408 | 571 | 12 | sí | sí | sí | 1382 |
| `0036_0010.UNI` | 1408 | 589 | 12 | sí | sí | sí | 1382 |
| `0038_0011.UNI` | 1408 | 569 | 12 | sí | sí | sí | 1382 |
| `0040_0012.UNI` | 1408 | 642 | 12 | sí | sí | sí | 1382 |
| `0042_0013.UNI` | 1408 | 603 | 12 | sí | sí | sí | 1382 |
| `0044_0014.UNI` | 1440 | 622 | 12 | sí | sí | sí | 1414 |
| `0046_0015.UNI` | 1440 | 579 | 12 | sí | sí | sí | 1414 |
| `0048_0016.UNI` | 1408 | 601 | 12 | sí | sí | sí | 1382 |
| `0050_0017.UNI` | 1408 | 600 | 12 | sí | sí | sí | 1382 |
| `0052_0018.UNI` | 1408 | 586 | 12 | sí | sí | sí | 1382 |
| `0054_0019.UNI` | 1408 | 580 | 12 | sí | sí | sí | 1382 |
| `0056_001A.UNI` | 1408 | 597 | 12 | sí | sí | sí | 1382 |
| `0058_001B.UNI` | 1408 | 622 | 12 | sí | sí | sí | 1382 |
| `0060_001C.UNI` | 1408 | 588 | 12 | sí | sí | sí | 1382 |
| `0062_001D.UNI` | 1408 | 600 | 12 | sí | sí | sí | 1382 |
| `0064_001E.UNI` | 1408 | 614 | 12 | sí | sí | sí | 1382 |
| `0066_001F.UNI` | 1408 | 581 | 12 | sí | sí | sí | 1382 |
| `0068_0020.UNI` | 1408 | 577 | 12 | sí | sí | sí | 1382 |
| `0070_0021.UNI` | 1408 | 582 | 12 | sí | sí | sí | 1382 |
| `0072_0022.UNI` | 1408 | 602 | 12 | sí | sí | sí | 1382 |
| `0074_0023.UNI` | 1440 | 607 | 12 | sí | sí | sí | 1414 |
| `0076_0024.UNI` | 1408 | 584 | 12 | sí | sí | sí | 1382 |
| `0078_0025.UNI` | 1408 | 605 | 12 | sí | sí | sí | 1382 |
| `0080_0026.UNI` | 1408 | 669 | 12 | sí | sí | sí | 1382 |
| `0082_0027.UNI` | 1408 | 592 | 12 | sí | sí | sí | 1382 |
| `0083_0028.UNI` | 1408 | 39 | 12 | sí | sí | sí | 1336 |

Archivos auditados: **41**.
La columna `bytes candidatos < Sec10` no prueba que todos esos bytes sean frames: sólo muestra que el valor cabría en el conteo parseado de Sec10.

## Subíndice 4

El consumidor estático usa el offset de la entrada 4 y multiplica un índice por 6. En Ash y en la variante reducida, esa región mide 96 bytes, es decir, 16 registros completos de 6 bytes.

| Archivo | Offset | Bytes | Registros de 6 | Resto |
|---|---:|---:|---:|---:|
| `0004_0000.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0006_0001.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0008_0002.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0010_0003.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0012_0004.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0014_0005.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0016_0006.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0018_0007.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0020_0008.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0022_0009.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0024_000A.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0026_000B.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0028_000C.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0030_000D.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0032_000E.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0034_000F.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0036_0010.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0038_0011.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0040_0012.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0042_0013.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0044_0014.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0046_0015.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0048_0016.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0050_0017.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0052_0018.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0054_0019.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0056_001A.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0058_001B.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0060_001C.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0062_001D.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0064_001E.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0066_001F.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0068_0020.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0070_0021.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0072_0022.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0074_0023.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0076_0024.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0078_0025.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0080_0026.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0082_0027.UNI` | `0x4E8` | 96 | 16 | 0 |
| `0083_0028.UNI` | `0x4E8` | 96 | 16 | 0 |

## Límites

Los payloads se obtienen entre offsets consecutivos y el fin de Sec3. Sólo el subíndice 4 tiene aquí un consumidor que demuestra registros de 6 bytes; hace falta seguir los demás consumidores y contrastar una acción ejecutada para separar índices de frame, controles y otros datos.

## Exclusiones

- `0087_0030.UNI`: missing Sec3
- `0089_0031.UNI`: missing Sec3
