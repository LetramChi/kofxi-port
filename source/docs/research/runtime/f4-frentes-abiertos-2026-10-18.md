# F4 · Frentes abiertos y cómo retomarlos (2026-10-18)

Archivo de retomada. Resume **solo lo que falta** y evita repetir lo ya cerrado.
Estado del árbol al escribirlo: HEAD `ad5ccc4`, tests `kofxi.devices` y
`kofxi.resume` en **2/2**, árbol limpio salvo los `*.json` de romsets sin versionar.

## 1. Lo cerrado (no volver a investigar)

Detalle y evidencia en `docs/research/f4-ai-match-remaining-2026-10-11.md`:

- Router/clasificador de resultado: `fn_8c0cef3c`, dispatcher `fn_8c0cdb98`,
  mapa código→escena y cadenas de victoria/derrota.
- Versus: victoria y derrota llegan a `0x0302`; no recorre `0x030A`/`0x030C`.
- Combates 1/2: c2 sigue la cadena de c3; c1 omite `0x030C` porque el router
  transiciona **antes** de la retirada (race de orden, keyframes 8503 vs 9049).
- `b1` (`base+1`) = slot designado por la selección de orden; `+0x24` cuenta sus
  KOs y `+0x26` los demás. `b1=1` es el orden por defecto confirmado con Start.
- `b2b` (`base+0x2B`) = recodificación de `actor+0x3EC`
  (`0/16/32/48→0`, `64→1`, `80→2`, `96→3`); `+0x20 = base+28+2*b2b`.
- RNG: `fn_8c05b18c → timer_get_ticks → srand (0x8C0FC970) → 0x8C1327EC`;
  semilla derivada del timer/RTC. Replay determinista con el mismo seed.
- Instrumentación: versus y arcade comparten `result` y `counters`; solo el
  `frame` de arcade añade `b1` y `b2b`.
- `actor+0x3EC` = caché por actor de `uni_descriptor_context_classify`
  (`fn_8c0b6388`): clase de contexto/acción `0x00/0x10/…/0x60`, **no** un
  timer, una fase ni un rango. `b2b` es su bucket grueso (`≤0x30→0`,
  `0x40/0x50/0x60→1/2/3`). Detalle y correlación en
  `docs/research/f4-ai-match-remaining-2026-10-11.md` §2.3.1.
- El menú de orden **no tiene cursor**: en la fase `0x18F1FE == 4` cada
  pulsación añade el miembro de su botón (A/B/C = bits `0x100/0x200/0x400` del
  word de juego); E (`0x1000`) junto al botón marca líder (`0x80` en
  `member+0x10`). Start solo confirma el orden por defecto. Detalle en F2.

## 2. Frentes abiertos

### F1. Nombres oficiales de las pantallas — cerrado por render headless

Cerrado el 18 de octubre. Detalle, receta y tabla completa en
[f1-pantallas-render-headless-2026-10-18.md](f1-pantallas-render-headless-2026-10-18.md);
capturas en `docs/research/images/f1-2026-10-18/`. No hizo falta ventana:
`--dump-ta` + `kofxi_render_capture` (Lavapipe).

- `0x0201` (513) = arranque/copyright. `328193` = `(0x0005 << 16) | 0x0201`: tras
  el final, el juego **vuelve al arranque**; no es una pantalla final propia.
- `0x0301` = selección de personaje.
- `0x0302` = preparación de combate: `ORDER SELECT` (entre combates),
  `LEADER SELECT` (arranque) y pantalla `VS` comparten el mismo word; el contenido
  depende del sub-estado.
- `0x0303` = **combate** (resuelve el `771` «sin confirmar» del estudio ORD-01).
- `0x0304` = `CONTINUE?`; `0x0306` = `GAME OVER`; `0x0308` = `winner` + bonos.
- `0x0307` = interludio de historia (diálogo + `PLEASE WAIT`).
- `0x030A` = `HERE COMES A NEW CHALLENGER`; `0x030C` = `NAME ENTRY` (derrota).
- `0x0300` = `INSERT COIN(S)`/`CREDITS 0`; `0x0005` = transición negra de dos
  frames antes de volver al arranque (no es pantalla propia).

**Cerrado también lo que faltaba (19 de octubre):** la ruta de timeout de versus
llega a `0x0201` y sigue el arranque `0x0201`→`0x0300`→`0x0301` con input, no a
Player Select. Capturas y detalle en
[obs01-pantallas-pendientes-2026-10-19.md](obs01-pantallas-pendientes-2026-10-19.md).

