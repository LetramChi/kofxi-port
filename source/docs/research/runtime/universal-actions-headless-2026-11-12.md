# Acciones universales y mapa del intérprete de input (12-nov-2026)

**Alcance.** Matriz controlada de entradas universales en Linux headless para
Tizoc y Ash, con el sampler de acciones. Sirve para dos cosas: fijar una tabla
de `input → actionID` que se pueda reutilizar, y localizar la cadena que
convierte el input en acción. No es un replay humano ni una aceptación
runtime; las entradas las escribe el escenario.

## 1. Método

Escenario `tizoc-universal2.toml`: 27 ventanas de 40 frames, cada una con una
entrada de 8 frames (o dos toques para dash/backdash/run), sampler
`KOFXI_VERSUS_SAMPLE_OBJECTS=1`, seed 1. La misma matriz se repitió con
`--player1 "ash,oswald,shen-woo"`. Se anota la secuencia de `actionID` de P1 en
los 18 frames siguientes a cada ventana; las ventanas largas (salto, especial)
pueden arrastrar la acción anterior, así que se conserva la secuencia completa.

Distancia inicial P1/P2: 608/928 (320 px). Los normales que salen son los que
el juego elige a esa distancia; no se fuerza close/far.

## 2. Tabla observada

| Entrada | Tizoc | Ash | Lectura |
|---|---|---|---|
| caminar adelante | `1` | `1` | universal |
| caminar atrás | `2` | `2` | universal |
| agacharse | `4` (transición `5/6`) | `4` (transición `5/6`) | universal |
| agacharse + atrás | `4` | `4` | universal (sin ataque entrante) |
| saltar | `8` → `11` | `8` → `11` | universal |
| saltar adelante | `9` → `12` | `9` → `12` | universal |
| saltar atrás | `10` → `13/16` | `10` → `13` | universal (variante de animación) |
| dash adelante | `25` → `29` | `25` → `29` | universal |
| backdash | `35` | `35` | universal |
| run | `29` → `30` | `29` → `30` | universal |
| LP | `88` | `88` | normal (variante de distancia) |
| HP | `95` | `95` | normal |
| LK | `92` | `92` | normal |
| HK | `98` | `98` | normal |
| blowback | `160` | `160` | universal |
| crouch LP | `90` | `90` | universal |
| crouch HP | `96` | `96` | universal |
| crouch LK | `93` | `93` | universal |
| crouch HK | `99` | `99` | universal |
| jump LP | (ventana contaminada) | `8` → `100` | específico de Ash |
| jump HP | `8` → `106` | `8` → `106` | universal en el aire |
| LP+LK | `27` | `27` | throw/agarre |
| atrás + LP+LK | `28` | — | **roll** |
| E | `160` | — | blowback (botón E) |
| arriba + E | `8` → `161` | — | blowback aéreo |
| HP+HK | `95` | `94` | **no** es blowback; el juego prioriza HP |
| start | `270` | `270` | taunt |
| 6+LP | (contaminado por taunt) | (contaminado) | repetir con más separación |
| 6+HP | `95` | `184` | específico: Ash 6C es 184 |
| 4+LP | `89` | `89` | normal de dirección |

## 3. Guardia y reacciones

La guardia se midió con P2 atacando a distancia de cuerpo y P1 aguantando
atrás en el momento del impacto:

| Entrada de P1 | Ataque de P2 | Acción de P1 | Vida |
|---|---|---|---:|
| `left` (de pie) | HP (94/95) | `47` → `48/49` | 112 (sin daño) |
| `down+left` | HP (94) | `5` → `51/53` | 112 (sin daño) |
| `left` (de pie) | salto + HP (107) | `47` → `49` → `48` | 112 (sin daño) |
| sin guardia | HP (94) | `305` | 104 → 97 |
| sin guardia | HK (97) | `308` → `305` | 105 → 97 |
| sin guardia | salto + HP (107) | `314` | 102 |

Acciones universales nuevas: **guardia de pie `47/48/49`**, **guardia agachada
`51/53`**, **roll `28`**, **blowback E `160`**, **blowback aéreo `161`**,
**throw LP+LK `27`** y **throws 4/6+C/D `176/177`**. Las reacciones de golpe sin guardia son `305` (de pie), `308`
(otro ángulo) y `314` (aéreo).


Los IDs universales coinciden en los dos personajes: movimiento `1/2/4`, salto
`8/9/10/11/12/13`, dash `25`, run `29/30`, backdash `35`, normales
`88/92/95/98`, agachado `90/93/96/99`, blowback `160`, aire `106`, throw LP+LK `27`, throws 4/6+C/D `176/177`
y taunt `270`. Las diferencias (`100`, `184`, `94`) son específicas del
personaje o de la prioridad de botones.

### 2.1 Normales cerca/lejos

Barrido con Ash/Kim, caminando 44 frames y atacando en f75 (P1 a 58 px), y
variantes a 80/122/224/320 px:

| Distancia P1/P2 | LP | LK | HP | HK |
|---:|---:|---:|---:|---:|
| 58 | **88** | **91** | **94** | **97** |
| 80 | 88 | 92 | 95 | 98 |
| 122 | 89 | 92 | 95 | 98 |
| 224 | 89 | 92 | 95 | 98 |
| 320 | 89 | 92 | 95 | 98 |

Los close normals `88/91/94/97` coinciden con los del
[informe de close normals](close-normals-activation-pushback-2026-11-12.md).
El umbral no es el mismo para los cuatro: a 80 px LP sigue en `88`, pero
LK/HP/HK ya usan `92/95/98`.

### 2.2 Throws universales

Barrido con Ash/Kim y Tizoc/Kula acercándose hasta ~68 px y probando 4/6 +
C/D:

| Entrada | Ash/Kim (67–68 px) | Tizoc/Kula (68 px) |
|---|---:|---:|
| 4 + HP | `176` | `176` |
| 6 + HP | `176` | `176` |
| 4 + HK | `176` | `176` |
| 6 + HK | `177` | `176` |
| 4/6 + HP a 74 px | normal (`94/95`) | normal (`94/95`) |
| 6 + HK a 74 px | normal (`97`) | — |

El rango medido es **≈68 px sí, 74 px no** en los dos pares: el umbral está
entre 68 y 74 px (≈70 px). `176` es el throw común; Ash usa `177` para el
6+HK. A 74 px el juego vuelve al normal correspondiente.

## 4. Dónde está el intérprete

La cadena que hace que las cosas pasen, de arriba a abajo:

| Pieza | Dirección | Papel |
|---|---|---|
| Parseo del buffer | `0x8C0829AC` | lee `actor+0x5F8`, escribe bytes de dirección/botón en `actor+0x314+0x28..0x31` (`0x33C`, `0x33E`, `0x340`–`0x345`) |
| Selector por frame | `0x8C075A2C` | llama a `0x8C0A4410` y aplica el resultado |
| Selector de candidatos | `0x8C0A4410` | elige tabla de 6/8/21 y llama `tabla[i](actor)`; `-1` continúa |
| Tablas | `0x8C12B450` / `0x8C12B430` / `0x8C12B3DC` | punteros a los candidatos |
| Cadena de botones | `0x8C080034` | despacha por bits de `actor+1164/1168/1172` a `0x8C080120/026C/03D8/0488/0534/05E0/0688/0764` |
| Emparejador | `0x8C07F724` | recibe `(actor, tabla, cuenta, flag)`; categoría de dirección `0x8C07A3E2`; probador `0x8C07A920` |
| Ruta especial | `0x8C07CC98` → `0x8C07CD44` | lista de comandos `0x8C07D494`, decodificación `0x8C07D114`, prueba `0x8C07DD38` |
| Tablas por personaje | `0x8C0BD30E` / `0x8C0BCF20` | `base + index*12`; bloque resuelto por `0x8C0BCEE8` |
| Aplicación | `+0xF4` o `+0xF0` | `0x8C06E3A8` / `0x8C06EDDC` aplican la acción |

En la traza de Tizoc, la atribución de las acciones universales es:

| Acción | Candidato |
|---:|---:|
| 1, 2, 4, 6 | 18 (`0x8C078868`) |
| 5 | 19 (`0x8C07794C`) |
| 8 | 18 |
| 11 | 16 (`0x8C077FDC`) |
| 25 | 5 (`0x8C09DF02`) |
| 29, 35 | 13 (`0x8C077DE4`) |
| 88, 92, 95, 98, 160 | 12 (`0x8C077D12`) |
| 270 | 11 (`0x8C077D82`) |

## 5. Lo que queda

- **6+LP / 4+HP / 6+HP / 4+LP:** probados; a esta distancia no añaden acciones
  nuevas salvo el 6+HP de Ash (`184`). Tizoc 6+HP sigue en `95`.
- **207/210:** no aparecen en esta matriz. La tabla 4 del bloque de Tizoc
  (`+0x4E8`, 288 entradas de 22 bytes) contiene filas tipo dispatch
  (`0x4301` + acción 190–197), no una lista de comandos limpia; 207/210 no
  aparecen en ella, pero eso no prueba inalcanzabilidad. Falta identificar la
  lista real de comandos.
- **No cierra R01.**

## 6. Rama ATG-01

`origin/ATG-01` tiene dos commits: uno de la página TIME RELEASE y otro que
añade `counter_hit_damage_per_action` / `guard_damage_per_action` en
`src/pal_uni_parser.py`, `scripts/dump_char_damage_table.py` y
`ACTION_LABELS` de Ralf/Clark. **No hay un estudio de close normals** en esa
rama, pero el daño CH/guard sí complementa el informe de close normals. No se
mergeó: la rama no cambia la activación ni el empuje medidos aquí.

## 7. Evidencia

- Escenario: `/tmp/opencode/action-select/tizoc-universal2.toml`.
- Corridas: `/tmp/opencode/action-select/{tizoc-universal2,ash-universal2}/events.ndjson`.
- Guardia: `/tmp/opencode/action-select/{guard-stand2,guard-crouch2,guard-jump}/events.ndjson`.
- E/roll: `/tmp/opencode/action-select/tizoc-E-roll/events.ndjson`.
- Normales cerca/lejos:
  `/tmp/opencode/action-select/ash-close-{lp,lk,hp,hk}/events.ndjson` y
  `/tmp/opencode/action-select/normals-{d320,d220,d120,d98}/events.ndjson`.
- Throws: `/tmp/opencode/action-select/throws2-{d58,d80}/events.ndjson`,
  `/tmp/opencode/action-select/throw-{ash,tiz}-w*/events.ndjson` y
  `throw-ash-rhk{,-far}/events.ndjson`.
- Rama ATG: `git log main..origin/ATG-01` (`a5b135f`, `d9987a3`).
- Traza de candidatos (Tizoc):
  `/tmp/opencode/action-select/tizoc-universal/uni-probe/events.ndjson` y
  `scripts/summarize_action_selector_trace.py`.
- Selector: `decomp/kofxi/src/uni.c` (`uni_8c0a4410`, `uni_8c075a2c`).
- Puerta y selector previos:
  [`r01-action-change-gate-2026-11-12.md`](r01-action-change-gate-2026-11-12.md)
  y [`r01-input-selector-2026-11-12.md`](r01-input-selector-2026-11-12.md).
