# Scripts auxiliares

Las copias históricas sin uso activo van en
[`experiments/archive/`](experiments/archive/README.md). Allí se conserva el
antiguo `uni_editor.py.bak` de la raíz; el editor vigente vive en `src/`.

Los scripts se están reorganizando gradualmente. La clasificación objetivo es:

- `sprites/`: análisis histórico del renderizado y selección de sprites.
- `analysis/`: análisis offline de formatos y datos.
- `capture/`: capturas de runtime y generación de logs.
- `mapping/`: mapeos de acciones, cancels, saltos y especiales.
- `validation/`: verificaciones y round-trip tests.
- `experiments/`: pruebas exploratorias o variantes temporales.
- `common/`: utilidades reutilizables entre scripts.

Los scripts que aún permanecen en la raíz se mantienen temporalmente para no
romper comandos documentados. Las nuevas herramientas deberían entrar en la
categoría correspondiente y usar rutas derivadas del root del repositorio,
nunca rutas absolutas de una máquina concreta.

## Auditoría completa del formato UNI

La sonda UNI del recomp observa ahora **Sec1, Sec2 y Sec3** además de Sec4,
Sec5, Sec10, Sec11 y Sec19: `scripts/run_recomp_versus.py --uni-probe` escribe
los `secN.bin` correspondientes y `recomp/devices/uni_probe.cpp` los reconoce
igual que las demás secciones. Así se pueden ver en runtime los contratos de
payload de Sec2 (cuatro bloques) y las doce subtablas de Sec3:

```bash
KOFXI_VERSUS_SAMPLE_OBJECTS=1 TMPDIR=$HOME/.cache/kofxi-tmp \
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/f4-teams-tag-ko-chain.toml \
  --uni-probe fs_extracted/0022_0009.UNI --uni-first 450 --uni-last 600 \
  --out artifacts/versus/sec23-ryo-entry

python3 scripts/analyze_recomp_uni.py artifacts/versus/sec23-ryo-entry/uni-probe \
  --mapped docs/research/uni-mapped/0022_0009.UNI.mapped.json
```

El analizador nombra esas lecturas con su bloque (`Sec2 bloque N`) y su
secuencia (`Sec3 secuencia N`). Lo que se leyó y cuándo, en
[`sec2-sec3-runtime-2026-10-19.md`](../docs/research/runtime/sec2-sec3-runtime-2026-10-19.md).

El inventario del corpus se genera con:

```bash
python3 scripts/audit_uni_structure.py fs_extracted \
  --json /tmp/uni_structure.json \
  --report /tmp/uni_structure.md
```

La auditoría valida los 43 directorios disponibles, resume la presencia y el
rango de tamaño de cada sección, mide la cobertura conocida de Sec10 y conserva
los candidatos A001 de Sec4/Sec6/Sec8. Los resultados no convierten hipótesis de
estructura en semántica de gameplay. El informe de referencia está en
[`docs/research/animation/uni-structure-corpus.md`](../docs/research/animation/uni-structure-corpus.md).

La primera ruta auxiliar ya medida se reproduce con:

```bash
python3 scripts/map_uni_auxiliary_routes.py fs_extracted \
  --json /tmp/uni_aux_routes.json \
  --report /tmp/uni_aux_routes.md
```

Esto valida las tablas `Sec7 → Sec6` y `Sec9 → Sec8` por límites e índices. El
resultado no implica que cada script sea alcanzable en runtime; ese cruce queda
documentado en [`docs/research/animation/uni-auxiliary-routes.md`](../docs/research/animation/uni-auxiliary-routes.md).

La cadena primaria de acciones se audita con:

```bash
python3 scripts/audit_sec5_sec19.py fs_extracted \
  --json docs/research/animation/uni-sec5-sec19-audit.json \
  --report docs/research/animation/uni-sec5-sec19-audit.md
```

Este comando separa el bloque primario de Sec5 de extensiones de variantes y
cruza actionID, tipo, slot, entrada Sec4, animID y categorías Sec19. La ejecución runtime
debe seguir tratándose como evidencia separada.

El cruce de las capturas runtime ya documentadas con Sec5/Sec4 de Ash se
reproduce con:

```bash
python3 scripts/audit_runtime_action_sec4.py fs_extracted \
  --json docs/research/animation/uni-runtime-action-sec4.json \
  --report docs/research/animation/uni-runtime-action-sec4.md
```

La matriz distingue capturas positivas de controles negativos y no asigna
semántica a los opcodes solo por aparecer en una entrada enlazada.

La matriz prioritaria de frame data de combate de Ash se genera con:

```bash
python3 scripts/build_ash_frame_data_matrix.py fs_extracted \
  --json docs/research/runtime/ash-frame-data.json \
  --report docs/research/runtime/ash-frame-data.md
```

Incluye las 642 acciones del dispatch primario. Los tiempos derivados de cajas
explícitas llevan estado `candidate-static-hitbox`; daño, stun y cancel quedan
`unknown` hasta localizar consumidores o realizar capturas controladas.

Las contadores de una acción se miden headless con una triada controlada
(whiff/hit/bloqueo) en el recomp:

```bash
KOFXI_VERSUS_SAMPLE_OBJECTS=1 TMPDIR=$HOME/.cache/kofxi-tmp \
python3 scripts/run_frame_data_triad.py --action 88 --button a --approach 44 \
  --defender kim --label fd-ash-88-kim-a44 --out /tmp/triad88.json
```

El script genera los tres escenarios, corre cada uno con la sonda UNI nativa y
delega el veredicto en `analyze_recomp_versus_trials.py`, que exige que la
acción pedida aparezca en las tres corridas y que las condiciones compartidas
coincidan. Los contadores son observaciones de esas condiciones, no parámetros
universales. Evidencia y límites en
[`ash-frame-data-triads-2026-10-19.md`](../docs/research/runtime/ash-frame-data-triads-2026-10-19.md).

El empaquetado del `box_id` de las cajas de Sec10 se audita con:

```bash
python3 scripts/audit_box_id_mask.py
```

El script relee los bytes crudos de cada caja del UNI, comprueba que el parser
devuelva el valor que lee el runtime (`& 0x7F` en las cajas 0-3, byte entero en
las 4-5) y barre las capturas runtime en busca de ids ≥ 0x80. Detalle en
[`sec10-box-id-mask-2026-10-19.md`](../docs/research/animation/sec10-box-id-mask-2026-10-19.md).

Los contadores de un golpe de Ash (vida, stun y guardia del rival) se miden
headless con:

```bash
python3 scripts/measure_ash_normal.py --button a --approach 44
```

El script corre las corridas de impacto y bloqueo de un mismo escenario y lee
los contadores del defensor de las muestras del versus. La tabla de normales
medidos y sus límites están en
[`ash-frame-data-triads-2026-10-19.md`](../docs/research/runtime/ash-frame-data-triads-2026-10-19.md).

Que el versus del recomp arranque una pelea para un personaje se comprueba con:

```bash
python3 scripts/check_versus_start.py ash kyo k-prime kula
```

El script lanza un versus corto por personaje y publica el estado inicial
(`timeover`, `clock`, escena y acciones). Con K' el reloj de ronda ya está a 0
y el flag de fin por tiempo está puesto, así que la ronda se cierra sola y no hay
combate: es lo que bloquea estudiar el dash de K' en headless.

Las dos tablas de combate que el motor copia del UNI (la clase por accion y la
tabla de parametros de 18 bytes que da el dano base) se extraen de forma
estatica con:

```bash
python3 scripts/uni_combat_tables.py ash --json /tmp/ash-tables.json
python3 scripts/uni_combat_tables.py --all --out-dir artifacts/uni-tables
```

El contraste contra una imagen de RAM del runtime se hace con
`--verify-ram <captura.ram>`.

El **daño base** y el **hitstun** por acción se calculan con las tres piezas
que viven en el UNI: la tabla de Sec17 (acción -> registro), los 64 registros de
18 bytes de la Sec3 seq0 del personaje y el contrato de bytes cruzados.  Salen
en `base_damage_per_action` y `stun_per_action` del JSON.

El reloj de ronda y su flag de fin por tiempo se muestrean frame a frame desde
el arranque con:

```bash
KOFXI_UNI_CLOCK_TRACE=1 python3 scripts/run_recomp_versus.py \
    --headless --scenario s.toml --uni-probe fs_extracted/0058_001B.UNI \
    --uni-first 0 --uni-last 199 --out artifacts/versus/x
```

