# Main loop CPU-only de KOF XI — 2026-09-23

## Alcance

Se ejecutó una instancia única de `flycast-gdb` desde frío, con:

- `Dynarec.Enabled=no`;
- GDB en el puerto `3400`;
- `Dreamcast.AutoLoadState=no`;
- ningún daemon de pad conectado;
- ningún input enviado y ninguna ficha añadida.

La sonda `scripts/probe_opening_demo_transition.py` se conectó después de
confirmar que el arranque ya había superado el warning regional, armó los
breakpoints lógicos de escena y los write-watch de `0x8C27CB64`/`0x8C27CB90`,
y solicitó un `soft-reset` para observar el flujo desde el inicio del juego.
La captura raw reproducible quedó en `/tmp/uni-opening-demo-cpu-only-reset.json`.

## Cambios de la sonda

La sonda ahora acepta `--cpu-only` para no crear `PadSeq` ni enviar botones,
y `--soft-reset` para solicitar el reset después de armar la instrumentación.
Cada hit conserva además:

- tiempo relativo de la captura;
- `r0..r7` y PC;
- word de estado `0x8C27CB64`;
- contador `0x8C27CB90`;
- flags `0x8C27CB94`.

El comando usado fue:

```sh
python3 scripts/probe_opening_demo_transition.py \
  --visual-ready --cpu-only --soft-reset --gdb-port 3400 \
  --duration 120 --json-output /tmp/uni-opening-demo-cpu-only-reset.json
```

## Evidencia runtime positiva

La secuencia observada en el loop instrumentado fue:

| tiempo aprox. | estado leído | evidencia | interpretación permitida |
|---:|---:|---|---|
| 18.342 s | `0400` | `0x8C079B32`, tarea `0x8C0EA498` | registro de tarea durante la primera transición observada |
| 19.938–22.899 s | `0400 → 0001` | setter `0x8C0950CC`, write-watch `0x8C0950E0`, descriptor `0x8C07A118` | transición de estado y registro de descriptor |
| 24.380–33.467 s | `0001` | varias llamadas a `0x8C079B32` | instalación de tareas posteriores de la misma máquina |
| 93.147–96.569 s | `0001 → 0800` | setter, write-watch y descriptor | segunda transición observada |
| 99.514–105.573 s | `0800 → 0401` | tareas, setter, descriptor y `0x8C07A156` | instalación de otra familia de escena |
| 108.526–119.363 s | `0401` | tareas `0x8C069A84`, `0x8C06A218` y auxiliares | actividad sostenida posterior a la transición |

Esto demuestra que el main loop CPU-only no queda detenido en BIOS: carga
escenas, cambia `0x8C27CB64` y registra tareas/descriptores durante el attract.
Los valores `0400`, `0001`, `0800` y `0401` permanecen como códigos crudos:
esta captura no basta para llamarlos logos, opening, leader select, order
select o combate.

## Negativos importantes

En los 120 s no hubo hits en:

- `0x8C0699BC` (`LEADER_SELECT`);
- `0x8C0EA218` (`PLAYER_SELECT`);
- `0x8C0CD84C` / `0x8C0CD9C4` (selector/dispatcher UNI);
- `0x8C0CA038` (`GAME_PLAY`);
- el callback UNI de roster `0x8C0CBA64`;
- el gate de transición de combate `0x8C0CB790 → 0x8C0CB978`.

Tampoco apareció una escritura a `0x0302` ni la ruta previa documentada hacia
`0x0102`. Por tanto, esta corrida **no demuestra** la cadena:

```text
logos → opening demo → leader select → order select → next stage → pelea
```

El negativo es de cobertura de attract CPU-only, no prueba que esas escenas no
existan. Es consistente con la auditoría anterior de recursos: `next_stage.lz`
no se solicita durante el attract, y su carga debe buscarse en una transición
posterior a una victoria real o en una ruta de modo arcade que todavía no fue
alcanzada.

## Corrida descartada

Antes de la corrida CPU-only se ejecutó la secuencia heredada de la sonda, que
envió `BTN_SELECT`, `BTN_START` y navegación. Produjo 13 hits, incluyendo
`0x8C0EA218` y estado `0x0201`, pero no se usa como evidencia “sin fichas”:
`BTN_SELECT` puede ser el servicio de coin en el mapeo arcade. Sirve sólo como
control histórico de que la ruta de Player Select es alcanzable con navegación
manual.

