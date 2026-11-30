# Cuerpos del lote de equipos (lider, orden, cambios, medidores XI) — 11 octubre 2026

Destino del fichero: `docs/research/runtime/f4-teams-bodies-2026-10-11.md`.

Este documento es solo de **localizacion**: dice que direcciones huésped hay detras de las reglas
ya medidas del lote de equipos (`docs/research/runtime/f4-teams-rules-2026-10-11.md`,
`f4-teams-tag-order-2026-10-11.md`) y de las celdas ya aceptadas de
`docs/research/runtime/f4-mechanic-matrix-spec.toml`. **No** recupera ningun cuerpo nuevo: clasifica
lo que ya esta en el repo por bloque, y declara lo que falta. Material usado: `docs/research/runtime/`,
`docs/plans/`, `decomp/kofxi/`, `recomp/`, `scripts/`, `artifacts/analysis/`.

Convencion de direcciones: la base de equipo es `0x8C27CB54` (P1) / `0x8C27CD4C` (P2), stride
`0x1F8` (`recomp/devices/versus.cpp:18`; `scripts/probe_roster_runtime.py:25`). El contexto de
recursos/lider del equipo es `team+0x50` = `0x8C27CBA4` (P1) / `0x8C27CB9C+0x1F8` (P2)
(`docs/research/runtime/roster-selector-probe-2026-09-21.md:5-6`;
`docs/research/runtime/f4-shen-warmup-supercancel-2026-10-10.md:191-192`).

---

## 1. Ruta de input/comando: de `x+y` a la accion 66

**Lo que 66 es (dato, no cuerpo).** La accion 66 es una accion del UNI por personaje, etiquetada
`"tag out"` en la tabla de etiquetas (`src/uni_editor.py:420`, via `COMMON_ACTION_LABELS`), con
`sec4_entry = 48` en `docs/research/runtime/ash-frame-data.json:5760-5764`. Se dispara con las
combinaciones de dos botones **designadas** `a+b` y `x+y` (botones crudos `a=1<<2, b=1<<1, x=1<<10,
y=1<<9` en `recomp/devices/aw_input.h`), y deja el estado 87: `docs/research/runtime/f4-input-priority-2026-10-11.md`
(tabla de pulsaciones y limite) y la nota de la celda en `f4-mechanic-matrix-spec.toml:260`.
En la ruta del tag el jugador 1 pasa por la accion 66 (>=32 frames) antes del cambio
(`docs/research/runtime/f4-teams-tag-order-2026-10-11.md`).

**El decodificador esta localizado y tiene cuerpo C.**

- `0x8C0A4410` — **dispatcher/selector de accion por input**, C recuperado. Elige una de tres tablas
  de candidatos segun dos palabras de flags del actor (`actor+0x494` bit 0 → 6 entradas en
  `0x8C12B450`; si no `actor+0x48C` bit `0x00020000` → 8 en `0x8C12B430`; si no 21 en `0x8C12B3DC`),
  escribe el indice en `0x8C3599C0` y llama `tabla[i](actor)`; `-1` continua, otro valor se devuelve
  con signo, agotar devuelve `0xFFFFFFFF`. Cuerpo: `decomp/kofxi/src/uni.c:887` (`uni_8c0a4410`),
  declaracion `decomp/kofxi/include/uni.h:160-163`; estado en `docs/decomp/kofxi/progress.md:53`.
  Recuperacion y verificacion aislada: `docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md`
  (`recomp/tools/verify_uni_action_selector.cpp`).
- El **candidato concreto** que decide el tag entra por esta tabla. Las celdas de equipos de la matriz
  nombran `uni_8c07a920` / `0x8C07A920` como la funcion de la ruta del tag
  (`f4-mechanic-matrix-spec.toml:320-321` y `:337-338`), y `0x8C07A920` es un cuerpo **transcrito**
  (`decomp/kofxi/src/uni.c:10380`, declaracion `uni.h:550-551`; en la tabla de despacho
  `decomp/kofxi/src/dispatch_table.c:333`).