Es lo que revela por que el versus de K' no arranca: el reloj de 99 segundos se
agota durante la fase de seleccion. Para repelerlo, el escenario admite
`[[clock]] boot_at` (frames absolutos de invitado) y `[[flags]] clear` (limpiar
bits de `0x8C35BF24`, por ejemplo el `0x40000` de fin por tiempo):

```toml
[[clock]]
at = 0
value = 99
hold = 1
boot_at = 5400

[[flags]]
at = 0
clear = 0x40000
```

La ventana de cancelacion de un normal se mide en headless con:

```bash
python3 scripts/measure_cancel_window.py --character kula --normal 99 --button y \
  --delays 0,4,8,12,16,20,24,28
```

El script hace un golpe controlado y mete la entrada del super con varios
retardos: si la accion del atacante salta a la del super, el cancel se salio.
Los flags por frame que el motor usa para las puertas van en el cuerpo del
registro de Sec10 (`state+0x18/0x19`) y el censo de esos bits por accion es:

```bash
python3 scripts/census_cancel_flags.py fs_extracted --normal 96 --normal 99
```

El detalle, con las medidas y sus limites, esta en
[`cancel-window-study-2026-10-20.md`](../docs/research/runtime/cancel-window-study-2026-10-20.md).

Los handlers de los «extras» de Sec10 se inventarían con:

```bash
python3 scripts/census_extra_nibbles.py fs_extracted
```

El recuento dice qué nibbles de `xflags` existen de verdad en el corpus: los
nibbles `8`, `9`, `A`, `B`, `E` y `F` no aparecen en ningún registro, así que
la semántica que falta se limita al nibble `2` y al `5`. La tabla y el detalle
están en
[`plan-estudio-extras-section10.md`](../docs/research/runtime/plan-estudio-extras-section10.md).

La escala de daño por receptor se puede recomputar sobre una imagen de RAM con:
```bash
python3 scripts/recompute_receiver_scale.py <captura.ram> <receiver_selector> \
  <parameter_selector> <record_index>
```

Reproduce en Python la lectura de `uni_combat_receiver_scale` (`0x8C0A522C`): la
clase del receptor en `0x8C27CBAB` y el parámetro externo que resuelve el
clasificador `0x8C35B058`. Sirve para contrastar una captura del motor con la
fórmula documentada en
[`ash-frame-data-triads-2026-10-19.md`](../docs/research/runtime/ash-frame-data-triads-2026-10-19.md).

`analyze_recomp_projectile_clash.py` compara una captura del choque Ash/Iori
con controles de cada disparo. Exige el mismo binario, contactos recíprocos,
objetos vivos en la captura anterior, desactivación posterior y daño individual.
La reproducción está en
[`projectile-clash-ash-iori-2026-10-10.md`](../docs/research/runtime/projectile-clash-ash-iori-2026-10-10.md).

Las animaciones que quedan fuera de esa cadena se caracterizan con:

```bash
python3 scripts/characterize_orphan_animations.py fs_extracted \
  --json /tmp/uni_orphan_animations.json \
  --report docs/research/animation/uni-orphan-animations.md
```

El resultado compara firmas de registros de Sec10 entre animaciones alcanzables
estáticamente y animaciones fuera de Sec5→Sec4. Sirve para elegir capturas y no
asigna semántica por frecuencia de flags.

El censo estructural de Sec4 se genera con:

```bash
python3 scripts/audit_sec4_opcodes.py fs_extracted \
  --json /tmp/sec4_opcodes.json \
  --report docs/research/animation/uni-sec4-opcodes.md
```

Las aridades reportadas son distancias observadas entre palabras `A0xx`; se
mantienen como hipótesis de layout hasta validarlas contra consumidores.

La estructura de Sec18 se inventaría con:

```bash
python3 scripts/audit_sec18.py fs_extracted \
  --json /tmp/sec18.json \
  --report docs/research/animation/uni-sec18-corpus.md
```

Comprueba el directorio de seis sub-tablas y la tabla de offsets de la
subtabla 6, sin convertir sus registros en cues de gameplay automáticamente.

La estructura inicial de Sec1 se audita con:

```bash
python3 scripts/audit_sec1_subtables.py fs_extracted \
  --json docs/research/animation/uni-sec1-subtables.json \
  --report docs/research/animation/uni-sec1-subtables.md
```

Comprueba los cinco offsets internos iniciales, caracteriza las subtablas 0–3
como listas `u16` delimitadas por `0xFFFF`, valida el span declarado por la
subtabla 4 y conserva cualquier cola posterior como bytes no clasificados.

La ruta estática conocida de consumidores de Sec1 se cruza con Sec3 y Sec2:

```bash
python3 scripts/audit_sec1_consumers.py fs_extracted \
  --json docs/research/animation/uni-sec1-consumers.json \
  --report docs/research/animation/uni-sec1-consumers.md
```

El informe conserva los campos que el desensamblado usa (`word[0]`, bits bajos
y byte alto de `word[2]`, y la máscara `word[5] & 0x3f00`). También registra el
mapa de lectura de `0x8C07D114`: esa rutina transforma los primeros diez words
del registro y deja `word[10]` sin leer. La unión es estática y no asigna
semántica física a esos campos.

Para capturar el filtro runtime de Ash junto con la salida de D114:

```bash
python3 scripts/capture_sec1_output2.py
```

La sonda imprime `player+0xF7` como `f7=..` en cada parada; las variantes
`capture_sec1_shen.py` y `capture_sec1_shen2.py` hacen lo mismo para Shen.
Estos scripts requieren el debugger runtime y una sesión de juego activa.

La frontera Sec1→intérprete se captura con:

```bash
python3 scripts/capture_sec1_script_dispatch.py \
  --count 200 \
  --jsonl docs/research/runtime/ash-sec1-script-dispatch.ndjson
```

La sonda instala un breakpoint lógico en `0x8C0BA950` y conserva los
argumentos SH-4 `r4..r7`: `r6` es el índice de entrada resuelto y `r7` el modo
de contexto seleccionado por `uni_sec1_event_builder`. También registra la
acción y el personaje del player base configurado. Los números son evidencia
de la frontera runtime; no se convierten automáticamente en nombres de
comandos ni en valores de combate.

La clasificación previa a esa frontera se captura directamente con:

```bash
python3 scripts/capture_sec1_context_class.py \
  --count 200 \
  --jsonl docs/research/runtime/ash-sec1-context-class.ndjson
```

La sonda instala breakpoints lógicos en la entrada de
`uni_descriptor_context_classify` (`0x8C0B6388`) y en su `rts`
(`0x8C0B6434`), emparejando `r4..r7` con `context_class` y
`context_class_nibble`. Conserva la clase como valor crudo y no le asigna un
nombre de gameplay.

Cuando las lecturas de RAM son posibles, cada fila añade
`descriptor_resolution` con `selector_byte`, `descriptor_class`,
`descriptor_base`, `subtable_base`, `record_base`, `record_word0` y
`record_byte_address`. Es la reconstrucción auditable de
`0x8C35B058 → 0x8C35B1FC → record + 0x50 + r6`, donde `r6` es el primer
word decodificado del registro Sec1; los fallos de lectura quedan
en `descriptor_resolution_error` y no se interpretan como un control negativo.

Si el puerto estándar está ocupado por otra instancia, todos los probes que
usan `gdb_client.py` aceptan `KOFXI_GDB_HOST` y `KOFXI_GDB_PORT`; por ejemplo,
`KOFXI_GDB_PORT=3264 make probe-sec1-context` junto con
`Debug.GDBPort=3264` en Flycast.

El barrido estático de accesos directos al offset se reproduce con:

```bash
python3 scripts/audit_player_f7_access.py \
  decrypted/ax3201p01.fmem1.dec disasm/ax3201p01_full.txt \
  --json docs/research/animation/uni-player-f7-access.json \
  --report docs/research/animation/uni-player-f7-access.md
```

Encuentra 67 lecturas y 14 escrituras directas. La escritura de `0x8C07966C`
queda cruzada con una rutina que inicializa el mismo objeto en
`+0xEA/+0xF6/+0xF7`; otras diez forman una familia que alterna `+0xF7` y
actualiza `+0x498`. El JSON también registra el enlace de `0x8C0CAD06` con el
payload de descriptor obtenido de `0x8C27CC0C + 0x1F8*g + 4*s`; la instancia
runtime concreta todavía requiere una captura.

