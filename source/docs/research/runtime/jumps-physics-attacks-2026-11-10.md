# Saltos: tipos, entradas, física y ataques (10-nov-2026)

**Alcance:** mapear los cuatro tipos de salto de KOF XI con el recomp
headless: acciones, secuencias de input, trayectoria, velocidad, aceleración,
impulso, y qué actionID de ataque sale en cada tipo y dirección. Física
medida con **Ash**; el dispatch se contrasta con **Oswald** y la
universalidad con los 40 sidecars UNI catalogados. La wiki de HardEdge se usa
como contraste, no como fuente de valores.

## Respuesta corta

| Tipo | Input | Startup | Aire | Altura | Aire (actionID) | Ataques (N/F/B) | E (N/F/B) |
|---|---|---:|---:|---:|---|---|---|
| Normal | `8` (7/9) sostenido | 4F | ~35F | 181 | 11 (12/13) | 100-111 | 161-163 |
| Small jump / hop | `8` (7/9), soltar ≤4F | 4F | ~24F | 84 | 14 (15/16) | 112-123 | 164-166 |
| Super jump | `2` y luego `8` sostenido | 4F | ~35F | 181 | 20 (21/22) | 136-147 | 161-163 |
| Hyper hop | `2` y luego `8`, soltar ≤4F | 4F | ~24F | 84 | 17 (18/19) | 124-135 | 164-166 |

El **E** es la excepción: no tiene cuatro bloques por tipo. Normal y super
comparten `161-163`; small hop y hyper hop comparten `164-166` (N/F/B =
+0/+1/+2).

- **Misma gravedad para los cuatro**; lo que cambia es el impulso vertical
  (dos tiers: 35F y 24F) y la velocidad horizontal.
- **Normal y super comparten la trayectoria vertical**; el super viaja más
  lejos en horizontal (vx ≈ 9,9 vs 6,15). Igual pasa con hop vs hyper hop
  (vx ≈ 9,2 vs 6,13).
- **Los ataques de small jump y hyper hop son counter-hit** (hurtbox
  `counterVuln` en los frames de startup); los de normal/super no.
- **Dash (6,6) + salto:** si durante el dash se sostiene `9`, sale un
  **super jump** (acción 21); si se toca `9`, sale un **hyper hop** (18).
  Un `8` neutro durante el dash no salta hasta que el dash termina.

## 1. Metodología

- Escenarios en `recomp/scenarios/jump-*.toml`; corridas headless con
  `scripts/run_recomp_versus.py`.
- Se muestrea por frame `actionID`, `x` (`actor+0x00`, s16) e `y`
  (`actor+0x02`, s16) desde los eventos `sample`.
- Para la física interna se activa
  `KOFXI_RAM_TRACE=8C19711C:8C19721C:<bin>` (el `object` de P1 que publica
  el sample) y se leen los campos del actor.
- El arnés aplica el input 3F después del `at` del escenario; por eso las
  tablas hablan del frame efectivo (p. ej. `at = 90` empieza en 93).
- Contraste con la captura original del 22-ago
  (`rom_samples/jump_physics_ash_oswald_20260822.tsv`), que ya estaba en el
  repo.

## 2. Estados de salto (actionID)

Todos los saltos tienen **4F de startup** (aire en F5) y **1F de recovery**
al aterrizar, como dice la wiki. El estado de aterrizaje (23/24/25) reproduce
una animación de 3F, pero el primer frame es el recovery accionable: se
puede volver a saltar al frame siguiente (medido: `23` en 133 → `8` en 134).

| Estado | Neutral | Adelante | Atrás |
|---|---:|---:|---:|
| Startup | 8 | 9 | 10 |
| Aire normal | 11 | 12 | 13 |
| Aire hop | 14 | 15 | 16 |
| Aire hyper hop | 17 | 18 | 19 |
| Aire super/high | 20 | 21 | 22 |
| Aterrizaje | 23 | 24 | 25 |

El startup **no distingue el tipo**: 8/9/10 sólo codifican la dirección. El
tipo se decide durante esos 4F según cuánto se mantenga el up y si antes se
tocó un down.

Secuencias observadas (P1, Ash, frames efectivos):

