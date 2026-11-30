# Sec10: el parser del webapp se comía frames reales (19 octubre 2026)

> Documento de investigación (corrida de runtime nueva, sin tocar UNI ni ROM).
> Herramientas: `scripts/resegment_sec10.py` y
> `scripts/audit_sec10_segmentation.py` (con `scripts/test_resegment_sec10.py`,
> 8/8 verde). La prueba runtime usó el probe ya existente
> `recomp/devices/uni_probe.cpp` sin cambiar su código.
>
> **Estado: arreglado el mismo día.** El diagnóstico de §0–§6 es el que motivó el
> cambio; §7 recoge el arreglo aplicado en `src/pal_uni_parser.py` con las cifras
> medidas después, y §7.2 la regeneración de los 43 sidecars de
> `docs/research/uni-mapped/` con la evidencia nativa remontada.

## 0. Resultado en una línea

El parser de la Sección 10 (`src/pal_uni_parser.py`,
`parse_animation_table` + `_is_anim_record_start`) delimitaba los registros con
una **heurística** (avanzar hasta la siguiente «firma»); el **runtime** en cambio
consume una cantidad **determinista** de bytes por registro
(`uni_decode_animation`, `0x8C082D78`). Cuando discrepan, el parser se traga
registros enteros. En el corpus mapeado (43 UNI, 20744 animaciones) **4479
animaciones (21.6%)** tenían registros perdidos: **19926 registros reales** que
el parser no veía (todos con `frame_id` válido en la Sec11, así que son sprites
jugables que el webapp nunca mostraba) y 2531 registros fantasma que sí
inventaba. El caso que originó la pregunta es Ralf `623+P`: el sprite perdido es
`fid 230`.

**Ya arreglado:** el parser camina ahora como el runtime. En el corpus pasa de
**20744 → 23858 animaciones** y de **134244 → 174015 registros**, y coincide al
100% (offsets, longitudes, `fid` y `xflags`) con el segmentador
(`scripts/test_pal_uni_parser_sec10.py`). El `fid 230` de Ralf se ve en el visor.

## 1. El caso que originó la pregunta: Ralf, `623+P`

Pista original: al ver las animaciones de Ralf en el webapp, una animación de un
movimiento parece «perder» un sprite que sí se ve en el arcade; «me tinca que hay
una decisión dentro del archivo UNI».

**Respuesta: el sprite que falta es el `frame_id` 230 de Ralf, y sí estaba dentro
del archivo: el parser lo enterró en el «extra» del registro anterior.**

Movimiento: Ralf `0034_000F.UNI`, roster 15, file 52. Las cuatro variantes del
`623+P` son las acciones 197/198/199/200 → anims 150/151/153/154, todas en el
slot 67. La acción 198 usa la anim 151 y el frame que reportó el usuario
(registro 9, `fid 229`) lleva `xflags = 0x8020`.

| | anim 150 | anim 151 | anim 153 | anim 154 |
|---|---|---|---|---|
| registros parser | 35 | **12** | 22 | 22 |
| registros runtime | 36 | **14** | 33 | 33 |
| perdidos (fid) | 230 | **230, 230** | 183, 188, 235, 233, 237, 238, 235, 233, 240, 241, 230 | 183, 188, 235, 233, 237, 238, 235, 233, 240, 241, 230 |

En la anim 151 (la del usuario) el parser salta los dos registros de `fid 230`
que van justo detrás de `fid 229`:

```
Sec10 offset  registro
23974         idx8   fid 229  xflags 0x8020   <- lo que reportó el usuario
24012         idx9   fid 230  xflags 0x8020   <- el parser NO lo ve
24044         idx10  fid 230  xflags 0x8000   <- el parser NO lo ve
24068         idx9'  fid 231  xflags 0x0020   <- el parser resincroniza aquí
```

`fid 230` en Ralf es un descriptor real de la Sec11 (índice 230 < 423
descriptores) y es **más alto** que el idle: `width_units=8, height_units=16`
(64×128) frente a 8×14 (64×112) de `fid 229`. No es un sprite de efecto
compartido: es un pose de cuerpo del propio Ralf.

### El extra `05 03 00 40` no era el sprite