La variación de los once campos se inventaría con:

```bash
python3 scripts/audit_sec1_fields.py fs_extracted \
  --json docs/research/animation/uni-sec1-fields.json \
  --report docs/research/animation/uni-sec1-fields.md
```

Compara los 1.453 registros de 40 archivos con las 173 filas que entran en la
ruta estática conocida y conserva rangos y cardinalidades sin nombrar todavía
parámetros físicos.

Los callers estáticos del getter Sec1 y de D114 se resuelven directamente
desde la imagen descifrada:

```bash
python3 scripts/audit_sec1_call_targets.py decrypted/ax3201p01.fmem1.dec \
  --json docs/research/animation/uni-sec1-call-targets.json \
  --report docs/research/animation/uni-sec1-call-targets.md
```

El barrido distingue cargas literales `mov.l` seguidas de `jsr` y ramas `bsr`;
no atribuye llamadas indirectas por tablas o direcciones calculadas.

La relación concreta de Sec1[0] con el conteo de Sec1[4] se mide con:

```bash
python3 scripts/audit_sec1_subtable0.py fs_extracted \
  --json docs/research/animation/uni-sec1-subtable0.json \
  --report docs/research/animation/uni-sec1-subtable0.md
```

Conserva el centinela, el byte bajo usado por el filtro y el byte alto usado
como índice candidato, incluyendo las excepciones fuera de rango.

Las subtablas 1–5 se caracterizan con:

```bash
python3 scripts/audit_sec18_subtables.py fs_extracted \
  --json /tmp/sec18-subtables.json \
  --report docs/research/animation/uni-sec18-subtables-corpus.md
```

La cadena estructural de sprites se audita con:

```bash
python3 scripts/audit_sprite_references.py fs_extracted \
  --json /tmp/uni-sprite-references.json \
  --report docs/research/animation/uni-sprite-references.md
```

Comprueba `frame_id → Sec11`, los índices de tiles de Sec11 contra Sec22 y
los contenedores SOSB/SOSP de Sec13/Sec15. Mantiene abierta la relación exacta
entre descriptores y páginas hasta contar con evidencia de render o runtime.

La variación de los encabezados de página SOSP se reproduce con:

```bash
python3 scripts/audit_sosp_headers.py fs_extracted \
  --json /tmp/uni-sosp-headers.json \
  --report docs/research/animation/uni-sosp-headers.md
```

Reporta los campos crudos que cambian en los encabezados de 64 bytes de Sec13 y
Sec15. Los offsets se conservan como observaciones estructurales hasta
identificar su consumidor.

La sonda runtime de Sec12, Sec18 o de una entrada de Sec14/Sec16/Sec17 se ejecuta con:

```bash
python3 scripts/run_sprite_section_reader.py \
  --section 12 --entry 0 --motion button

python3 scripts/run_sprite_section_reader.py \
  --section 18 --offset 0x1C --motion button
```

Valida primero la copia RAM y luego arma un watchpoint de lectura CPU; un
resultado sin hits es evidencia negativa de esa ruta concreta, no una prueba
de que la tabla sea irrelevante para el renderer.

Para probar los candidatos de ocho bytes del modo 2 con la dirección derivada
del bloque vivo se usa:

```bash
python3 scripts/probe_sec18_runtime.py \
  --entries 0,1,8,15 --window 1.2 --watch-consumer
```

La sonda registra las direcciones de archivo y RAM, arma read-watches sobre
los candidatos del tercer bloque de Sec18 y puede vigilar la ejecución de
`0x8C0E82D0`. El bloque mide 128 bytes en Ash (16 registros de 8 bytes). Los
índices y acciones no observados se conservan como controles negativos
acotados; no se debe usar esta sonda para inferir lecturas de Sec18.6.

Para observar el byte que selecciona la categoría antes del handler se puede
añadir `--watch-category`; la tabla de umbrales está en `0x8C113468` y la
categoría 10 corresponde al rango `191..192`.

La ruta de cola se puede observar junto con ambos puntos de dispatch mediante:

```bash
python3 scripts/probe_sec18_runtime.py \
  --entries 0,1,8,15 --watch-entry-points --watch-queue \
  --watch-category --watch-consumer
```

`--watch-queue` captura `0x8C0E84EA`, sus registros de entrada y el cursor
`object+0x208`. Una sesión con `kofxi_2.state` y las acciones normales del
probe no produjo entradas; queda como control negativo de esa escena, no como
prueba de que la cola nunca se use.
`--watch-entry-points` añade `0x8C0E7F2A` y `0x8C0E7F64`, las entradas
primarias que desembocan en esa cola.
`--watch-resolver` añade un breakpoint en `0x8C0BCD48` y registra `r4..r7`,
incluido el modo cero-based solicitado en `r7`; es la forma preferida de
validar qué descriptor runtime alimenta al consumidor.
En estados que no contienen una pelea activa puede usarse
`--resolver-only --watch-resolver`; omite la localización de `player+0x200` y
observa el resolvedor durante el menú o la transición cargada.
Para forzar una secuencia básica de coin/start/confirmación se añade
`--transition-input`.

El inventario estructural reproducible de Sec17 se ejecuta con:

```bash
python3 scripts/audit_sec17.py fs_extracted \
  --json docs/research/animation/uni-sec17-corpus.json \
  --report docs/research/animation/uni-sec17-corpus.md
```

Separa la tabla externa, los dos spans principales observados y los bloques
cortos; conserva `0xFFFF` como entrada ausente y no asigna semántica de juego.
El JSON y el informe también exponen la capacidad de lectura por fila
(`max_byte_offset`) para contrastarla con el `actionID` usado por el consumidor
de Sec17.

Para investigar la inicialización de las tablas que podrían recibir Sec3:

```bash
make probe-sec3-writes OUTPUT=docs/research/runtime/sec3-table-writes.ndjson
```

El constructor runtime limpia primero el campo `+0x44` de 19 registros; para
buscar sólo población no nula y atravesar esos stores de reset:

```bash
make probe-sec3-writes NONZERO_ONLY=1 \
  OUTPUT=/tmp/sec3-table-writes.ndjson COUNT=32
```

Los ceros iniciales no prueban una relación con Sec3. Ver el control negativo
documentado en `docs/research/runtime/ash-sec3-table-writes-2026-09-23.md`.

La sonda vigila entradas seleccionadas de `0x8C35B21C` usando el remapeo de
`0x8C35B058`, registra PC, registros y cambios del puntero escrito, y no llama
automáticamente a esa tabla “Sec3”. Debe ejecutarse contra un boot/savestate
que llegue a cargar personajes; un timeout durante MPR/DMA queda como
inconcluso.

Para probar directamente las lecturas de cada subtabla Sec3, serializando un
watchpoint por índice:

```bash
make probe-sec3-reads SLOT=2 GDB_PORT=3276 \
  ENTRIES=0,1,2,3,4,5,6,7,8,9,10,11 \
  OUTPUT=docs/research/runtime/sec3-reads.ndjson
```

La sonda cubre el payload completo en rangos adyacentes de hasta nueve bytes
(el límite del parser de paquetes GDB), ejecuta movimiento, salto, normales y
especiales, y conserva el PC lector y los registros SH-4. `--base-only`
permite una comprobación rápida de los primeros cuatro bytes. Un índice sin
hits sólo es negativo para ese savestate y esa ventana; no demuestra ausencia
global.

El getter directo del descriptor se puede verificar con:

```bash
make probe-descriptor-sec3 SLOT=2 GDB_PORT=3281 \
  OUTPUT=docs/research/runtime/ash-descriptor-sec3-slot2.json
```

`probe-sec3-consumers` pone breakpoints de ejecución en los consumidores
Ghidra de Sec3[1], [7–10], [11] y [12]. Registra los argumentos `r4–r7` y no
asigna artificialmente un índice cuando varios subíndices comparten la misma
función. Para intentar cubrir transiciones de menú:

```sh
make probe-sec3-consumers SLOT=2 GDB_PORT=3277 TRANSITION_INPUT=1 \
  OUTPUT=docs/research/runtime/ash-sec3-consumer-entries-slot2.json
```

`WATCH_CATEGORY_CALLER=1` añade el caller `0x8C07F724` y el callsite
`0x8C07FC16`; registra la categoría justo antes de la llamada indirecta a
`0x8C0BD39E`, separándola de sus otros parámetros. `WATCH_CATEGORY_RESOLVER=1`
añade además la entrada `0x8C07A3E2` y su retorno `0x8C07F756` para observar
el valor producido en `r0`:

```bash
make probe-sec3-consumers SLOT=2 TRANSITION_INPUT=1 TAG_INPUT=1 \
  WATCH_CATEGORY_CALLER=1 WATCH_CATEGORY_RESOLVER=1 GDB_PORT=3317 \
  OUTPUT=/tmp/sec3-category-callsite.json
```

`COMBAT_INPUTS=1` añade normales, crouch, salto y command normals para recorrer
estados de combate adicionales antes de evaluar la cobertura de categorías.

`FORCE_WIN=1` reutiliza los campos de vida de P2 de la sonda de victoria y
solicita el KO normal antes de la secuencia, manteniendo la captura de callers
Sec3 activa:

```bash
make probe-sec3-consumers SLOT=2 FORCE_WIN=1 TRANSITION_INPUT=1 \
  WATCH_CATEGORY_CALLER=1 WATCH_CATEGORY_RESOLVER=1 GDB_PORT=3338 \
  OUTPUT=/tmp/sec3-win-categories.json
```

`WATCH_INDEPENDENT_CALLERS=1` añade el callsite Ghidra `0x8C0CAD92`, que
invoca el lector de Sec3[11] durante la inicialización de roster:

```bash
make probe-sec3-consumers SLOT=2 WATCH_INDEPENDENT_CALLERS=1 \
  ENTRIES=11 GDB_PORT=3352 OUTPUT=/tmp/sec3-11-roster.json
```

La máquina que alcanza ese callsite usa el global runtime `0x8C27CB98` como
estado `0→1→2`. Para un experimento descartable sobre un savestate se puede
forzar el estado `1` después de cargarlo:

```bash
make probe-sec3-consumers SLOT=2 ENTRIES=11 \
  WATCH_INDEPENDENT_CALLERS=1 FORCE_ROSTER_INIT=1 \
  GDB_PORT=3358 OUTPUT=/tmp/sec3-11-forced-roster.json
```

La sonda conserva los bytes originales y el readback; el cambio sólo vive en
la instancia de Flycast y no modifica el archivo de estado.

`WATCH_ROSTER_STATE_MACHINE=1` añade la entrada `0x8C0CA0C8` y registra el
estado global que la máquina observa en cada llamada. Combinado con el
forzado permite distinguir “la máquina no se invoca” de “se invoca pero no
entra en la fase de inicialización”.

`WATCH_ROSTER_REGISTRATION=1` añade `0x8C0C9FF8`, el callsite que registra ese
handler mediante `0x8C079B32`; conserva el handler en `r4` y el objeto de tarea
en `r5`.

`WATCH_ROSTER_SETUPS=1` añade las dos entradas de escena (`0x8C0C9FB8` para
`GAME_PLAY_DEMO` y `0x8C0CA038` para `GAME_PLAY`) y el registro de juego
`0x8C0CA07A`.

`WATCH_SCENE_DISPATCH=1` sigue la cadena estática descubierta en Ghidra:
`uni_scene_task_update` (`0x8C0CB978`), `uni_scene_preloader`
(`0x8C0CBA64`), selector (`0x8C0CD84C`), dispatcher (`0x8C0CD9C4`) y sus
callsite de casos. También vigila el registrador genérico `0x8C079B32` y
lee los pools runtime de callbacks. El campo `scene_task_registration` permite
comprobar si se registra el preloader (`r4=0x8C0CBA64`) antes de interpretar
los valores del selector; los valores de `r4` de otros callbacks no se
promueven a nombres de escena.

Ejemplo de captura cold-boot:

```bash
make probe-sec3-consumers SLOT=2 NO_AUTOLOAD=1 TRANSITION_INPUT=1 \
  WATCH_SCENE_DISPATCH=1 GDB_PORT=3371 \
  OUTPUT=/tmp/scene-registration.json
```

Para identificar qué familia de transición está activa antes del matcher:

```bash
make probe-sec3-consumers SLOT=2 TRANSITION_INPUT=1 TAG_INPUT=1 \
  WATCH_CATEGORY_CALLER=1 WATCH_TRANSITION_FAMILIES=1 \
  GDB_PORT=3322 OUTPUT=/tmp/sec3-transition-families.json
```

La opción añade los callers recuperados en Ghidra (`0x8C07FFD8`,
`0x8C080120`, `0x8C0803D8`–`0x8C0805E0`, `0x8C080764`, `0x8C080842` y
`0x8C080CD0`–`0x8C080E08`). Sus registros se conservan como evidencia cruda
en `transition_family`; no se asigna todavía una semántica de gameplay.

Para reducir el coste de breakpoints y aislar una familia concreta, se puede
usar `TRANSITION_FAMILY_ADDRESSES`:

```bash
make probe-sec3-consumers SLOT=2 TRANSITION_INPUT=1 \
  WATCH_CATEGORY_CALLER=1 WATCH_TRANSITION_FAMILIES=1 \
  TRANSITION_FAMILY_ADDRESSES=0x8C080764 GDB_PORT=3323 \
  OUTPUT=/tmp/sec3-family-080764.json
```

Para un experimento reversible de las ramas pendientes, `FORCE_CATEGORY_SOURCE`
conserva los bits altos y cambia sólo los bits bajos de `object+0xDC` en P1/P2.
Los valores `2` y `3` deberían producir las categorías correspondientes en
`0x8C07A3E2`, que el consumidor compartido traduce a Sec3[9] y Sec3[10]:

```bash
make probe-sec3-consumers SLOT=2 TRANSITION_INPUT=1 \
  WATCH_CATEGORY_CALLER=1 FORCE_CATEGORY_SOURCE=2 GDB_PORT=3324 \
  OUTPUT=/tmp/sec3-forced-category-2.json
```

La escritura sólo vive durante el proceso de Flycast y el JSON conserva los
valores originales y forzados. No debe interpretarse como comportamiento normal
hasta comprobar el control negativo sin la opción.

`probe-sec3-getter` captura el selector `r4` y `PR` cada vez que se ejecuta
el getter directo `0x8C0BCA26` de `Character Descriptor+0x24`. Esto permite
buscar el caller real de Sec3 sin confundirlo con la ruta externa
`0x8C0BCF20`:

```sh
make probe-sec3-getter SLOT=2 GDB_PORT=3278 TRANSITION_INPUT=1 \
  OUTPUT=docs/research/runtime/ash-sec3-getter-slot2.json
```

`probe-sec3-context` añade breakpoints en `0x8C0B6388` y `0x8C0B6440`, los
dos callers indirectos que conservan los subíndices antes de invocar el
getter. Sus eventos se intercalan con `0x8C0BCA26`, permitiendo reconstruir la
secuencia selector/subíndice/mode sin confundirla con `0x8C0BCF20`.
Con `TAG_INPUT=1` intenta además el tag-out de P2 usando la combinación
validada `BTN_SOUTH+BTN_EAST`.
Con `NO_AUTOLOAD=1` arma los breakpoints desde reset, deja correr el boot
durante `SETTLE` segundos y luego registra también la navegación enviada.
Con `KO_INPUT=1` escribe vida `1` en el slot 0 de P2 y ejecuta un close-LK
como experimento de transición a victoria; la escritura queda explícita en
la captura y no se interpreta como una medición de daño. También coloca P1 a
48 unidades de P2 antes del input, conservando las posiciones usadas en las
pruebas de daño; si no aparecen eventos bajo `ko-close-lk`, el control no
demuestra que el golpe haya conectado.

Para probar el estado de victoria sin depender del input, la sonda de recursos
acepta `--force-win` y ahora registra también los callers indirectos de Sec3:

```bash
python3 scripts/probe_win_runtime.py --slot 2 --force-win --gdb-port 3291 \
  --output docs/research/runtime/ash-win-sec3-slot2.json
```

La vida escrita y leída de vuelta se separa de los eventos Sec3 y de las
cargas `DECORD`; un resultado vacío sólo es un control negativo de esa ventana.

`capture_damage_trial.py` acepta `--gdb-port` para aislar una corrida de otras
sesiones GDB y `--block-release-after SECONDS` para soltar el input defensivo
durante el muestreo. `--reuse-pads` reutiliza daemons P1/P2 existentes cuando
la sesión de Flycast ya tiene los dispositivos virtuales abiertos; sólo debe
usarse si sus sockets responden.

