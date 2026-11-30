# ALL BOSSES, SAME CHARS, ONE HIT KILL, JUDGEMENT P1 WIN, ROUND TIME y TIME STOP en el menú del host (10-nov-2026)

**Alcance:** dos opciones opt-in del host. No son aceptación de gameplay ni
equivalencia independiente; no cierran ninguna fase del plan maestro.

## Origen de ALL BOSSES

Comparación byte a byte de `gdrom_KOFXI_v5.bin` y `gdrom_KOFXI_v5_AllFighters.bin`
(ports NAOMI de Darksoft, 240 MiB cada uno): difieren en **1 byte**, `fmem1+0x5675A`
(`0x8C06665A`), `00` -> `FF`. Es el inmediato de `mov #0,r2` en la rutina
`0x8C066646`, que calcula la máscara de liberación (`0x8C18F09A`): empieza en 0 y
suma un bit por cada una de 5 etapas de time release cuyo umbral de
`SXA_TOTAL_TIME` se supera. Los lectores (`0x8C067700..`) consultan los bits
`0x01..0x40`; con `0xFF` quedan activos también `0x20` y `0x40`, que ningún umbral
enciende (hipótesis: los extras Magaki/Shion; **bit a personaje sin confirmar**).
El resto de diferencias Darksoft vs. Atomiswave (carga GD-ROM, literales de
hardware, flash en blanco) es idéntico en ambos ports y **no** desbloquea nada.

## Implementación

- `recomp/patches/0071-menus-unlock-bosses.patch`: fila `ALL BOSSES` en SYSTEM
  (bajo `MODE`), clave `unlock_bosses`, y `ONE HIT KILL` en CHEATS.
- `recomp/devices/kofxi_cheats.{h,cpp}`: `unlock_bosses` escribe `0xFF` en
  `0x8C18F09A` cada vblank (PC 0). Token `unlock` en `KOFXI_CHEATS`.
- Límite: la rutina recalcula la máscara al invocarse (callers `0x8C06691C` y
  `0x8C06998C`), así que puede haber hasta un vblank con el valor por tiempo antes de
  que el host reescriba. No se midió en ventana.

## ONE HIT KILL

Generaliza `P2 HEALTH = 1`: selector OFF / P1 / P2 / BOTH (`cheat_p1_ko`,
`cheat_p2_ko`; tokens `ko1`, `ko2`, `ko`). Deja el punto activo con 1 de vida cada
vblank; `all` no lo incluye.

## JUDGEMENT P1 WIN y ROUND TIME (arcade solo con CPU)

Objetivo: recorrer el arcade ganando por tiempo con P1 inerte y la CPU en 2P.

- `judge_p1`: escribe `+90` en el s16 `0x8C27D392` cada vblank. El timeout
  (`0x8C0CC484`) decide por el signo (positivo = P1); un golpe del CPU resta como
  mucho ~12, así que sigue positivo hasta la siguiente reescritura. Un KO a P1
  lo fijaría en -90 (con vida infinita no ocurre).
- `round_time`: si el reloj real `0x8C27CB78` (leído con signo) está entre N+1 y 99, lo
  baja a N. Los valores fuera de 0..99 no se tocan, porque el underflow del contador
  es lo que dispara el timeover (`0x8C35BF24` bit `0x00040000`) y reponerlo lo
  impediría. 1 s de reloj = ~93 frames (~1,55 s reales): 10 s de reloj = ~15 s reales.
- Se combina con los cheats existentes de vida/super/tag de P1 (se aplican en todos los
  modos, también arcade).
- Traza `KOFXI_CHEAT_TRACE`: columnas 8-10 nuevas = reloj real, judgement, timeover.
- Tokens: `judge1`, `timeN` (N 1..98). Claves: `cheat_judge_p1`, `cheat_round_time`.

