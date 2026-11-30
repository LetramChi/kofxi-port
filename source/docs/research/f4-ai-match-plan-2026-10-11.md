# F4 · IA y partida: CPU, temporizador, derrota/victoria y progresión con semilla fija

Fecha: 2026-10-11. Lote «IA y partida» de F4 (§F4 del plan maestro).
Estado: **abierto y sin celda de matriz**. Este documento localiza lo que ya existe
en el repo para este lote, marca qué celdas/verificadores lo cubren y qué no, y deja un
plan de prueba reproducible que otro agente puede ejecutar sin volver a investigar.
Convención de evidencia: rutas y líneas/ficheros citados; lo no observado se marca
`[INFERENCE]`.

## 0. Veredicto

| Sub-ítem | Estado real en el repo |
|---|---|
| Decisiones de CPU (IA) | **No identificado.** Ninguna función de decisión/AI tiene dirección ni cuerpo C documentado. Lo único con dirección es el *marcador* de que un luchador es CPU (descriptor `+0xDC` bit `0x200`) y un flag de debug sin comportamiento confirmado. |
| Temporizador (base de tiempo) | **Identificado y levantado**: trío TMU `0x8C021DFE`/`0x8C021E08`/`0x8C021E0E` (`decomp/kofxi/src/timer.c`). Es la base de tiempo del binario, **no** el reloj de ronda. |
| Reloj de ronda / round clock | **No identificado.** El repo prohíbe explícitamente deducirlo del `state_timer` de animación. |
| Derrota / victoria | **No identificado el productor del resultado.** Hay cadena de escena/transición con C verificado en aislamiento, y observación de KO en captura, pero sin política de ganador ni callback causal recuperado. |
| Progresión con semilla fija | **Parcial**: existe camino reproducible (replay arcade + `--rtc-seed`) y evidencia de progresión observada; falta el diferencial con C y las funciones que deciden. El RNG del juego está identificado (`libc_rand`/`libc_srand`, estado `0x8C1327EC`) y verificado, pero **el camino de siembra al arranque no está identificado**. |

El propio inventario lo dice: la fila «IA y partida» de `docs/research/runtime/f4-closure-audit-2026-10-10.md:14`
(«Arcade capturado, escenarios reproducibles») exige «Decisiones de CPU, temporizador, derrota,
victoria y progresión con C recuperado», y `docs/research/runtime/f4-matrix-accepted-2026-10-11.md:53-55`
confirma que «los lotes de combos y recursos, equipos, personaje (43 UNI) e IA/partida no tienen celda
todavía». `docs/research/runtime/f4-mechanic-matrix-spec.toml` lo lista como condición no cubierta:
`"IA y partida: CPU, temporizador, derrota, victoria y progresión"`. El plan maestro (`docs/plans/plan-maestro-decomp-port.md`,
tabla de lotes F4) pide como evidencia de cierre «Secuencias reproducibles con seed y condiciones fijadas».

## 1. Herramientas de partida que ya existen (versus y arcade)

### 1.1 Runner versus (combate controlado, P1/P2)
- `scripts/run_recomp_versus.py`: genera el spec nativo, fija `--rtc-seed` y lanza
  `build/recomp/games/kofxi/kofxi_boot` con `KOFXI_VERSUS_SPEC` / `KOFXI_VERSUS_OUT`.
  Campos de escenario admitidos: `version, p1, p2, duration_frames, boot_timeout_frames, seed, actions, captures, resource_controls`
  (validación estricta en el script). **No hay campo de CPU ni de control de lado.**
- `recomp/devices/versus.cpp`: lee `KOFXI_VERSUS_1`, filas `limits/team/action/resources/capture`
  (parser en `versus.cpp:504-553`). Tras asentar la selección exige, para ambas partes,
  `read(ram, team + 0x5A, 1) == 1`  // `human, as consumed by 067C98/06D89C` (`versus.cpp:~640`).
  Es decir: **los escenarios versus marcan ambos lados como humanos y no inyectan input a P2**;
  P2 queda inactivo, no bajo IA.
- Escenarios existentes: 43 ficheros en `recomp/scenarios/` (todos con `[p2] team/order/leader`, ninguno con
  bit de CPU).
- Línea base obligatoria: `KOFXI_C_FUNCS=none` (nunca `env -u`), tal como exige la spec de la matriz
  (`f4-mechanic-matrix-spec.toml`, `base_env`).

### 1.2 Runner arcade (única ruta con CPU real observada)
- `scripts/run_recomp_arcade.py`: modo `--record` / `--replay`, toma el seed del `session.json`
  (`seed = source_meta['seed']`, y rechaza un `--seed` distinto).
- Ruta arcade en `recomp/devices/versus.cpp` (`kofxi_versus_arcade_capture`, `arcade_frame`, `arcade_actors`).
  `arcade_actors()` (`versus.cpp:184-201`) documenta que **los luchadores CPU de arcade usan el bit `0x200`
  del descriptor, los controlados por jugador el `0x100`**, y captura ambos (slots 0..5).