- Cuerpos de decodificacion de botones ya transcritos en el mismo lote de input: `0x8C080034`
  (cadena de comparaciones por boton), `0x8C080842` (bloques de decodificacion), `0x8C080688`
  (gate por bit de tabla dentro de `0x8C080034`), `0x8C07914E`; lista completa de 26 y su verificacion
  en `docs/research/runtime/f4-input-batch-2026-10-11.md` (tabla de grupos y cierre 26/26).
- El motor que ejecuta la accion 66 es la via generica de estado: **driver `0x8C075A2C`** (C recuperado,
  `uni.h:150-155`, `docs/research/runtime/f4-closure-audit-2026-10-10.md:808-819`), que publica la
  accion en la tabla `0x8C27CD94 + indice*504` (indice del actor), con el update `0x8C06E3A8`
  (transcrito, `uni.h:180-185`) y el cierre `0x8C075952` (C, `docs/research/runtime/f4-closure-audit-2026-10-10.md:1191-1194`).

**Instrumentacion ya existente para ver esta ruta**: el trazador de accidentes del selector
`KOFXI_UNI_ACTION_SELECTOR_TRACE` observa el store en el PC `0x8C0A4460` con el actor en `r4`
(`recomp/devices/uni_probe.cpp:191-194,529-533`); `KOFXI_ACTION_CANDIDATE_CALL_TRACE` traza las
llamadas a los candidatos (`recomp/devices/uni_manual.cpp:481-486`).

**NO localizado en este punto**: que **candidato/indice concreto** de la tabla devuelve 66 al pulsar
`x+y` (la tabla `0x8C12B3DC`/`0x8C12B430` no esta volcada con nombres, y ningun documento atribuye el
tag a un indice). Tampoco hay **cuerpo C especifico de la accion 66**: lo que existe es el
`sec4_entry 48` del UNI y la via generica de estado; no se ha escrito el cuerpo del script del tag.

---

## 2. Tabla de equipo y quien cambia de miembro activo

**La tabla esta localizada y sus campos estan leidos en runtime.**

- Base `0x8C27CB54` (P1) / `0x8C27CD4C` (P2), stride `0x1F8`
  (`recomp/devices/versus.cpp:18`, `scripts/probe_roster_runtime.py:25`,
  `scripts/capture_combat_probe.py:35`).
- Campos usados por los muestreadores (host):
  - `+1` leader (byte) — `versus.cpp:278`.
  - `+3` punto/slot activo (byte) — `versus.cpp:178,274,383`; `versus_resource_control.h:54`.
  - `+0x10` palabra de escena/estado leida al arrancar — `versus.cpp:707` (muestrea `kTeam+0x10`).
  - `+0x55` tamano de equipo (3) — `versus.cpp:708`.
  - `+0x5A` campo humano/CPU — `versus.cpp:670,681` (`1` = humano).
  - `+0x78 + slot` byte de orden por miembro — `versus.cpp:605`.
  - `+0x150 + slot*0x20` estado por slot, campos `char_id +0`, `health +4`, `visible_health +6`,
    `stun +8`, `guard +0xA`, `team_position +0xC` — `recomp/devices/uni_probe.cpp:584-590`,
    `scripts/export_uni_mapped.py:2021-2024` (`runtime_globals` con `confidence: runtime-confirmed`).
  - `+0x100` (= `0x8C27CC54`) registro de proyectiles de ocho plazas por lado, stride `0x1F8`
    (`docs/research/runtime/f4-projectile-allocation-body-2026-10-10.md:6`).
- Identidad de objeto: `object+0xDC` = descriptor (bits 0..1 lado, 4..5 slot, 0x100 jugador /
  0x200 CPU) y `object+0xEA` = `char_id`; muestreados en `versus.cpp` `sample_objects()`
  (`object+0xDC`, `object+0xEA`, `object+0xEC` = actionID; `versus.cpp:229-260`) y
  `docs/research/runtime/roster-selector-probe-2026-09-21.md:10-30`.

**Lectores huésped de la tabla ya recuperados (no son el motor del cambio, pero la tocan):**

- `0x8C0A5A50` — lector crudo de recurso de equipo: `uni_team_resource_raw(side,index)` devuelve el
  u32 en `0x8C27CBDC + side*0x1F8 + index*4` (`decomp/kofxi/src/uni.c:336-338`, `uni.h:397-398`).