El extra de `xflags 0x8020` que el usuario señaló son **6 bytes**:
`08 00` (unidad del nibble bajo, 2 B) + `05 03 00 40` (unidad `0x8000`, 4 B). El
runtime lo consume entero y encola `value = 0x40000305` vía
`uni_queue_extended_value` (`0x8C082528`). El id bajo (`0x305`) aparece en 21
registros de 12 personajes (incluida la ventana Sans-Culottes de Ash), así que es
un **id de recurso/efecto auxiliar compartido**, no el sprite perdido. La pista
correcta era, literalmente, «la decisión dentro del UNI»: el extra tiene una
longitud fija que el parser no respeta, y lo que sigue sí son registros.

## 2. Prueba runtime directa

El probe `recomp/devices/uni_probe.cpp` emite eventos `decoder_args` con el
`section_offset` exacto que el juego pasa a decodificar. Corriendo el `623+P` de
Ralf (`act 197`, anim 150) y filtrando por el objeto de Ralf:

```
frame 6324  off 23398   (fid 226)
frame 6327  off 23436
...
frame 6332  off 23548   fid 229
frame 6334  off 23586   fid 230   <- offset que el parser NO tiene
frame 6354  off 23618
frame 6356  off 23652
frame 6372  off 23686   (último)
```

El juego **decodifica 23586 en el frame 6334**. La lista del parser para la anim
150 va `... 23548 → 23618`, sin 23586. Es la prueba directa de que el runtime
coincide con el segmentador y no con el parser.

## 3. Método

`scripts/resegment_sec10.py` replica byte a byte el consumo de
`uni_decode_animation` (líneas 3912–4093 de `decomp/kofxi/src/uni.c`):

1. 2 bytes (duración, flags) + 10 bytes de cuerpo.
2. 1–3 descriptores de 6 B (bit 0 siempre; bits 4/5 de `cuerpo[8]`).
3. `xflags` (u16).
4. cajas: 6 B por bit activo en `cuerpo[6]` (bits 0–5).
5. `second_extras` por descriptor activo (tabla primaria).
6. handlers del nibble bajo (`bits 4–7` y luego `bits 0–3`; anchuras de
   `describe_runtime_extra_handlers.py`).
7. bucle `0x4000` (mientras la 2.ª u16 tenga `0x2000`) y bucle `0x8000`
   (mientras la 2.ª u16 tenga `0x8000`).

Criterio de verdad: la segmentación runtime debe caer **exactamente** en el fin
de la animación; ese fin lo da la tabla de offsets de la Sec10 (dato
independiente del parser) y las 20744 animaciones mapeadas lo cumplen.

`scripts/audit_sec10_segmentation.py` recorre los 43 sidecars
(`docs/research/uni-mapped/*.UNI.mapped.json`), compara conjuntos de offsets y
guarda el resultado en
[`sec10-segmentation-audit-2026-10-19.json`](../runtime/sec10-segmentation-audit-2026-10-19.json).

## 4. Alcance en el corpus

| métrica | valor |
|---|---|
| archivos auditados | 43 |
| animaciones | 20744 |
| segmentación runtime que cae **exacto** en el fin de tabla | 20744 (100%) |
| de esas, cierran con `flags & 0x80` | 14274 |
| animaciones con registros perdidos | 4479 (21.6%) |
| registros perdidos (están en runtime, no en parser) | 19926 |
| registros fantasma (están en parser, no en runtime) | 2531 |
| registros parser / runtime (total) | 134244 / 151639 |
| de los perdidos, `fid` válido en Sec11 | 19926 (100%) |

Que **las 20744** animaciones caigan exactas en el fin de tabla (límite que da
la tabla de offsets de la Sec10, independiente del parser) valida el segmentador
al 100% del corpus mapeado. 40 de 43 archivos tienen faltantes; cada personaje
pierde entre 441 y 580 registros. El parser además inventa ~2531 registros
fantasma al confundir bytes del extra con una firma. No es un caso aislado de
Ralf.

## 5. Mecanismo (errores del parser que se combinaban) — corregido en §7

1. **El extra es determinista, no «hasta la firma».** El parser hacía
   `if xflags & 0x8000: pos += 4` y luego `while not firma: pos += 2`
   (`pal_uni_parser.py:1075-1080`). El runtime consume además los bytes de los
   handlers del nibble bajo (`08 00` en el caso de Ralf) **antes** del bloque
   `0x8000`, así que la posición del parser ya nacía desfasada, y luego
   escaneaba de más hasta encontrar una firma.
