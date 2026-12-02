# R03 — Alcanzabilidad del despacho extra de UNI: tres tablas, no dos

Corte: 2026-10-28. Investigación **estática y de lectura** sobre la ROM original
y la traza de llamadas ya existente, más una **corrida de ampliación** que añadió
los 4 destinos que faltaban a `KOFXI_UNI_TRACE_CALLS` (sección «Traza ampliada»).
No cambia overrides, no registra cuerpos, no toca el runtime y no acredita
aceptación runtime de ninguna ruta.

## Por qué este corte

El subplan de R03 pide aceptar el UNI recuperado y, para las rutas no
alcanzadas, **investigar estáticamente sin declararlas muertas**. El informe
anterior ([cobertura de las dos tablas](uni-full-dispatch-coverage-2026-10-23.md))
dejaba una contradicción sin resolver: el censo de nibbles de `xflags` de los 43
UNI da *cero* registros para los nibbles 8–F, pero la traza de llamadas contaba
**C = 8728** y **D = 464** invocaciones. Si los nibbles C/D no existen, ¿de dónde
salen esas llamadas? Este corte responde con evidencia de ROM y de la propia
traza, y de paso corrige el universo de destinos.

## Fuentes y hashes

| Artefacto | SHA-256 |
|---|---|
| ROM `decrypted/ax3201p01.fmem1.dec` (programa mapeado) | `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |
| Traza `artifacts/arcade-runs/uni-full-tables-call-coverage-01/uni-probe/events.ndjson` | `6fc42f0670b504f5bef558baca619cbf029117f0fa071b312f11853b90c8a777` |
| Sesión `…/uni-full-tables-call-coverage-01/session.json` | `106c43d6054cfe95d7b9102ee692f1d262d8d9525002dbfee184fb028f708fd2` |
| Cobertura previa `docs/research/runtime/uni-full-dispatch-coverage-2026-10-23.json` | `2511d21012ea9f98f2cc60dcf6e3c796ce4635d2eeb550c3e926782dde4444e5` |
| Enumerador nuevo `scripts/enumerate_uni_dispatch_tables.py` | `17561d75671f3fa517215c5a25c6819ec3b9c70688b49f9dfcea03df59f62156` |
| Evidencia `artifacts/r03-dispatch-tables-2026-10-28.json` | `77d4c26a982dcf225e1863626d4ec0392bee5a58184107df2bf699e83db3e127` |
| Traza ampliada `artifacts/arcade-runs/r03-extras-alt-trace-01/uni-probe/events.ndjson` | `13035d7d596860b742d08f91681ba15a9eafac1196224b37a7617e7cae5b8050` |
| Sesión de la traza ampliada `…/r03-extras-alt-trace-01/session.json` | `4cb4332ab443907a3cd90aa906e49a9b65b281ade45ba6b746e7c83d1ca7ec59` |
| Evidencia ampliada `artifacts/r03-dispatch-tables-extended-trace-2026-10-28.json` | `2dff07dbdc7ee44c28ac0089ea5f83ef249bb0327d3355e8766b0f64ad46053a` |

La traza es la del replay Duck/Gato de 3651 frames con el hook de llamadas
directas e indirectas (`KOFXI_UNI_CALLS_ONLY`). Solo registró las direcciones
declaradas en `KOFXI_UNI_TRACE_CALLS` (29 direcciones). Eso es una **limitación
de instrumentación**, no una medida de alcanzabilidad: un destino fuera de esa
lista lee cero porque no se observó, no porque no se ejecutara (ver Límites).

Receta reproducible:

```text
python scripts/enumerate_uni_dispatch_tables.py \
  --rom decrypted/ax3201p01.fmem1.dec \
  --trace artifacts/arcade-runs/uni-full-tables-call-coverage-01/uni-probe/events.ndjson \
  --session artifacts/arcade-runs/uni-full-tables-call-coverage-01/session.json \
  --out artifacts/r03-dispatch-tables-2026-10-28.json
