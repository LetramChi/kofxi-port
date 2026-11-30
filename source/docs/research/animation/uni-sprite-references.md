# Referencias estructurales de sprites en UNI

Esta auditoría separa tres observaciones: `frame_id` apunta a un
descriptor de Sec11, los descriptores decodifican índices de tiles de
Sec22, y Sec13/Sec15 contienen páginas SOSP. No se infiere un enlace
descriptor→SOSP a partir de coincidencias de bytes.

## 0004_0000.UNI

Sec10: 3325 registros; Sec11: 893 descriptores. `frame_id` válido en 3304 registros y fuera de rango en 21.  Descriptores usados: 676; sin referencia desde Sec10: 217.

Sec22 tiene capacidad calculada de 40421 tiles de 32 bytes. De 52161 referencias decodificadas desde Sec11, 0 quedan fuera de esa capacidad.

Excepciones `frame_id` fuera de Sec11: valores `[(957, 1), (964, 2), (984, 1), (987, 14), (991, 1), (1003, 2)]`; `tile_ref` observados: `[0]`. Se conserva la procedencia por animación/registro en el JSON; Animaciones que los contienen: `[60, 613, 614, 621, 622, 645, 648, 653, 654, 667, 674, 676, 729, 755, 820, 821, 826, 827, 857, 874, 875]`; huérfanas de Sec5→Sec4: `True`. No se fuerza como descriptor de Sec11.

| Contenedor | Páginas | page_idx | Payloads duplicados |
|---|---:|---|---:|
| Sec13 | 32 | `{256: 13, 257: 10, 258: 7, 259: 2}` | 0 |
| Sec15 | 10 | `{256: 8, 257: 2}` | 0 |

Sec12: encabezado de 32 bytes; stride de tile `32`, rejilla declarada `8×8`, conteo contra Sec22: `True`.

Cobertura decodificada de Sec22 desde Sec11: 40420/40421 tiles únicos válidos; 1 no aparecen en las referencias decodificadas. Rangos contiguos: `[[0, 30808], [30810, 40420]]`.
Huecos: `[30809]`. Referencias `0xFFFF` usadas como valor fuera de rango: 0.
Origen de referencias fuera de rango: `[]`.
Detalles de tiles sin referencia: `[{'tile': 30809, 'sha256': '2c8a3123ce2ffbfb4df56a00482bb8c80928ea557264d84d7dc756a4122a0d8f', 'nonzero_byte_count': 6, 'first_bytes': '00 00 00 00 00 00 00 00'}]`.

Sec14 frente a Sec13: 32/32 registros de 6 bytes disponibles en el prefijo (`complete_prefix=True`).

Sec16 frente a Sec15: 10/10 registros de 6 bytes disponibles en el prefijo (`complete_prefix=True`).

Los registros de 6 bytes se conservan como `u16 + float32` observado; esta forma no asigna todavía nombres a los campos.

Los 21 `frame_id` fuera de rango de Ash quedan como casos para revisar contra aliases o registros especiales. El campo `tile_ref` del frame no se usa como índice de Sec11: su dominio y su consumidor siguen abiertos. SOSB/SOSP queda inventariado, pero todavía no hay evidencia suficiente para asignar sus páginas a un descriptor concreto.

## Corpus

Analizados: 43 de 43 archivos; prefijos Sec14/Sec16 completos frente a sus SOSB: 40.
`frame_id` fuera del pool local: 40 archivos, 979 registros y 85 valores distintos; valores más frecuentes: `[(984, 54), (992, 46), (990, 44), (976, 36), (978, 34), (968, 32), (987, 31), (977, 31), (982, 31), (512, 30)]`.
En esas excepciones, `tile_ref=0` aparece 872 veces y `flags=0xFF` 691 veces; la forma es frecuente pero no universal. `tile_ref` cae dentro del pool local en 913/979 casos, pero esta coincidencia no demuestra que sea un índice de Sec11.
El próximo paso de Fase 4 es validar un render contra captura y trazar lecturas de Sec12/13/14/15/16; estos conteos no cierran aún la semántica del renderer.
