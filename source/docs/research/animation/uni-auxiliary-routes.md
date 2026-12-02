# Rutas auxiliares de UNI: Sec7/Sec9 → Sec6/Sec8

La relación de índices se valida estructuralmente. Este informe no
afirma que cada entrada sea alcanzada por una acción en runtime.

Archivos analizados: 43.

| Ruta | Archivos | Parejas completas | Conteos iguales | Targets dentro de rango |
|---|---:|---:|---:|---:|
| Sec7 → Sec6 | 43 | 30 | 30 | 30 |
| Sec9 → Sec8 | 43 | 31 | 31 | 31 |

## Estados por archivo

| Archivo | Sec7→6 | Sec9→8 |
|---|---|---|
| 0004_0000.UNI | resolved_structural | resolved_structural |
| 0006_0001.UNI | resolved_structural | resolved_structural |
| 0008_0002.UNI | resolved_structural | resolved_structural |
| 0010_0003.UNI | resolved_structural | resolved_structural |
| 0012_0004.UNI | resolved_structural | resolved_structural |
| 0014_0005.UNI | resolved_structural | resolved_structural |
| 0016_0006.UNI | resolved_structural | resolved_structural |
| 0018_0007.UNI | missing_section | missing_section |
| 0020_0008.UNI | missing_section | missing_section |
| 0022_0009.UNI | resolved_structural | resolved_structural |
| 0024_000A.UNI | resolved_structural | resolved_structural |
| 0026_000B.UNI | resolved_structural | missing_section |
| 0028_000C.UNI | resolved_structural | resolved_structural |
| 0030_000D.UNI | resolved_structural | resolved_structural |
| 0032_000E.UNI | missing_section | resolved_structural |
| 0034_000F.UNI | missing_section | missing_section |
| 0036_0010.UNI | missing_section | missing_section |
| 0038_0011.UNI | resolved_structural | resolved_structural |
| 0040_0012.UNI | resolved_structural | resolved_structural |
| 0042_0013.UNI | resolved_structural | resolved_structural |
| 0044_0014.UNI | resolved_structural | resolved_structural |
| 0046_0015.UNI | missing_section | resolved_structural |
| 0048_0016.UNI | resolved_structural | resolved_structural |
| 0050_0017.UNI | missing_section | missing_section |
| 0052_0018.UNI | resolved_structural | missing_section |
| 0054_0019.UNI | resolved_structural | resolved_structural |
| 0056_001A.UNI | resolved_structural | resolved_structural |
| 0058_001B.UNI | resolved_structural | resolved_structural |
| 0060_001C.UNI | resolved_structural | resolved_structural |
| 0062_001D.UNI | resolved_structural | resolved_structural |
| 0064_001E.UNI | resolved_structural | resolved_structural |
| 0066_001F.UNI | resolved_structural | resolved_structural |
| 0068_0020.UNI | missing_section | resolved_structural |
| 0070_0021.UNI | missing_section | missing_section |
| 0072_0022.UNI | resolved_structural | resolved_structural |
| 0074_0023.UNI | resolved_structural | resolved_structural |
| 0076_0024.UNI | missing_section | resolved_structural |
| 0078_0025.UNI | resolved_structural | resolved_structural |
| 0080_0026.UNI | resolved_structural | missing_section |
| 0082_0027.UNI | resolved_structural | resolved_structural |
| 0083_0028.UNI | missing_section | missing_section |
| 0087_0030.UNI | missing_section | missing_section |
| 0089_0031.UNI | missing_section | missing_section |

## A001 y Sec10 en Ash

| Ruta | Filas con A001 | Filas con ID parseado en Sec10 | Referencias A001 | Referencias parseadas | Valores parseados |
|---|---:|---:|---:|---:|---|
| Sec7→Sec6 | 12 | 0 | 12 | 0 | `[]` |
| Sec9→Sec8 | 8 | 3 | 8 | 3 | `[145, 165, 192]` |

## Lectura

En los archivos con ambas secciones válidas, cada tabla auxiliar
usa entradas de cuatro bytes `01 43 <índice>` y sus conteos coinciden
con la tabla de scripts seleccionada. En las filas que contienen
`A001`, el auditor cruza además el ID con Sec10 y conserva el resultado
como `parsed_anim_ids`. La siguiente pregunta es de
alcanzabilidad: seguir el dispatcher runtime y capturar una acción que
entre en cada familia.