- `scripts/study_recomp_arcade_progression.py` indexa las capturas sin inferir ganador desde la vida.
- Capturas de referencia citadas en docs: `artifacts/arcade-runs/20261010T020041.480546Z/` (33.446 frames)
  y `artifacts/arcade-runs/20261010T140935.195789Z/` (13.704 frames, `docs/research/runtime/f4-arcade-followups-2026-10-10.md`).

Consecuencia: **hoy solo el replay arcade ejerce decisiones de CPU** (oponentes con descriptor `0x200`).
Los escenarios versus, tal como están, no son una plataforma de prueba de IA.

## 2. CPU: decisión y fuente de input

### 2.1 Lo que sí tiene dirección
- **Marcador de CPU**: descriptor del objeto en `+0xDC`; bit `0x200` = CPU arcade, bit `0x100` = jugador
  (`recomp/devices/versus.cpp:199-201`; `docs/research/runtime/f3-arcade-capture-2026-10-10.md:45-47`).
- **Campo human/CPU por lado**: `team + 0x5A` (base de equipo `0x27CB54`, stride `0x1F8`; `versus.cpp`
  constantes y `versus.cpp:~640`). El valor `1` es humano; el valor alterno no está certificado como CPU
  `[INFERENCE]`.
- **Flag de debug `g_dbgmenu_flags` = `0x8C35AB38`** (`docs/decomp/kofxi/kofxi_debug_menu.md:40,59`).
  - `Cpu Select` = OR `0x00080000` (`docs/plans/plan-decompilacion-main-loop-attract-arcade.md:192-194`;
    `docs/research/runtime/arcade-fight-entry-2026-09-23.md:50-64`). Su escritura se validó, pero
    **el comportamiento CPU-vs-CPU no**: la ventana quedó congelada tras la escritura y la corrida
    volvió a attract (`arcade-fight-entry-2026-09-23.md`, «Límite actual»).
  - `CP` = OR `0x00000400` es **Center Point** (cruces magenta), **no** convierte a nadie en CPU
    (`arcade-fight-entry-2026-09-23.md:41-46`).
  - Bits de tiempo del mismo registro (contexto): `Time Stop` `0x10`, `Time Down` `0x20`, `Time Over` `0x40`
    (`kofxi_debug_menu.md:76-78`).

### 2.2 Lo que NO existe
- **No hay dirección de la función de decisión de CPU/AI** documentada. Búsquedas negativas:
  `recomp/games/kofxi/symbols.tsv` no tiene ningún nombre con `cpu`/`ai`/`enemy`; `decomp/kofxi/`
  (include+src) no contiene lógica de IA; el único símbolo de control es `g_dbgmenu_flags`.