**Riesgos abiertos (sin medir):** (1) si el reloj corre durante las entradas, un tope
fijo puede agotarse antes de la pelea (la entrada de K' espera al reloj); habría que
armar el tope al empezar la pelea; (2) no se ha probado que el arcade avance igual
(ranking, jefes, final) cuando las rondas se ganan por tiempo; (3) el pin de vida a
`0xFFFF` no se midió en todas las rutas.

## Por qué el headless de Linux «no llegaba a la pelea»

No eran bibliotecas. El binario compilado en Docker lleva grabada la ruta
`KOFXI_DEFAULT_DECRYPTED_DIR=/work/recomp/../decrypted` (la del contenedor); al
ejecutarlo en el host imprime `kofxi cart: ... no se puede abrir ...; sin cartucho`, el
juego no lee ROM (`GD-ROM sectors read: 0`, accesos sin mapear a `0xA05F7000..7080`) y se
queda en `pc 0x8c0fd2f8` sin pasar del arranque. Solución: ejecutarlo con
`KOFXI_DECRYPTED_DIR=<repo>/decrypted`.

## Prueba en pelea real (headless, versus, 10-nov)

`KOFXI_DECRYPTED_DIR=<repo>/decrypted KOFXI_CHEATS=judge1,time10,health1
KOFXI_CHEAT_TRACE=... kofxi_boot --mode versus --max-frames 16000`:

- Ronda 1: el reloj parte en **10** al empezar la pelea (frame 5969), baja 1 por ~93
  frames, llega a 0 y el flag `timeover` pasa a 1 en el frame 6941 con judgement 90; la
  escena cambia a la de cierre de ronda (50529032) en 7349.
- La ronda siguiente (frame 9569) vuelve a arrancar con reloj **10**: el tope se
  re-aplica en cada ronda.
- Sin cheats, versus arranca con vida 112/112 y reloj 99 que baja desde el primer frame
  de pelea: el reloj **no** corre durante la entrada (a diferencia de lo temido), así que
  el tope de N segundos mide pelea.
- A los ~14789 frames la escena pasa a 328193 con P2 en vida 0 y P1 en 65535 (fin del
  set). No se verificó quién ganó cada ronda (`result.side_bits` queda en 0 en versus), ni
  cómo sigue el arcade después.
- No se reprodujo el «0 de vida en ambos» que reportó el usuario: en versus sin cheats
  las vidas arrancan en 112.

## Prueba de ALL BOSSES (headless, versus, 10-nov)

Spec con P1 = Shion (id 38), Magaki (id 39) y Ralf (0); P2 = 7, 6, 9 (ids de
`uni-structure-corpus`: `0x26` Shion, `0x27` Magaki), mismo binario y semilla:

| `KOFXI_CHEATS` | Resultado |
|---|---|
| (vacío) | falla en el frame 3124: `requested character has no available selection path` |
| `unlock` | selección completa, pelea lista en el frame 5973 con Shion de punto (vida 112) y 300 frames de pelea |

Confirma que `unlock` (máscara `0x8C18F09A` = `0xFF`) hace seleccionables a Shion y Magaki
en el char select del juego. Limitación: el selector de equipos del lanzador
(`char0..5` en `settings.txt`) solo acepta ids < 33, por lo que ahí no se pueden elegir; sí
en el char select normal.

## ¿Save/NVRAM o runtime? (10-nov, headless versus, mismo binario y semilla)

Equipo P1 con ids a probar, selección real en el char select, sin cheats salvo lo indicado:

| Ids | Flash | Resultado |
|---|---|---|
| 33, 34, 35 y 36, 37 | `recomp/defaults/kofxi_unlocked_console_flash.bin` | seleccionables (pelea lista) |
| 33, 34, 35 y 36, 37 | flash en blanco (sintetizada) | `no available selection path` |
| 38 (Shion), 39 (Magaki) | flash desbloqueada | `no available selection path` |
| 38, 39 | flash desbloqueada + `KOFXI_RAM_POKE=8C35AB40:60:32@0+` | `no available selection path` (**prueba mal hecha**: `60` se lee en decimal = `0x3C`, que no incluye el bit de Magaki; ver corrección abajo) |
| 38, 39 | `KOFXI_RAM_POKE=8C35AB40:0x60:32@0+` (flags de debug PS SHION + PS MAGAKI) | seleccionables (pelea lista en el frame 5976) |
| 38 | `KOFXI_RAM_POKE=8C35AB40:0x20:32@0+` (solo PS SHION) | seleccionable (frame 5952) |
| 38, 39 | `unlock` (máscara `0x8C18F09A` = `0xFF`) | seleccionables |

Lectura: los 5 personajes de time release dependen del contador de tiempo del save (el
fixture lleva 383 817 603, por encima de los 5 umbrales); Shion y Magaki dependen de los bits
`0x20`/`0x40` de la máscara, que `0x8C066646` pone a 0 en cada cálculo y que ningún umbral de
tiempo enciende. **Corrección:** los flags de debug `PS xxx` de `0x8C35AB40` sí los
desbloquean (ver «Entorno del byte»). Esos flags viven en la BSS, que el CRT pone a cero en
cada arranque, y no se guardan en la flash: tampoco hay vía por save. Quedan el parche de
programa (el byte `fmem1+0x5675A`) o escribir los flags en runtime. El formato de la NVRAM de un Atomiswave real no se verificó (aquí es la flash
de consola del recomp).

## Entorno del byte: qué más hay cerca (10-nov)

**Lector por personaje** `0x8C06779C(ctx, id, flag)`: devuelve 1 si el personaje está bloqueado
(o ya elegido por el otro lado). Para los ids 33..39 el personaje queda **desbloqueado si el
bit correspondiente de la máscara `0x8C18F09A` está activo, o si su flag de debug está activo
en `0x8C35AB40`**:

| id | máscara `0x8C18F09A` | debug `0x8C35AB40` | personaje (menú de debug) |
|---|---|---|---|
| 33 | `0x01` | `0x01` | PS GAI |
| 34 | `0x02` | `0x02` | PS HAYATE |
| 35 | `0x04` | `0x04` | PS ADELHIDE |
| 36 | `0x08` | `0x08` | PS SILBER |
| 37 | `0x10` | `0x10` | PS JAZU |
| 38 | `0x20` | `0x20` | PS SHION |
| 39 | `0x40` | `0x40` | PS MAGAKI |

Además `0x8C35AB40` bit `0x80` (**PS SAME**) permite elegir el mismo personaje en ambos lados
(la rutina recorre los 3 miembros de `0x8C27CCA0 + lado*0x1F8` y devuelve 1 si el id ya está).
La rutina sale por una tabla `0x8C128198` (10 bytes por personaje) cuyo primer byte decide
si el personaje es restringido (>= 1) o siempre disponible.

La máscara solo la escribe `0x8C066646` (a 0 al entrar, un OR por etapa de tiempo); las otras
referencias son lectores. El bloque que sigue en RAM (`0x8C18F09C`, 47 dwords) es una tabla
de punteros que se liberan en `0x8C067658`, no flags de configuración. Las constantes
`90/20/60/10` de `0x8C066624` (en `0x8C18EF28..2E`) y `0x8C18F182` son parámetros de HUD de
ese mismo módulo, sin significado de ajuste confirmado.

**Los flags de configuración están en el menú de debug retail** (`g_dbgmenu_flags` en
`0x8C35AB38`, una word por grupo; 63 opciones; ver `docs/research/kofxi_debug_menu.md`).
Cerca de los de personajes (grupo 2, `0x8C35AB40`) hay, entre otros: `DAMAGE` `0x100`,
`BILINAER 1P/2P` `0x200/0x400`, `PIYO MUTEKI` `0x1000`, `GRAD MUTEKI` `0x2000`,
`FIX OFF` `0x4000`, `COMMAND DISP/LIST` `0x8000/0x10000`; y en el grupo 1 (`0x8C35AB3C`):
`SURVIVAL`, `SHADOW`, `MEM VIEW`, `QUICK FREE`, `SAVING FREE`, `L CMD FREE`, `MODE TIMEOFF`
(`0x40000000`), `DIR SPRITE`. En arranque limpio todas están a 0 y nada las guarda ni las
limpia por frame.

### Barrido de efectos medibles (headless, versus, 10-nov)

Cada flag se pone solo con `KOFXI_RAM_POKE=<word>:<valor en hex>:32@0+` (ojo: sin `0x` el
valor se lee en decimal) y se compara con un control sin flag, mismo binario y semilla. Escenario:
P1 = 0,1,2 y P2 = 7,6,9; P2 camina y pega fuerte cada 45 frames durante 1500 frames de pelea
(solo conecta un golpe: P1 pasa de 112 a 84 de vida y de 112 a 91 de stun); variante con P1
manteniendo atrás para medir el guard. Se comparan vida, stun, guard, meter, reloj, timeover y
acción de ambos.

| Flag | Word / bit | Resultado |
|---|---|---|
| **PS GAI..MAGAKI** | `0x8C35AB40` `0x01..0x40` | **desbloquean** los ids 33..39 en el char select (probado 38/39) |
| **PS SAME** | `0x8C35AB40` `0x80` | **permite repetir personaje dentro del equipo**: pulsando lp tres veces en Benimaru el equipo queda `(5,5,5)`; sin el flag `(5,4,3)`. Entre lados ya se podía repetir sin flag |
| **Time Stop** | `0x8C35AB38` `0x10` | **congela el reloj de ronda en 99** durante los 1500 frames medidos (el control baja 99 -> 83) |
| MODE TIMEOFF | `0x8C35AB3C` `0x40000000` | sin efecto en el reloj de versus |
| PIYO MUTEKI, GRAD MUTEKI, DAMAGE | `0x8C35AB40` `0x1000`, `0x2000`, `0x100` | sin diferencia: el stun baja igual (112 -> 91), el guard igual (112 -> 92) y la vida igual |
| MUTEKI, No Life, Death, Undead | `0x8C35AB38` `0x1..0x8` | sin diferencia |
| Time Down, Time Over, Wait, Still | `0x20`, `0x40`, `0x80`, `0x200` | sin diferencia |
| P Recovery, P Max, S Max, Seq Stop | `0x1000`, `0x2000`, `0x4000`, `0x8000` | sin diferencia |

### QUICK FREE, SAVING FREE y L CMD FREE (10-nov)

| Flag | Prueba | Resultado |
|---|---|---|
| **L CMD FREE** (`0x8C35AB3C` `0x20000000`) | JOKER de Oswald (punto) con el líder forzado al slot 1 (`0x8C27CBA5` = 1 = `team+0x51`, que es lo que compara la rutina `0x8C07C854`) | **sin el flag** JOKER no sale (acción 160); **con el flag** sale (acciones 222, 223, 224) y consume el gauge |
| QUICK FREE (`0x04000000`) | Quick Shift: el skill bar baja de 224 a 113 | idéntico con el flag: sin efecto |
| SAVING FREE (`0x08000000`) | Saving Shift: el skill bar baja de 224 a 0 | idéntico con el flag: sin efecto |

Estático: `L CMD FREE` lo lee la rutina `0x8C07C854` (comprobación de disponibilidad de un comando): si
el comando tiene el atributo de líder (bit `0x4`), exige que el personaje sea el líder
(`0x8C27CBA5 + lado*0x1F8`, comparado con el slot del personaje); con el flag salta esa comprobación.
Para `QUICK FREE` y `SAVING FREE` no hay ningún lector directo del bit. Nota de método: con el
escenario `oswald-joker` sin forzar `team+0x51`, Oswald saca JOKER aunque el driver ponga el líder en
otro slot, porque `team+0x51` queda en 0 (el driver marca el líder en `member+0x10` bit `0x80` pero esa
variable no cambia), así que ese escenario no ejerce el chequeo por sí solo.

### ¿Time Stop es de selección o de pelea?

De pelea. Su único lector es `0x8C0A7964` (en `0x8C0A7C48`, `tst #16`), la función que actualiza el
reloj de ronda y el judgement; se midió el reloj de ronda fijo en 99 durante la pelea. Si congela también el
contador de la pantalla de selección no se probó.

Lectura: la mayoría de las opciones del menú de debug retail no tienen efecto observable (de
acuerdo con el barrido visual del 20-sep: solo `Debug Disp0` y `CP` hacían algo). Los que sí
actúan son los `PS xxx` (desbloqueo), `PS SAME` y `Time Stop`. Límites: un solo escenario y
un solo golpe conectado; un flag sin efecto aquí podría actuar en otro contexto (modo arcade,
CPU como P2, otros personajes). Sin probar: `SURVIVAL`, `Cpu Select`, `Stage Select` y el resto del grupo 1.
Plan de búsqueda por cercanía a las fases: [`plan-flags-por-fase.md`](../../plans/plan-flags-por-fase.md);
herramienta A/B: `scripts/probe_debug_flag.py`.

### Opciones del host que usan estos flags

`SAME CHARS` (SYSTEM, `same_chars`, token `same`), `TIME STOP` (CHEATS, `cheat_time_stop`,
token `timestop`) y `LDM ANY CHAR` (CHEATS, `cheat_ldm_any`, token `ldm`, flag L CMD FREE) escriben solo sus bits y los limpian al apagar la opción; `ALL BOSSES`
ahora también enciende `PS GAI..MAGAKI` además de la máscara. Verificado con el binario
nuevo: `unlock` -> Shion/Magaki seleccionables, `timestop` -> reloj fijo en 99, `same` ->
equipo `(5,5,5)`, `ldm` + líder forzado al slot 1 -> JOKER sale (222/223/224). `TIME STOP` con `ROUND TIME` activos a la vez deja el reloj fijo en el tope.

### BILINAER 1P/2P: flag muerto en el código (10-nov, análisis estático)

Pregunta: ¿tiene efecto `BILINAER 1P/2P` (`0x200`/`0x400` en `0x8C35AB40`, grupo 2)? En vez
de un barrido por runtime (no mide filtrado de texturas, solo vida/stun/guardia/reloj), se
buscaron en el payload completo de `decrypted/ax3201p01.fmem1.dec` (1,16 MiB) **todas** las
referencias al literal `0x8C35AB40`: en SH4 un `tst` contra un bit >= `0x100` no puede usar
inmediato de 8 bits, así que cualquier lectura real de esos bits tiene que cargar la
dirección desde un literal pool. Hay exactamente 6 ocurrencias:

| Dirección del literal | Máscara leída ahí | Uso |
|---|---|---|
| `0x8C067748`, `0x8C06789C`, `0x8C0678F4` | `0x01..0x80` | PS GAI..MAGAKI / PS SAME (char select, ver arriba) |
| `0x8C0BA7CC` | `0x100` | DAMAGE (llama una función con `r4=-1` si está activo) |
| `0x8C0BB078` | `0x10000` | COMMAND LIST |
| `0x8C0BB528` | `0x8000` | COMMAND DISP |

Ninguna de las 6 prueba `0x200` ni `0x400`, y no hay una séptima referencia al literal. Con
eso: `BILINAER 1P/2P` no se lee en ningún punto del código del juego retail; el flag está
desconectado, no solo "sin diferencia observable" como DAMAGE/PIYO/GRAD en el barrido de
arriba, sino verificado que ningún código puede reaccionar al bit, por ausencia total de
lectura en más de un millón de bytes de payload.

Límite: no descarta un acceso indirecto por offset desde otro puntero (p. ej. desde el grupo
1, `0x8C35AB38`, +8) que no reusara el literal de `0x8C35AB40`; en contra de esa hipótesis,
las 6 lecturas confirmadas siempre repiten su propia copia del literal en vez de indexar
desde una base cercana, que es el patrón consistente del compilador en todo el resto del
módulo.

## Variante a nivel de ROM (sin host ni save)

`scripts/make_allfighters_rom.py --out <dir>` parte de `decrypted/ax3201p01.fmem1.dec`
(original), exige `E2 00` (`mov #0,r2`) en `0x5675A`, cambia ese byte a `FF`, cifra con
`src/aw_crypto.py` (clave `0xD3`) y comprueba que descifrar reproduce la `.dec`. Salida de
la corrida del 10-nov: `bytes cambiados: ['0x5675a']`, ida y vuelta OK; la `fmem1` cifrada
queda en `<dir>/rom/ax3201p01.fmem1` (8 MiB, SHA-256 `ff0c5685…`, **no se versiona**). Es el
mismo cambio de un byte que distingue `gdrom_KOFXI_v5_AllFighters` de `gdrom_KOFXI_v5`.
Se usa sustituyendo solo esa fmem1 en un set Atomiswave original.

Límites: no se ejecutó esta ROM en un emulador (el recomp compila el payload de la fmem1
en tiempo de build, así que no la ejecuta sin recompilar); la evidencia de que el valor
`0xFF` en la máscara habilita a Shion y Magaki es la prueba por runtime de arriba.

## SAME CHARS a nivel de ROM (sin flag de debug ni host)

El cheat `same` del host solo escribe el bit `0x80` (PS SAME) en `0x8C35AB40` cada vblank
(ver arriba); no sirve fuera del recomp. Desensamblado (capstone, SH4) de
`0x8C06779C(ctx, id, flag)` en el tramo `0x8C0678D8..0x8C067926`:

```
8C0678D8: mov.l @r15,r1
8C0678DA: tst r1,r1
8C0678DC: bf 0x8c06792e        ; personaje ya bloqueado por id -> retorna bloqueado
8C0678DE: mov.l 0x8c0678f4,r0  ; r0 = &0x8C35AB40 (flags de debug, literal reusada)
8C0678E0: mov.l @r0,r0
8C0678E2: tst #128,r0          ; bit 0x80 (PS SAME)
8C0678E4: bf 0x8c06792e        ; si el bit está activo, salta el bucle de "ya elegido"
8C0678E6: mov #0,r2            ; si no, i = 0
...                            ; bucle 0x8c0678f8..0x8c067926: recorre los 3 miembros del
                                ; propio lado (0x8C27CCA0 + lado*0x1F8, stride 0x20) y pone
                                ; resultado = 1 (bloqueado) si el id ya está en el equipo
8C06792E: mov.l @r15,r0        ; retorna el resultado acumulado
```

Patch: cambiar el `bf` de `0x8C0678E4` (condicional) por un `bra` al mismo destino
(incondicional). Mismo opcode de 16 bits y mismo desplazamiento (`0x23`); solo cambia el
byte alto, `0x8B -> 0xA0`. El `bra` tiene delay slot (a diferencia de `bf`), así que la
instrucción siguiente (`mov #0,r2`) se ejecuta de todos modos antes de saltar; no tiene
efecto porque `r2` no se usa después del salto. Con esto el bucle de "ya elegido" nunca se
ejecuta: personaje repetible en el equipo sin leer ni escribir `0x8C35AB40`, en cualquier
emulador u hardware real.

`scripts/make_samechars_patch.py --out <dir>` parte de `decrypted/ax3201p01.fmem1.dec`
(original), exige `23 8B` (`bf #0x23`) en `0x579E4`, cambia el byte en `0x579E5` a `A0`,
cifra y comprueba la ida y vuelta. Salida de la corrida del 10-nov: `bytes cambiados:
['0x579e5']`, ida y vuelta OK; `fmem1` cifrada en `<dir>/rom/ax3201p01.fmem1` (8 MiB,
SHA-256 `3d490d0d…`, **no se versiona**). Verificado con capstone que el byte parcheado
desensambla como `bra 0x8c06792e` en vez de `bf`.

Aplicado también sobre la `fmem1` ya parcheada con ALL BOSSES en
`kofxi for AW multi/ax3201p01.fmem1` (carpeta de trabajo del usuario, no versionada):
mismo offset `0x579E5`, mismo cambio de byte, sin tocar `0x5675A`. Backup previo en
`ax3201p01.fmem1.before-samechars-backup`.

Límites: no se ejecutó en un emulador ni en hardware real, solo verificado por
desensamblado + ida y vuelta de cifrado. No se comprobó que el resto del char select
(orden de equipo, HUD) tolere miembros repetidos fuera del recomp.

## ONE HIT KILL y vida

Ambos escriben el mismo campo (vida del punto activo, `team+0x150+punto*0x20+4`): HEALTH
INF fija `0xFFFF` y ONE HIT KILL fija `1`. Si se activan para el mismo lado en el mismo
vblank, gana ONE HIT KILL (se escribe después). Se podrían fundir en una sola fila por lado
(NORMAL / INF / 1 HIT).

## Docker

`make recomp-docker-build | -test | -run | -shell` (ver `Makefile`) y el servicio `run` de
`recomp/docker/compose.yaml`, que ejecuta el binario dentro del contenedor con el repo en
`/work` (la ruta de ROMs grabada en el binario es válida ahí). Ejemplo:
`make recomp-docker-run MODE=versus FRAMES=9000 CHEATS=judge1,time10 TRACE=1`.
`make` no estaba instalado en la máquina de la prueba: se ejecutaron a mano los mismos
comandos de compose (build, tests, run), no los targets.

## Menú durante la partida

`F2` o `P` abren el menú en cualquier momento con la ventana; el invitado queda en pausa
mientras está abierto y los cambios de CHEATS/ALL BOSSES se aplican al instante al
cerrarlo o al cambiar la fila. Modo, equipos y escala quedan para el siguiente arranque.

## Prueba pendiente (en ventana)

```sh
KOFXI_CHEATS=health1,super1,tag1,judge1,time10 KOFXI_CHEAT_TRACE=/tmp/cheats.csv \
  kofxi_boot --config recomp/games/kofxi/kofxi.toml --window --mode arcade
```
En la traza, `clock` debe quedar en <=10 al empezar la pelea, `judgement` en 90 y
`timeover` pasar a 1 al agotarse; la ronda debe darla P1.

## Lo que no se pudo comprobar

- ONE HIT KILL no se ejerció en juego. Compilación Docker OK; 5 tests unitarios de cheats pasan; humo headless: `judge1` deja
  `0x8C27D392` = 90 y la traza trae las columnas nuevas.
- Aviso del usuario: en el modo versus del lanzador ambos jugadores aparecían con
  0 de vida y morían de un toque. No se reprodujo; el perfil versus no escribe vida
  (solo training lo hace, a 112). Falta su `settings.txt` y la sesión
  (`events.ndjson`) para localizar la causa.

## Corrección de la vida infinita y reorden del menú (10-nov, tarde)

- **Fallo:** `HEALTH INF` fijaba la vida del punto activo a `0xFFFF`. Leído con signo es -1, y al apagar el cheat la
  barra quedaba rota (en cero) con el personaje a un golpe de morir; `ONE HIT KILL` además dejaba la vida en 1 al apagarlo.
  Es probablemente lo que se veía como «0 de vida y se mueren de un toque».
- **Arreglo:** la vida infinita rellena el punto activo a **112** (el máximo) en cada vblank, y al apagar la vida (infinita o
  de un golpe) se devuelve el punto activo a 112. Un golpe que quite más de 112 entre dos vblanks todavía mata (no medido).
  Verificado en pelea real con recarga en caliente: `health1` -> P1 en 112; `ko1,cpustop` -> P1 en 1 y el bit `0x8000` de
  `0x8C35AB38` encendido; `none` -> P1 de vuelta en 112 y el bit apagado. La primera versión del arreglo no restauraba la
  vida cuando ya no quedaba ningún cheat activo; la prueba lo detectó y se corrigió.
- **Menú:** una sola fila de tres estados por lado (`NORMAL` / `INFINITE` / `1 HIT`) sustituye a `HEALTH INF` + `ONE HIT KILL`,
  de modo que no hay combinaciones contradictorias; `PAGE` es la primera fila en todas las páginas; `CPU STOP` es nueva; los
  selectores de equipo `P1/P2 A/B/C` solo salen en training.
- **Versus libre:** el driver del versus de producto ya no elige equipos ni orden: mete crédito y Start hasta la selección y
  deja que los dos jugadores elijan (spec con `free 1`). Verificado headless sin entradas: tras el último Start (frame 3114) el
  driver no vuelve a pulsar, no hay error ni timeout y la partida llegó a pelea sola en el frame 7437 (el juego elige solo
  al agotarse el contador de selección). No se probó con dos mandos reales.

## Etapa y páginas DEBUG 3 y 4 (10-nov, tarde)

- `STAGE` (SYSTEM, `cheat_stage`, token `stage0`..`stage8`): fuerza el byte de etapa `0x8C2179A0` en cada vblank. Análisis en
  [`debug-flags-search-2026-11-10.md`](debug-flags-search-2026-11-10.md). Verificado en versus headless (`stage5` -> byte = 5,
  pelea lista en el frame 7435, assets de etapa distintos).
- Páginas `DEBUG 3` y `DEBUG 4` con las 28 banderas restantes del menú de debug (sin lector estático directo) y `QUICK FREE` /
  `SAVING FREE` en `DEBUG 2`. 63 tests unitarios y la prueba de lógica del menú pasan.

## Reset del ROM (10-nov, noche)

`RESET GAME` en `SYSTEM` (`kofxi_restart.{h,cpp}`, parche `0071`): guarda ajustes y relanza el ejecutable con los mismos
argumentos; token de prueba `KOFXI_RESTART_AT=N`. 65 tests unitarios pasan (incluye la recordada de la línea de comandos y el
entrecomillado de argumentos de Windows). En Windows se usa `_execv`; **no se pudo compilar ni ejecutar aquí**. Un lanzador que
espera al proceso (como `run_recomp_freeplay_windows.py`) verá terminar el original en Windows aunque el juego siga en el proceso nuevo.

## JUDGEMENT con empate (10-nov, noche)

`JUDGEMENT` pasa a ser `OFF` / `P1 WIN` / `DRAW` (`cheat_judge`, tokens `judge1` y `draw`). `DRAW` escribe 0 en el score
(`0x8C27D392`). El timeout (`0x8C0CC254`) devuelve 0 si el score es positivo, 1 si es negativo y, con score 0, 2 (empate) **solo
si las dos cuentas de líder por lado coinciden**; si no, decide por esas cuentas.

Medido en versus headless con `time10` y semilla fija: con `DRAW` ambos actores salen del combate 180 frames antes que con
`P1 WIN` y las **dos vidas pasan a 0** (doble KO, «ambos pierden»); la partida cae en la cadena de pantallas de fin/continue
(escenas `327939`, `131076`, `262400`, `524548`, `17039618`) y luego en un set nuevo. En la escalera del arcade un empate se
parece, pues, a una derrota; en un versus real quedaría por ver.

**`P2 WIN` descartado:** se probó con -90 y dio el mismo resultado observable que `P1 WIN` (mismos avances de punto) en un versus
sin golpes, así que no se puede afirmar que decida el ganador; no se ofrece. Hallazgo sobre el entorno de la etapa y la paleta en
[`match-setup-memory-2026-11-10.md`](match-setup-memory-2026-11-10.md).
