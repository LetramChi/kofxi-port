# Sec10 · el `box_id` de las cajas 0-3 se lee enmascarado (`& 0x7F`)

> Cierra el detalle que quedó abierto en
> [`sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](sec10-segmentacion-parser-vs-runtime-2026-10-19.md)
> §7.1 y en `uni-animations.md` §2.2: 49 cajas del fichero llevan `box_id ≥ 128`
> y no estaba claro si el parser debía plegarlas.

## Respuesta

Sí: **el parser debe enmascarar `& 0x7F` en las cajas 0-3 y dejar el byte entero
en las 4-5**, porque eso es exactamente lo que hace el decodificador del motor.
No es una hipótesis: la máscara es literal en `uni_decode_animation`.

## Evidencia estática

`decomp/kofxi/src/uni.c`, bucle de cajas 0-3 (`uni_decode_animation`):

```c
for (index = 0; index < 4; ++index) {
    ...
    word = R16(cursor); cursor += 2;
    slot = boxes + index * 10u;
    W8(slot + 4u, (word >> 8) & 0x7Fu);   // 3968: id enmascarado
    ...
}
```

y bucle de cajas 4-5:

```c
for (index = 4; index < 6; ++index) {
    ...
    word = R16(cursor);
    W8(slot + 4u, word >> 8);             // 3986: byte entero
    ...
}
```

El byte del id del fichero ocupa los bits 8-15 de la palabra; de esos, el bit 15
es un flag aparte (`W8(slot + 5u, (word >> 15) << 2)`), así que el id sólo
tiene 7 bits y por eso el runtime lo enmascara. Las cajas 4-5 leen el byte
entero.

## Evidencia runtime

`scripts/audit_box_id_mask.py` decodifica la tabla de cajas del motor
(`hitbox_bytes`, 7 slots × 10 B, `boxID` en `+4`, layout documentado en
`uni-ram.md` §12) en **5038 muestras** de capturas:

```text
runtime: 5038 muestras de hitbox_bytes; ids >= 0x80 por slot: {0: 1, 6: 1}
  slot 0: 00000000ffffffff0000   (registro sin escribir: todo 0xFF)
  slot 6: 000000009c1f198c0000   (caja de colisión, otro struct)
```

- En los slots 0-5 **no hay ningún id ≥ 0x80**.
- El `0xFF` del slot 0 es un slot que el decodificador no tocó (registro
  `00 00 00 00 ff ff ff ff 00 00`, sin caja activa para ese índice), no un id
  real.
- El `0x9C` del slot 6 pertenece a la **caja de colisión** (`+0x350`), que tiene
  otro layout y no sale del byte de cajas de Sec10.

## Corrección de la nota anterior

En `08452a7` escribí que «las capturas de runtime también muestran ids 128/255».
Era incorrecto: esos ids salen de los **sidecars del fichero**
(`artifacts/uni-decomp/corpus-audit/*.mapped.json`), no de una captura del
motor. La revisión de las 5038 muestras de arriba no encuentra ninguno en los
slots 0-5. El único `0xFF` de runtime es el slot sin escribir y el `0x9C` es la
caja de colisión.

## Efecto

- **49 cajas** del corpus (de 48 342): **47 en el slot 0 y 2 en el slot 1**,
  repartidas en 30 animaciones de 11 ficheros.
- Ids crudos observados: `0x9E`–`0xF0`. Plegados: `0x1E`–`0x70`.
  Ejemplos: `0xCC→0x4C` (4 en `0012_0004` anim 174), `0xDD→0x5D` (6),
  `0xF0→0x70` (10), `0xBB→0x3B`, `0xBC→0x3C`, `0xBE→0x3E`.
- Los valores plegados ya existían en el corpus con muchas más apariciones, así
  que la clasificación de `boxtype_name` no inventa tipos nuevos.
- Cambio de tipo en las 49 cajas: **42 `dummy` → `attack`**, **4 `vulnerable` →
  `attack`** y **3 `dummy` → `guard`**. Antes se clasificaban con ids que no
  están en la tabla de `boxtypes` (`0xBC`, `0xCC`…), es decir como tipos sin
  nombre o como cajas vulnerables equivocadas.

| Fichero | Cajas | Fichero | Cajas |
|---|---:|---|---:|
| `0042_0013.UNI` | 14 | `0020_0008.UNI` | 5 |
| `0080_0026.UNI` | 10 | `0012_0004.UNI` | 4 |
| `0050_0017.UNI` | 5 | `0044_0014.UNI` | 3 |
| `0060_001C.UNI` | 3 | `0038_0011.UNI` | 2 |
| `0034_000F.UNI` | 1 | `0046_0015.UNI` | 1 |
| `0070_0021.UNI` | 1 | | |

## Validación de silueta (ETL)

`webapp/kofxi_web/etl/validate_offsets.py` mide si una caja de ataque solapa los
píxeles visibles del sprite. Comparando la DB reconstruida con y sin la
máscara:

| | cajas de ataque | cobertura 2D media | mal alineadas (<0.25) |
|---|---:|---:|---:|
| sin máscara | 10 974 | 0.70 | 1645 (15.0 %) |
| con máscara | **11 020** | 0.70 | 1645 (14.9 %) |

Las 46 cajas que entran en el conjunto de ataque (las que el runtime siempre
trató como ataque) **no añaden ni una caja mal alineada** y la cobertura media
no se mueve: plegadas caen donde está el sprite. Es una comprobación
independiente del empaquetado.

## Estado regenerado

- Sidecars: los 43 de `docs/research/uni-mapped/` regenerados; cambian los de los
  11 ficheros con ids ≥ 0x80 (49 líneas de `box_id`/`box_type`). La evidencia
  nativa de Ash (5 trazas) y Kim (1) se vuelve a montar y sale **idéntica**
  (244 y 187 observaciones, 0 cambios de etiqueta).
- DB (`data/kofxi.db`): 40 personajes, 23 799 animaciones, 173 471 frames,
  **48 342 cajas** y **0 con `box_id ≥ 128`**.
- Visor (`dist/`): 246 archivos, 146.7 MiB.

## Verificación

- `src/pal_uni_parser.py::_decode_record` enmascara los índices 0-3.
- `scripts/test_pal_uni_parser_sec10.py`:
  - `test_box_id_folds_the_high_bit_in_slots_0_to_3_only` fija el layout
    sintético (0-3 plegadas, 4-5 enteras).
  - `test_high_box_ids_in_the_file_fold_like_the_runtime` fija seis casos reales
    del corpus con su offset.
- `scripts/audit_box_id_mask.py` recorre el corpus y **falla** si alguna caja
  parseada no coincide con el valor del runtime; después barre las capturas.

## Receta

```text
python3 scripts/audit_box_id_mask.py
python3 -m unittest discover -s scripts -p 'test_pal_uni_parser_sec10.py'

# sidecars (ver docs/research/uni-mapped/README.md para la evidencia nativa)
python3 scripts/export_uni_mapped.py fs_extracted --out docs/research/uni-mapped

# DB y visor
cd webapp && python3 -m kofxi_web.etl.build_db
cd webapp && python3 -m kofxi_web.etl.export_static
cd webapp && python3 -m kofxi_web.etl.validate_offsets
```