- `0x8C0A39C8` / `0x8C0A3AF0` / `0x8C0A3B50` — consultas por lado sobre bytes de la tabla
  (`0x8C27CBAE+i*1F8`, `0x8C27CBAA+i*1F8`), con cuerpos C y evidencia en
  `docs/research/runtime/f4-scene-side-queries-2026-10-10.md:5-8` y
  `docs/research/runtime/f4-scene-selector-keyframes-2026-10-10.md:20`.
- `0x8C0CECEC` / `0x8C0CED80` — usan la mascara `0x27CB5D` y words `0x27CBB8+i*1F8`
  (`docs/research/runtime/f4-scene-continuation-selector-2026-10-10.md:19-20`).
- `0x8C0A5E94` — si `byte 0x27CB5D & 3 == 3` no escribe; en otro caso suma `increment` al dword
  `0x27CBE8 + side*1F8` con aritmetica modulo 32 (`docs/research/runtime/f4-projectile-action-update-2026-10-10.md:17-20`).
- Construccion estatica del descriptor (roster): `0x8C0CABD6-0x8C0CAD06` predice `object+0xDC` para
  `group/index` dados (`docs/research/runtime/roster-selector-probe-2026-09-21.md:19-30`).

**El cambio de miembro activo (el "tag") a nivel de objeto esta medido, no a nivel de cuerpo.**
Reglas en `docs/research/runtime/f4-teams-rules-2026-10-11.md` y `f4-teams-tag-order-2026-10-11.md`:
entra el **tercer miembro**, el lider no altera el destino, y la atribucion se hace por la tabla viva
de objetos (`objects[]`, `KOFXI_VERSUS_SAMPLE_OBJECTS=1`, `versus.cpp:229-260`).

**NO localizado**: la **funcion huésped que escribe el cambio** — el escritor de `team+3` (punto
activo) y/o el que activa al companero en la tabla. Es decir: no hay direccion atribuida al swap,
ni cuerpo C, ni transcripcion. Candidatos a mirar (no confirmados): `0x8C0CB596` (callback de
transicion/contador; recibio 39 entradas en la secuencia con tag y KO, pero su gate posterior
`0x8C0CB790` no se activo;
`docs/research/runtime/ash-sec3-pending-consumers-slot2-2026-09-23.md:457-489` y
`docs/plans/plan-uni-secciones-abiertas.md:1351-1358`), `0x8C0699BC` (LEADER_SELECT) y `0x8C06E0F2`
(gate de mascara) — `docs/plans/plan-uni-secciones-abiertas.md:1361-1362`. Ninguno esta enlazado
todavia a una escritura de `team+3`.

---

## 3. Campo de lider y quien lo lee

**Localizado (campo) pero sin lector huésped conocido.**

- El campo que el conductor publica como `leader` es `team+1` (byte) — `recomp/devices/versus.cpp:278`
  (`read(ram, team + 1, 1)` dentro del muestreo por lado).
- El escenario lo escribe 0-based: `scripts/run_recomp_versus.py:101-102` guarda `leader-1`, y el
  conductor valida `d.leader[side] > 2` (`versus.cpp:513`).
- En Order Select el lider no se marca en `team+1` sino como bit `0x80` en el byte de orden del
  miembro: el registro usa `0x1000` en `0x8C06D966..06D96E` y almacena `0x80` en el miembro
  seleccionado; la normalizacion logica de botones esta en `0x8C07AFEA..07B04C`
  (`docs/recomp/offline-versus.md:149-157`). El conductor comprueba esa marca al completar Order
  Select (`versus.cpp:621-630`: `assignment & 0x80 == (slot == leader)`; el lider se pulsa con `c`,
  `versus.cpp:666-668`).
- `team+0x50` (`0x8C27CBA4`) es el subbloque **usado por la ruta de seleccion de lider**
  (`docs/research/runtime/roster-selector-probe-2026-09-21.md:5-6`); ese mismo subbloque es el
  contexto de recursos (seccion 4).