### F2. Menú de orden — cerrado: no hay cursor, se elige por botón

Lo medido:

- Ventana de selección en la captura original: **500–1040** (escena
  `50397954`). En el arranque del conductor de versus la fase de elección
  (`0x18F1FE == 4`) cae en **4500–4776**, otro origen de frames.
- Sin inputs de orden: `b1=0`. Start (`0x08`) sostenido 659–690 (32 frames)
  confirma el orden por defecto y fija `b1=1`.
- El menú **no se navega** con direcciones. En fase 4, cada pulsación **añade
  el miembro cuyo botón se pulsa**: botones A/B/C del juego (bits
  `0x100/0x200/0x400`) para los miembros 1/2/3 (slot original). El miembro se
  **añade al final** del orden, así que el orden de pulsación es el orden del
  equipo. Start solo confirma el orden por defecto (`b1=1`); las flechas no
  cambian el orden.
- Estado en los datos de la tarea `0x8C06D89C`: `+1` cantidad elegida, `+2`
  máscara `used` (`0x1/0x2/0x4` por miembro), `+4` flags del miembro (bit
  `0x80` = líder).
- Las tres ramas de elección están en `0x8C06DAE2..DB88` (miembro 0),
  `0x8C06DBA0..DC48` (miembro 1) y `0x8C06DC60..DD08` (miembro 2): cada una
  exige `used & 1/2/4 == 0`, prueba el botón `0x100/0x200/0x400`, escribe el
  miembro en la tabla de orden, pone su bit en `used` y suma 1 a la cantidad.
- Líder: `0x8C06D966..06D96E` convierte E (`0x1000`) en `0x80` y
  `0x8C06DB60..06DB6C` lo escribe en el byte de flags del miembro en la tabla
  de orden (`0x8C27CBA4 + lado*0x1F8 + miembro*0x20 + 0x10`, junto con la
  posición elegida). Hay que mantener E **junto con** el botón del miembro; no
  hay un botón de líder separado.

Evidencia dinámica (headless, sin rebuild):

- `artifacts/versus/order-acb-device`: orden ACB, `used` **1 → 5 → 7**
  (miembros 0, 2, 1) con transiciones en 4592/4684/4776.
- `artifacts/versus/order-cba`: mismo guion de tiempos y transiciones
  idénticas, `used` **4 → 6 → 7** (miembros 2, 1, 0). Como el tiempo es el
  mismo y solo cambia el botón, el botón —no el frame— elige al miembro.
- `artifacts/versus/order-acb-leader3`: el segundo miembro elegido (Shen-woo,
  ni el primero ni el último) es el líder; la verificación del conductor pasa,
  así que E marca al miembro pulsado y no al primero/último por defecto.

**Límite (resuelto el 19 de octubre):** CBA y CAB completaban el menú
(`count=3`, `used=7`) pero el arranque del conductor se quedaba en la escena 771
(`0x0303`) sin declarar `ready`. Era un falso negativo del selector de actor del
conductor: leía `team+3` (un byte que el programa no referencia) en vez del
miembro activo real `team+0x53`. Con ese byte, las cuatro órdenes declaran
`ready` en 5957. Causa, evidencia y controles:
[ord01-cierre-point-2026-10-19.md](ord01-cierre-point-2026-10-19.md). La
interacción manual con pad sigue sin probarse en el recomp: el conductor
automatiza las pulsaciones (8 frames pulsado, ≥24 de separación, 90 frames de
asentamiento por transición).

**Resuelto en el lado del original** (18 de octubre): `771` es la pantalla de
combate y el ROM original entra en `0x0303` también con **CAB y CBA** (y con
ABC), así que el juego no rechaza esos órdenes. El original fija que el orden es
válido; el recomp fallaba por el selector, no por el orden. Detalle y evidencia:
[flycast-original-ref-2026-10-18.md](flycast-original-ref-2026-10-18.md).

**Cómo retomar (si se quiere la ventana manual):** ejecutar con ventana y
pulsar, en fase 4, los botones de los tres miembros en el orden deseado,
manteniendo E con el que será líder; no usar flechas ni Start salvo para el
orden por defecto.

Artefactos de las pruebas: `artifacts/arcade-runs/order-*` y
`artifacts/versus/order-*` (no versionados; el recetario está en §3).