La herramienta localiza la fila del personaje desde el puntero vivo de Sec1 y
vigila `descriptor+0x24`; conserva el PC lector y los registros que prueban la
tabla de remapeo y el stride `0x98`.

Sec20 se inventaría con:

```bash
python3 scripts/audit_sec20.py fs_extracted \
  --json /tmp/uni-sec20.json \
  --report docs/research/animation/uni-sec20-corpus.md
```

Valida el offset interno y los límites del payload `u16`, manteniendo abierta
su semántica hasta encontrar un consumidor.

La misma sonda puede localizar Sec20 directamente en RAM y comprobar una
entrada con (el índice se cuenta desde el payload después del header interno
de `0x10`):

```bash
python3 scripts/run_sprite_section_reader.py \
  --section 20 --entry 0 --motion button
```

Para auditar la copia RAM completa y encontrar coincidencias de seis bytes:

```bash
python3 scripts/run_sprite_section_reader.py \
  --section 20 --entry 0 --dump
```

Para buscar el productor del descriptor que habilita la ruta upstream de
Sec18, `probe-sec18-descriptor-writes` instala watches sobre `+0xDC` de P1/P2,
los dos objetos candidatos y `0x8C35AB38` antes de liberar el autoload:

```bash
make probe-sec18-descriptor-writes SLOT=2 GDB_PORT=3311 \
  OUTPUT=/tmp/sec18-descriptor-writes.json QUIET=1
```

Registra PC, registros y valores de todos los stores CPU observados. Un
resultado vacío sólo descarta stores SH-4 durante esa restauración; no descarta
una copia host del savestate, DMA ni otro objeto runtime.

El cruce estático de acciones Sec5 con entradas Sec4 se reproduce con:

```bash
python3 scripts/audit_sec4_action_links.py fs_extracted \
  --json docs/research/animation/uni-sec4-action-links.json \
  --report docs/research/animation/uni-sec4-action-links.md
```

Separa las entradas Sec4 enlazadas por `actionID` de las que quedan fuera de la
tabla primaria; no clasifica estas últimas como datos muertos.

Las variantes estructurales de Sec2 se inventarían con:

```bash
python3 scripts/audit_sec2_corpus.py fs_extracted \
  --json docs/research/animation/uni-sec2-corpus.json \
  --report docs/research/animation/uni-sec2-corpus.md
```

El inventario distingue los 40 archivos de 256 bytes del único caso de 320
bytes y conserva sus fronteras y cola como observaciones estructurales.

Las secuencias de Sec3 se inventarían con:

```bash
python3 scripts/audit_sec3_sequences.py fs_extracted \
  --json docs/research/animation/uni-sec3-sequences.json \
  --report docs/research/animation/uni-sec3-sequences.md
```

Comprueba la tabla de offsets, sus límites y monotonía, y separa la cantidad
de bytes que sólo caben numéricamente dentro del conteo de frames de Sec10.

Los consumidores históricos y las ramas dinámicas de Sec3 se cruzan con esas
subtablas con:

```bash
python3 scripts/audit_sec3_consumers.py \
  disasm/ax3201p01_full.txt fs_extracted \
  --json docs/research/animation/uni-sec3-consumers.json \
  --report docs/research/animation/uni-sec3-consumers.md
```

El barrido localiza los `mov #N,r5` próximos a `bsr 0x8C0BCF20`; es evidencia
estática de índices candidatos y no prueba alcanzabilidad durante una pelea.
La validación dinámica del 2026-09-23 confirmó Sec3[3], [4], [5] y [6], con
lecturas en sus callers correspondientes. Ghidra resolvió además Sec3[11]
como el primer `u16` leído durante la inicialización del roster; un watchpoint
temprano sobre la copia de Ash no produjo lecturas en `kofxi_2.state`, así que
esa ruta conserva un negativo reproducible con la salvedad de posibles copias
alternativas/DMA. Los probes se pueden armar antes del boot así:

```bash
python3 scripts/run_sprite_section_reader.py \
  --section 3 --entry 11 --early-read-address 0x8CD2FE42 \
  --early-read-size 2 --motion idle --seconds 3
```

Esto no convierte `0x8C0BCF20` en un getter general de Sec3; la evidencia y
los controles completos están en `docs/research/animation/uni-sec3-consumers.md`.

La comparación estructural de bytecode entre Sec4, Sec6 y Sec8 se reproduce con:

```bash
python3 scripts/audit_auxiliary_opcodes.py fs_extracted \
  --json docs/research/animation/uni-auxiliary-opcodes.json \
  --report docs/research/animation/uni-auxiliary-opcodes.md
```

Cuenta terminadores, familias A0xx y spans observados por sección, manteniendo
abierta la semántica de las familias exclusivas.

Para inspeccionar por qué un visor muestra sólo las cajas escritas en cada
registro de Sec10, se puede generar el linaje de slots de una animación:

```bash
python3 scripts/report_sec10_hitbox_lineage.py fs_extracted/0004_0000.UNI \
  --anim-id 86 --json /tmp/ash-anim86-lineage.json \
  --report /tmp/ash-anim86-lineage.md
```

El informe separa `hitbox_mask` (slots definidos en el registro) de
`hitbox_active` (slots activos), y marca como `inherited` los slots activos
que no tienen definición nueva. El arrastre es un modelo de depuración
conservador: `effective_missing_slots` queda visible y ninguna caja se
promueve a semántica runtime sin una captura.

La comparación de la tabla Sec18.6 con Sec19 se reproduce con:

```bash
python3 scripts/compare_sec18_sec19.py fs_extracted \
  --json /tmp/sec18_sec19.json \
  --report docs/research/animation/uni-sec18-sec19.md
```

Las coincidencias de registros `FF` se separan de las coincidencias no vacías
para conservar un control negativo contra la hipótesis de que Sec18.6 sea un
alias de Sec19.

La comprobación de la fórmula de Sec19 y la búsqueda de una tabla de frames
iniciales se ejecuta con:

```bash
python3 scripts/probe_sec19_animids.py
```

El resultado de referencia está en
[`docs/research/animation/uni-sec19-action-starts.md`](../docs/research/animation/uni-sec19-action-starts.md).

Las familias de payload extra de Sec10 se inventarían con:

```bash
python3 scripts/inventory_uni_extras.py --json /tmp/uni-extras.json
python3 scripts/report_uni_extra_families.py /tmp/uni-extras.json \
  --output docs/research/animation/uni-extra-families.md --top 20 \
  --max-families 15
```

El resumen conserva separadas las longitudes y los hashes exactos; `xflags`
por sí solo no se considera un identificador de formato.

La sonda de Sec18 acepta `--gdb-port` y `--rom` para trabajar con una instancia
aislada; `--quiet --json-output salida.json` suprime el log de Flycast y guarda
el resultado completo, incluidos los controles negativos `hits=[]`.

Para vigilar la población durante la restauración del estado, antes de que
Flycast continúe el autoload:

```bash
python3 scripts/capture_sec18_load.py --slot 3 --base 0x8CE52180 \
  --quiet --json-output /tmp/sec18-load.json
```

Esta sonda sólo detecta stores CPU; no convierte un resultado vacío en prueba
contra DMA o tablas ya serializadas dentro del estado.

`compare_recomp_projectile_c.py` exige baseline SH-4 y candidata con
`KOFXI_C_FUNCS=all`, objetos completos por frame y condiciones iniciales
idénticas. `--require-damage` exige entrada al calculador C;
`--require-p1-action 189` evita aceptar un botón/movimiento equivocado
como evidencia del proyectil fuerte. Ejemplo y alcance:
[`f4-ash-strong-projectile-2026-10-10.md`](../docs/research/runtime/f4-ash-strong-projectile-2026-10-10.md).


Diagnóstico de ciclos de la hoja `0x8C077AF4`:

```sh
KOFXI_DIAG_STATE94_CYCLES=1 build/recomp/kofxi_verify_uni_action_selector \
  artifacts/versus/f4-shen-recorded-motion-mirrored-native-20261010/capture-150-shen-motion-150.ram \
  0x8C199B6C
```

Emite 16 filas JSON con rutas forzadas del gate, flags del estado e input.
Coteja retorno y RAM externa; excluye el stack privado y no declara
igualdad del contexto CPU ni de interrupciones dentro de la hoja.
La tabla y sus hashes están en `f4-shen-state94-cycle-measurements-2026-10-10.json`.