- **Intento del 15 de octubre de 2026 (método y lección).** Con la traza de palabra vigilada
  (`KOFXI_UNI_WATCH_WORDS`) se vigilaron `+0x490`, `+0x494`, `+0x498` y `+0x4A0` de dos objetos del
  lado CPU en el replay `aw2/a` (P2, descriptores `0x205`/`0x215`), más `+0x498` del jugador como
  control. Dos cosas medidas:
  1. **La ventana viva manda.** El objeto `0x8C19A5FC` existe como P2 slot 0 sólo en los frames
     14199-15999 (`actors[]` con descriptor `0x200`); a lo largo de los 16000 frames esa misma
     dirección recibe 387 escrituras, pero **sólo 3 caen dentro de la ventana viva**, y el resto son
     memoria reutilizada por otros objetos (incluidos stores de coma flotante: `0x8C06215E` es
     `fmov fr2,@(64,r3)` y cae en la misma dirección con otra vista del bloque). Vigilar por
     dirección **no** atribuye una estructura: hay que acotar por frame contra `actors[]`.
  2. Dentro de la ventana, el `+0x498` del **jugador** recibe 141 escrituras de la familia de
     decodificación de input (`0x8C079226`, `0x8C07928E`, `0x8C080E6E`) mientras que el del **P2
     slot 0** sólo recibe 3 — y ese objeto está en **acción 87**, o sea el miembro de reserva, no el
     luchador activo (en el frame 15000 el activo del lado CPU es el slot 1, `0x8C19B400`, con
     acción 49). Ese es el objeto que hay que vigilar para buscar el productor de entradas del lado
     CPU; la corrida con esa base está en `/home/tortita/.cache/kofxi-aw-defeat/cpu/run2`.
  3. Con el luchador **activo** del lado CPU (P2 slot 1, `0x8C19B400`, vivo en los mismos
     14199-15999, acciones 0/49/190/258/305/322), su `+0x498` recibe **27 escrituras y todas de
     `0x8C079226`**, que es `r0 = read32(actor + 0x498) | 0x80; write32(actor + 0x498)`
     (`fn_8c079176`, 1176 = `0x498`; el desmontaje está en `kofxi_part_06.cpp:62551-62572`). Es una
     **marca compartida**, no una decodificación de pad: que humano y CPU pasen por ahí no localiza
     ningún productor de entrada ni implica que exista uno aguas arriba.
     En la corrida anterior (run 1), el `+0x498` del objeto del jugador recibió además escrituras de
     `0x8C080E6E` (10) y de `0x8C07928E` (10). Son objetos y corridas distintas, así que eso **no**
     acredita todavía que el camino del pad sólo toque al jugador; compararlo exige vigilar las dos
     bases **en la misma corrida**.
  4. **La misma corrida, los dos lados (run 3).** Vigilados a la vez el `+0x498` del jugador
     (`0x8C198044`) y el del luchador CPU activo (`0x8C19B898`), con los dos vivos en los mismos
     frames 14199-15999:

     | escritor | qué escribe | jugador | CPU activo |
     |---|---|---|---|
     | `0x8C080E6E` | `actor+0x498 \|= 2` (`fn_8c080e40`, familia de input `0x8C080Exx`) | **10** | **0** |
     | `0x8C079804` | `\|= 0x200` | **3** | **0** |
     | `0x8C098926`, `0x8C078160` | limpian (incluido el bit 1) | 3 + 2 | **0** |
     | `0x8C079226` | `actor+0x498 \|= 0x80` (`fn_8c079176`) | 95 | 79 |
     | `0x8C07928E` | `\|= 0x80` | 20 | 14 |
     | `0x8C0AED4C` / `0x8C0AED60` | `\|= 0x2000` / lo limpia | 3 / 2 | 2 / 2 |

     Total dentro de la ventana: 141 **cambios** en el `+0x498` del jugador y 97 en el del CPU. Dos
     precisiones para no leer de más:
     * La traza **omite las escrituras que no cambian el valor** (`uni_probe.cpp:519`), así que «0
       cambios de `0x8C080E6E` en el lado CPU» **no** prueba que esa hoja no se ejecute allí: sólo
       prueba que el bit 1 no cambió en esta ventana. Lo medido es el histograma de cambios.
     * La hoja `fn_8c080e40` no tiene guarda human/CPU: condiciona el `|2` al resultado de
       `0x8C07E470(resolver(actor + 0xDC), 48)`. Si los dos lados difieren, la diferencia está en la
       **entrada** de esa condición, no en la hoja.
     Con eso, la lectura honesta es: en esta ventana el bit 1 (y su limpieza) **cambió** sólo en el
     lado del jugador, y ambas partes comparten los cambios de `0x80` y `0x2000`. Que el lado CPU
     omita esa ruta, y que el bit venga del pad, quedan **sin afirmar**. Dónde se decide el lado CPU
     sigue sin atribuir.
  5. **Cuatro campos, los dos lados, la misma ventana (run 4).** Vigilados `+0x494`, `+0x498`,
     `+0x49C` y `+0x4A0` del jugador (`0x8C198040`..) y del CPU activo (`0x8C19B894`..), con los dos
     vivos en los frames 14199-15999:

     | campo | jugador (0x100) | CPU activo (0x200) |
     |---|---|---|
     | `+0x494` (banderas de acción, el bit 0 elige la tabla de 6) | 138 cambios de **27 PCs** (`0x8C06F0B6`, `0x8C0AD4D2`, `0x8C0AA51E`, `0x8C0AF356`...) | 135 cambios de **22 PCs**, **los mismos cuatro primeros** y con cuentas parecidas |
     | `+0x498` | 141 cambios de 11 PCs (`0x8C079226`, `0x8C07928E`, `0x8C080E6E`, `0x8C079804`) | 97 cambios de **4 PCs** (`0x8C079226`, `0x8C07928E`, `0x8C0AED4C`, `0x8C0AED60`) |
     | `+0x49C` | 9 cambios, 6 PCs | 10 cambios, **los mismos PCs** |
     | `+0x4A0` | **0** | **0** |

     Lectura acotada a lo contado, sin declarar equivalencia de máquinas: en esta ventana de 1801
     frames los **cuatro escritores principales** de `+0x494` coinciden en los dos lados
     (`0x8C06F0B6`, `0x8C0AD4D2`, `0x8C0AA51E`, `0x8C0AF356`) con recuentos parecidos, pero el
     conjunto no es el mismo (27 PCs frente a 22), y en `+0x49C` son 6 frente a 5. Es decir: hay
     **escritores compartidos** de la bandera de acción; eso **no** demuestra que la máquina de acción
     sea la misma ni que la decisión del CPU esté necesariamente antes. En `+0x498` los recuentos son
     11 PCs frente a 4, y dos de los del jugador no aparecen en el CPU (`0x8C080E6E` =
     `fn_8c080e40`, `|= 2`; y `0x8C079804`, `|= 0x200`), con el límite ya dicho de que la traza omite
     reescrituras que no cambian el valor. `+0x4A0` no lo escribe ninguno de los dos en la ventana.
     Los puntos de llamada de `fn_8c080e40` son `0x8C0780AC`, `0x8C0783FA` y `0x8C0802B6`; los de
     `fn_8c079176` (la marca `0x80`) son `0x8C06E768`, `0x8C06EAC4` y `0x8C06EDB8`.
  6. **Lo observado en los seis llamantes, sin semántica añadida.** Los seis tienen la misma forma:
     incrementan un byte en `actor+0x264`, hacen un OR sobre `actor+0x49C` (`r0 = 1180`) y entran en
     la hoja que marca `+0x498` (`fn_8c080e40` el bit 1, `fn_8c079176` el `0x80`). En las
     instrucciones inspeccionadas **ninguno** lee `team+0x5A` ni el bit `0x200` del descriptor; eso
     **no** sitúa la decisión aguas arriba, sólo dice dónde no está en esas instrucciones. El cuerpo
     de `fn_8c079176` (`kofxi.cpp:551445-551574`) resuelve una tabla vía `0x8C0BCC3A` e indexa con
     `r5` para escribir `+200`/`+204`, además de la marca: no es «decode/commit de pad» ni se afirma
     que lo sea.
     Recuentos de run 4 que sí están medidos: el `+0x498` de los dos lados recibe el `0x80` del
     **mismo** PC (`0x8C079226`, 95 cambios en el jugador y 79 en el CPU) y el `0x2000` de los mismos
     PCs. `[HIPOTESIS, no acreditada]` que la confirmación sea compartida y que la diferencia —si
     existe— esté en qué la dispara; con el límite de que la traza omite reescrituras idénticas.
     Lo que falta para pasar de hipótesis a medida: un disparador observable por lado.
  7. **Cómo se mediría el disparador (diseño, no ejecutado).** Los bloques de confirmación no
     distinguen humano de CPU, así que la diferencia tiene que estar en **quién los llama**. El
     runtime tiene un único punto de entrada para las llamadas directas del invitado,
     `call_guest_direct` (`build/recomp/boot_tree/runtime/include/dream/runtime/sh4/abi.h:63`, definido
     en un fichero que ya gestionan los parches: `runtime/src/sh4/abi_bare.cpp`), así que un enganche
     **opt-in** ahí (bandera apagada por defecto, patrón de `on_ram_read`) registraría cada entrada a un
     PC con su `r4` —que es el actor— y separaría los dos lados por el propio actor. Con eso, la
     pregunta «¿desde dónde se confirma en el lado CPU?» pasa a ser un histograma. No se ha escrito ni
     ejecutado.
  8. **El disparador, medido con un enganche de llamadas.** Con `KOFXI_UNI_TRACE_CALLS` (parche
     `0030-uni-guest-call-hook.patch`: un observador opt-in en `call_guest_direct`) sobre el mismo
     replay, se cuentan las entradas a los dos cuerpos de confirmacion y se separan por el actor que
     llega en `r4`:

     | destino | entradas en la ventana viva | por lado |
     |---|---|---|
     | `0x8C080E40` (bit 1) | 5 | **P1: caller `0x8C0780AC` x4; CPU: caller `0x8C0780AC` x1** |
     | `0x8C079176` (marca `0x80`) | 12 | todas de otros objetos (`0x8C19F1FC`, `0x8C19F340`...), caller `0x8C06EDB8` |

     Dos lecturas: (a) **el lado CPU si entra en el cuerpo del bit 1**, por el **mismo** sitio de
     llamada que el jugador (`0x8C0780AC`), de modo que la lectura anterior de «0 cambios en ese PC
     para el CPU» era un artefacto del *valor* que no cambiaba, no de una ruta ausente; (b) el
     disparador no es un camino distinto: es el **mismo** sitio, y lo que decide es cuantas veces se
     entra. El siguiente paso es mecanico: subir un escalon con el mismo enganche (quien entra a
     `fn_8c0780xx`) hasta encontrar el punto donde la cuenta se separa por lado.
  9. **La cadena, validada con la traza del selector.** Dos piezas juntas:

     * **Estatica**: el sitio `0x8C0780AC` cae dentro de `fn_8c077fdc` (`0x8C077FDC..0x8C0781A8`),
       que es la **entrada 16 de la tabla de 21** del selector (`0x8C12B3DC`).
     * **Dinamica**: en los **cinco** frames en que se entra al cuerpo del bit 1 (P1 cuatro, CPU uno,
       por el mismo `caller 0x8C0780AC`), emparejando `action_selector_entry` con
       `action_candidate_result` **por actor y orden** —la entrada es el indice a evaluar y el status
       es el retorno del candidato, `uni_probe.cpp:620-631`— sobre 17 indices evaluados (tabla 21) la
       **unica fila con `status != 0xFFFF` es el indice 16** (status 21 o 12, un id de accion).

     Con eso, la eleccion esta medida y no deducida: **el selector eligio el candidato 16** en esos
     frames, y el reparto 4/1 dice que lo que difiere son las **entradas del selector**, no el cuerpo
     ni la ruta. La pregunta queda donde empezaba, ya precisa: que alimenta las banderas que leen las
     hojas del selector en un lado CPU.
 10. **Que depende el candidato 16 (medido en su cuerpo, sin cadena de pad).** En `fn_8c077fdc`
     (`0x8C077FDC..0x8C0781A8`) estan, comprobados en el codigo emitido: la mascara `0x08000100` y el
     offset `1180` (`+0x49C`), es decir la **guarda `+0x49C & 0x08000100`**; la llamada al resolvedor de
     direccion `0x8C07A3E2`; las llamadas a `0x8C07A47E`, `0x8C0781C4` y `0x8C083904`; y lecturas de
     palabras del propio actor por offsets en registro. Es un **predicado compuesto sobre el estado del
     actor**, no una lectura del pad.
     **Correccion de un razonamiento mio**: yo habia empezado a encadenar «pad -> decode -> commit»
     mezclando cuerpos (el nombre `uni_action_candidate_input_07ffd8` es de `077CB6`/indice 10, no de
     `077FDC`/16) y dando por hecho que los recuentos del candidato 16 identificaban una entrada de
     pad. No la identifican: lo medido es la guarda, las llamadas y las lecturas de arriba.
     Dato aparte, del mismo dia: la hoja transcrita `uni_8c080034` lee **`actor+0x490`** (offset 1168)
     y ramifica con una mascara, que es lo que hace ese camino de decodificacion (`uni.c:7824-7900`).
  **Actualización (17-Oct)**: el enganche ya se puede usar desde el runner de versus
  (`scripts/run_recomp_versus.py` preserva `KOFXI_UNI_TRACE_CALLS`). El A/B simétrico
  (P1 humano/P2 CPU contra P1 CPU/P2 humano, mismos inputs) observa que
  `fn_8c06e3a8` y `fn_8c079176` se entran por el **mismo** llamante en los dos
  lados en esa ventana. Queda como **hipótesis** que `fn_8c080e40` dependa de la
  acción y no del lado: al invertir los papeles también cambian personajes,
  posición y acciones elegidas, así que no se aísla. El trace del selector y el
  control de la acción 188 separan acción de lado: **tabla21[12]** gana para
  los ataques normales 92/93/94/95 en ambos lados, y **tabla21[4]** gana para el
  cargado 188 del humano. **tabla6[4]** es otro candidato (`0x8C07794C`) y no se
  debe confundir por índice. El mapeo acción→candidato es compartido; lo que
  queda aguas arriba es **qué acción elige la IA frente al input**. Ver
  [`runtime/f4-ai-call-hook-symmetric-2026-10-17.md`](runtime/f4-ai-call-hook-symmetric-2026-10-17.md).

  **Siguiente paso acotado**: leer los tres llamantes de `fn_8c080e40` y los tres de `fn_8c079176`
  buscando dónde entra el lado (humano/CPU) —el campo documentado es `team+0x5A`— y, si no está ahí,
  vigilar los campos que esos llamantes leen antes de decidir. Corridas crudas:
  `/home/tortita/.cache/kofxi-aw-defeat/cpu/run1`..`run4` (fuera del repositorio).
