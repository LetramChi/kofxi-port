# Caracterización de animaciones fuera de la cadena Sec5

Este informe clasifica por firmas estáticas de Sec10. `orphan`
significa que el animID no apareció al recorrer Sec5→Sec4; no implica
que la animación sea descartable ni que su significado esté resuelto.

## 0004_0000.UNI

Sec10 contiene 580 animaciones.

### reachable

Animaciones: 164; registros: 1210.
Distribución de longitud: `{1: 27, 2: 23, 3: 11, 4: 12, 5: 9, 6: 8, 7: 3, 8: 18, 9: 7, 10: 9, 11: 7, 12: 4, 13: 7, 14: 3, 17: 3, 18: 2, 19: 3, 20: 1, 21: 1, 22: 1, 24: 1, 25: 1, 28: 1, 44: 1, 59: 1}`.
Registros con `extra`: 205; registros con boxID >= 0x20: 71.
`frame_id` fuera del pool local: 0; animaciones afectadas: `[]`.

Firmas de registros (frecuencia):

| Campo | Valores más frecuentes |
|---|---|
| `state` | `{'0': 698, '2': 391, '1': 116, '16': 4, '128': 1}` |
| `flags` | `{'0': 955, '32': 91, '128': 81, '96': 48, '160': 24, '64': 10, '224': 1}` |
| `flags2` | `{'7': 1070, '2055': 68, '71': 26, '15': 19, '1031': 9, '16391': 8, '135': 2, '3079': 2, '32775': 2, '143': 1, '16903': 1, '33799': 1}` |
| `flags3` | `{'256': 779, '0': 273, '16': 66, '272': 43, '512': 25, '304': 8, '4352': 5, '48': 4, '384': 3, '768': 3, '320': 1}` |
| `xflags` | `{'0': 931, '32768': 93, '17': 73, '32785': 41, '51': 9, '16384': 9, '34': 8, '32': 7, '32819': 6, '49169': 5, '16401': 4, '32864': 4}` |

### orphan

Animaciones: 416; registros: 3106.
Distribución de longitud: `{1: 32, 2: 38, 3: 28, 4: 28, 5: 28, 6: 55, 7: 50, 8: 31, 9: 18, 10: 31, 11: 18, 12: 8, 13: 9, 14: 3, 15: 7, 16: 4, 17: 5, 18: 3, 19: 4, 20: 2, 22: 1, 23: 2, 24: 2, 25: 2, 26: 4, 34: 1, 37: 1, 44: 1}`.
Registros con `extra`: 2138; registros con boxID >= 0x20: 188.
`frame_id` fuera del pool local: 0; animaciones afectadas: `[]`.

Firmas de registros (frecuencia):

| Campo | Valores más frecuentes |
|---|---|
| `state` | `{'0': 2100, '2': 844, '1': 162}` |
| `flags` | `{'0': 2440, '32': 250, '128': 228, '96': 103, '160': 50, '64': 17, '224': 13, '192': 5}` |
| `flags2` | `{'7': 2851, '15': 191, '16391': 36, '1': 20, '519': 3, '0': 2, '1031': 2, '263': 1}` |
| `flags3` | `{'256': 2090, '0': 683, '2048': 78, '33024': 76, '2304': 46, '320': 37, '51456': 31, '49408': 28, '272': 27, '16': 5, '2368': 4, '384': 1}` |
| `xflags` | `{'119': 1719, '0': 901, '17': 65, '32868': 60, '85': 53, '112': 35, '16503': 26, '32768': 21, '32': 21, '51': 20, '32820': 20, '113': 17}` |

## Cobertura del corpus

Archivos analizados con Sec4/Sec5/Sec10: 41 de 43.
La comparación sirve para seleccionar capturas: primero deben probarse huérfanas con firmas poco comunes y rutas de sistema; ninguna firma recibe un nombre semántico solo por esta medición.