Diagnósticos adicionales del mismo verificador sobre un snapshot real:
`KOFXI_DIAG_INPUT078768_CYCLES=1` fuerza 20 variantes de las restricciones
primaria/secundaria y el bit de acción; `KOFXI_DIAG_GENERIC_INPUT_CYCLES=1`
mide 36 contratos de ocho wrappers genéricos, con stubs locales de retorno
rechazado/aceptado. Estos stubs sólo se escriben en las copias de RAM del
verificador, no en ROM ni en el juego. Los informes
`f4-input078768-cycle-measurements-2026-10-10.json` y
`f4-generic-input-cycle-measurements-2026-10-10.json` describen el alcance.

`KOFXI_UNI_OBJECT_TRACE_OFFSET=0x279` rastrea las escrituras que contienen
ese byte de los actores de la tabla viva. Las filas `live_object_byte_write`
incluyen PC de store, tamaño, valores anterior/nuevo, ciclos CPU y reloj del
scheduler. Las muestras versus también incluyen ciclos CPU; estos tiempos
son diagnósticos y no sustituyen el cotejo completo de objetos/contactos.

`KOFXI_DIAG_DAMAGE_CYCLES=1` en `kofxi_verify_uni_combat_damage_effect`
emite los totales del original y exige que el modelo recuperado coincida en
cada caso. Usa los mismos argumentos entry.ram/entry.json del verificador.
La evidencia de los 458 casos de Ash está en
`f4-damage-cycle-model-2026-10-10.json`; no acredita polls ni contexto CPU.

`KOFXI_UNI_TEAM_RESOURCE_TRACE=1` añade `team_resource_write` dentro de la
ventana de la sonda UNI: dos lados, contextos 0x8C27CBA4/0x8C27CD9C y campos crudos +34/+38/+3C, PC de store,
ciclos CPU, tamaño y valores anteriores/nuevos reconstruidos sobre 32 bits.
La anchura de la muestra no atribuye por sí sola el tipo o significado del campo.
El runner versus conserva esta opción en los metadatos.

### Diagnóstico aislado de recursos de Shen

`KOFXI_DIAG_RESOURCE_GATE_DESCRIPTOR=0x8c00eebc` activa en
`kofxi_verify_uni_action_selector <snapshot.ram> <actor>` un diagnóstico del
predicado SH-4 `0x8C07E94C`. Ejecuta 25 combinaciones de los dos recursos
sobre copias del snapshot y emite NDJSON. El descriptor debe existir en esa
RAM; la dirección indicada corresponde a la captura documentada en
`f4-shen-resource-gate-boundaries-2026-10-10.json`. Usa stack sintético y no
interrupciones: demuestra el predicado aislado, no la cadena completa de input
ni equivalencia C. No se aplica a una sesión jugable.

`KOFXI_DIAG_RESOURCE_SELECTOR_BOUNDARIES=1` amplía el diagnóstico a una
invocación completa del selector `0x8C0A4410`, comparando SH-4 con el dispatcher
C sobre la captura anterior al callback. Compara resultado y los 0x600 bytes
del actor, y registra cambios pendientes. Los callbacks siguen siendo nativos;
no demuestra una implementación C del gate ni la reproducción de frames con
interrupciones. Evidencia y receta de snapshot:
`docs/research/runtime/f4-shen-resource-selector-boundaries-2026-10-10.json`.

`KOFXI_DIAG_TEAM_RESOURCE_READ=1` compara el retorno de
`uni_team_resource_raw` contra SH-4 `0x8C0A5A50` en 28 variantes de lado,
índice y valor sobre copias de RAM. Incluye límites que distinguen uint32,
word y signo. No compara los efectos privados de stack/contexto ni habilita
el helper como override runtime. Reporte:
`docs/research/runtime/f4-team-resource-reader-c-2026-10-10.json`.

`KOFXI_DIAG_ACTION_CLASSIFICATION=1` compara
`uni_action_classification` con `0x8C0B6388` para valores de acción 0..511,
usando selector/variante del actor indicado. Comprueba retornos sobre RAM
capturada; no significa que todos sean movimientos jugables ni cubre costes,
contexto CPU o todo el roster. Evidencia inicial de Shen:
`docs/research/runtime/f4-shen-action-classification-c-2026-10-10.json`.

`KOFXI_DIAG_CANCEL_CLASSIFICATION=1` coteja 0x8C07EE94 con
`uni_action_cancel_classification`, usando representantes de las clases
presentes en el actor capturado y cinco flags. No comprueba efectos CPU ni
costes. El diagnóstico de recursos con `KOFXI_DIAG_RESOURCE_GATE_DESCRIPTOR`
ahora también compara el retorno de `uni_command_resources_available`, con
dependencias enteramente C. Los reportes iniciales son
`f4-shen-cancel-classification-c-2026-10-10.json` y
`f4-shen-resource-gate-c-2026-10-10.json`.

`KOFXI_DIAG_RESOURCE_GATE_VARIANTS=<descriptor>` amplía el cotejo aislado
del gate a los dos lados de recursos, bytes de coste 0..255 por separado,
modos 0/1/2/255 y valores alrededor del coste y de límites de signo. Modifica
copias de RAM: no corresponde a cambios de orientación física, rivales o
partidas jugables. Evidencia inicial de 24.576 casos:
`docs/research/runtime/f4-shen-resource-gate-variants-c-2026-10-10.json`.

El lector tiene adaptador runtime explícito:
`KOFXI_C_FUNCS=uni_team_resource_raw`. Su frame privado, registros enteros
y coste de 17 ciclos pasan 28 casos aislados frente a SH-4, incluida RAM
completa. La evidencia está en
`docs/research/runtime/f4-team-resource-reader-abi-2026-10-10.json`.
La rama de IRQ y la integración en replay requieren evidencia separada.

`KOFXI_DIAG_ACTION_CLASSIFICATION_VARIANTS=1` ejecuta 2048 variantes
sintéticas del clasificador: null, offset normal, fallback, truncado de variante,
raw bytes y signo de tabla de salida. Compara retorno y coste de instrucciones
con `uni_action_classification_cycles`, sin probar eventos ni un adaptador ABI.
Evidencia: `docs/research/runtime/f4-action-classification-variants-c-2026-10-10.json`.

El diagnóstico `KOFXI_DIAG_CLASSIFICATION_POLLS=1` se combina con
`KOFXI_DIAG_ACTION_CLASSIFICATION_VARIANTS=1` en
`kofxi_verify_uni_action_selector`: fuerza y observa seis polls por caso,
comparando PC/PR/SP/ciclo. El hook no entrega una IRQ real; no prueba
cambios de tarea ni retornos no locales.

Integración experimental del clasificador: `KOFXI_C_ACTION_CLASSIFICATION=1`
activa `0x8C0B6388` y queda registrado por `run_recomp_versus.py`.
`compare_recomp_projectile_c.py --classifier-increment` compara dos runs
con `KOFXI_C_FUNCS=all`, exige que sólo el candidato habilite el clasificador
y confirma entrada C; los contactos se toman de los eventos C de ambos.
No está incluido aún en la selección `all`.

`KOFXI_DIAG_CANCEL_CLASSIFICATION=1` compara ahora también el adaptador
`call_cancel_classification` contra registros enteros, ciclos y RAM completa.
Con `KOFXI_DIAG_CLASSIFICATION_POLLS=1` observa 13 polls por caso de la
matriz de Shen (ambos clasificadores con ruta normal); no entrega IRQ real.

`KOFXI_C_CANCEL_CLASSIFICATION=1` habilita experimentalmente la transición
`0x8C07EE94`, fuera de `all`. El runner conserva y registra la opción.
`compare_recomp_projectile_c.py --cancel-increment` exige `all` y el
clasificador de acción C en ambos runs, sólo transición C en candidato,
y entrada C confirmada. No se puede combinar con `--classifier-increment`.

Los diagnósticos `KOFXI_DIAG_RESOURCE_GATE_DESCRIPTOR` y
`KOFXI_DIAG_RESOURCE_GATE_VARIANTS` ahora comparan además el adaptador
compartido `call_command_resources_available`: registros enteros, ciclos
y los 16 MiB de RAM completos. Eventos desactivados; no acredita
trazas de accesos, IRQ ni integración del gate en runtime.

`KOFXI_DIAG_RESOURCE_GATE_CLASSES=<descriptor>` compara ABI/RAM del gate
en la matriz de siete clases de Shen, cinco flags, modos 0/2 y recursos
0/112. `KOFXI_DIAG_CLASSIFICATION_POLLS=1` combinado con
`KOFXI_DIAG_RESOURCE_GATE_DESCRIPTOR` observa 29 polls por caso; exige
explícitamente el descriptor capturado de Shen 207→216. No entrega IRQ real.