**NO localizado**: ningun **lector huésped de `team+1`**. No hay cuerpo C ni transcripcion que lea
el campo; la unica evidencia de que el puesto del lider no cambia el destino del tag es la medida de
objeto (`docs/research/runtime/f4-teams-rules-2026-10-11.md:37-40`) y la celda `f4-teams-tag-leader-third`
(`f4-mechanic-matrix-spec.toml:314-328`).

---

## 4. Medidores de XI (Quick Shift / Saving Shift)

**Direcciones de medidor ya conocidas (crudas, de `refill.py`/`kofxi.cht`, no son cuerpos).**
Estan en el contexto de equipo `team+0x50` = `0x8C27CBA4`, offsets `+0x34/+0x38/+0x3C` =
`0x8C27CBD8/DC/E0` (`docs/research/runtime/f4-shen-warmup-supercancel-2026-10-10.md:188-193`):

| campo | P1 | P2 | offset en `team` | origen |
|---|---|---|---|---|
| super meter | `0x8C27CBDC` | `0x8C27CDD4` | `+0x88` | `docs/plans/plan_debugging_runtime.md:1657`; `docs/research/runtime/plan-estudio-extras-section10.md:1339-1341` |
| tag meter | `0x8C27CBE0` | `0x8C27CDD8` | `+0x8C` | `docs/plans/plan_debugging_runtime.md:1658,3057-3062` |

Nombres verificados contra el cheat de entrenamiento: `0x27CBDC` = `cheat11 "p1 super meter"`,
`0x27CBE0` = `cheat9 "p1 tag meter"` (`docs/plans/plan_debugging_runtime.md:3057-3062`). El lector
huésped de `0x8C27CBDC` (via `team+0x50`) ya tiene cuerpo C: `uni_team_resource_raw` (`uni.c:336-338`).
Ojo: los documentos avisan que estos nombres y offsets "siguen siendo crudos"
(`f4-shen-warmup-supercancel-2026-10-10.md:193`) y que `0x8C27CB54` no contiene escrituras de
recursos (la sonda inicial apuntaba mal).

**Lo que se sabe de las mecanicas (medido en emulador real, no en el conductor versus):**

- Tag Out (normal): `66 → 67 → 87` — `docs/plans/plan_debugging_runtime.md:2113-2116`.
- Saving Shift (al ser golpeado): `305 (hitstun) → 74 → 71 → 87` — misma tabla; el tag meter
  (`0x27CBE0`) **no se mueve**; el super meter (`0x27CBDC`) cae 224→0 al activar la LDM
  (`plan_debugging_runtime.md:3194-3196`).
- Quick Shift (atacando): **sin confirmar** (`plan_debugging_runtime.md:2116`); la celda
  `f4-teams-quick-shift` de la matriz no lo alcanza con su guion y lo declara
  (`f4-mechanic-matrix-spec.toml:331-345`).

**NO localizado**: el recurso que gasta Quick Shift. El "1 skill bar" que pide el FAQ **debe vivir
en otro byte sin identificar** distinto del meter de DM/LDM `0x8C27CBDC`
(`docs/plans/plan_debugging_runtime.md:4485-4488`). No hay direccion, ni lector huésped, ni cuerpo
C para Quick Shift ni para Saving Shift (estas solo estan observadas por secuencia de actionID).

---

## 5. Resumen de lo NO localizado

1. El **indice/candidato** de la tabla de `0x8C0A4410` que produce la accion 66 con `x+y` (y la
   tabla de combinaciones designadas).
2. El **cuerpo C de la accion 66** (script del tag, `sec4_entry 48`); solo existe la via generica.
3. La **funcion huésped que cambia el miembro activo** (escritor de `team+3` / activacion del
   companero).
4. Cualquier **lector huésped de `team+1`** (campo de lider).
5. El **recurso/byte de Quick Shift** ("1 skill bar"); y los cuerpos de Quick/Saving Shift.

---

## 6. Plan de verificacion ordenado (reutilizando el utillaje existente)