2. **La firma es demasiado estricta.** `_is_anim_record_start` exige
   `(byte+4 & 0x30) == 0` y `12 bits de fid < 1024`. Pero el runtime usa sólo
   **10 bits** para el `frame_id` (`word & 0x3FF`); los bits 10–11 son flags
   (`slot+0x15`). Un registro real con esos bits altos nunca pasaba el filtro y
   el escaneo se lo saltaba.
3. **El parser no modela los descriptores extra.** El runtime admite hasta 3
   descriptores de 6 B (bit 0 siempre; bits 4/5 de `cuerpo[8]`), y su `xflags`
   va **después**. El parser asume un único descriptor de 6 B y `xflags` siempre
   en `+18`, así que para registros con descriptores extra leía mal `xflags` y
   todo lo que sigue.

El efecto conjunto: registros reales quedaban clasificados como «cola
desconocida» y desaparecían de la lista de la animación, y el webapp mostraba
una animación con menos frames que los que ejecuta el arcade.

### 5.1 Los lectores `0x4000`/`0x8000` encadenan (corrige notas de la herramienta)

`uni.c:4019-4029` cierra el bucle `0x4000` con `while (value & 0x2000)` y
`uni.c:4030-4037` cierra el `0x8000` con `while (word & 0x8000)`: ambas unidades
altas **pueden repetirse**. `scripts/describe_runtime_extra_handlers.py` dice
todavía «one packed pair of u16 -> 8B queue; single unit in current binary»,
«the current `0x8000` reader is a single four-byte unit» y que el `0x4000`
continúa «when the second u16 has bits `0xFF00`». Las dos afirmaciones son
incorrectas para el binario actual:

- `0x8000` encadena con el bit `0x8000` de la segunda `u16` (en Gato act 94 la
  cadena es de 8 B: `02 01 00 80` + `01 02 30 00`).
- `0x4000` encadena con el bit `0x2000`, no con el byte alto. Medido sobre el
  corpus: con `value & 0x2000` las 20744 animaciones caen exactas en el fin de
  tabla; con `value & 0xFF00` **61 animaciones fallan y 53 se pasan del fin**.
  Hay 54 unidades cuyo segundo `u16` tiene bits en `0xFF00` pero no `0x2000`
  (p. ej. `0x400e`, `0x403a`, `0xc03b`), que es justo donde las dos reglas
  discrepan.

**Corregido el 2026-10-19** en `scripts/describe_runtime_extra_handlers.py`:
`payload_layout()` sigue ya los dos bucles con sus máscaras reales (`0x2000`
para `0x4000`, `0x8000` para `0x8000`), y `HIGH_UNITS` ya no dice «single unit»
ni `0xFF00`. Cuatro tests en `webapp/tests/test_frame_data.py` fijan el
encadenado de ambos lectores y, con un segundo `u16` real (`0x403a`), que el
`0x4000` corta con `0x2000` aunque tenga bits del byte alto. `total_length()`
sigue siendo una **cota inferior**: sin payload no se sabe cuántas unidades
encadena. Los sidecars `docs/research/uni-mapped/*` y la base de la webapp
generados entonces conservaban el reparto antiguo (unit + «tail»); se
regeneraron ese mismo día con el parser arreglado (§7.2, que además ya usa las
máscaras corregidas). `resegment_sec10.py` ya seguía los dos bucles reales.

### 5.2 Contraste con el plan de extras: Gato act 94 (anim 92)

El [plan de estudio de extras](../runtime/plan-estudio-extras-section10.md)
describía, para la anim 92, cuatro «subregistros de seis bytes» dentro de la
cola del registro `0x8000`:

```text
0c 21 21 12 0c 16 / 3f 01 20 14 10 16 / 3f 01 28 04 0e 0e / 3f 02 11 04 22 14
```

La segmentación runtime muestra que esos cuatro span **no son cola**: son las
cuatro cajas de un **registro propio** (offset 13108, `fid 124`, `cuerpo[6]=0x0f`
→ 4 cajas). El parser se lo traga porque su byte +4 es `0x27`. El registro
anterior (`fid 123`, `xflags 0x8000`) tiene una cadena `0x8000` de 8 bytes
(`02 01 00 80` + `01 02 30 00`), no de 4 como decía el plan. La conclusión
«la cola puede contener subregistros» era correcta en la dirección, pero la
frontera correcta es la del runtime, y ahí esos bytes son registros completos,
no colas.