### F3. Nombre de gameplay de la clase de `b2b` — cerrado en su forma verificable

Lo medido (cerrado el 18 de octubre):

- `fn_8c075974` lee `actor+1004` (`0x3EC`) y escribe `base+0x2B` con la tabla
  0/16/32/48→0, 64→1, 80→2, 96→3.
- Los cuatro escritores quedan atribuidos: `fn_8c06e3a8` (`0x8C06E6D8`/
  `0x8C06E734`) y `fn_8c06e788` (`0x8C06EA30`/`0x8C06EABA`) llaman a
  `fn_8c0b6388` con `(word[actor+0xEA], byte[actor+0xF7], word[actor+0xEC])`
  y guardan el retorno en `actor+0x3EC`; `fn_8c06eae4` lo copia de otro actor
  si `word[actor+0x4A0] & 0x20`; `fn_8c06eddc` lo pone a 0.
- `fn_8c0b6388` es `uni_descriptor_context_classify`
  (`docs/research/animation/uni-ghidra-mapping-2026-09-21.md`) y devuelve una
  de las 16 entradas de `0x8C111630`, que solo contiene
  `0x00/0x10/0x20/0x30/0x40/0x50/0x60` (más colapsos a `0x00`/`0x10`). Es una
  **clase de contexto/acción**, no un timer, fase ni rango.
- Correlación en `artifacts/versus/ko-chain/` (7321 muestras de `objects[]`
  con `ram_hex`, 134 tuplas `(char,action,byte[0xF7])`): la clase es
  determinista por tupla y depende de `(action, f7)`, no del tiempo; solo
  aparecen `0x00` (acciones 0/1/87 y efectos), `0x10` (76/77/300/322/400) y
  `0x20` (95/176).
- `b2b` es el bucket grueso: 0 para clase `≤0x30`, 1/2/3 para
  `0x40/0x50/0x60`. `fn_8c095918` deriva de la clase un índice 0..11 (pares o
  impares según `word[actor+0x4EA] & 3`) y `fn_8c0958a0` escribe
  `base+28+2*b2b`, así que `+0x1C/+0x1E/+0x20/+0x22` son los cuatro buckets.

**Cierre de la asociación clase↔acción (19 de octubre).** Faltaba «qué acciones
producen cada clase». Se resolvió en el recomp headless con escenarios dirigidos
y `scripts/extract_context_classes.py` (2700 samples, 17 184 objetos, 216
tuplas): aparecen `0x00` (reposo/caminar/agacharse y slot común `87`), `0x10`
(acciones propias del personaje: run `29/30`, `47-49`, `76/77`, sintéticas
`300+`), `0x20` (normales de pie `89/91/92/94/95/98` cerca y lejos, y agarre
`176`), `0x30` (command normal `186`, 4B advancing) y `0x40` (proyectil `188`
más especiales de Shen `187/198/224`). Contrastes: cerca/lejos comparten clase
(no es rango), `0x20` cubre varias categorías Sec4 (más gruesa que la categoría)
y el efecto/proyectil comparte `(char,action,f7)` con el jugador (la clave debe
llevar la dirección del objeto). No se asigna nombre a cada valor; `0x50/0x60`
siguen sin casos. Detalle y evidencia:
[sem01-clases-accion-2026-10-19.md](sem01-clases-accion-2026-10-19.md).

### F4. Equivalencia C-vs-SH-4

**Avance (18 de octubre):** ya hay una corrida del ROM original en Flycast
(emulador, no placa) leyendo la RAM del SH-4 con las mismas direcciones guest
que el recomp: cadena de escena, tabla de orden y banderas de resultado
coinciden en el tramo selección→orden→4 combates. Queda como referencia
independiente, no como medición de hardware. Evidencia:
[flycast-original-ref-2026-10-18.md](flycast-original-ref-2026-10-18.md).

**Falta:** la comparación frame a frame y de tareas dentro de escena contra un
volcado del recomp, y ampliar a KO→relevo→resultado. Las capturas de arcade del
recomp no acreditan por sí solas equivalencia de contexto CPU/RAM/IRQ.

**Avance (19 de octubre):** el **lado recomp** ya está preparado. La captura de
arcade publica el bloque `teams[]` (point/líder/tabla de orden/personajes/salud
por miembro) con los mismos campos que `scripts/flycast_ref_log.py` extrae del
original, y `scripts/compare_recomp_flycast_ref.py` empareja las dos corridas por
escena y reconstruye KO/relevo. Queda (a) una corrida del **original con los
mismos inputs** y (b) el contraste frame a frame, que siguen fuera de esta
máquina. Detalle:
[eq01-recomp-side-2026-10-19.md](eq01-recomp-side-2026-10-19.md).