```text
normal     : 0 → 8 (4F) → 11 (aire) → 23 (aterrizaje)
hop        : 0 → 8 (4F) → 14 (24F) → 23
super      : 4 (down 2F) → 8 (4F) → 20 (aire) → 23
hyper      : 4 (down 2F) → 8 (4F) → 17 (24F) → 23
normal  F  : 0 → 9 (4F) → 12 → 24
hop     F  : 0 → 9 (4F) → 15 → 24
super   F  : 4 → 9 (4F) → 21 → 24
hyper   F  : 4 → 9 (4F) → 18 → 24
normal  B  : 0 → 10 (4F) → 13 → 25
hop     B  : 0 → 10 (4F) → 16 → 25
```

El aterrizaje de un ataque aéreo usa el actionID que le pasa su `A01C`: la
mayoría cae en 23/24/25, pero por ejemplo `j.D (N)` (109) cae en **25**.

## 3. Trayectorias y física

Medición por frame (x/y), primer frame de aire a último frame antes de tocar
suelo. Altura = `672 − y_mínima` (suelo de Ash en el arnés = 672).

| Salto | Aire | Altura | v0 vertical | g | vx | Distancia horizontal |
|---|---:|---:|---:|---:|---:|---:|
| Normal N | 35F | 181 | 20,1 | 1,15 | 0 | 0 |
| Normal F | 35F | 181 | 20,1 | 1,15 | 6,15 | 215 (608→823) |
| Hop N | 24F | 84 | 14,4 | 1,24 | 0 | 0 |
| Hop F | 24F | 84 | 14,4 | 1,24 | 6,13 | 147 (608→755) |
| Super N | 35F | 181 | 20,1 | 1,15 | 0 | 0 |
| Super F | 35F | 181 | 20,1 | 1,15 | 9,89 | 346 teórico¹ |
| Hyper N | 24F | 84 | 14,4 | 1,24 | 0 | 0 |
| Hyper F | 24F | 84 | 14,4 | 1,24 | 9,23 | 221 (608→829) |

¹ El super F medido se frenó al chocar con P2 (x≈884); la velocidad libre se
midió antes del choque (267 unidades en 27F).

Unidades: píxeles/frame para v0 y vx, píxeles/frame² para g. Los valores
salen de un ajuste cuadrático sobre `y(t)` y de la distancia horizontal libre.

**Hallazgos:**

- La gravedad es la misma en los cuatro tipos (≈1,2 u/F²). No hay
  aceleración horizontal: `vx` se mantiene constante durante todo el vuelo.
- Sólo hay **dos impulsos verticales**: 35F (20,1) y 24F (14,4). Normal y
  super comparten el mismo; hop y hyper comparten el mismo.