Nada de maquinaria nueva. Se reutilizan `scripts/run_recomp_versus.py`,
`scripts/uni_verify_probe.py`, el runner de la matriz (`scripts/run_f4_matrix.py`, que lee
`docs/research/runtime/f4-mechanic-matrix-spec.toml` y fija `base_env = KOFXI_C_FUNCS=none`,
`run_f4_matrix.py:148-153,194-199`) y los escenarios `recomp/scenarios/f4-teams-*.toml` ya existentes.

1. **Baseline limpio, confirmado en stderr.** Correr
   `KOFXI_C_FUNCS=none python3 scripts/run_recomp_versus.py --scenario recomp/scenarios/f4-teams-tag-order-abc.toml --out artifacts/versus/<nuevo>-base`
   y comprobar en el log `kofxi C override: translated baseline selected` con **cero** lineas
   `C override selected` (regla de `f4-timing-tag-route-2026-10-11.md`, seccion "metodo verificado").
2. **Atribuir el actor y el cambio con objetos vivos.** Repetir el paso 1 con
   `KOFXI_VERSUS_SAMPLE_OBJECTS=1` y leer `objects[]` (`char_id`, `actionID`, `table_index`) y el
   campo `point` de `players[]` por frame. Esto reproduce la regla ya medida (entra el tercer
   miembro) y deja el rastro de **cuando cambia `point`** — el observable directo del escritor de
   `team+3`.
3. **Localizar la ruta del tag en el dispatcher.** Repetir con
   `KOFXI_UNI_ACTION_SELECTOR_TRACE=1` (y/o `KOFXI_ACTION_CANDIDATE_CALL_TRACE=<fichero>`) sobre el
   mismo escenario. El trace del store `0x8C0A4460` (`uni_probe.cpp:529-533`) da actor e indice por
   llamada; cruzar el frame de la pulsacion `x+y` (frame 20 del TOML) con el indice ganador
   identifica el candidato de la accion 66 sin inventar tablas.
4. **Verificar cada cuerpo candidato con `uni_verify_probe.py`.** Con el grupo de input **apagado**
   (el cuerpo sobrescrito no deja PC de store; aviso en `f4-timing-tag-route-2026-10-11.md`,
   "la sonda no puede capturar un cuerpo ya sobrescrito"), activar sonda con `KOFXI_UNI_PROBE_DIR`
   en la corrida del tag y despues, por cada cuerpo de la lista de 16/26
   (`f4-timing-tag-route-2026-10-11.md` y `f4-input-batch-2026-10-11.md`), ejecutar
   `python3 scripts/uni_verify_probe.py <probe_dir> <direccion> [--entry <tallo>]`
   (`uni_verify_probe.py:22-41`). Esto da el PASS de devolucion/accesos/RAM(/ciclos) por cuerpo con
   entradas de la propia ruta del tag.
5. **Registrar las celdas de equipos en la matriz.** Correr el runner de la matriz sobre las celdas
   `f4-teams-tag-order-abc`, `f4-teams-tag-order-acb`, `f4-teams-tag-leader-third` y
   `f4-teams-quick-shift` tal como estan declaradas en `f4-mechanic-matrix-spec.toml`, y comprobar
   `pass | aceptado=True` con el `base_env` en `none`. Cualquier cuerpo C nuevo entra como
   `candidate_env` y la fila debe bajar a `0` frames de diferencia de ciclos (metodo de
   `f4-timing-tag-route-2026-10-11.md`).
6. **Lider.** El campo `team+1` y la marca `0x80` ya los publica el conductor; comparar
   `f4-teams-tag-leader-third` (leader 3) contra `f4-teams-tag-order-abc` (leader 1) leyendo `leader`
   y `objects[]` por frame. Para buscar el lector huésped, usar `KOFXI_UNI_READ_RANGE` sobre
   `8c27cb55:8c27cb56` durante la corrida del tag (mecanismo ya existente, `uni_probe.cpp`).
7. **Medidores.** No hay control para `team+0x88/+0x8C`; el `resource_controls` actual escribe
   `0x8C27CBDC + side*0x1F8` y `+4` (contexto de recursos, `versus_resource_control.h:26-29`) y el
   `[[health]]` escribe solo la vida del punto activo (`versus_resource_control.h:53-56`). Para
   medir Quick/Saving Shift con la via existente, aprovechar que `resource_controls.first/second`
   caen en `0x8C27CBDC/CBE0` (super/tag meter) y comparar la serie de acciones por objeto; el byte
   desconocido de Quick Shift, si aparece, se acota con `KOFXI_UNI_READ_RANGE` alrededor de
   `0x8C27CBA4`.