## 6. Límites

- La auditoría mide **dónde** discrepan parser y runtime, y prueba el caso de
  Ralf con evidencia runtime; no re-deriva la semántica de cada campo.
- La segmentación cubre el 100% del corpus mapeado (tiling exacto al fin de
  tabla), pero **43 UNI** son los que tienen sidecar. Hay más ficheros en
  `fs_extracted` que no se auditan aquí.
- Aun con tiling exacto, dos segmentaciones distintas podrían en teoría tapizar
  el mismo rango; el caso de Ralf se decidió con el probe del runtime, y el
  mecanismo (§5) es el del código original.
- La webapp no se tocó durante el diagnóstico; el arreglo de §7 sí toca el
  parser, así que los sidecars `docs/research/uni-mapped/*` se regeneraron con él
  (§7.2). La auditoría de §4 guarda el JSON del **fallo histórico**: se ejecutó
  con los sidecars viejos y no se reescribe.
- No se afirma que `fid 230` sea la única causa de la percepción del usuario en
  todos los movimientos; sí es la causa medida en este frame.

## 7. Arreglo aplicado a `src/pal_uni_parser.py`

Se sustituyó el escaneo «hasta la firma» por el recorrido **determinista** de la
tabla (`[start, end)` de cada animación), igual que `resegment_sec10.py`:

- `_decode_record()` recorre el registro en el orden del runtime: 2 B + 10 B +
  1–3 descriptores de 6 B + `xflags` + cajas + `second_extras` por descriptor +
  handlers del nibble alto y bajo + cadenas `0x4000`/`0x8000`.
- `frame_id` = bits 0–9 del 3.er `u16` del descriptor 0; `fid_flags` = bits
  10–11; nuevo `descriptor_index` = bits 12–15 (índice en la tabla primaria, el
  que elige los `second_extras`).
- `extra` = carga útil **consumida** de los handlers (nibble bajo + unidades
  `0x4000`/`0x8000`), sin los `second_extras` (que van a
  `descriptor_extras`). Así `payload_layout(xflags, extra)` y
  `velocity = extra[0:2]` caen exactos.
- Ninguna lectura cruza el fin de la animación (`end`): un registro truncado
  decodifica con ceros en vez de leer bytes de la animación siguiente.
- `length` = bytes que ocupa el registro; una cola final de menos de 20 B no
  cabe como registro y queda fuera (el auditor de cobertura la cuenta como
  extra opaco).
- **Relleno `0xFF`:** el último slot de 14 ficheros (`capacity = 1024`, anim
  `1023`) apunta a ~20 B de `0xFF` al final de la sección. La heurística vieja
  los rechazaba por firma; el recorrido determinista los habría aceptado como
  registro basura, así que el barrido se detiene si el span es todo `0xFF`
  (medido: es la única ocurrencia en el corpus, y ningún registro real tiene
  `flags == 0xFF`).

Cifras medidas tras el arreglo (43 UNI con sidecar, corpus mapeado):

| métrica | parser viejo | parser nuevo | runtime |
|---|---|---|---|
| animaciones con datos | 20744 | **23858** | 23858 |
| registros | 134244 | **174015** | 174015 |
| animaciones que pierden registros | 4479 | **0** | — |
| registros fantasma | 2531 | **0** | — |
| animaciones que caen exacto al fin de tabla | — | **23858/23858** | 23858/23858 |

- Animaciones **nuevas** (el visor no las listaba en absoluto): **3114**
  (22376 registros).
- `+39771` registros netos (19926 perdidos recuperados, 2531 fantasma
  eliminados, y 22376 registros dentro de las 3114 animaciones nuevas).
- `scripts/test_pal_uni_parser_sec10.py` (10/10) compara el parser contra el
  segmentador **en todo el corpus**: mismos offsets, longitudes, `duration`,
  `flags`, `frame_id` y `xflags` en los 174015 registros, más los casos
  sintéticos de frontera (fid con bits 10–11, descriptores 1/2, tabla primaria,
  cajas, cadenas, payload que «parece» un registro, cola corta, relleno).

### 7.1 Hallazgos colaterales del arreglo