- La diferencia normal↔super y hop↔hyper es **sólo horizontal**: 6,15→9,89
  y 6,13→9,23. Eso es exactamente lo que describe la wiki ("travels further
  but has the same duration").
- La altura del salto normal de Ash es **181**, no 160. La captura original
  del 22-ago tenía el pico en 492 (altura 180) y el high jump en 491 (181):
  **normal y high jump miden prácticamente lo mismo** también en Ash y
  Oswald. El 160 que se usó en `plan_debugging_runtime.md` §9.6 no sale del
  TSV crudo; queda corregido por esta medición.

### Campos internos (traza RAM)

Con el `object` de P1 (`0x8C19711C`) trazado durante el salto:

| Campo | Tipo | Lectura | Papel observado |
|---|---|---|---|
| `+0x00` | s16 | 608→… | x |
| `+0x02` | s16 | 672→491→672 | y |
| `+0x18` | s32 | 0 / 202.752 / 323.072 | velocidad horizontal |
| `+0x1C` | s32 | 631.552→591.104→… | velocidad vertical |
| `+0x90` | f32 | `0x40000000` = 2.0 | escala de posición X |
| `+0x94` | f32 | `0x40000000` = 2.0 | escala de posición Y |

- `+0x18`: 202.752/65.536 = 3,09 para normal/hop F y 323.072/65.536 = 4,93
  para super/hyper F. Multiplicando por la escala 2.0 da **6,19** y **9,86**,
  que coinciden con la medición por posición.
- `+0x1C`: 631.552/65.536 = 9,64 (tier 35F) y 409.600/65.536 = 6,25
  (tier 24F). **Baja exactamente 40.448 unidades cada frame**
  (0x9E00 → 0,617; ×2 = **1,234 u/F²**). El signo cambia en el ápice.
- El valor absoluto del campo vertical queda ~1 paso de gravedad por detrás
  del primer desplazamiento observado; el impulso efectivo es 20-21 (35F) y
  14-15 (24F). La escala de posición 2.0 explica la diferencia entre el
  campo y el píxel.

## 4. Ataques por tipo de salto

Los cuatro bloques de acciones aéreas están separados por tipo. Dentro de
cada bloque: A/B/C/D y, para cada botón, N/F/B = +0/+1/+2.

| Tipo | A (LP) | B (LK) | C (HP) | D (HK) | Bloque |
|---|---|---|---|---|---|
| Normal | 100-102 | 103-105 | 106-108 | 109-111 | 100-111 |
| Small hop | 112-114 | 115-117 | 118-120 | 121-123 | 112-123 |
| Hyper hop | 124-126 | 127-129 | 130-132 | 133-135 | 124-135 |
| Super/high | 136-138 | 139-141 | 142-144 | 145-147 | 136-147 |

Confirmado en runtime con un botón por trial (N):

| Salto | A | B | C | D |
|---|---:|---:|---:|---:|
| Normal (8 sostenido) | **100** | **103** | **106** | **109** |
| Small hop (8 tap) | **112** | **115** | **118** | **121** |
| Hyper hop (2→8 tap) | **124** | **127** | **130** | **133** |
| Super (2→8 hold) | **136** | **139** | **142** | **145** |

La dirección también se confirmó en runtime: `normal F + A = 101`,
`super F + A = 137`, `normal B + A = 102`, `hop B + A = 114`.

El sidecar UNI ya etiquetaba 100-135 (`j.*`, `sj.*`, `lj.*`); el bloque
**136-147** estaba "unclassified" y esta medición lo identifica como los
ataques del **super/high jump**.

### Counter-hit de hop/hyper

Inspección de Sec10: las animaciones de hop/hyper (`104-115`) usan
`box_type = counterVuln` en los frames de startup (y parte del recovery);
las de normal/super (`82-102`) usan `vulnerable`. En las animaciones
counterVuln los frames activos siguen teniendo caja de ataque y el recovery
tardío vuelve a `vulnerable`. Esto respalda la regla de la wiki: los ataques
de small jump / hyper hop están en estado de counter hit.

Tiempos de las versiones neutrales (Sec10):

| Acción | Startup | Activo | Recovery |
|---|---:|---:|---:|
| j.A 100 | 5 | 7 | 9 |
| j.B 103 | 5 | 11 | 8 |
| j.C 106 | 6 | 6 | 14 |
| j.D 109 | 11 | 11 | 11 |
| sj.A 112 | 5 | 8 | 9 |
| sj.B 115 | 5 | 4 | 6 |
| sj.C 118 | 10 | 6 | 10 |
| sj.D 121 | 9 | 5 | 11 |
| lj.* 124-135 | iguales a sj.* | | |
| hj.* 136-147 | iguales a j.* | | |

(La variante F/B puede cambiar 1F el startup/activo; la tabla completa está
en `docs/research/uni-mapped/0004_0000.UNI.mapped.json`.)

### Jump E (blow-off)

El E aéreo **no** tiene cuatro bloques: comparte acción entre los dos tiers
de duración.

| Bloque | N | F | B | Lo usan |
|---|---:|---:|---:|---|
| `j.E` | 161 | 162 | 163 | normal **y** super |
| `j.E (sj)` | 164 | 165 | 166 | small hop **y** hyper hop |

Medido en Ash (botón `c` = E; `5E` de pie = 160):

| Salto | Acción E |
|---|---:|
| Normal (8 sostenido) | **161** |
| Super (2→8 hold) | **161** |
| Small hop (8 tap) | **164** |
| Hyper hop (2→8 tap) | **164** |
| Normal F | **162** |
| Hop F | **165** |

Es decir, con E no se puede distinguir normal de super (ni hop de hyper) por
actionID. Cada bloque comparte animación y timing `8/4/21`: 161-163 usan la
anim 117 y 164-166 la anim 118. El hop/hyper E sí conserva el estado
counter-hit (anim 118, `counterVuln` en el startup); el normal/super E no
(anim 117, sólo `vulnerable`).

## 5. Sec4: qué se ejecuta en cada estado

Ops por estado (Ash, Sec4):

```text
startup 8/9/10   : A001(anim 3) · A010 · A029 · A028 · A05C
aire 11-22       : A001(ascent) · A029 · A02C(FFFF,0) · A028
                   A001(descent) · A029 · A01C(landing,1,0) · A028 · A05C
aterrizaje 23-25 : A001(anim 6) · A015 · A029 · A01A(0,1) · A028 · A05C
normal aéreo     : A001(anim del golpe) · A029 · A01C(landing,1,0) · A028 · A05C
```

Handlers (implementación C en `decomp/kofxi/src/uni.c`):

| Op | Dirección | Efecto |
|---|---:|---|
| A001 | `0x8C097E5A` | pide la animación (`uni_request_animation`) si `+0x438` bit 1 |
| A010 | `0x8C09879C` | pone bit 6 de `+0x438` |
| A015 | `0x8C098912` | limpia bit 9 de `+0x498` |
| A01A | `0x8C0989DE` | escribe `+0x242` (siguiente acción/estado) si pasa la puerta del registro |
| A01C | `0x8C098AAE` | escribe `+0x442`=1º, `+0x444`=2º, `+0x446`=`trunc(3º × +0x94)`; arma `+0x46C` bit 1 |
| A028 | `0x8C099166` | guarda el puntero de script en `+0x3FC`; con bit 2 de `+0x438` lo confirma (`0x8C095FD6`) |
| A029 | `0x8C0991BE` | llama a `0x8C082616` (avance de animación) y `0x8C0844FC` (colisión); actualiza `+0x430/+0x432` |
| A02C | `0x8C099450` | compara `+0x1C` con un umbral y, si `vy ≤ umbral`, escribe el valor/sentinela |
| A05C | `0x8C09B6FC` | termina la entrada y confirma el puntero de script |

Lo importante para los saltos: **`A02C(FFFF,0)` es el detector del ápice**.
Compara el campo de velocidad vertical `+0x1C` contra 0; cuando `vy ≤ 0`
(empieza a caer), escribe el sentinela `0xFFFF`, que pone bit 2 de `+0x438`
y hace que `A028` pase del script de subida al de bajada. Es decir, la
transición subida→bajada no es un contador de frames: es la comprobación de
la velocidad vertical.

Empíricamente, el primer operando de `A01C` en los estados aéreos es la
acción de aterrizaje (23/24/25): `j.A (N)` (100, A01C=23) aterriza en 23
y `j.D (N)` (109, A01C=25) aterriza en 25, y las variantes B caen en 25. Por eso el aterrizaje de un jump attack se elige por move y no
sólo por dirección. `A01A(0,1)` del estado de aterrizaje devuelve a la
acción 0 (idle).

La integración de posición/velocidad en sí vive en el código guest, no en
estos handlers; por eso se documenta por sus campos (`+0x18`, `+0x1C`,
`+0x90`, `+0x94`) y no por una función C del decomp.

## 6. Dash / run + salto

`6,6` produce:

```text
29 (startup/dash) → 30 (movimiento) → 31 (recovery 4F) → 0
```

Medido: 29 empieza en F1, 30 dura ~11F y avanza ~136 unidades
(x 620→756, ≈12,4 u/F), 31 es el recovery de 4F si no se cancela.

Durante el estado **30**:

| Input | Resultado | Evidencia |
|---|---|---|
| `9` sostenido | **super jump F** (21) | x 741→1077, h 181, 35F |
| `9` tocado ≤4F | **hyper hop F** (18) | x 741→912 (frena al tocar a P2), h 84, 24F |
| `8` neutro | no salta durante el dash; salta al terminar (normal 11) | `dashhold`: 30 termina en 104, salto en 109 |
| `7`/`4` | no permitido durante el dash (según wiki) | no probado |

El salto **cancela el dash** directamente: en el trial con `9` sostenido,
el estado 30 se corta en 103 y pasa a startup 9; no hay recovery 31 antes
del salto. Además, el `9` se mantiene: la dirección del salto ya viene del
input de dash.

Esto confirma lo que describe el usuario: **6,6 + hold = super jump;
6,6 + tap = hyper hop**, y sólo en forward.

## 7. Ataque temprano y tipo de salto

La wiki dice que atacar al mismo tiempo que el up siempre saca el ataque de
salto normal, aunque se haya metido un small jump. Medido:

| Input | Aire | Acción de ataque | Altura | Lectura |
|---|---|---:|---:|---|
| `8`+A en el mismo frame | F2 (1F startup) | **100** (j.A N) | 181 | 2F-jump + ataque normal |
| `8`, A a +2F | F3 (2F startup) | **100** | 181 | sigue siendo normal |
| `8`, A a +7F | F5 (4F startup) | **112** (sj.A N) | 84 | el hop ya estaba comprometido |

Es decir: el ataque temprano no sólo cambia el actionID, también **convierte
el salto en normal** (36F/181). Para que salga el ataque de hop/hyper hay que
dejar que el salto se comprometa y atacar después.

## 8. ¿Es universal para todos los personajes?

Hay tres niveles distintos: el **grafo de acciones**, la **propiedad de
counter-hit** y los **valores por personaje**.

### 8.1 Grafo de acciones: sí, para los 40 jugables

Se revisaron los 43 `*.mapped.json` del repo. De ellos, 40 son los personajes
catalogados (roster 0-39) y todos tienen exactamente:

- los estados de salto `8-25` (startup, aire, aterrizaje),
- los 48 ataques aéreos `100-147`,
- los seis E aéreos `161-166`.

No sólo existen: la **forma del script Sec4** es idéntica en los 40. Para
`8`, `11`, `14`, `17`, `20`, `23`, `100`, `112`, `124`, `136`, `161` y `164`
la secuencia de opcodes coincide con la de Ash en **40/40** (los operandos y
las animaciones cambian; los opcodes no).

Además:

- El primer operando de `A01C` es `(23,24,25)` para N/F/B en **40/40**
  personajes, en todos los bloques. La única anomalía es sistemática: el
  bloque D (`109-111`, `145-147`) usa `(25,24,25)` en los 40, no sólo en Ash.
- `100` y `136` tienen sólo cajas `vulnerable` en 40/40.
- `112` y `124` tienen `counterVuln` en 40/40.
- `161` es sólo `vulnerable` en 40/40; `164` es `counterVuln` en 40/40.

La excepción es `0083_0028.UNI` (roster local 40, sin nombre, sólo 63
acciones y secciones 1/6/7/8/9/13-21 ausentes): no es uno de los 40
personajes jugables y no sigue el layout. Los ficheros `0087_0030` y
`0089_0031` no traen `action_dispatch` en el sidecar, así que no entran en
la comparación.

### 8.2 Confirmación runtime con Oswald

Para descartar que el grafo sólo exista en el `.UNI` pero el dispatch
runtime sea distinto, se repitió el test con **Oswald**:

| Input | Acción Ash | Acción Oswald |
|---|---:|---:|
| normal + A | 100 | **100** |
| hop + A | 112 | **112** |
| super + A | 136 | **136** |
| hyper + A | 124 | **124** |
| normal + E | 161 | **161** |
| hop + E | 164 | **164** |
| super + E | 161 | **161** |
| hyper + E | 164 | **164** |

Los estados de salto también coinciden (8/11/14/20/17). El dispatch es
compartido.

### 8.3 Lo que NO es universal

- **Altura y duración:** son por personaje. La wiki da tiers de 35F, 36F,
  37F… para normal/super y 24F, 25F, 26F… para hop/hyper; Ash está en
  35F/24F y Oswald en 39F/26F (su salto normal mide 196, no 181).
- **Animaciones, hitboxes, timing exacto, daño y stun:** son del `.UNI` de
  cada personaje. El bloque es universal; el contenido del bloque no.
- **Movimientos extra:** un personaje puede tener command normals aéreos o
  especiales aéreos en otras acciones; eso no rompe la rejilla 100-147,
  pero el webapp no debe asumir que esas 48 son *todas* las opciones aéreas
  del personaje.
- **El E no distingue tier:** normal/super comparten 161-163.

### 8.4 Implicación para el webapp/UNI

Sí se puede etiquetar de forma universal, con esta separación:

```text
slot universal:
  jump_state: normal | hop | hyper | super
  air_normal: A | B | C | D
  direction:  N | F | B
  air_E:      normal-super | hop-hyper
  counter_hit: sí para hop/hyper (normales y E); no para normal/super

dato por personaje:
  anim_id, startup/active/recovery, hitboxes, daño, stun, altura/duración
```

La etiqueta universal segura es la **categoría** (p. ej. "salto normal,
j.A neutral"), no "el j.A de Ash". Para los IDs 136-147, que el sidecar de
Ash dejó como `unclassified`, la etiqueta correcta es **super/high jump
A/B/C/D (N/F/B)**. Para 161-166, **jump E normal-super / hop-hyper**.

Estas etiquetas ya están aplicadas en el editor UNI
(`src/uni_editor.py`, `COMMON_ACTION_LABELS`) y en el ETL del webapp
(`webapp/kofxi_web/etl/extractors.py`), con tests que cubren los estados
8-25, los 48 ataques 100-147 y los E 161-166
(`tests/test_uni_action_labels_jumps.py`,
`tests/test_webapp_jump_labels.py`). El editor usa "jump hyper/super"; el
webapp conserva los nombres históricos "Fast hop/High Jump" para no romper
la UI, pero ambos apuntan a la misma rejilla.

## 9. Límites

- La física se mide a fondo con Ash; Oswald sólo se usa para confirmar el
  dispatch de acciones. La altura es dependiente del personaje
  (Malin/Benimaru flotan más, según la captura del 22-ago y el §9.7 del plan
  de debugging); este estudio no re-mide su física.
- El borde exacto del aire es ±1F según se cuente el frame de suelo; la
  duración relativa (35 vs 24) y la altura son las que importan.
- La distancia horizontal del super F se truncó al chocar con P2; se reporta
  la velocidad libre, no una distancia limpia.
- No se probaron hitboxes contra un receptor, counter-hit real, ni
  interacción con super freezes.
- La conversión campo→píxel vertical tiene un offset de ~1 paso de gravedad;
  el horizontal es exacto con la escala 2.0.
- La universalidad se comprueba sobre la forma de los scripts y la propiedad
  counter-hit (40/40 personajes) más runtime en Ash y Oswald. No demuestra
  que el timing/hitbox/daño de cada slot sea equivalente entre personajes;
  eso sigue siendo dato por personaje.
- El `A01C` de `j.D`/`hj.D` (109-111, 145-147) cae en 25/24/25 (no
  23/24/25) en los 40 personajes. Es sistemático, no una rareza de Ash; no se
  investigó el motivo. Los bloques `sj.D`/`lj.D` (121-123, 133-135) sí usan
  23/24/25.

## 10. Artefactos

- Escenarios: `recomp/scenarios/jump-normal.toml`,
  `jump-normal-forward.toml`, `jump-hop.toml`, `jump-hop-forward.toml`,
  `jump-super.toml`, `jump-super-forward.toml`, `jump-hyper.toml`,
  `jump-hyper-forward.toml`, `jump-dash-super.toml`, `jump-dash-hyper.toml`,
  `jump-attack-normal.toml`, `jump-attack-hop.toml`,
  `jump-attack-super.toml`, `jump-attack-hyper.toml`,
  `jump-special-rules.toml`, `jump-e-ash.toml`,
  `jump-cross-oswald.toml`.
- Comprobación estática de universalidad: los 43 `*.mapped.json` de
  `docs/research/uni-mapped/` (40 personajes catalogados + 3 locales).
- Traza de campos: `KOFXI_RAM_TRACE=8C19711C:8C19721C:<bin>` sobre P1.
- Captura original de contraste:
  `rom_samples/jump_physics_ash_oswald_20260822.tsv`.
- Sidecar de acciones/animaciones/cajas:
  `docs/research/uni-mapped/0004_0000.UNI.mapped.json`.