---

## 7. Evidencia (rutas)

- Conductores: `recomp/devices/versus.cpp:18,103-105,120-122,178,205-206,229-260,273-278,381-385,508-515,601-605,621-630,642-645,666-670,680-683,706-708`;
  `recomp/devices/versus_resource_control.h:26-29,53-56`; `recomp/devices/uni_probe.cpp:192-194,529-533,584-590`;
  `recomp/devices/aw_input.h` (mapa de botones).
- Cuerpos C / declaraciones: `decomp/kofxi/include/uni.h:150-163,180-185,336-338,397-398,545-553`;
  `decomp/kofxi/src/uni.c:336-338,887,980-984,10380`; `decomp/kofxi/src/dispatch_table.c:332-333`.
- Scripts: `scripts/run_recomp_versus.py:62-80,89,101-102,116-129,253`; `scripts/uni_verify_probe.py:22-41`;
  `scripts/run_f4_matrix.py:148-153,194-199`; `scripts/export_uni_mapped.py:2021-2024`;
  `scripts/probe_roster_runtime.py:25`; `scripts/capture_combat_probe.py:35`; `src/uni_editor.py:382-420`.
- Matriz y reglas: `docs/research/runtime/f4-mechanic-matrix-spec.toml:260,314-328,331-345`;
  `f4-teams-rules-2026-10-11.md`; `f4-teams-tag-order-2026-10-11.md`; `f4-input-priority-2026-10-11.md`;
  `f4-timing-tag-route-2026-10-11.md`; `f4-input-batch-2026-10-11.md`;
  `ash-input-action-selector-manual-c-2026-10-09.md`; `ash-frame-data.json:5760-5764`.
- Equipo / medidores: `roster-selector-probe-2026-09-21.md:5-30`; `f4-shen-warmup-supercancel-2026-10-10.md:188-193`;
  `f4-projectile-allocation-body-2026-10-10.md:6`; `f4-projectile-action-update-2026-10-10.md:17-20`;
  `f4-scene-side-queries-2026-10-10.md:5-8`; `f4-scene-selector-keyframes-2026-10-10.md:20`;
  `f4-scene-continuation-selector-2026-10-10.md:19-20`; `docs/recomp/offline-versus.md:149-157`;
  `docs/plans/plan_debugging_runtime.md:1657-1658,2110-2116,3057-3062,3194-3196,4485-4488`;
  `docs/research/runtime/plan-estudio-extras-section10.md:1339-1341`;
  `docs/research/runtime/ash-sec3-pending-consumers-slot2-2026-09-23.md:457-489`;
  `docs/plans/plan-uni-secciones-abiertas.md:1351-1362`.

**Correccion (12 octubre 2026).** Este documento citaba `0x8C0A4414` como el punto donde el selector
escribe el indice. Es falso: en `0x8C0A4414` hay un `mov.l r4,@(16,r15)`, el store del argumento en
la pila. El indice se escribe en **`0x8C0A4460`** (`mov.b r1,@r3`, con `r3 = 0x8C3599C0`), justo
antes del `shll2` que indexa la tabla, y se comprobo en el codigo generado
(`build/recomp/games/kofxi/gen/kofxi.cpp`). La direccion de este documento esta corregida.

**Segunda correccion (12 octubre 2026).** El store del indice dentro de `0x8C0A4410` es
**`0x8C0A4460`** (`mov.b r1,@r3` con `r3 = 0x8C3599C0`), y el actor se lee de `sp+16` porque `r4` no
se recarga hasta `0x8C0A446A`. Medido con la traza corregida: en la pulsacion del tag el selector se
detiene en el **indice 8** (`0x8C077BFC`) y la accion 66 entra al frame siguiente; el indice 19 es
quien consume la palabra pendiente, aguas abajo. Ver `f4-teams-action66-candidate-2026-10-11.md` §6.