- **No hay `frame_id` fuera del pool de la Sec11.** Con el parser viejo había
  979 registros (en 40 ficheros) con `frame_id ≥` nº de descriptores — el
  comentario del dataclass los llamaba «IDs especiales/globales por encima del
  pool local». Con la frontera del runtime son **0**: eran registros fantasma
  (Ash tenía 21, con `frame_id` 957…1003 y `tile_ref 0`). Se actualizaron los
  tests `test_ash_has_bounded_sprite_links` y
  `test_frame_ids_are_always_inside_the_descriptor_pool`.
- **Los «subregistros» del plan de extras no eran colas.** Lo que el plan veía
  como cola dentro de un registro son registros completos (§5.2): el conteo de
  bytes «sin atribución» de la Sec10 baja a ~0. El auditor
  `sec10_coverage` ahora reparte cada registro con su `length` declarada
  (fijo + cajas + extras) y sólo deja sin atribuir la cola corta final.
- **Ralf `623+P` (el caso del usuario):** anims 150/151/153/154 ya incluyen
  `fid 230` (anim 151: 14 registros, `fid 230` en seq 9 y 10). Ralf pasa de
  496 → 570 animaciones y de 3151 → 4099 registros en el visor.
- **Las cajas del fichero no incluyen el estado «apagada».** El barrido de
  cajas baja de 49066 (parser viejo) a **48342** y ninguna trae `box_id=0` ni
  `collision_half_w=0`: el `.UNI` sólo codifica cajas definidas y el
  `box_id=0`+`half_w=0` que documentaba §19.5 de
  `plan_debugging_runtime.md` es el estado que el motor deja en la tabla de
  cajas en runtime (los 4698 casos coinciden con las capturas de
  `artifacts/`). Las 49 cajas de los slots 0-1 que traen `box_id ≥ 128` **se
  leen enmascaradas** (`& 0x7F`), igual que hace el runtime en los slots 0-3
  (`uni.c:3968`) y a diferencia de los 4-5 (`uni.c:3986`); el parser ya aplica
  la máscara y las capturas no muestran ningún id ≥ 0x80 en los slots 0-5. Ver
  [`sec10-box-id-mask-2026-10-19.md`](sec10-box-id-mask-2026-10-19.md) y
  [`uni-animations.md`](../../architecture/formats/uni-animations.md) §2.2.

### 7.2 Sidecars regenerados el mismo día

Los 43 `docs/research/uni-mapped/*.UNI.mapped.json` se regeneraron con el
parser arreglado (`scripts/export_uni_mapped.py`): pasan de 20744 a **23858
animaciones** y de 134244 a **174015 registros**, y el reparto de payloads se
cierra (95.412 registros con extra, 0 colas sin atribuir, 0 truncados; antes:
269 colas y 42 truncados sólo en Ash). La evidencia nativa se volvió a montar en
la misma pasada: `scripts/analyze_recomp_uni.py` re-derivó el `analysis.json` de
las 6 capturas contra el sidecar nuevo (244 observaciones de Ash, 187 de Kim,
**sin cambios de etiqueta** respecto al volcado anterior) y las claves
`combat_contact`, `creation_cpu_chain`, `nivose_lk_sec4_creation` y
`projectile_air_contact`, que ningún script produce, se conservaron tal cual.
Receta completa en [`uni-mapped/README.md`](../uni-mapped/README.md).

La auditoría de §4 se ejecutó con los sidecars **viejos** y su JSON
(`docs/research/runtime/sec10-segmentation-audit-2026-10-19.json`) queda como
registro histórico del fallo. Re-ejecutada contra los sidecars nuevos da el
cierre:

```text
animaciones               : 23858
runtime cae exacto en fin : 23858/23858 (100.0%)
animaciones con faltantes : 0 (0.0%)
records perdidos (runtime): 0
records fantasma (parser) : 0
records parser / runtime  : 174015 / 174015
```

`scripts/test_resegment_sec10.py` ya no contrasta «parser malo / runtime bueno»:
comprueba que el sidecar mapeado coincide registro a registro con el
segmentador (Ralf 150/151/153/154 con `fid 230`, Gato anim 92 con el `fid 124`
recuperado), y `scripts/test_pal_uni_parser_sec10.py` añade una guarda de
sincronía para que un cambio futuro del parser sin regenerar los sidecars falle
en la suite.

### 7.3 Offset de dibujo del ETL (`_draw_offsets`), arreglado el mismo día