- **No hay productor de inputs para un lado CPU** documentado. Lo que existe es la *decodificación* de pad
  (`decomp/kofxi/src/uni.c`, familia transcrita `0x8C080034` … `0x8C080842`, ver
  `docs/research/runtime/f4-input-batch-2026-10-11.md`) y la inyección manual del versus
  (`kofxi_versus_manual` → `dream::maple::ControllerState`). No se ha localizado el código que
  *sintetiza* el buffer de un lado controlado por CPU.

Ruta de investigación pendiente (sin resolver): encontrar los escritores del buffer que consumen los
lados `0x200`. Los consumidores nombrados son `0x8C067C98` (tarea de personaje) y `0x8C06D89C`
(orden), citados en `versus.cpp` (`task_data`, `kCharTask`/`kOrderTask`) y en el parser de
`team+0x5A`.

## 3. RNG y camino de semilla

### 3.1 RNG del juego (identificado y verificado)
- `decomp/kofxi/src/libc.c:7` — estado guest `#define LIBC_RNG_STATE_ADDR 0x8C1327ECu`.
- `libc_rand` **`0x8C0FC8B8`** (`libc.c:50-63`): LCG `state = state * 0x41C64E6D + 0x3039`, retorna `(state >> 16) & 0x7FFF`.
- `libc_srand` **`0x8C0FC970`** (`libc.c:65-72`): escribe la semilla en `0x8C1327EC`.
- Estado: `verified` en `docs/decomp/kofxi/progress.md:124-125`; cubierto por `decomp/kofxi/tests/test_startup.c:349-405`
  (secuencia de semilla 1, wrap de `0xFFFFFFFF`, una sola escritura sin lecturas de srand).
