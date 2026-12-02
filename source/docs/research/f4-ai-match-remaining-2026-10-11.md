# F4 · IA y partida: reloj de ronda, victoria/derrota y progresión con semilla fija

Fecha: 2026-10-11. Segundo lote del tramo «IA y partida» de F4, continuación de
`docs/research/f4-ai-match-plan-2026-10-11.md` (en adelante «el plan»). El plan cerró CPU marcador,
RNG y la cadena de escena; este documento convierte lo que ya existe en el repo en el camino ejecutable
más corto para los tres huecos que quedan: **reloj de ronda**, **victoria/derrota** y **progresión con
semilla fija**. Convención de evidencia: rutas y líneas citadas; lo no observado se marca `[INFERENCE]`.

## 0. Instrumental existente (prerrequisito ya cubierto)

Desde el plan, el conductor de versus cambió y **el prerrequisito del lote (CPU + salud forzable) ya está
en el repo**, así que los tres huecos no parten de cero:

- `kofxi::apply_versus_cpu_control` (`recomp/devices/versus_resource_control.h:63-98`): orden `cpu` del
  escenario, marco los luchadores vivos de un lado con el bit `0x200` del descriptor `+0xDC` (quita
  `0x100`), recorriendo la tabla `0x8C217FD0`. Emite `cpu_side_override`.
- `kofxi::apply_versus_point_health` (`versus_resource_control.h:36-61`): orden `health`, escribe la misma
  palabra que el muestreador publica como `health` (`team + 0x150 + point*0x20 + 4`). Emite
  `point_health_override` con el índice `point`.
- `kofxi::apply_versus_resource_control` (`versus_resource_control.h:12-34`): los dos medidores en
  `0x8C27CBDC + side*0x1F8`.
- Escenarios ya escritos: `recomp/scenarios/f4-ai-cpu-side.toml` (P1 quieto, P2 CPU en el frame 60) y
  `recomp/scenarios/f4-teams-tag-ko.toml` (salud 0 en 60 + golpe `b` de P1 en 75).
- `scripts/run_recomp_versus.py` valida los campos `{actions, captures, resource_controls, health, cpu}`
  del TOML; `health` y `cpu` ya son legales.
- Medición del diagnóstico CPU: `artifacts/versus/cpu-test/` — el evento `cpu_side_override` sale en
  `fight_frame 60` con `fighters:3` (`artifacts/versus/cpu-test/events.ndjson`, línea 263), y P2 actúa y se
  mueve solo (acciones 4/5/6/187/196, x de 817 a 928; hecho ya verificado en el encargo de este documento).

Dos muestreadores distintos, con observables distintos — conviene no confundirlos:

| emisor | escenario | evento | campos útiles |
|---|---|---|---|
| conductor versus | `sample` (`versus.cpp:292-303`) | `kind:"sample"` | `fight_frame`, `cycles`, `interrupts`, `players[].{object,char_id,point,leader,actionID,x,y,health,stun,guard,held}`, `objects[].descriptor` (bit `0x200`=CPU, `0x100`=jugador) |
| sonda arcade | `frame` (`versus.cpp:371-395`) | `kind:"frame"` | `scene` (long `0x27CB64`), `scene_counter` (`0x27CB90`), `clock_real` (`0x27CB78`), `timeover` (bit `0x00040000` de `0x8C35BF24`), `result{side_bits,rank,gate}` (`0x8C27CA8A`, `0x8C27CA9C`, `0x8C369E19`), `fighters[].health` (team+`0x150`+slot*`0x20`+4), `actors[]` (descriptor, `health` signed16, `state_timer`=`+0x29C`); desde el 19-oct-2026, `sel_phase`/`order_phase` y `teams[]` (mismos campos que `flycast_ref_log.py`: `point`, líder, tabla de orden, tres miembros y contadores) |

> La sonda arcade creció el 19-oct-2026 con `sel_phase`, `order_phase` y `teams[]`
> para EQ-01 (ver [eq01-recomp-side-2026-10-19.md](runtime/eq01-recomp-side-2026-10-19.md)).

Clave: **el `sample` de versus NO lleva `scene` ni `scene_counter`**; solo el `frame` de arcade los lleva.

---

## 1. Reloj de ronda (round clock)

### 1.1 Qué queda descartado
- El trío TMU `0x8C021DFE`/`0x8C021E08`/`0x8C021E0E` (`decomp/kofxi/src/timer.c`, `docs/decomp/kofxi/timer.md`)
  es la **base de tiempo del binario** (`~TCNT0`, con ~60 call sites), no el reloj de ronda.
- El `state_timer` de animación (`off+0x29C`) está **prohibido** por el repo como reloj de ronda
  (`docs/research/runtime/f4-arcade-progression-boundaries-2026-10-10.md:18`;
  `docs/research/runtime/f5-arcade-progression-2026-10-11.json`, límite «Actor state_timer is not assumed to be
  the round clock»).
- El `scene_counter` que **sí** muestrea la sonda (`0x27CB90`) **no es el reloj**: se leyó 0 en todas las
  muestras inspeccionadas de las dos capturas (frames 991→3993 y 19977 en
  `artifacts/arcade-runs/20261010T020041.480546Z/events.ndjson`; frames 1041, 1044 (cambio de escena) y 3989
  en `.../20261010T140935.195789Z/events.ndjson`), y un grep de `"scene":50463491,"scene_counter":[1-9]`
  sobre los primeros 4 MB no encuentra ninguno. `0x27CB90` es el **contador de escena/transición** que
  decrementa `0x8C0CB596` (`docs/research/runtime/scene-scheduler-2026-09-23.md:19-22`), no un reloj per-frame.

### 1.2 Dónde está el candidato (direcciones ya en el repo)
El repo ya tiene direcciones de reloj de ronda, verificadas contra el juego real por la herramienta de
training (`refill.py`, originalmente `kofxi_training_lua/kofxi.cht`), pero **la sonda de recomp no las lee**:

| dirección | valor | evidencia |
|---|---|---|
| `0x8C131E2C` | timer de ronda, se escribe `99`, decrementa 99→0 | `scripts/kofxi/sweep_dbgmenu_flags.py:52-54` (`TIMER_ADDRS = [0x131E2C, 0x27CB78, 0x27CB7E]`, `TIMER_VAL = 99`); `docs/research/kofxi_debug_menu.md:212-214`; `docs/plans/plan_debugging_runtime.md:1655` |
| `0x8C27CB78` | mirror del timer | idem |
| `0x8C27CB7E` | mirror del timer | idem; `scripts/frame_wait.py:23-27` lo describe como «timer de ronda `0x8C131E2C`, decrementa de forma estable» (byte; cadencia real sin determinar) |

Nota de contexto: `0x8C27CB78`/`0x27CB7E` viven en el mismo bloque de estado que `0x8C27CB64`
(escena) y `0x8C27CB90` (contador), y `0x8C27CB94` (flags), que son justo los dos words que la sonda ya
muestrea — el reloj estaría a `+0x14`/`+0x1A` del word de escena.

Otras pistas de la misma zona, ya nombradas en el repo:
- Par PS2 `0x8C0CAEE0` con cadenas `HPBAR`/`POWBAR`/`**TIMER**` (`docs/decomp/kofxi/ps2_pairs.json:3563-3582`):
  tarea de HUD que dibuja vida/super/**reloj**; candidata natural del **consumidor** del reloj `[INFERENCE]`.
  La misma entrada trae `1P INFO`/`1P TELOP`/`2P INFO`/`HitCombo`.
- `g_dbgmenu_flags = 0x8C35AB38` bits `Time Stop 0x10`, `Time Down 0x20`, `Time Over 0x40`
  (`docs/research/kofxi_debug_menu.md:76-78`): flags de debug con semántica de tiempo; servirían para
  confirmar el reloj en vivo (los bits están en el mapa, su lector no).
- Timeout de escena de attract `0x8C0EA2C4` (espera a `0x0E10`≈3600 ticks): es un timeout de escena, **no**
  el reloj de ronda (`docs/research/runtime/scene-scheduler-2026-09-23.md:123-126`).

### 1.3 Prueba concreta (sin emulador, sin build nuevo)
Los keyframes de arcade son dumps de **RAM completa (16 MiB)** en cada borde de escena más cada 3600
frames (`versus.cpp:448-455`, `dump(... DcMemory::kRamSize)`), y la dirección guest mapea al offset
`addr & 0xFFFFFF`. Las dos capturas ya los tienen en los bordes de pelea:
`.../20261010T020041.480546Z/keyframe-{0000001044,0000005870,000006786,000012792,000013702,000019570,000020653,000026992,000028290}.ram`
y `.../20261010T140935.195789Z/keyframe-{0000001146,0000007385,000008678,000013318}.ram`.

1. **Lectura estática (prueba mínima, ~segundos):** leer los bytes en los offsets `0x131E2C`,
   `0x27CB78`, `0x27CB7E` de cada dump y tabularlos contra el frame. Predicción: ~99 al **entrar** a combate
   (frames 1044, 6786, 13702, 20653, 28290; y 1146, 8678) y ~0 (o reinicio a 99) en el **paso a la escena
   `0x0308`** (5870, 12792, 19570, 26992; y 7385). Si los tres valores no se mueven de 99 durante toda la
   captura, las direcciones del cheat no mapean al reloj de este build y hay que localizarlo de nuevo.
2. **Por frame (diferencial de conducta):** añadir tres lecturas (byte) al evento `frame`/`sample` —o un
   campo `timer` en el `sample` de versus— y re-ejecutar `f4-ai-cpu-side`; el observable es la secuencia del
   reloj frame a frame, comparable base (línea traducida) vs candidato C como el resto de la matriz.
3. **Localizar el consumidor (sin código):** una corrida con
   `KOFXI_UNI_READ_RANGE="8c131e2c:8c131e30"` (`recomp/devices/uni_probe.cpp:232-247`) registra con su PC
   cada lectura de rango; repetir con `"8c27cb78:8c27cb80"`. La pista de HUD `0x8C0CAEE0` (TIMER) es la
   hipótesis a comprobar como lector. (El rango es único por corrida.)

### 1.4 Resultado de la prueba estática (2026-10-18)

Hecha sobre los keyframes existentes, sin runtime:
`0x8C27CB78` muestra **99 en los resets** (14400, 28800);
`0x8C131E2C` y `0x8C27CB7E` se mueven con el reloj pero pueden leerse 0 en el
mismo keyframe; `0x8C27CB90` sigue 0. El candidato del cheat mapea al reloj de
este build. La traza de lecturas identifica además al consumidor principal:
`fn_8c0e5198` (llamado desde `fn_8c0e4e98`, 419 lecturas) devuelve 0..4 según
umbrales 50/40/30/20, consistente con el HUD. El update está en
`fn_8c0a7964`: `0x8C27CB78--`, clamp 99, y si queda negativo pone
`0x8C35BF24 |= 0x00040000` (timeover). `fn_8c0cb596` consume ese bit, pone
`0x00010000` y llama `fn_8c0a2060(295,0)`; la política de escena ya está
cerrada en §2.3. Tabla completa y reproducción:
[`f4-round-clock-keyframes-2026-10-18.md`](runtime/f4-round-clock-keyframes-2026-10-18.md).

---

## 2. Victoria / derrota

### 2.1 Qué valores de escena corresponden al fin de pelea
El índice `docs/research/runtime/f5-arcade-progression-2026-10-11.json` (producido por
`scripts/study_recomp_arcade_progression.py`) da los segmentos con `scene_word_27cb64` = word actual en
`0x8C27CB64` (el word contiguo es el anterior, lo escribe `0x8C0950CC`):

| escena raw | word `0x27CB64` | lectura |
|---|---|---|
| 50463491 (`0x03020303`) | `0x0303` | **combate** (tramos largos 1044-5869, 6786-12791, 13702-19569, 20653-26991, 28290-33445) |
| 50529032 (`0x03030308`) | `0x0308` | **primera escena tras cada combate** (5870, 12792, 19570, 26992; y 7385, 13318, con el que **terminan** las dos capturas) |
| 50856706/50856711/50856714/50987778/50791170 | `0x0302`/`0x0307`/`0x030A`/`0x0302`/`0x0302` | escenas cortas entre el fin de combate y el siguiente (6238, 13056, 19845, 27276, 27758) |
| 50397954 (`0x03010302`) | `0x0302` | pantalla de carga/menú (485-1043), comparte word con el reciclado post-combate |

Lectura más corta y soportada: **el combate es `0x0303`; el fin de combate es el paso a `0x0308`**, y el
reciclado a `0x0302` es la pantalla de carga del siguiente rival. Ambas capturas **mueren en `0x0308`**
(13703 y 33445), es decir, sin llegar a la escena de resultado del combate.

### 2.2 El observable que ya muestrea el conductor
- **Versus**, evento `sample`: `players[].point` (=`team+3`, el miembro activo), `players[].char_id` y
  `object` (cambian al entrar el siguiente miembro: `fighter_identity_changes` en el índice),
  `players[].health`, `players[].actionID`, `players[].leader`; `objects[].descriptor` (bit `0x200`=CPU).
  El `point_health_override` auditado imprime `point`, `address`, `before`, `after`. El sample
  incluye además `result{side_bits,rank,gate}` = `0x27CA8A`, `0x27CA9C`, `0x369E19`, los tres
  bytes que lee el router de resultado, y `counters[]` con los cuatro contadores
  `0x27CBA4 + lado*0x1F8 + 0x20..0x26` que lee `fn_8c0cef3c`.
- **Arcade**, evento `frame`: `scene` (`0x27CB64`), `scene_counter` (`0x27CB90`), `fighters[].health`
  (`team+0x150+slot*0x20+4`) y `actors[].health` (signed16) + `descriptor`. También trae
  `result{side_bits,rank,gate}` y `counters[]` con los mismos cuatro campos del clasificador.

**Estado actual: la rama de resultado ya está medida en arcade** (15 octubre 2026,
`runtime/f4-arcade-defeat-branch-2026-10-15.md` §0):

| desenlace | cadena de escenas |
|---|---|
| victoria (KO del equipo rival) | `0x0308 → 0x030A → 0x0302 → 0x0303` |
| derrota (KO propio o tiempo) | `0x0308 → 0x030C → 0x0304 → 0x0306 → 0x0005 → 0x0103 → … → 0x0102` |

La distinción se hace con `0x8C27CA8A & 3`: en las tres derrotas ese word vale 1 y
el router toma `0x030C`; en la victoria no. El **empate a 112 con timeover**
(corrida D de `runtime/f4-arcade-defeat-branch-2026-10-15.md`) toma la misma
cadena de derrota, no la de victoria: con salud igual, P1 no recibe la victoria.
El encadenamiento de los tres KOs
ya está medido (§2.5, versus llega a `0x0302`). Versus usa esa pantalla genérica
para **ambos** desenlaces (§2.6), así que no recorre `0x030A` ni `0x030C`; esas
variantes son de arcade. Lo que sigue abierto son las etiquetas semánticas de
los contadores, no la cadena de escenas.

### 2.3 Productores candidatos (ya nombrados en el repo)
La **cadena de escenas** está recuperada (§2.2); lo que faltaba era el código que
la elige, y las secciones siguientes lo atribuyen. Nombres ya en el material: transición `0x8C0950CC`, selector
`0x8C0CD84C`/dispatcher `0x8C0CD9C4` (`docs/research/runtime/f4-scene-transition-word-2026-10-10.md`),
gate de combate `0x8C0CB790`/`0x8C0CB978`/`0x8C0CBA64`, `0x8C0CB596` («TimeOver»),
y los candidatos de ruta de KO `0x8C07FC16` y `0x8C0BD39E` (el plan, §5.2-5.3).

Inspección estática (2026-10-18): `fn_8c0950cc` recibe el word de escena en
`r4`. Los seis wrappers pasan constantes:

| wrapper | escena |
|---|---:|
| `fn_8c0661bc` | `0x030A` |
| `fn_8c06625c` | `0x030A` |
| `fn_8c0668e4` | `0x0300` |
| `fn_8c0669ee` | `0x0301` |
| `fn_8c0698a8` | `0x0104` |
| `fn_8c0699bc` | `0x0302` |

Ninguno pasa `0x0303` (combate) ni `0x0308` (fin de combate). Esos words deben
venir del selector/scheduler `0x8C0CD84C`/`0x8C0CD9C4`, no de estos wrappers.

La política de escena **en arcade** queda cerrada con el mapa de abajo: victoria =
`0x030A`/`0x0307` → `0x0302` → `0x0303`; derrota = `0x030C` (código 7) →
`0x0304` (código 3) → `0x0306` (código 4). El gate de derrota es
`0x8C27CA8A & 3 != 0`. Versus no usa estas variantes: va de `0x0308` a `0x0302`
para victoria y derrota (§2.6).

Estructura del scheduler: `fn_8c0cd9c4` llama a `fn_8c0cd84c` para obtener un
código 0..7 y despacha:

| código | handler | escena escrita |
|---:|---|---:|
| 0 | `0x8C0CA038` | **`0x0303`** (combate) |
| 1 | `0x8C0D1D60` | **`0x0308`** (post-combate) |
| 2 | ruta de timer/flags | — |
| 3 | `0x8C0D3754` | `0x0304` |
| 4 | `0x8C0D73F8` | `0x0306` |
| 5 | `0x8C0D1D60` | **`0x0308`** |
| 6 | `0x8C0E9B0C` | `0x0307`, además `0x8C27CA9C = 13` |
| 7 | `0x8C0EAD2C` | `0x030C` |

El código 0 es combate (`0x0303`) y 1/5 es el paso a post-combate (`0x0308`).
**Corrección:** el código 6 **sí** es una rama de resultado. Escribe `0x0307` y
F5 §6 midió la secuencia `0x0307 → 0x0302` como pantalla de **victoria + frase**
(escena raw `50791170 = 0x0307_0302`). La otra pantalla de victoria va
`0x030A → 0x0302` (raw `50987778`); `0x030A` lo escriben `fn_8c0661bc` y
`fn_8c06625c`. Es decir, hay **dos ramas de victoria**; la derrota sigue sin
medirse.

### 2.3.1 Clasificador de resultado

`fn_8c0cdb98` llama a `fn_8c0cef3c(slot)` con el lado activo (0/1). El
clasificador usa la base `0x8C27CBA4 + slot*504` y devuelve:

| retorno | condición observada | destino |
|---:|---|---|
| 2 | `word+0x22 >= 2`, `word+0x24 == 0`, `word+0x26 == 0`, timer `0x8C27CB80 <= 10800`, byte `0x8C27CB72+slot != 0` | `0x8C27CA9C = 2`, callback `0x8C06625C` (`0x030A`) |
| 1 | `word+0x22 >= 1`, timer `<= 10800`, byte `== 0` | `0x8C27CA9C = 1`, callback `0x8C06625C` |
| 4 / 5 | `word+0x22 + word+0x20 >= 6`, `+0x24 == 0`, `+0x26 == 0`; paridad de `fn_8c0fc8b8()` decide | `0x8C27CA9C = 4/5`, callback `0x8C06625C` |
| 3 | resto | `0x8C27CA9C = 3`, callback `0x8C06625C` |
| 0 | sin rama que lo fije | callback `0x8C0699BC` → escena `0x0302` |

Los campos `+0x20/+0x22/+0x24/+0x26` son contadores de ronda/estado.
`+0x24`/`+0x26` quedan etiquetados abajo (slot designado vs otros); `+0x20` y
`+0x22` siguen abiertos. La consecuencia sí es concreta:
**1..5 = rama de victoria** (`0x030A`), **0 = rama por defecto**
(`0x0302`). El lado clasificado es el slot 0 si `fn_8c0a3af0() & 1`, y el slot
1 en caso contrario.

Medición con el replay de arcade (`artifacts/arcade-runs/counter-trace/`, tres
combates, 21 000 frames):

| lado | contador | transiciones observadas |
|---|---|---|
| P1 | `+0x20` | `0 → 1` (2699), `1 → 2` (19073) |
| P1 | `+0x22` | 0 todo el replay |
| P2 | `+0x24` | `0 → 1` (2699), `1 → 2` (11069), `2 → 3` (18214) |
| P2 | `+0x26` | `0 → 1` (3946), `1 → 2` (5495), `2 → 3` (9217), `3 → 4` (12287), `4 → 5` (17370), `5 → 6` (19073) |

`+0x24` sube una vez por combate y `+0x26` dos veces por combate; `+0x20` sube
en los combates 1 y 3. Cada subida coincide con un actor de P2 alcanzando el
centinela `65535`: los **nueve KOs** del replay se reparten 3 en `+0x24` y 6 en
`+0x26` según el slot designado por `b1` (3 del slot designado, 6 de los otros). Al cierre del combate 3 el `rank`
pasa a **3** (19844), que es el código por defecto, no una variante 1/2/4/5.
Con esto `+0x24`/`+0x26` quedan etiquetados (slot designado por `b1` vs otros).
`+0x20` lo escribe `fn_8c0958a0` en `base+28+2*byte[base+43]`; el índice
`base+43` (`0x2B`, expuesto como `b2b`) varía 0..3. En el KO de 2698 vale 2 y
el store va a `+0x20`; con 1/0 escribiría `+0x1E`/`+0x1C` (no observados en el
watch). El valor 3 **sí aparece** (p. ej. 4463), pero no se observó un
incremento de `+0x22`: puede que `fn_8c0958a0` no se invoque mientras vale 3.
La etiqueta semántica del índice sigue abierta; lo medido es la fórmula y el
destino. En los nueve KOs del replay completo
(`artifacts/arcade-runs/counter-b2b-full/`), `b2b` de P1 vale 2 solo en 2698 y
19072, que son exactamente los dos incrementos de `+0x20`; los otros KOs
ocurren con `b2b` 0/1. No se identifica una regla simple con el slot del KO.
El watch persistente sobre `base+0x2B` (3000 frames,
`artifacts/arcade-runs/b2b-watch/`) sí localizó el escritor: `fn_8c075974`
(`0x8C075974..0x8C075A22`; PCs `0x8C0759B6`/`0x8C0759D2`/`0x8C0759EE`), que escribe explícitamente 0, 1
y 2 en `base+0x2B` tras calcular el lado desde los bits 2-3 del descriptor del
objeto. El watch lo ve alternar en 1932/1968/1993/2102/2615/2698/2839. El
valor se elige por tramos de un byte de estado: `0/16/32/48 → 0`, `64 → 1`,
`80 → 2`, `96 → 3` (`0x8C0759B6`/`0x8C0759D2`/`0x8C0759EE`/`0x8C075A16`). El
byte fuente se lee de `actor+1004` (`0x3EC`) en `fn_8c075974`.

**El byte es la clase de contexto del descriptor (no un timer ni un rango).**
Los cuatro escritores de 8 bits quedan atribuidos: `fn_8c06e3a8`
(`0x8C06E6D8`/`0x8C06E734`) y `fn_8c06e788` (`0x8C06EA30`/`0x8C06EABA`)
llaman a `fn_8c0b6388` con `(word[actor+0xEA], byte[actor+0xF7],
word[actor+0xEC])` y guardan el retorno en `actor+0x3EC`; `fn_8c06eae4` copia
el byte de otro actor cuando `word[actor+0x4A0] & 0x20`, y `fn_8c06eddc` lo
pone a 0. `fn_8c0b6388` es `uni_descriptor_context_classify`
(`docs/research/animation/uni-ghidra-mapping-2026-09-21.md`): resuelve la fila
del descriptor y devuelve una de las 16 entradas de la tabla `0x8C111630`, que
solo contiene `0x00/0x10/0x20/0x30/0x40/0x50/0x60` (más colapsos a
`0x00`/`0x10`). Por tanto `actor+0x3EC` es una **clasificación estática de la
acción/contexto**, cacheada por actor.

Correlación en el replay de versus (`artifacts/versus/ko-chain/`, 7321
muestras de `objects[]` con `ram_hex`, 134 tuplas `(char_id, actionID,
byte[0xF7])`): la clase es **determinista por tupla** (ninguna tupla con dos
valores) y depende de `(action, byte[0xF7])`, no del tiempo; en la muestra solo
aparecen `0x00` (acciones 0/1/87 y objetos de efecto), `0x10`
(76/77/300/322/400) y `0x20` (95/176).

Con eso, `b2b` queda como **bucket grueso de la clase**: 0 para clase `≤0x30`,
1/2/3 para `0x40/0x50/0x60`. No es un nivel ni un rango del jugador.
`fn_8c095918` deriva de la misma clase un índice 0..11 en la tabla de
`base+0x15C` (dos entradas por tramo; par/impar según `word[actor+0x4EA] & 3`),
y `fn_8c0958a0` escribe `base+28+2*b2b`, de modo que `base+0x1C/0x1E/0x20/0x22`
son los cuatro buckets de `b2b`. Sigue abierto solo el **significado de
gameplay de cada clase** (ya marcado como abierto en la nota de UNI); la
etiqueta del byte y la fórmula de `b2b` quedan cerradas. La evidencia confirma
la **recodificación exacta** de ese byte (tabla de arriba); `b2b` no es un
índice de orden ni un contador incremental.

Atribución estática del reparto: el escritor es `fn_8c0958d4(side, slot)`
(`0x8C0958D4..0x8C095910`). Calcula `base = 0x8C27CBA4 + side*504` y:

- si el byte `base+1` **es igual** a `slot`, incrementa `+0x24`;
- si no, incrementa `+0x26`.

El único llamador directo es `fn_8c076f60` (`0x8C076F60..0x8C0770D8`): deriva `side`
de los bits 2-3 y `slot` de los bits 4-5 de un campo del objeto en `+220`, y
llama al escritor tras el evento de KO. Por tanto `+0x24`/`+0x26` no son dos
contadores independientes: son el **reparto match/no-match contra `base+1`**.
**Verificado** por el replay completo (`artifacts/arcade-runs/counter-b1/`): `base+1`
es el **slot designado** contra el que compara el escritor, y la alineación con
los nueve KOs es exacta:

| combate | `b1` de P2 | KO de P2 y rama |
|---|---|---|
| 1 | 2 | slot 2 → `+0x24`; slot 0 → `+0x26`; slot 1 → `+0x26` |
| 2 | 2 | slot 0 → `+0x26`; slot 2 → `+0x24`; slot 1 → `+0x26` |
| 3 | 0 | slot 1 → `+0x26`; slot 0 → `+0x24`; slot 2 → `+0x26` |

Es decir, `+0x24` cuenta los KOs del **slot designado por `b1`** y `+0x26` los
de los otros slots. `b1` cambia en 660/691, 6238, 13056/13231 y 20078.
**Confirmado:** al anular los inputs de la ventana de orden 500–1040
(`artifacts/arcade-runs/order-noinput/`), `b1` de P1 pasa de **1 a 0** y el de
P2 sigue en 2. Por tanto `b1` lo fija la **selección de orden**. Subventanas
separadas (500–700, 700–900, 900–1040) mantienen `b1=1`; solo el cero de toda
la ventana lo baja a 0. Ventanas únicas de ±2 alrededor de 500/560/740/800/900/
1040 no bastan (`b1=0` en las seis), ni los pares (500,1040), (500,900),
(560,1040), (740,1040): la selección requiere una **secuencia más larga**, no
un press aislado ni un par. Prefijos: 660/680/685 dan `b1=0`; 690/700 dan
`b1=1`. El input decisivo es el **hold de Start** (`0x08`, bit 3 según
`BITS` en `scripts/run_recomp_versus.py`) desde **659 hasta 690 = 32 frames**
exactos; 660–690 (31 frames) no basta. Mantener Start confirma el orden y fija
`b1`. **Solo el hold de 32 frames, sin presecuencia, ya fija `b1=1`**
(`artifacts/arcade-runs/order-start32-only/`); sin Start, `b1=0`. Por tanto
`b1=1` es el **orden por defecto confirmado**. Añadir left/right/up/down o A/B/C/X/Y antes del Start
(500–510 o 620–630) deja `b1=0`; la navegación no es “un input + Start” simple. El mapeo exacto sigue abierto.
El candidato de escritura sigue siendo `fn_8c06b1e0` (`libc_smod(...,3)`, task
callback `0x8C1106D8`/`0x8C1106E8`); el mapeo botón→slot exacto queda abierto.

Verificación dinámica con el watch persistente (`artifacts/arcade-runs/counter-watch2/`,
7000 frames): 13 escrituras capturadas. Los PCs relevantes son:

| PC | función | escritura |
|---:|---|---|
| `0x8C0958C4` | `fn_8c0958a0` | `base+28+2*byte[base+43]`; en el evento `byte=2`, o sea `+0x20` |
| `0x8C0958FA` | `fn_8c0958d4` | rama `+0x24`; capturada en 2698 (`base P2+0x24`, 0 → 1) |
| `0x8C095908` | `fn_8c0958d4` | rama `+0x26` (capturada en 3945 y 5494) |

`base+1/+2/+3` los escriben `fn_8c06b1e0`, `fn_8c0ca2cc`, `fn_8c069cb8` y
`fn_8c075778`; por eso `base+1` no es un valor fijo de inicialización.

Nota de método: la traza anterior escribía en
`KOFXI_UNI_PROBE_DIR/events.ndjson` (`/tmp/probe-watch/`) y se perdió al
reiniciar; la de esta ventana está dentro de `artifacts/`.

El mismo byte `0x8C27CA9C` tiene otras variantes ya enlazadas:

| valor | callback | escena |
|---:|---|---:|
| 1..5 | `0x8C06625C` | `0x030A` |
| 13 | `0x8C0E9B0C` | `0x0307` |
| 14 | `0x8C0E9CD4` | `0x0307` |
| 15 | `0x8C0E9E9C` | `0x0307` |
| 16 | `0x8C0EA880` | `0x0307` |
| 0 | `0x8C0699BC` | `0x0302` |

Es decir, `0x0307` es la escena genérica de resultado/variante y `0x030A` la
otra rama de victoria; `0x0302` es la salida por defecto.

El mismo dispatcher compara el word de escena con `781/782/783`
(`0x030D/0x030E/0x030F`): `781` → callback `0x8C0699BC` (`0x0302`), `782` →
`0x8C0669EE`, y `783` → si `0x8C27CB66 == 0x0308` sigue a las variantes; si
no, al código 4 (`0x0306`).

El handler de `0x0308`, `fn_8c0d1d60`, es **setup**, no decisión:
limpia `0x8C3695D0`, `0x8C3695D4`, `0x8C3695D5`, escribe `150` en
`0x8C3695D2` y lanza una tarea con `fn_8c079918` (`r4=0x8C0D1F20`,
`r5=0x8C111F44`, `r6=9`, `r7=4`). El ganador debe decidirse antes de entrar
a `0x0308`, no dentro de este handler.

La entrada del selector está más acotada: `fn_8c0a39c8` devuelve una **máscara
de 4 bits** con los slots cuyo byte en `0x8C27CBAE + slot*504` vale `2`;
`fn_8c0cd84c` recorre esa máscara contra `0x8C27CB5D` y `0x8C35BF24` para
elegir el código 0..7. `fn_8c0a3af0` es el otro helper de estado.

Condiciones observadas en las ramas:

| código | condición |
|---:|---|
| 6 | `bitmask != 0`, `fn_8c0a3b50()==0`, `0x8C27CA9C==7` |
| 2 | `bitmask == 0`, `fn_8c0a3af0() != 0` |
| 7 / 4 | `bitmask == 0`, `fn_8c0a3af0()==0`; `0x8C27CA8A & 3` decide 7 vs 4 |
| 1 | resto de las ramas con `bitmask != 0` |

`fn_8c0a3b50` detalla la comparación de máscaras:

- `mascara1 = fn_8c0a39c8() & 3` (slots con `0x8C27CBAE+slot*504 == 2`).
- `mascara2 = fn_8c0a3af0() & 3` (bit 0 de `0x8C27CBAA+slot*504`).
- devuelve **2** si `mascara2 == 0`, **1** si las máscaras se cruzan, **0** si
  no.

Por tanto el código 6 = `mascara2 != 0`, sin intersección, y
`0x8C27CA9C == 7`; el código 1 cubre la intersección. El código 6 sigue siendo
el candidato a cierre/resultado; las etiquetas de 7/4 y 1 no están confirmadas.

### 2.4 Prueba concreta
1. **KO forzado: el relevo sí ocurre; la escena no cambia con un solo miembro.** La variante
   con `health=1` en el frame 60 y golpe `b` en el 75 (`recomp/scenarios/f4-teams-tag-ko-health1.toml`,
   `artifacts/versus/ko-health1-obj/`, con `KOFXI_VERSUS_SAMPLE_OBJECTS=1`) muestra el
   relevo real en `objects[]`: Oswald (`char_id 1`) cae en el 84 y entra el objeto de
   transición `char_id 48`; en el 200-290 el miembro activo es **Terry (`char_id 6`,
   acción 0, slot 1)**. El muestreo de jugador, en cambio, deja `point=0` y
   `char_id=255`: es el campo obsoleto que advierte `f4-teams-rules-2026-10-11.md:§6`.
   La escena sigue en `0x0303` en 300/1200 frames porque **solo cayó uno de los tres
   miembros**; el resultado requiere agotar el equipo. El control `health` apunta a
   `team+3`, que ya está obsoleto tras el primer relevo, así que encadenar overrides
   no alcanza al siguiente miembro: hace falta dirigir la salud por objeto/slot o dejar
   que el combate siga hasta el KO de los tres.
2. **Con CPU (para que el rival actúe):** añadir `[[cpu]] player=2 at=N` al mismo escenario (`f4-ai-cpu-side`
   ya demuestra que la IA decide) y confirmar que el `point` de P2 avanza igual con IA que en el control.
3. **Anotar el valor de resultado:** al alcanzar el cierre por KO en arcade —replay `--replay
   artifacts/arcade-runs/20261010T140935.195789Z` no vale porque no hay KO; usar el versus con el cierre
   forzado— registrar el word `0x27CB64` de la escena nueva; el sample de versus ya trae `scene`
   (p. ej. `50529032` en el cierre de §2.5), además de `objects[]` con
   `KOFXI_VERSUS_SAMPLE_OBJECTS=1`.
4. **Diferencial C:** activar los candidatos `0x8C0CB596`/`0x8C0CB790`/`0x8C0950CC` y exigir mismo frame de
   resolución, mismo ganador y misma escena posterior (base vs candidato), como pide
   `f4-ai-match-plan-2026-10-11.md:§9`.

### 2.5 Cadena de tres KOs: el cierre ya se alcanza en versus (18 octubre 2026)

Con `recomp/scenarios/f4-teams-tag-ko-chain.toml` y los tres slots de P2 en salud 1 (`health` para el slot 0 en el frame 59 y dos
`resource_controls` para los slots 1/2 en 60/61; direcciones `0x8C27CCC8`/`0x8C27CCE8`
con el offset de lado que aplica el control) y P1 avanzando mientras golpea con `b`,
la corrida `artifacts/versus/ko-chain2/` (1200 frames, `KOFXI_VERSUS_SAMPLE_OBJECTS=1`)
recorre el equipo entero:

| frame | miembro activo | lectura |
|---:|---|---|
| 195 | Terry (`char_id 6`, slot 1) | Oswald cayó; entra el segundo |
| 420 | Ryo (`char_id 9`, slot 2) | Terry cayó; entra el tercero |
| 459 | Ryo, acción 322 | el tercer miembro cae |
| 966 | — | no quedan objetos vivos |
| **991** | **escena `50529032` (`0x0308`)** | **cierre de combate alcanzado** |
| **1533** | **escena `50856706` (word `0x0302`)** | **pantalla de resultado**; se queda hasta 2400 |

La corrida de 2400 frames (`artifacts/versus/ko-chain3/`) recorre
`0x0303 → 0x0308 → 0x0302`. En esta corrida **no** aparece `0x030A`: el
resultado salta directo a `0x0302`, la misma pantalla final del flujo de arcade,
pero sin la escena intermedia de victoria/frase. Es el primer recorrido de versus
que llega a la pantalla de resultado.

### 2.6 Derrota en versus: pantalla genérica, no la cadena de arcade

La corrida simétrica (`recomp/scenarios/f4-teams-tag-defeat-chain.toml`,
`artifacts/versus/defeat-chain/`, P1 con los tres slots en salud 1 y P2
avanzando/golpeando) agota el equipo propio:

| frame | lectura |
|---:|---|
| 78 / 228 / 378 | caen Ash (`char_id 0`), Oswald (`1`) y Shen-woo (`2`) |
| 898 | no quedan objetos vivos |
| **923** | **`0x0308`** |
| **1465** | **`0x0302`** |

No aparecen `0x030C`, `0x0304` ni `0x0306`. Es decir, la cadena de derrota de
arcade (`f4-arcade-defeat-branch-2026-10-15.md`) **no se ejerce en versus**:
este modo usa la pantalla genérica `0x0302` para ambos desenlaces. La cadena
`0x030C → 0x0304 → 0x0306` queda como comportamiento medido del modo arcade, no
como una ruta que el versus reproduzca.

El motivo queda medido con los campos `result` y `counters` del sample: en las
dos corridas (victoria `artifacts/versus/ko-chain-counters/` y derrota
`artifacts/versus/defeat-chain-counters/`) los tres bytes se quedan en
`side_bits=0, rank=0, gate=127` durante todo el combate. Los cuatro contadores
`counters[]` (`+0x20..+0x26`) también quedan en **0** en los dos lados y en los
dos desenlaces. Con `rank=0`, el dispatcher toma el callback por defecto
`0x8C0699BC`, que escribe `0x0302`. En arcade, la victoria medida deja `rank=3`
y la derrota pone `side_bits` con el bit del lado; ésos son los valores que
versus no produce. La consecuencia de método es que **versus no alimenta el
clasificador**: sus contadores no sirven para etiquetarlos; eso requiere una
traza del modo arcade.

---

## 3. Progresión con semilla fija

### 3.1 Cómo se siembran hoy las corridas
- **Versus:** el TOML admite `seed` (por defecto 1) y `scripts/run_recomp_versus.py` lo pasa a
  `--rtc-seed` (parseo `seed = integer(args.seed if args.seed is not None else cfg.get('seed', 1) ...)`;
  `command += [..., '--rtc-seed', str(seed), ...]`; el `seed` queda en `scenario.json`).
- **Arcade:** `session.json` es la fuente. Al grabar guarda `seed` (1), `binary_sha256`, ROM SHA-256, la
  flash inicial; al reproducir (`scripts/run_recomp_arcade.py`, rama `--replay`) toma los inputs de
  `inputs.csv`, **rechaza un `--seed` distinto** del grabado, y verifica SHA de binario, ROM y flash inicial.
- El `seed` de `--rtc-seed` fija el **reloj AICA** (`third_party/dream-recomp/docs/runtime/boot/boot_main.cpp`),
  del que depende la reproducibilidad observada.
- **Camino de siembra identificado:** `fn_8c05b18c` llama a `timer_get_ticks` (`0x8C021DFE`), pasa su
  retorno a `fn_8c0fc970` (`srand`) y este escribe `0x8C1327EC` (semilla observada 513730). La semilla
  deriva del timer/RTC; `--rtc-seed` la fija indirectamente. No existe un `--rng-seed` separado.

### 3.2 Evidencia de reproducción ya presente
`artifacts/arcade-runs/20261010T150730.918931Z/session.json` es un **replay** (`mode:"replay"`) de
`20261010T140935.195789Z`, con el **mismo seed 1** y **13704 frames**, terminado en `complete`. Cotejo puntual:
la muestra del frame 3989 coincide byte a byte entre original y replay (`pc 2349325624`, `pr 2349321904`,
`cycles 13310608892`, mismo vector `r`) — es evidencia de que el replay reproduce la corrida grabada, aunque
el binario del replay tenía otro SHA (`92421b5...` frente a `49cd19f...`), o sea se ejecutó con
`--allow-binary-mismatch` [INFERENCE por la única ruta del script que lo permite].

Verificación 2026-10-18: dos replays de la captura original con el mismo seed (1), 3000 frames,
producen `events.ndjson` **idénticos** (SHA-256 `ab1668294ca564381a6cbc2e245ab93be08547ce3d39df80944c01093310b885`;
`artifacts/arcade-runs/seed-a/` y `seed-b/`). Confirma que el replay es determinista con el mismo
binario/inputs/seed. Además, el camino de siembra queda identificado: en el frame 40,
`fn_8c05b18c` llama a `timer_get_ticks` (`0x8C021DFE`), pasa su retorno a
`fn_8c0fc970` (`srand`) y este escribe `0x8C1327EC` (semilla 513730). Es una
semilla **derivada del timer/RTC**, no un control RNG separado; `--rtc-seed` la
fija indirectamente.

### 3.3 Prueba concreta
1. **End-to-end con el instrumental actual:**
   ```sh
   python3 scripts/run_recomp_arcade.py --replay artifacts/arcade-runs/20261010T140935.195789Z \
     --headless --out /tmp/prog-a
   python3 scripts/run_recomp_arcade.py --replay artifacts/arcade-runs/20261010T140935.195789Z \
     --headless --out /tmp/prog-b
   python3 scripts/study_recomp_arcade_progression.py /tmp/prog-a/events.ndjson /tmp/prog-b/events.ndjson \
     --out /tmp/prog-ab.json
   ```
   Criterio: mismo SHA-256 de `events.ndjson` (o, si no, misma lista de segmentos de escena y los mismos 6
   cruces de salud en 3858/5156/6840/10507/11649/12790 de la captura de referencia).
2. **RNG ya identificado (2026-10-18):** `fn_8c05b18c → timer_get_ticks → srand`; la semilla deriva del
   timer/RTC. Si se quisiera una semilla RNG inyectable habría que overridear la llamada a `srand` o el
   retorno de `timer_get_ticks`; no hace falta para la reproducibilidad del replay.
3. **Celda de matriz:** añadir una fila `ia-partida-*` con `mechanic = "IA y partida"`, la instrumentación
   que ya existe para el resto (`instrumentation_env = { KOFXI_VERSUS_SAMPLE_RAM = "1" }`), y ejecutar
   `python3 scripts/run_f4_matrix.py --spec docs/research/runtime/f4-mechanic-matrix-spec.toml`. Hoy ninguna
   fila del lote IA/partida existe (`f4-mechanic-matrix-spec.toml:30,52-55`; `f4-matrix-accepted-2026-10-11.md`).

---

## 4. Lo que sigue sin saberse (lista explícita)

1. **Reloj de ronda:** unidad y cadencia (frames reales ↔ decremento) sin confirmar; sin confirmar que
   `0x8C131E2C` sea el valor que decrementa por ronda en *este* build (las direcciones vienen del cheat de
   training, no de una observación del recomp); consumidor/lector no identificado (candidato `0x8C0CAEE0`
   por las cadenas HUD, `[INFERENCE]`).
2. **Victoria/derrota:** la cadena de escenas y el gate `0x8C27CA8A & 3` están medidos
   (`runtime/f4-arcade-defeat-branch-2026-10-15.md`); el encadenamiento de los tres KOs ya está
   medido (§2.5, `0x0303 → 0x0308 → 0x0302`), y versus usa esa pantalla genérica para victoria y
   derrota (§2.6), sin `0x030A`/`0x030C`. El empate a 112 con timeover ya toma derrota (§2.2);
   queda abierto el desempate fino en otras combinaciones y la etiqueta semántica de
   `0x8C27CA9C` (1..5 / 13..16); no se confirmó si `team+0x5A != 1`
   significa CPU (el diagnóstico CPU usa el descriptor, no ese campo).
3. **Progresión con semilla:** el camino está identificado (`timer_get_ticks → srand`) y la semilla deriva
   del RTC; no hay semilla RNG inyectable. La igualdad «mismo seed → mismo `events.ndjson`» está verificada a
   mano (`seed-a`/`seed-b`, SHA idéntico), pero no automatizada dentro de `scripts/`.
4. **Cuerpos C pendientes** del tramo: `0x8C0CB596`, `0x8C0CB790`, `0x8C0CB978`, `0x8C0CBA64`,
   `0x8C0CA038`, `0x8C0C9FB8`, `0x8C0CA0C8`, `0x8C0669EE`, `0x8C0699BC`, `0x8C06E0F2`, `0x8C0CAEE0`
   (sin `c_source` en `decomp/kofxi/function_manifest_tracker.tsv`), y los candidatos de resultado
   `0x8C07FC16`, `0x8C0BD39E`.

---

## Reproducción de las referencias citadas

```sh
# índice de progresión (ya en docs/research/runtime/)
python3 scripts/study_recomp_arcade_progression.py \
  artifacts/arcade-runs/20261010T020041.480546Z/events.ndjson \
  artifacts/arcade-runs/20261010T140935.195789Z/events.ndjson \
  --out docs/research/runtime/f4-arcade-progression-boundaries-2026-10-10.json

# versus con P2 CPU (el prerrequisito ya cubierto)
KOFXI_C_FUNCS=none python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-ai-cpu-side.toml --seed 1 --out artifacts/versus/<base>

# versus con salud forzada + golpe (ruta de KO)
KOFXI_C_FUNCS=none python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-teams-tag-ko.toml --seed 1 --out artifacts/versus/<base>
```

## 1.bis Medido: el reloj existe, se puede observar, y no es lo que cierra la ronda

Se implemento lo que faltaba del hueco: el campo `clock` del muestreo del conductor de versus lee
`0x8C131E2C` en cada frame, con lo que el reloj pasa a ser un observable comparado por cualquier
celda de la matriz (verificado: la celda testigo `f4-teams-tag-order-abc` sigue `pass` y la matriz
sigue en 20 de 20 con el campo nuevo dentro de la comparacion).

Medido en `artifacts/versus/clock-test/` con el escenario `recomp/scenarios/f4-ai-round-timeout.toml`:

| hallazgo | evidencia |
|---|---|
| el reloj arranca en **99** y decrementa | muestras: 99 en el frame 0, 98 en el 46, 97 en el 137, 96 en el 228, 95 en el 319, 94 en el 410 |
| cadencia | un tic cada **~91 frames** de pelea |
| el juego lo **reescribe** dentro del frame | forzarlo a 1 en el 60 dejo el valor 98 en el 61 (evento `clock_override`, `before: 98, after: 1`) |
| sostenido a cero **no** cierra la ronda | con `hold` el reloj queda en 0 (99 -> 98 -> 0 y ahi se queda) y el `point` y la salud del otro lado no cambian en 420 frames |

Es decir: el reloj de ronda esta **localizado y es observable**, que era el hueco, pero es un
contador **derivado** (lo reescribe el juego), y ni el ni el contador de salud son el disparador de
la transicion: los finales de ronda -por tiempo y por KO- los decide otra cosa que no se ha
localizado. Lo que si quedo probado es el camino practico para el KO: forzar la salud **y** que el
golpe entre (seccion 6 de `f4-teams-rules-2026-10-11.md`).

## 3.bis La progresion con semilla, comprobada con su control (12 octubre 2026)

El lote pide «progresion con semilla fijada». Lo comprobado son las dos mitades que lo definen, con
el escenario mas largo que hay en versus (`recomp/scenarios/f4-ai-match-timeout.toml`, 2400 frames,
que recorre combate, fin de ronda por tiempo, cambio de escena y pantalla final):

| comprobacion | resultado |
|---|---|
| dos corridas con la **misma** semilla | `events.ndjson` **identicos byte a byte** (misma suma SHA-256) |
| una corrida con semilla **distinta** | **difiere** de las anteriores (otra suma) |

Lo primero es reproducibilidad; lo segundo es el control que impide concluir de mas: si el seed
fuera ignorado, dos corridas distintas tambien habrian salido identicas y la reproducibilidad no
probaria nada. El conductor pasa el `seed` del escenario al binario como `--rtc-seed`
(`scripts/run_recomp_versus.py:185`), asi que la semilla llega al reloj de la placa y governa la
corrida.

Queda fuera de esto la progresion **de arcade** (la que encadena creditos, seleccion y varios
combates), que se mide con `scripts/run_recomp_arcade.py` y sus capturas; lo que aqui queda probado
es que el mecanismo de semilla es reproducible y efectivo en el conductor de versus.