`KOFXI_C_RESOURCE_GATE=1` activa experimentalmente `0x8C07E94C`, fuera
de `all`. El runner registra la opción. `--gate-increment` del comparador
exige ambos clasificadores C en baseline/candidato y añade sólo el gate
en candidato, confirmando entrada C. Los modos incrementales son excluyentes.

`KOFXI_DIAG_UNKNOWN_CANCEL_CLASS=0x70` (también 0x80/0xF0), junto a
`KOFXI_DIAG_CANCEL_CLASSIFICATION=1`, cambia sólo tabla[3] en la copia
aislada del snapshot para ejercer la salida de clases no reconocidas.
No modifica los recursos originales ni representa un caso observado del juego.

Para estudiar límites durante inputs, un escenario versus admite
`[[resource_controls]]` con `player` (1/2), `at` (frame de pelea),
`first` y `second` (raw uint32). El driver aplica una vez antes de inputs/
muestra del frame y registra `resource_override` con before/after y
direcciones. Es una intervención diagnóstica, no acumulación natural;
controles duplicados o no aplicados hacen fallar la sesión.

`python3 scripts/study_recomp_resource_boundaries.py --tag <id>` ejecuta
la matriz 111/112/113 de ambos recursos en +2324 del warmup de Shen,
comparando gate nativo frente al override C (los demás módulos aceptados
y ambos clasificadores C permanecen activos). `--reuse-complete` sólo
reutiliza sesiones completas del mismo binario y configuración. Usa
hasta cuatro procesos; no reconstruyas el binario mientras corre.
Los logs propios se comprimen sólo después del PASS, verificando SHA de
contenido y registrando `event-archives.json`. El comparador soporta
`events.ndjson.gz` y calcula el hash descomprimido original.

La opción `--player 2` usa Shen P2 contra Adelheid P1 y refleja las
direcciones del escenario. Guarda pruebas con prefijo `f4-resource-frame-p2`;
la aceptación debe comprobarse en los estados de P2, no en P1.

`KOFXI_C_DAMAGE_TRACE=1` habilita trazas diagnósticas del calculador C en
stderr: argumentos, RNG antes/después, efecto y coste. Requiere que
`uni_combat_compute_damage_effect` esté seleccionado (por ejemplo `KOFXI_C_FUNCS=all`).
No fija el RNG ni modifica los recursos; el runner registra la opción en metadata.

`python3 scripts/study_recomp_damage_traces.py <primera-sesion> <segunda-sesion>
--out <informe.json>` compara las tres llamadas de daño de la cadena Shen
agarre→supercancel. Exige sesiones completas, traza registrada y mismo binario;
comprueba el paso LCG y muestra argumentos, término aleatorio y campos distintos.
El informe es una observación diagnóstica, no prueba causal de escalado ni ABI nativa.

La traza ampliada incluye `base`, `parameter_byte`, `receiver_scale_bits`
y `bucket_scale_bits`. El comparador conserva las operaciones float32 y
la truncación a int16 del calculador, exige que reproduzcan los efectos
capturados y evalúa intercambios del término aleatorio y los nueve valores
-4..4 con ambos conjuntos de componentes. Es un análisis contrafactual
del calculador C, no una intervención ejecutada en el guest.

El comparador `compare_recomp_projectile_c.py` admite `--require-p2-action`
además de `--require-p1-action`; exige la acción en el jugador indicado
en ambas sesiones, evitando aceptar una pelea espejo sin ejecutar su super.

Para un control de evasión, `--expect-no-contacts` exige cero contactos
aceptados en ambas sesiones. Requiere `--require-p1-action` o
`--require-p2-action` para demostrar que el ataque se ejecutó; es incompatible
con `--require-damage`. Mantiene la comparación de jugadores y objetos
completos y la evidencia de entrada al selector C.

`KOFXI_C_SEC4_A000=1` habilita el adaptador experimental A000; se registra
en metadata y el comparador exige entrada real cuando sólo la candidata
lo activa. No está incluido en `KOFXI_C_FUNCS=all`. El control aislado usa
`KOFXI_VERIFY_SEC4_A000_ONLY=1`; añadir `KOFXI_VERIFY_SEC4_A000_ABI=1`
compara además registros/ciclos y bytes privados escritos frente a SH-4.

`--sec4-increment` del comparador exige `all` en ambas sesiones y sólo
A000 experimental en la candidata; los otros flags experimentales deben
coincidir. Requiere entrada A000 real y compara contactos C en ambas rutas.

`kofxi_verify_uni_creation_handoff <fmem1.dec>` comprueba sólo los cuerpos
A002/A003: 721498 casos de argumentos y lecturas ordenadas hasta la entrada
de sus helpers. Detiene SH-4 antes del helper y usa retorno sintético
ignorado para cerrar el epílogo; no acredita los helpers ni ABI/ciclos runtime.
Los nuevos callbacks `UniSec4Calls.invoke_many` reciben r4..r7 y stack
en orden, deben consumir/copiar el array sin retenerlo y son optativos
para los callers existentes. Sin callback, el dispatcher mantiene el bridge
nativo de los handlers A002/A003.

### Incremento experimental de callers de creación Sec4

`KOFXI_C_SEC4_CREATION_CALLERS=1` activa adaptadores CPU de A002/A003 con helpers SH-4 originales; no activa sus helpers semánticos C. El runner versus conserva ese flag en metadata. Para comparar una baseline `KOFXI_C_FUNCS=all` y la misma selección más el flag, usar `compare_recomp_projectile_c.py --creation-increment`. Por defecto exige entry de ambos callers; usar `--require-creation-caller a003` sólo para escenarios cuya cobertura declarada sea A003. El piloto Ash 188 pasa 180 frames; A002 no fue ejercitado. Ver `docs/research/runtime/f4-sec4-creation-callers-runtime-integration-2026-10-10.json`.

### Piloto experimental de la cadena de creación

`KOFXI_C_CREATION_CHAIN=1` habilita los contratos CPU de helpers/updates y etapas C compartidas de queries/counter/estado. Los allocators y los callees internos de updates siguen originales. Está desactivado por defecto. Para comparar un incremento aislado, ambas rutas usan `KOFXI_C_FUNCS=all` y las mismas otras selecciones, y sólo la candidata activa este flag. El comparador acepta `--creation-chain-increment --require-creation-caller a003` para el piloto de proyectiles, o `a002` para efectos. Exige entries de helper/update de esa ruta, misma escena/binario/flash y comparación de objetos/contactos/recursos. La evidencia inicial de A003 está en `docs/research/runtime/f4-creation-chain-ash-runtime-2026-10-10.json`; no prueba toda la cadena C ni el cierre de F4.

### Replay de arcade con intervenciones declaradas

Las variantes de una grabación de arcade (un lado inerte desde un frame, el pin de salud del punto
activo) se construyen como un directorio de sesión, se corren con el runner de arcade y se indexan:

```bash
python3 scripts/make_arcade_replay_variant.py \
  --source artifacts/arcade-runs/20261010T020041.480546Z --out /tmp/var --pin 1:14700:4
python3 scripts/run_recomp_arcade.py --replay /tmp/var --out /tmp/run --max-frames 32000 \
  --headless --keyframe-every 0 --allow-binary-mismatch
python3 scripts/study_arcade_defeat_branch.py /tmp/run --out /tmp/run.json
```

El índice deja la cadena de escena descompuesta en sus dos palabras, los combates con el reloj real
(`clock_real`) y el flag de fin por tiempo (`timeover`), el inventario de objetos vivos por lado y el
registro del propio control. La cadena de derrota del modo arcade y su método están en
[`docs/research/runtime/f4-arcade-defeat-branch-2026-10-15.md`](../docs/research/runtime/f4-arcade-defeat-branch-2026-10-15.md).

### Clase de contexto por acción en versus

`scripts/extract_context_classes.py` agrega la clase cacheada por actor
(`actor+0x3EC`) contra la acción, leyendo `objects[].ram_hex` de corridas de
versus hechas con `KOFXI_VERSUS_SAMPLE_OBJECTS=1`. La clave incluye la dirección
del objeto porque los efectos/proyectiles comparten `char_id` y `actionID` con
el jugador; exige una sola clase por objeto y tupla:

```bash
KOFXI_VERSUS_SAMPLE_OBJECTS=1 python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/f4-input-sweep-ash-oswald.toml --out artifacts/versus/f3-sweep
python3 scripts/extract_context_classes.py artifacts/versus/f3-sweep/events.ndjson \
  --ash-frames docs/research/runtime/ash-frame-data.json
```

No asigna nombres de gameplay; publica la partición acción→clase y los
contraejemplos. Cierre y evidencia en
[`docs/research/runtime/sem01-clases-accion-2026-10-19.md`](../docs/research/runtime/sem01-clases-accion-2026-10-19.md).
La ampliación con doce escenarios dirigidos (aparición de `0x50` en Shen 216/217
y un segundo caso de `0x30`) y su volcado están en la misma nota y en
[`sem01-clases-accion-supers-2026-10-19.json`](../docs/research/runtime/sem01-clases-accion-supers-2026-10-19.json).

### Segmentación de la Sección 10 (parser = runtime)

`scripts/resegment_sec10.py` re-segmenta una animación con el algoritmo exacto
del runtime (`uni_decode_animation`, `decomp/kofxi/src/uni.c`), que consume una
cantidad **determinista** de bytes por registro; el parser del webapp usaba
antes una heurística «hasta la siguiente firma» y se tragaba registros reales:

```bash
python3 scripts/resegment_sec10.py fs_extracted/0034_000F.UNI 151 \
  --mapped docs/research/uni-mapped/0034_000F.UNI.mapped.json
```

`scripts/audit_sec10_segmentation.py` recorre los 43 sidecars, compara los
conjuntos de offsets y escribe un JSON con el detalle (sin `--json`, sólo
resume):

```bash
python3 scripts/audit_sec10_segmentation.py
cd scripts && python3 -m unittest test_resegment_sec10 test_pal_uni_parser_sec10 -v
```

Con los sidecars viejos las 20744 animaciones mapeadas caían exactas en el fin
de tabla, pero 4479 tenían registros perdidos (19926 reales) y 2531 fantasma: ese
JSON histórico queda en
`docs/research/runtime/sec10-segmentation-audit-2026-10-19.json`. Cierre y prueba
runtime (Ralf `623+P`, `fid 230`) en
[`docs/research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](../docs/research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).

`scripts/census_close_normal_activation.py` recorre los 43 `.UNI` de
`fs_extracted` y reporta, por personaje y para las acciones `88/91/94/97`
(normales cercanos), la ventana de caja ofensiva derivada de `Section 10`
(inicio y duración en ticks, con ventanas separadas si hay hueco). Es evidencia
estática: no mide contacto ni daño. Uso:

```bash
python3 scripts/census_close_normal_activation.py          # tabla
python3 scripts/census_close_normal_activation.py --json   # detalle
```

Contraste runtime y límites en
[`docs/research/runtime/close-normals-activation-pushback-2026-11-12.md`](../docs/research/runtime/close-normals-activation-pushback-2026-11-12.md).

`scripts/attribute_ec94_selectors.py` enlaza, de forma estática, acciones de
`Section 5` con animaciones de `Section 10` (opcode `0xA001`) y extrae los
selectores de las unidades `0x4000` (el segundo `u16`). Con `selector & 0xFF >=
224` calcula el índice EC94 (`low-224`), lo cruza con la tabla de handlers
recuperada y lo muestra junto a las acciones que usan esa animación. Es un
enlace de datos: no prueba ejecución ni alcance. Uso:

```bash
python3 scripts/attribute_ec94_selectors.py                    # todo el corpus
python3 scripts/attribute_ec94_selectors.py --character 0x0e   # Tizoc
python3 scripts/attribute_ec94_selectors.py --json out.json
```

Contraste dirigido y límites en
[`docs/research/runtime/r01-ec94-attribution-2026-11-12.md`](../docs/research/runtime/r01-ec94-attribution-2026-11-12.md).

`scripts/attribute_action_change_gates.py` recorre los `.UNI` y enlaza las
puertas de cambio de acción de `Section 4`: `0xA022` (`+0x43C`), `0xA01C`
(`+0x442`), `0xA01E` (`+0x44E`) y `0xA021` (`+0x460`). Por cada puerta informa
la acción, la animación, la acción siguiente, la palabra de selección de base y
el umbral. El consumidor del invitado (`0x8C09DF02` → `0x8C097B00`) sólo se
verificó para `A022`; el resto se publica como enlace de datos. `0xFFFF` en
«Siguiente» es el centinela de «sin cambio». Uso:

```bash
python3 scripts/attribute_action_change_gates.py fs_extracted \
  --json /tmp/action-change-gates.json --report /tmp/action-change-gates.md
```

Lectura y límites en
[`docs/research/runtime/r01-action-change-gate-2026-11-12.md`](../docs/research/runtime/r01-action-change-gate-2026-11-12.md).

`scripts/summarize_action_selector_trace.py` resume la traza opt-in
`KOFXI_UNI_ACTION_SELECTOR_TRACE=1` (con `--uni-probe`): agrupa
`action_candidate_result` por frame y actor, se queda con el primer candidato
cuyo retorno no es `0xFFFF` y lo cruza con el sampler para mostrar
`candidato → acción`. Uso:

```bash
python3 scripts/summarize_action_selector_trace.py \
  --events <run>/uni-probe/events.ndjson \
  --samples <run>/events.ndjson \
  --json /tmp/selector-summary.json
```

Atribución y negativos en
[`docs/research/runtime/r01-input-selector-2026-11-12.md`](../docs/research/runtime/r01-input-selector-2026-11-12.md).

`scripts/decode_command_tables.py` decodifica las tablas de comandos por
personaje desde una captura RAM: resuelve `row`/`block`
(`0x8C35B058`/`0x8C35B1F8`), lee las cuatro listas de índices u16 (índice en
el byte alto, fin `0xFFFF`) y la tabla de metadatos de 22 bytes con el
actionID en el campo 0. Uso:

```bash
python3 scripts/decode_command_tables.py --uni fs_extracted/0032_000E.UNI
python3 scripts/decode_command_tables.py --uni fs_extracted/0032_000E.UNI --char 0x0E
python3 scripts/decode_command_tables.py --ram <captura>.ram
python3 scripts/decode_command_tables.py --ram a.ram --ram b.ram --json out.json
python3 scripts/decode_command_tables.py --uni fs_extracted/0004_0000.UNI \
  --cib fs_extracted/0451_cmndlist.cib
```

`--uni` lee la **sección 1** del `.UNI` (la tabla de comandos del formato) y
`--ram` lee el bloque copiado en una captura; ambos son repetibles y se
fusionan por personaje. `--cib` cruza el campo `f1` de los registros con
`cmndlist.cib` y muestra qué entradas usa cada personaje. El censo estático
de los 40 personajes sale de los 40 `--uni`.

Estructura, censo y cadena 195→207→208→209 en
[`docs/research/runtime/r01-command-tables-207-210-2026-11-12.md`](../docs/research/runtime/r01-command-tables-207-210-2026-11-12.md).

`scripts/trace_uni_action.py` imprime la cadena
acción→Sec5→Sec4→Sec10→Sec11→Sec22 de un `.UNI`, con offsets y `frame_id`, y
marca las animaciones o descriptores que faltan. Uso:

```bash
python3 scripts/trace_uni_action.py fs_extracted/0032_000E.UNI --action 209
python3 scripts/trace_uni_action.py fs_extracted/0074_0023.UNI --action 206
python3 scripts/trace_uni_action.py fs_extracted/0032_000E.UNI --all-actions
```

Cadena y ejemplos en
[`docs/research/runtime/uni-animation-reference-chain-2026-11-12.md`](../docs/research/runtime/uni-animation-reference-chain-2026-11-12.md).

**Arreglado:** `src/pal_uni_parser.py` camina ahora los registros como el runtime
(`_decode_record`), no con una firma de bytes. El corpus pasa de 20744 → 23858
animaciones y de 134244 → 174015 registros, sin pérdidas ni fantasma, y
`scripts/test_pal_uni_parser_sec10.py` compara el parser contra el segmentador en
todo el corpus (más una guarda de sincronía con los sidecars). Los 43 sidecars
`docs/research/uni-mapped/*` se regeneraron con el parser nuevo y la evidencia
nativa remontada (receta en `docs/research/uni-mapped/README.md`); la auditoría de
arriba documenta el fallo histórico.