- `libc_srand` figura en la tabla de despacho (`decomp/kofxi/src/dispatch_table.c:63`), pero
  **`call_targets.json` da `0x8C0FC970` = null: no hay llamante directo estático registrado.**
- El LCG está además **duplicado inline** en la ruta de daño C: `decomp/kofxi/src/uni.c:3605-3610`
  (mismo multiplicador/suma, `-4` sobre el término). Es el RNG que entra en el cálculo de daño
  (`docs/research/runtime/ash-88-damage-compute-static-2026-10-09.md:11-12`).
- RNG afecta al daño por receptor: `f4-shen-receptor-damage-components-2026-10-10.json` (citado en el plan)
  atribuye la diferencia de daño Adelheid/Benimaru a distintos RNG y selector de tabla del receptor.

### 3.2 Semilla reproducible (`--rtc-seed`)
- El único control de semilla del runtime es `--rtc-seed N` de dream-recomp: fija el reloj de consola
  (`third_party/dream-recomp/docs/runtime/boot/boot_main.cpp:1183-1186`, parseo `:1283-1284`, uso
  `:1705-1710` sobre `dream::aica::Rtc`, base MMIO `<AICA RTC 0x00710000>`).
- **Es obligatorio para reproducibilidad**: sin él dos corridas divergen (~frame 24)
  (`third_party/dream-recomp/docs/per-game-bring-up.md:330-332`).