```

## Hallazgo 1 — Hay tres tablas de 16 slots, no dos

Junto al flujo de registros hay **tres** tablas de punteros consecutivas. El
analizador anterior solo leía la primera (`0x8C12A7E0`, «low») y la tercera
(`0x8C12A850`, «primary»), y por eso no podía explicar las llamadas a C/D.

| Tabla | Dirección | Índice | Lector en el programa original |
|---|---|---|---|
| extras | `0x8C12A7E0` | nibble de `xflags` (`state+0x10`) | `uni_decode_animation` (`0x8C082D78`) y el envoltorio `0x8C084038` |
| extras' | `0x8C12A820` | campos de 2 bits de la palabra `+14` del registro | `0x8C08A000` (también lee `0x8C12A840` y `0x8C12A884`) |
| primary | `0x8C12A850` | `descriptor+0x18` / tipo | `uni_decode_animation`, `uni_8C084E28` (`0x8C084E28`) y `0x8C08A000` |

Mapa de slots (volcado directo de la ROM):

| Slot | `0x8C12A7E0` extras | `0x8C12A820` extras' | `0x8C12A850` primary |
|---:|---|---|---|
| 0 | `8c08394c` | `8c084c14` | `8c084e7c` |
| 1 | `8c083966` | `8c084c2e` | `8c084e96` |
| 2 | `8c0839e8` | `8c084c86` | `8c084ef0` |
| 3 | `8c083a70` | `8c084d02` | `8c084f4a` |
| 4 | `8c083afc` | `8c084dc0` | `8c084fa4` |
| 5 | `8c083b9c` | `8c084dda` | `8c085000` |
| 6 | `8c083c20` | `8c084df4` | `8c08506c` |
| 7 | `8c083cf2` | `8c084e0e` | `8c0850d0` |
| 8 | `8c083d80` | `8c084dc0` | `8c085160` |
| 9 | `8c083e0e` | `8c084dda` | `8c085234` |
| A | `8c083ea4` | `8c084df4` | `8c0852a2` |
| B | `8c083f64` | `8c084e0e` | `8c0853d6` |
| C | `8c084c14` | `8c084e7c` | `8c08544c` |
| D | `8c084c2e` | `8c084e96` | `8c084e7c` |
| E | `8c084c86` | `8c084ef0` | `8c084e96` |
| F | `8c084d02` | `8c084f4a` | `8c084ef0` |

(La cola de `primary` repite punteros: `primary/D-E-F` son los mismos handlers
que `primary/0-1-2`; los slots 8–B de `0x8C12A820` repiten los slots 4–7.)

Consecuencia: el universo real de destinos únicos es **33**, no 29. Faltaban
`0x8C084DC0`, `0x8C084DDA`, `0x8C084DF4` y `0x8C084E0E` (slots 4–7/8–B de
`0x8C12A820`), ausentes del informe del 23-oct por no leer esa tabla.

## Hallazgo 2 — C/D no se despachan por nibble; vienen de la tabla extras'

El despacho de extras de `uni_decode_animation` (líneas ~4504–4516 de
`decomp/kofxi/src/uni.c`) es:

```text
index = (*(state+0x10) & 0xF0) >> 4    /* nibble alto */
value =  *(state+0x10) & 0x0F          /* nibble bajo  */
target = *(0x8C12A7E0 + index*4);  CALL(target, …, first_extras, 1, 0);
target = *(0x8C12A7E0 + value*4);  CALL(target, …, first_extras, 2, 0);
```

La palabra `state+0x10` es exactamente el `xflags` que lee el parser
(`src/pal_uni_parser.py`, `_decode_record`): se escribe en `W16(state+0x10, R16(cursor))`
justo tras los descriptores, y el parser lee `xflags` en la misma posición. Por
tanto el censo estático de nibbles **sí** describe el índice de esa tabla.

En la traza, las llamadas al despacho de extras salen siempre de dos sitios
dentro de `0x8C082D78`:

| Caller | Modo (`r6`) | Destinos observados |
|---|---:|---|
| `0x8C08340A` | 1 (nibble alto) | slots 0–7 de `0x8C12A7E0` |
| `0x8C083426` | 2 (nibble bajo) | slots 0–7 de `0x8C12A7E0` |

Nunca llaman a `0x8C083D80`/`…`/`0x8C084D02` (slots 8–F). Las **8728** llamadas
a `0x8C084C14` y las **464** a `0x8C084C2E` vienen de **otra** función:

| Caller | Modo (`r6`) | Destino | Tabla real | Frames |
|---|---:|---|---|---|
| `0x8C08A36C` | 1 | `0x8C084C14` / `0x8C084C2E` | `0x8C12A820` slots 0/1 | 1042–3650 |
| `0x8C08A38A` | 2 | `0x8C084C14` / `0x8C084C2E` | `0x8C12A820` slots 0/1 | 1040–3637 |

`0x8C08A36C` y `0x8C08A38A` son sitios `computed_indirect` dentro de
`0x8C08A000`, que carga la base `0x8C12A820` (`mov.l 0x8C08a358,r0`) y elige
slot con campos de 2 bits de la palabra en `registro+14`: `(word>>10)&3` (modo 1)
y `(word>>8)&3` (modo 2); `(word>>12)&3` se usa con la base `0x8C12A840`
(slots 8–B). El puntero de registro es `argumento+0x124`.

Es decir: **la sobre-atribución es del analizador, no del juego.** El analizador
del 23-oct agrupa llamadas *por dirección destino* sobre las dos tablas que
conoce; como `0x8C084C14` es el slot 12 de `0x8C12A7E0`, etiqueta esas 8728
llamadas como «low/12», cuando en realidad entraron por el slot 0 de
`0x8C12A820`. El mismo cuerpo se comparte entre tablas, así que contar por
dirección mezcla despachos distintos.

## Hallazgo 3 — E y F sí tienen despachador; 8/9/A/B no aparecen

Con la tercera tabla a la vista, la situación por extra queda así:

| Extra | Cuerpo | Tabla/slot que lo alcanza | Observado en el corpus |
|---|---|---|---|
| 8 | `0x8C083D80` | extras/8 | no (`0`), e instrumentado |
| 9 | `0x8C083E0E` | extras/9 | no (`0`), e instrumentado |
| A | `0x8C083EA4` | extras/A | no (`0`), e instrumentado |
| B | `0x8C083F64` | extras/B | no (`0`), e instrumentado |
| C | `0x8C084C14` | extras/C **y** extras'/0 | sí: 8728, por extras'/0 (`0x8C08A000`) |
| D | `0x8C084C2E` | extras/D **y** extras'/1 | sí: 464, por extras'/1 |
| E | `0x8C084C86` | extras/E **y** extras'/2 | no (`0`), e instrumentado |
| F | `0x8C084D02` | extras/F **y** extras'/3 | no (`0`), e instrumentado |

- **8/9/A/B** solo existen en `0x8C12A7E0` (slots 8–B). El único camino
  observado a esa tabla es el nibble de `xflags` (corpus: 0–7) o el envoltorio
  `0x8C084038`, que selecciona slot con el nibble de su segundo argumento. Sus
  **14 llamadas directas** (literales cargados de la ROM) pasan constantes
  **{1, 3, 4, 6}**; ninguna puede valer 8–B. No hay, por tanto, camino con
  corpus ni con constante estática hacia 8/9/A/B. No se declara que estén
  muertas: el envoltorio acepta el nibble completo (0–15) y podría recibir 8–B
  desde un llamador no observado.
- **E y F** (y C/D) sí viven en `0x8C12A820`, la tabla que **sí se despacha** en
  el corpus (`0x8C08A000` la recorre en cada frame desde 1040). Bastaría con que
  `(word>>10)&3` o `(word>>8)&3` valiesen 2/3. En el corpus valen 0/1, de ahí
  que solo se vean C y D. E/F quedan **alcanzables por estructura** y sin
  observación, que es un estado distinto de «nunca invocados».

Esto responde a la pregunta abierta del plan maestro («E no aparece en los
registros Sec10»): E no está en `0x8C12A7E0` por nibble, sino en la tabla extras'
`0x8C12A820`; su cuerpo C (`uni_extra_aux_operand_float_regs`) ya existe y su
contrato dirigido está documentado, pero no está registrado como override y no
tiene corpus que lo despache.

## Traza ampliada (28-oct) — 17/33 destinos observados

La limitación de instrumentación se resolvió con una nueva corrida que añadió los
4 destinos exclusivos de `0x8C12A820` (`0x8C084DC0`, `0x8C084DDA`, `0x8C084DF4`,
`0x8C084E0E`) a `KOFXI_UNI_TRACE_CALLS`, con los 33 destinos declarados y
`KOFXI_C_FUNCS=none`. Replay de
`artifacts/freeplay-windows/20261022T225839.946421Z` (3651 frames,
`--allow-binary-mismatch`, binario `fa59e1ab…`) en
`artifacts/arcade-runs/r03-extras-alt-trace-01/`, `returncode 0`, `stderr` sin
fallos. El contador de eventos fue idéntico al de la sesión anterior para los 15
destinos que ambas comparten (**0 discrepancias**, total `33313` frente a
`28717`), lo que confirma que agregar destinos no altera la corrida.

Resultado: **17 de 33** destinos observados. Los dos nuevos son exclusivos de la
tabla extras' y **sí se ejecutan**:

| Destino | Slots | Invocaciones | Callers | Frames |
|---|---|---:|---|---|
| `0x8C084DC0` | extras'/4, extras'/8 | 4364 | `0x8C08A2F4` | 1042–3650 |
| `0x8C084DDA` | extras'/5, extras'/9 | 232 | `0x8C08A2F4` | 1040–3637 |

Los otros dos destinos exclusivos, `0x8C084DF4` (slots 6/10) y `0x8C084E0E`
(slots 7/11), quedan en **cero ya instrumentados**: no se ejecutan en este
corpus, que es un estado distinto del de «no se puede juzgar». La tabla extras'
se recorre por `0x8C08A000`; en esta partida los campos de 2 bits nunca valen lo
que selecciona los slots 6/7.

Los 6 destinos registrables (cuerpo C presente) observados son, con su recuento:
`0x8C08394C` = 4146, `0x8C084E7C` = 4111, `0x8C084E96` = 5286,
`0x8C084F4A` = 52, `0x8C08506C` = 75 y `0x8C085234` = 357. Los dos últimos usan
lecturas `_fast` en el código emitido; los otros cuatro, lecturas/escrituras
`_at` (etiquetadas). Ninguno tiene `UNI_TRACE` en cero tras la ampliación.

## Hallazgo 4 — Qué está ya aceptable y qué no

- Los destinos **observados** con cuerpo C disponible son: extras 0–7
  (`0x8C08394C`…`0x8C083CF2`) y primary `0x8C084E7C`, `0x8C084E96`,
  `0x8C084F4A`, `0x8C08506C`, `0x8C085234`. De ellos, los extras 1–7 ya tienen
  override opt-in y contrato; el **noop extras/0** (`0x8C08394C`) y los
  **primary observados** aún no están registrados en `uni_manual.cpp`. El
  puente `uni_animation_invoke_known` ya contiene sus cuerpos, pero solo lo usa
  un verificador dirigido, no el runtime.
- Los 4 destinos exclusivos de `0x8C12A820` ya están instrumentados (traza
  ampliada): `0x8C084DC0` y `0x8C084DDA` **se ejecutan** (4364 y 232 llamadas,
  desde `0x8C08A2F4`), mientras que `0x8C084DF4` y `0x8C084E0E` siguen en cero.
  Los dos que se ejecutan **no tienen cuerpo C recuperado** (ausentes del
  manifiesto): no son registrables hasta levantarlos; los dos en cero no tienen
  cuerpo ni se ejecutan en este corpus.

## Límites

- **Cero observado ≠ inalcanzable.** La traza inicial solo grabó 29 direcciones;
  con la traza ampliada quedan los 33 declarados. Los conteos valen para *este*
  corpus (replay Duck/Gato de 3651 frames): un destino en cero sigue sin camino
  en este material, no se declara muerto.
- La observación de C/D por `0x8C08A000` **no** demuestra que el nibble C/D de
  `0x8C12A7E0` sea inalcanzable; solo que en este corpus ese camino no se usó.
  Igual para `0x8C084DF4`/`0x8C084E0E` en la tabla extras'.
- El análisis de desplazamiento se apoya en el código recompilado generado
  (`build/recomp-win-window/games/kofxi/gen/kofxi_part_07.cpp`) y en el volcado
  de ROM, no en un desensamblado independiente con herramienta SH-4 (Ghidra raw
  no expone SH-4 en el puente Windows P0). Los literales de tabla y los ABI se
  citan por dirección; no se reinterpretan las firmas de los cuerpos.
- No se modificó ningún override, registro, inventario ni estado por función. El
  conteo de 33 destinos es estático de ROM; no implica cobertura runtime.

## Consecuencias

1. Corregir el universo de tablas/destinos en el material de R03: de «dos tablas,
   29 destinos» a «tres tablas, 33 destinos», con el mapa de slots de este
   informe como referencia.
2. Registrar como override opt-in, en un lote posterior y con su propia
   aceptación, el **noop extras/0** (`0x8C08394C`) y los **primary observados**
   (`0x8C084E7C`, `0x8C084E96`, `0x8C084F4A`, `0x8C08506C`, `0x8C085234`), que ya
   tienen corpus y cuerpo. Eso es «aceptar los destinos primarios/noops ya
   observados».
3. Para 8/9/A/B: no hay camino con corpus; buscar un estado guest que alimente el
   nibble 8–B (registro Sec10 con `xflags` 8–B, o un llamador del envoltorio
   `0x8C084038` con ese nibble), sin fabricar fixtures ni declararlos muertos.
4. Para E/F: la traza ampliada descarta el campo de 2 bits de esta partida
   (los slots 2/3 de `0x8C12A820` siguen en cero). Al no tener cuerpo C
   recuperado, E/F y los dos extras' ya observados (`0x8C084DC0`/`0x8C084DDA`)
   requieren **lifting previo**: no hay, por ahora, nada que registrar.

## Enlaces

- [Cobertura previa (dos tablas)](uni-full-dispatch-coverage-2026-10-23.md) y su
  [JSON](uni-full-dispatch-coverage-2026-10-23.json).
- [Contratos de extras 8–F](uni-late-extras-contract-2026-10-23.md),
  [integración C/D](uni-aux-c-d-integration-2026-10-23.md),
  [recuperación de E](uni-extra-e-recovery-2026-10-24.md).
- [Cobertura de handlers extra 1–7](uni-extra-handler-coverage-2026-10-23.md).
- Evidencia estática de este corte: `artifacts/r03-dispatch-tables-2026-10-28.json`.
- Evidencia de la traza ampliada:
  `artifacts/r03-dispatch-tables-extended-trace-2026-10-28.json` y la sesión
  `artifacts/arcade-runs/r03-extras-alt-trace-01/`.