El mismo campo `+12`/`+14` que arreglaba el parser estaba mal leído en el ETL
del visor: `_draw_offsets()` calculaba `draw_x = tile_ref − 1024` y descartaba
el par si el resultado se salía de [−512, 511]. El runtime los lee como enteros
de **10 bits con signo** (`word & 0x3FF`, bit `0x200` = negativo) y escribe el
negado de la Y en `slot+0x0E` (`uni.c:3943-3955`); las dos lecturas coinciden
sólo mientras el valor crudo caiga en `0x0200..0x05FF`.

Medido sobre los 174015 registros: **7.750 (4,5%)** recuperan su x —eran `None`
(«centrar») y ahora tienen el valor del juego, p. ej. Ash anim 116 con
`tile_ref 0x13DB` → `−37`— y **59** corrigen la Y, que con el sesgo salía
`+941..+1023` (~900 px por encima del pivote) y son offsets negativos de pocos
píxeles. El ETL devuelve ya siempre enteros (ningún `NULL`), con un test
sintético de frontera (`0x03FF → −1`, `0x0400 → 0`, `0xFFFF → −1`, …) y una
guarda de que la DB no tiene offsets nulos. `_sx10` replica el desplazamiento
del runtime en `webapp/kofxi_web/etl/extractors.py`.

El validador de silueta (`python3 -m kofxi_web.etl.validate_offsets`, cobertura
2D de las attack boxes contra el bounding box del sprite) da antes y después:

```text
antes  : 10495 attack boxes | cobertura media 0.71 | mal alineadas 1514 (14.4%)
después: 10974 attack boxes | cobertura media 0.70 | mal alineadas 1645 (15.0%)
```

No hay regresión en lo ya medido: las 10495 cajas que el validador puntuaba
antes siguen dando exactamente 0.710 y 1514 malas (el cambio sólo afecta a los
registros que el ETL descartaba). Las 479 cajas nuevas —los frames con attack
box cuyos 7.750 offsets se recuperan— puntúan 0.535 con 131 malas (27,3%),
concentradas en animaciones compartidas (669, 681, 824, 637…, la misma familia
que las excepciones ya documentadas 585/586/636/642/711/733/736/737/743/756/768,
donde la caja marca al oponente del agarre). El campo de 10 bits del runtime es
la verdad de *dibujo*; la silueta sólo mide solape caja↔sprite, así que esas
479 entran en la métrica como un conjunto nuevo y más sucio, no como un empeoramiento
de lo anterior.

### 7.4 Herramientas e informes que heredan el parser viejo

- **Herramientas que leen los sidecars** (`report_extra_static_correlation.py`,
  `watch_sec10_record.py`, `inventory_uni_extras.py`,
  `verify_xflags_handler_sizes.py`, `map_uni_auxiliary_routes.py`,
  `scripts/ps2/compare_ps2_uni.py`): al regenerar §7.2 heredan el reparto nuevo
  en cuanto se re-ejecutan, pero los informes ya publicados siguen siendo del
  parser viejo. `verify_full_chain.py` ya camina con `parse_animation_table` en
  vez de su copia de la firma.
- **`uni-orphan-animations.md`/`.json`** se regeneraron con el parser arreglado
  (Ash 504 → 580 animaciones). **`uni-structure-corpus.md`** (sin generador en el
  repo) lleva una nota con las cifras nuevas, y **`offline-animation-diff.md`** ya
  citaba las 580.

## 8. Reproducción