- `scripts/run_recomp_versus.py` lo pasa (`--rtc-seed <seed>`, por defecto 1) y
  `scripts/run_recomp_arcade.py` lo toma del `session.json`.

### 3.3 Lo que falta
- **El camino de siembra del RNG del juego al arranque no está identificado**: no se sabe quién llama a
  `libc_srand` (o escribe `0x8C1327EC`) al inicio, ni si el valor procede del RTC de la AICA.
  `--rtc-seed` fija el reloj; **no hay un `--rng-seed` equivalente para `0x8C1327EC`**.
- Consecuencia: la reproducibilidad observada se apoya en el reloj de consola, no en una semilla de RNG
  inyectable verificada.

## 4. Temporizador y reloj de ronda

### 4.1 Base de tiempo TMU (existente, levantada)
- `decomp/kofxi/src/timer.c` + `decomp/kofxi/include/timer.h` + `docs/decomp/kofxi/timer.md`:
  - `timer_get_ticks` **`0x8C021DFE`** = `~TCNT0` (TMU `0xFFD8000C`, contador que desciende → invertido asciende).
  - `timer_elapsed_ticks` **`0x8C021E08`** = `end - start`.
  - `timer_scale_ticks` **`0x8C021E0E`** = `t*128/100` (usa `libc_udiv`/`libc_umod`).
  - Nombres confirmados en `recomp/games/kofxi/symbols.tsv:13-15`.
- Probado contra el modelo TMU del backend en `decomp/kofxi/tests/test_integration_host.c:92-140`
  (ascenso, wrap, factor 128/100).
- **No es el reloj de ronda**: es el mecanismo de timeout de los loaders (`timer.h` lo dice) y base de
tiempo genérica del binario. No hay celda F4 para este trío.

### 4.2 Reloj de ronda (round clock) — no identificado
- `docs/research/runtime/f4-arcade-progression-boundaries-2026-10-10.md:18`: «No se deduce el round clock
  del state_timer de animación»; el JSON conserva la limitación `"Actor state_timer is not assumed to be
  the round clock"`.
- Candidato de transición/contador (no certificado como reloj de ronda):
  - `FUN_8C0CB596` **`0x8C0CB596`** decrementa la palabra de escena `0x8C27CB90`
    (`docs/research/runtime/scene-scheduler-2026-09-23.md:19-22`; el PC `0x8C0CB678` es un store dentro de ella, no
    una función aparte). Tiene la cadena PS2 **`"TimeOver"`** (`ps2_pairs.json` entrada `0x8C0CB596`) y
    `docs/decomp/README.md:188` la rotula `TimeOver`, pero el análisis la trata como *transición común de escena*.
  - Tarea temporizada `0x8C0EA2C4`: espera a que el contador llegue a `0x0E10` (~3600 ticks ≈ 1 min a 60 Hz)
    antes de registrar `0x8C0EA364` (`scene-scheduler-2026-09-23.md:123-126`) — es un timeout de escena/attract,
    no el reloj de ronda.
  - Flags de debug de tiempo en `0x8C35AB38`: `Time Stop 0x10`, `Time Down 0x20`, `Time Over 0x40`
    (`kofxi_debug_menu.md:76-78`), útiles como punto de partida de instrumentación.

## 5. Victoria / derrota y progresión

### 5.1 Cadena de escena ya recuperada (C, verificado en aislamiento)
- Transición word `0x8C0950CC` (`docs/research/runtime/f4-scene-transition-word-2026-10-10.md`): copia word
  `0x27CB64`→`+0x66`, instala el low16 nuevo y limpia byte `0x27CAA4`; **no cambia el contador de escena ni
  decide el resultado**.
- Selector `0x8C0CD84C`, dispatcher `0x8C0CD9C4`, queries de lado `0x8C0A39C8`/`0x8C0A3AF0`/`0x8C0A3B50`,
  updates `0x0CECEC`/`0x0CED80`, lookups `0x0EB008`/`0x0EB054`, retiro de lado `0x0CEC4A`/`0x0CEE14`/`0x0CEEC4`/`0x095732`:
  cuerpos C en `decomp/kofxi/src/uni.c`, verificados por diferencial/regresión
  (`f4-scene-dispatcher-c`, `f4-scene-side-queries`, `f4-side-retirement`, `f4-scene-continuation-selector`).
  Todos declaran: **sin política de ganador, sin round clock, sin atribución causal.**