**Cómo retomar:**
1. Flycast/Demul con el ROM original y los **mismos inputs**.
2. Save state + dump de RAM en los frames de interés (KO, transición, resultado).
3. Comparar contra el recomp: mismas banderas `result`, misma cadena de escena,
   mismo estado de actores.
4. Solo entonces afirmar equivalencia para ese tramo; documentar límites.

## 3. Comandos útiles

```sh
# Build y tests (TMPDIR evita la cuota de /tmp)
TMPDIR=$HOME/.cache/kofxi-tmp cmake --build build/recomp --target kofxi_boot kofxi_devices_tests -j4
ctest --test-dir build/recomp -R kofxi --output-on-failure

# Windows: Developer Command Prompt de VS + patch.exe de Git en el PATH
# (ver f7-windows-msvc-2026-10-18.md; el runner necesita --binary ...kofxi_boot.exe)
cmake --preset windows-x86_64-msvc-release -S recomp
cmake --build build/recomp-win --target kofxi_boot kofxi_devices_tests kofxi_resume_tests
ctest --test-dir build/recomp-win -R kofxi --output-on-failure

# Versus: cadena de resultado (victoria/derrota)
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/f4-teams-tag-ko-chain.toml --frames 2400 \
  --out artifacts/versus/ko-chain-retry
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/f4-teams-tag-defeat-chain.toml --frames 2400 \
  --out artifacts/versus/defeat-chain-retry

# Versus: menú de orden (el conductor elige por botón; ver F2)
python3 scripts/run_recomp_versus.py --headless \
  --player1 "ash,oswald,shen-woo" --order1 ACB --leader1 3 \
  --player2 "oswald,terry,ryo" --order2 ABC --leader2 1 \
  --frames 30 --out artifacts/versus/order-acb-leader3-retry

# Arcade: replay de la captura original
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/20261010T020041.480546Z \
  --headless --max-frames 21000 --keyframe-every 0 \
  --allow-binary-mismatch --out artifacts/arcade-runs/retry

# Variante de derrota/inerte
python3 scripts/make_arcade_replay_variant.py \
  --source artifacts/arcade-runs/20261010T020041.480546Z \
  --out artifacts/arcade-runs/defeat-c1-retry --inert 1:1100
```

## 4. Evidencia versionada (leer esto, no los artefactos)

- `docs/research/f4-ai-match-remaining-2026-10-11.md` — resultado, escenas,
  contadores, RNG.
- `docs/research/runtime/f5-final-screens-2026-10-11.md` — pantallas, c1/c2/c3,
  race de retirada.
- `docs/research/runtime/f4-arcade-defeat-branch-2026-10-15.md` — derrota de
  arcade, pin/cap.
- `docs/research/runtime/2026-10-15-handoff-f4.md` — handoff general de F4.
- `docs/plans/plan-maestro-decomp-port.md` — estado del lote y criterios.

## 5. Trampas de método

- `players[].point`/`char_id` quedan obsoletos tras un relevo; leer `objects[]`.
- `KOFXI_UNI_WATCH_WORDS` no ve todas las escrituras (p. ej. retirada/flags);
  no concluir “no se escribe” desde cero eventos.
- `--inert`/pin denso puede adelantar la transición respecto de la retirada:
  c1 omite `0x030C` por ese race, no por una regla distinta.
- `b1`/`b2b` son solo del `frame` de arcade; el sample de versus no los emite.
- `actor+0x3EC` ya viaja en `objects[].ram_hex` del sample de versus (byte
  1004): se puede correlacionar sin rebuild. En cambio, los keyframes de arcade
  se toman en el borde de escena y su tabla `0x217FD0` está vacía en ese
  instante; no sirven para leer actores.
- Builds frescos: `TMPDIR` fuera de `/tmp`; un `make` fallido deja cache sucia.

## 6. Entorno

La máquina sufrió un apagón/corte durante la sesión: journal sucio, sin
`MCE`/`EDAC`/OOM y ~1 h 39 min apagada. No hay evidencia de RAM; si se repite
bajo carga, revisar PSU/cables/ventilación. Mantener los avances commiteados.