```bash
# un caso concreto: Ralf anim 151 -> 14 registros, sidecar y runtime de acuerdo
python3 scripts/resegment_sec10.py fs_extracted/0034_000F.UNI 151 \
  --mapped docs/research/uni-mapped/0034_000F.UNI.mapped.json

# auditoría completa del corpus (con los sidecars viejos daba 4479/19926/2531;
# con los de §7.2 da 0/0/0 y 174015/174015)
python3 scripts/audit_sec10_segmentation.py

# regenerar los sidecars (mapa estático; con evidencia, ver uni-mapped/README.md)
python3 scripts/export_uni_mapped.py fs_extracted --out docs/research/uni-mapped

# pruebas (segmentador + frontera del parser contra el segmentador)
cd scripts && python3 -m unittest test_resegment_sec10 test_pal_uni_parser_sec10 -v

# base de la webapp desde el corpus completo (data/ va en .gitignore)
cd webapp && python3 -m kofxi_web.etl.build_db && python3 -m kofxi_web.etl.export_static

# offsets de dibujo: cobertura 2D de las attack boxes contra el sprite
python3 -m kofxi_web.etl.validate_offsets

# informes derivados que se regeneran con el parser nuevo
python3 scripts/characterize_orphan_animations.py fs_extracted --focus 0004_0000.UNI \
  --json docs/research/animation/uni-orphan-animations.json \
  --report docs/research/animation/uni-orphan-animations.md

# prueba runtime del 623+P de Ralf (probe UNI existente)
python3 - <<'PY'
import sys; sys.path.insert(0,'src')
from pal_uni_parser import UNIFile
u=UNIFile.parse(open('fs_extracted/0034_000F.UNI','rb').read())
import os; os.makedirs('/tmp/opencode/ralf/probe',exist_ok=True)
for sid in (4,5,10,11,19):
    open(f'/tmp/opencode/ralf/probe/sec{sid}.bin','wb').write(u.sections[sid].data)
open('/tmp/opencode/ralf/probe/window.txt','w').write('0 900\n')
PY
KOFXI_UNI_PROBE_DIR=/tmp/opencode/ralf/probe KOFXI_UNI_RELATIVE=1 \
  python3 scripts/run_recomp_versus.py --headless \
  --scenario /tmp/opencode/ralf/ralf-dp-623.toml --out artifacts/versus/ralf-dp-623-probe
# y buscar el evento decoder_args con section_offset 23586
```

## 9. Ficheros

- Nuevos (diagnóstico): `scripts/resegment_sec10.py`,
  `scripts/audit_sec10_segmentation.py`, `scripts/test_resegment_sec10.py`, este
  documento y `docs/research/runtime/sec10-segmentation-audit-2026-10-19.json`.
- Nuevo (arreglo): `scripts/test_pal_uni_parser_sec10.py`.
- Tocados (arreglo): `src/pal_uni_parser.py` (`_decode_record`,
  `parse_animation_table`, campos `descriptor_index`/`descriptor_extras`/
  `length`), `scripts/resegment_sec10.py` (misma acotación y guarda de relleno),
  `scripts/audit_uni_structure.py` (reparto por `length`),
  `scripts/test_audit_uni_structure.py`, `scripts/test_audit_sprite_references.py`,
  `scripts/verify_full_chain.py`, `webapp/tests/test_etl.py`,
  `webapp/tests/test_api.py` (conteos nuevos).
- Regenerados (`scripts/export_uni_mapped.py`): los 43
  `docs/research/uni-mapped/*.UNI.mapped.json` (§7.2) y su
  `docs/research/uni-mapped/README.md`; `scripts/export_uni_mapped.py` añade
  `length`/`descriptor_index`/`descriptor_extras_hex` al registro de Sec10.
  `scripts/test_resegment_sec10.py` se reescribió para contrastar sidecar contra
  runtime en vez de parser contra runtime.
- Tocados (§7.3, offsets de dibujo): `webapp/kofxi_web/etl/extractors.py`
  (`_sx10`, `_draw_offsets`), `webapp/kofxi_web/db/models.py` (comentario) y
  `webapp/tests/test_etl.py` (test de frontera + guarda de nulos).
- Corregidos con el parser/frontera nuevos: `docs/architecture/formats/uni-animations.md`
  (§2.1 + §7), `docs/architecture/formats/uni.md` y
  `docs/architecture/runtime/uni-ram.md` (punteros al modelo vigente),
  `docs/plans/plan_debugging_runtime.md` (§10.1),
  `docs/research/animation/uni-orphan-animations.{md,json}` (regenerados),
  `docs/research/animation/uni-native-first-chain-2026-09-30.md` (receta de
  evidencia), `docs/research/animation/uni-structure-corpus.md` y
  `docs/research/runtime/plan-estudio-extras-section10.md` (notas).
- Relevantes ya existentes: `decomp/kofxi/src/uni.c:3912-4093` (runtime),
  `scripts/describe_runtime_extra_handlers.py` (anchuras),
  `docs/research/animation/offline-animation-diff.md:42` (ya avisaba de esta
  limitación), `scripts/analyze_recomp_uni.py` (etiqueta las observaciones
  nativas contra el sidecar).
- Probe runtime: `recomp/devices/uni_probe.cpp` (`decoder_args`).