- Palabras de escena observadas: `0x8C27CB64`/`0x8C27CB66` (long empaquetado), `0x8C27CB70/71`, byte
  selector `0x3695F4` (`f4-scene-selector-keyframes`).

### 5.2 Infraestructura de escena de combate (sin C)
Direcciones nombradas en `docs/plans/plan-decompilacion-main-loop-attract-arcade.md:147-152` y
`docs/research/runtime/main-loop-cpu-only-2026-09-23.md`, todas **sin cuerpo C** en el inventario:
- `0x8C0CB790` gate de combate, `0x8C0CB978` tarea de transición/update, `0x8C0CBA64` preloader UNI,
  `0x8C0CA038` bootstrap `GAME_PLAY`, `0x8C0C9FB8` `GAME_PLAY_DEMO`, `0x8C0CA0C8`/`0x8C0C9FF8`
  (

construcción de roster), `0x8C0669EE` (CharaDirector), `0x8C0699BC` (LEADER_SELECT), `0x8C06E0F2`
  (gate de máscara).
- `0x8C0CB596` mantiene 39 hits pero `0x8C0CB790/80/978/BA64` dieron cero en la prueba de tag/KO
  (`plan-uni-secciones-abiertas.md:1356-1358`): la ruta previa está viva, el gate de transición no se activa.

### 5.3 Progresión observada (capturas, no causal)
- `docs/research/runtime/f4-arcade-progression-boundaries-2026-10-10.md`: 33.446/13.704 frames indexados;
  32 segmentos de escena; la 2.ª captura tiene **6 cruces de health signed16** en frames **3858, 5156, 6840,
  10507, 11649, 12790** (todos en escena raw `0x03020303`).