## Próximo experimento válido

Para cerrar el objetivo completo falta una captura controlada de la ruta que
sale del attract: identificar cómo se habilita el modo arcade sin coin, o usar
un estado preparado que ya esté después de la selección, y vigilar de forma
conjunta `0x8C0699BC`, `0x8C0EA218`, `0x8C0950CC`, `0x8C0CD84C`,
`0x8C0CD9C4`, `0x8C0CA038` y `0x8C0CB596`. El slot 6 ya fue recuperado por el
operador y debe usarse como base; no debe sustituirse silenciosamente por los
slots 1–5.

## Verificación visual del savestate 6

El operador guardó explícitamente `/home/tortita/.local/share/flycast/kofxi_6.state`
desde la pantalla del warning. Esta vez se cargó ese slot directamente con
`flycast-gdb`, sin pads ni entradas, y se esperó 90 segundos adicionales.

La evidencia visual de la misma ventana de Flycast es:

- `/tmp/flycast-slot6-t0.png`: pantalla negra con `INSERT COIN(S)` y
  `CREDITS 0` inmediatamente después de cargar el estado;
- `/tmp/flycast-slot6-t90.png`: opening demo activo, con el logo de KOF XI y
  la pelea de demostración en pantalla.

Esto confirma que el opening demo sí se ejecuta desde el slot 6 y que la
ausencia inicial de gráficos no era causada por interrupciones del debugger.
El attract tarda más que la ventana corta de las primeras sondas. La captura
CPU-only del slot 6 registró además `0700 → 0200 → 0400 → 0001`, pero la
captura visual posterior demuestra que esos códigos también pueden aparecer
durante el opening demo; no se debe interpretar `0201` o `0001` como una
pantalla de selección sin una entrada runtime y evidencia visual concordante.

Una lectura no mutante mientras el operador dejó pausada la pelea demo
Benimaru–Terry mostró `PC=0x8C0CB678`, `0x8C27CB64=0x0201` y contador `0x152`.
La ventana seguía mostrando el attract fight. Esto corrige la clasificación
anterior: `0x0201` no es un identificador exclusivo de Player Select; puede ser
un estado compartido o interno de la ruta demo.

## Primera recolección Ghidra del flujo

Se exportaron desde el proyecto `kofxi_atomis` las funciones estáticas de
escena, dispatcher UNI, registro de tareas, preloader y transición a combate
en `decomp/_ghidra_export/kofxi/scene_flow/`. La recolección confirma que
`0x8C0CB596` contiene el decremento del contador cuyo store produjo el hit en
`0x8C0CB678`; ese PC no es una función independiente. La pantalla del slot 6
seguía siendo opening demo en esa corrida, así que el estado `0x0201` observado
por el watcher queda clasificado como código interno del attract hasta obtener
una entrada visual de Player Select.

Una prueba posterior activó el flag `CP` (`0x8C35AB38 |= 0x400`) sobre el
slot 3. La instrumentación confirmó `0x0303` y actividad de combate, pero la
RAM identifica ese estado inequívocamente como Malin–Benimaru. Se interrumpió y
se descarta como evidencia de la ruta arcade solicitada.

La clasificación local verificable queda:

| slot | contenido observado | uso para este objetivo |
|---:|---|---|
| 0 | roster vacío / attract | boot y demo, no selección arcade |
| 1 | equipos cargados sin vida de combate | Order Select |
| 2 | Ash–Oswald | pelea de investigación, no la secuencia objetivo |
| 3 | Malin–Benimaru | descartado: pelea ajena |
| 4 | Gato | pelea de investigación, no la secuencia objetivo |
| 5 | roster vacío / reset | no es el slot preparado |
| 6 | warning → `INSERT COIN` → opening demo Benimaru–Terry | savestate base requerido; confirmado visualmente y usado en las sondas posteriores |

La sonda `scripts/probe_cpu_arcade_loop.py` ahora exige `--slot` explícito para
evitar repetir una pelea no validada. No se volverá a usar un slot 2–4 para
afirmar que se observó `leader select → order select → next stage`.