- `docs/research/runtime/f4-arcade-followups-2026-10-10.md`: orden de rivales y KO por etapa (Elisabeth,
  Benimaru, Duo Lon, K', Kula, Maxima) a partir de `actors`, no de `fighters`.
- `docs/research/runtime/ko-capture-recomp-2026-09-29.md`: captura F11 con `WINNER P1` en el frame 6296,
  **sin RAM/PC**: no atribuye función de resultado. Candidatos de ruta: `0x8C07FC16` (ruta de KO preparado),
  `0x8C0BD39E` (getter).

## 6. Cobertura actual: qué cubre una celda/verificador y qué no

| Elemento | Dirección(es) | Cubierto por | ¿Celda/verificador F4? |
|---|---|---|---|
| RNG juego | `0x8C0FC8B8`, `0x8C0FC970`, estado `0x8C1327EC` | `progress.md:124-125` (verified) + `test_startup.c:349-405` | **No** hay celda de matriz; no se declara como lote |
| Base de tiempo TMU | `0x8C021DFE/E08/E0E` | `test_integration_host.c:92-140` (modelo TMU) | **No** hay celda |
| Cadena de escena/transición | `0x8C0950CC`, `0x8C0CD84C/9C4`, `0x8C0A39C8/3AF0/3B50`, `0x0CECEC/0CED80/0EB008/0EB054`, `0x0CEC4A/0CEE14/0CEEC4/095732` | verificadores dirigidos (`f4-scene-*`, `f4-side-retirement`) | **No** hay celda de matriz; sin política de ganador |
| Gate/transición de combate | `0x8C0CB790/80/978/BA64/596`, `0x8C0CA038/9FB8/CA0C8` | ninguno | **No** (sin C) |
| Progresión observada | escenas `0x03020303`/`0x03030308` | `study_recomp_arcade_progression.py` + `f4-arcade-progression-boundaries` | Solo índice/observación, **no** equivalencia |
| Decisiones CPU / AI | — | — | **No existe** |

Celdas existentes de la matriz (`f4-mechanic-matrix-spec.toml`; 15 aceptadas, `f4-matrix-accepted-2026-10-11.md`):
ninguna es de IA/partida. La única relación tangencial es `f4-teams-tag-order-*` (cambio de miembro), que **no**
prueba control de CPU.

## 7. Lo que falta exactamente (no está en el repo)

1. **Función(es) de decisión de CPU**: no hay dirección ni nombre. Falta localizar al productor de inputs del
   lado `0x200`. Falta también confirmar si `team+0x5A != 1` es realmente control CPU.
2. **Reloj de ronda**: no hay dirección del contador de tiempo de round ni de su consumidor. `0x8C0CB596`
   ("TimeOver") es el candidato más cercano, pero el repo lo clasifica como transición común.
3. **Productor del resultado (victoria/derrota)**: no identificado. `0x8C0950CC`/selector/dispatcher no deciden
   resultado; el callback posterior a KO/TimeOver no se ha capturado.
4. **Camino de siembra del RNG**: no se sabe quién escribe `0x8C1327EC` al arranque, ni si depende del RTC.
5. **Camino versus → CPU**: `versus.cpp` no admite un lado CPU; los 43 escenarios no lo ejercen.
6. **Cuerpos C pendientes**: `0x8C0CB596`, `0x8C0CB790`, `0x8C0CB978`, `0x8C0CBA64`, `0x8C0CA038`,
   `0x8C0C9FB8`, `0x8C0CA0C8`, `0x8C0669EE`, `0x8C0699BC`, `0x8C06E0F2` y los candidatos de resultado
   `0x8C07FC16`, `0x8C0BD39E` (sin cuerpo C en el inventario `decomp/kofxi/function_manifest_tracker.tsv`).

## 8. Plan de prueba reproducible (ordenado, ejecutable sin reinvestigar)

Entorno común: mismo binario `build/recomp/games/kofxi/kofxi_boot`, flash inicial
`recomp/defaults/kofxi_unlocked_console_flash.bin`, **línea base `KOFXI_C_FUNCS=none`** (nunca `env -u`),
comparador `scripts/compare_recomp_manual_c.py`, agregador `scripts/run_f4_matrix.py`.

1. **Habilitar un lado CPU en un escenario versus** (prerrequisito de todo lo demás).
   - Confirmar la semántica de `team+0x5A` (humano vs CPU) y/o usar el flag `Cpu Select`
     (`0x8C35AB38 |= 0x00080000`). Hoy **ninguna de las dos está verificada como control CPU en partida**.
   - Implementación: extender el parser de `recomp/devices/versus.cpp` (`versus.cpp:504-553`) y el spec de
     `scripts/run_recomp_versus.py` con un campo/entorno tipo `KOFXI_VERSUS_CPU=<side>` que fije el bit.
   - Criterio de que P2 es CPU: aparece con descriptor `+0xDC` bit `0x200` en `actors`
     (`KOFXI_VERSUS_SAMPLE_OBJECTS=1`) y ejecuta acciones sin input inyectado.
2. **Alternativa sin tocar código**: usar el replay arcade ya existente
   (`scripts/run_recomp_arcade.py --replay artifacts/arcade-runs/20261010T140935.195789Z --headless`),
   que ya ejerce CPU con descriptor `0x200`. Sirve para observar, no para diferencial C.
3. **Temporizador/reloj de ronda**: instrumentar watchers sobre el candidato `0x8C0CB596`/`0x8C27CB90` y
   sobre `0x8C35AB38` (bits `0x10/0x20/0x40`) durante una corrida arcade que llegue a TimeOver/KO; recuperar el
   cuerpo (`0x8C0CB596` y siguientes) y comparar con diferencial dirigido.
4. **Victoria/derrota**: reproducir el KO de `20261010T140935` y observar `0x8C07FC16`, `0x8C0BD39E` y la
   transición `0x8C0CB596 → 0x8C0CB790 → 0x8C0CB978 → 0x8C0CBA64`; recuperar el productor del resultado.
5. **Progresión con semilla fija**: repetir el replay con el seed del `session.json` y aceptar igualdad de
   segmentos de escena y de los seis cruces de vida (frames 3858/5156/6840/10507/11649/12790); luego repetir
   con los cuerpos C activados y comparar.
6. **Añadir la celda** `ia-partida-*` a `docs/research/runtime/f4-mechanic-matrix-spec.toml` con
   `mechanic = "IA y partida"`, `instrumentation_env = { KOFXI_VERSUS_SAMPLE_RAM = "1", KOFXI_VERSUS_SAMPLE_OBJECTS = "1" }`,
   `candidate_env`, `boot_activated`, `callees_still_original`, `temporal_coverage`, `irq_directed`, y ejecutar
   `python3 scripts/run_f4_matrix.py --spec docs/research/runtime/f4-mechanic-matrix-spec.toml`.

Comandos de referencia:
```sh
# base traducida (nunca env -u)
KOFXI_C_FUNCS=none python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/<escenario>.toml --seed <N> \
  --out artifacts/versus/<base>

# replay arcade reproducible (seed viene del session.json)
python3 scripts/run_recomp_arcade.py --replay artifacts/arcade-runs/20261010T140935.195789Z \
  --headless --out /tmp/arcade-progresion

# índice de progresión
python3 scripts/study_recomp_arcade_progression.py \
  artifacts/arcade-runs/20261010T140935.195789Z/events.ndjson \
  --out /tmp/progresion.json
```

## 9. Aceptación observable del lote (propuesta, derivada de las celdas existentes)

- **CPU**: una celda con P2 bajo control de la lógica del juego (descriptor `0x200`) que pase el diferencial
  base `KOFXI_C_FUNCS=none` vs candidato C: mismas acciones/posiciones/vida por frame y mismos eventos.
- **Temporizador**: el valor del contador de ronda y su decremento coinciden por frame entre base y candidato.
- **Victoria/derrota**: mismo frame de resolución, mismo ganador y misma escena de resultado posterior.
- **Progresión**: mismo seed → misma secuencia de escenas y mismos cruces de vida que el replay de referencia.

Todos los criterios exigen, como en el resto de F4, diferencial de **conducta**; la equivalencia temporal se
declara aparte (`f4-matrix-accepted-2026-10-11.md`, sección «Lo que la aceptacion NO dice: el tiempo»).
