# Búsqueda de banderas y ajustes ocultos (10-nov-2026)

**Alcance:** barrido estático de las 63 opciones del menú de debug retail, mapa de los módulos de
depuración del binario y pruebas A/B en pelea headless. Es investigación opt-in del host: no es
aceptación de gameplay ni cierra fases del plan maestro. Complementa
[`kofxi_debug_menu.md`](../kofxi_debug_menu.md) y
[`unlock-bosses-2026-11-10.md`](unlock-bosses-2026-11-10.md). Plan de seguimiento:
[`plan-flags-por-fase.md`](../../plans/plan-flags-por-fase.md).

## Resumen

- Solo **tres words** (`0x8C35AB38/3C/40`, una por grupo) tienen lectores directos en el código:
  24 funciones del grupo 0, 9 del grupo 1 y 3 del grupo 2, todas entre `0x8C05xxxx` y `0x8C0Exxxx`.
- Con efecto **probado**: `PS GAI..MAGAKI`, `PS SAME`, `Time Stop`, `L CMD FREE`.
- Con lector pero **sin efecto medible** en nuestras pruebas: `Pause`, `Seq Stop`, `P Max`, `S Max`, y las
  ranuras sin nombre de G0 `0x01000000` y G1 `0x400` (probadas solas, con el escenario de golpes del 10-nov).
- Con efecto de **flujo**: `Stage Select` (el driver de versus no llega a pelea: aparece la pantalla
  `STAGE SELECT`).
- Sin lector estático directo: `QUICK FREE`, `SAVING FREE`, `MODE TIMEOFF`, `PIYO/GRAD MUTEKI`, `Time Down`,
  `Time Over`, `Wait`, `Still`, `P Recovery`, entre otras (ver tabla).

## Cómo se obtuvo

`scripts/scan_debug_flag_readers.py` busca las cargas literales de las tres words y, tras cada una, sigue unas
decenas de instrucciones con un seguimiento de constantes (`tst #imm,r0`, `tst rm,rn` con literal,
`and`, lecturas de byte/word) para sacar la máscara. Es **heurístico** (recorrido lineal, no sigue saltos):
una máscara es candidata y un bit sin lector puede ser leído por una ruta que el barrido no ve. Salida
resumida: 59 sitios, 35 máscaras resueltas, 7 sitios sin máscara (`0x8C05CC2E`, `0x8C05CED4`,
`0x8C05CEDA`, `0x8C05CEFA`, `0x8C05CF00`, `0x8C05D066`, `0x8C0B91E4`, todos del constructor del menú de
debug y su UI).

## Las 63 opciones y sus lectores

| # | Opción | Grupo | Máscara | Lectores (funciones) | Estado |
|---:|---|---:|---|---|---|
| 0 | MUTEKI | 0 | `0x1` | — | sin lector estático directo |
| 1 | No Life | 0 | `0x2` | — | sin lector estático directo |
| 2 | Death | 0 | `0x4` | — | sin lector estático directo |
| 3 | Undead | 0 | `0x8` | — | sin lector estático directo |
| 4 | Time Stop | 0 | `0x10` | `0x8c0a7964` | **Time Stop**: congela el reloj de ronda (probado) |
| 5 | Time Down | 0 | `0x20` | — | sin lector estático directo |
| 6 | Time Over | 0 | `0x40` | — | sin lector estático directo |
| 7 | Wait | 0 | `0x80` | — | sin lector estático directo |
| 8 | Pause | 0 | `0x100` | `0x8c05aff8`, `0x8c060640` | lector sin efecto probado |
| 9 | Still | 0 | `0x200` | — | sin lector estático directo |
| 10 | CP | 0 | `0x400` | `0x8c086b6e`, `0x8c09075a` | lector sin efecto probado |
| 11 | Rect | 0 | `0x800` | `0x8c09075a`, `0x8c098196`, `0x8c098320`, `0x8c098ec4`, `0x8c09aa3c`, `0x8c09ae84`, `0x8c09b250`, `0x8c09b3f4` | lector sin efecto probado |
| 12 | P Recovery | 0 | `0x1000` | — | sin lector estático directo |
| 13 | P Max | 0 | `0x2000` | `0x8c05aff8` | lector sin efecto probado |
| 14 | S Max | 0 | `0x4000` | `0x8c076870` | lector sin efecto probado |
| 15 | Seq Stop | 0 | `0x8000` | `0x8c0744e0` | lector sin efecto probado |
| 16 | Watch | 0 | `0x10000` | — | sin lector estático directo |
| 17 | Soft Reset | 0 | `0x20000` | — | sin lector estático directo |
| 18 | Vs Reset | 0 | `0x40000` | — | sin lector estático directo |
| 19 | Cpu Select | 0 | `0x80000` | — | sin lector estático directo |
| 20 | Stage Select | 0 | `0x100000` | `0x8c06ca7c`, `0x8c0857f4` | lector sin efecto probado |
| 21 | Sound Test | 0 | `0x200000` | — | sin lector estático directo |
| 22 | Hori | 0 | `0x400000` | — | sin lector estático directo |
| 23 | Status | 0 | `0x800000` | — | sin lector estático directo |
| 24 | COMMAND BUFF | 0 | `0x2000000` | `0x8c07c100` | lector sin efecto probado |
| 25 | Debug Disp0 | 0 | `0x80000000` | `0x8c08db72` | lector sin efecto probado |
| 26 | F PARA Disp | 0 | `0x4000000` | `0x8c0b94dc`, `0x8c0b9af0` | lector sin efecto probado |
| 27 | ACTION TOOL | 1 | `0x1` | `0x8c0b9c2c`, `0x8c0d0206` | lector sin efecto probado |
| 28 | CONVERSION | 1 | `0x2` | `0x8c09075a` | lector sin efecto probado |
| 29 | COKPIT OFF | 1 | `0x4` | — | sin lector estático directo |
| 30 | DIST ON | 1 | `0x8` | — | sin lector estático directo |
| 31 | TASK ON | 1 | `0x10` | — | sin lector estático directo |
| 32 | SEQ DISP | 1 | `0x20` | `0x8c0e322e` | lector sin efecto probado |
| 33 | SEQ TOOL | 1 | `0x40` | `0x8c0b9c2c` | lector sin efecto probado |
| 34 | PAL TOOL | 1 | `0x80` | `0x8c0d0206` | lector sin efecto probado |
| 35 | FRONT DISP | 1 | `0x100` | `0x8c091b36` | lector sin efecto probado |
| 36 | SHUTTER OFF | 1 | `0x200` | `0x8c0d1a12` | lector sin efecto probado |
| 37 | SURVIVAL | 1 | `0x800000` | — | sin lector estático directo |
| 38 | SHADOW | 1 | `0x1000000` | `0x8c0b7af0` | lector sin efecto probado |
| 39 | MEM VIEW | 1 | `0x2000000` | — | sin lector estático directo |
| 40 | QUICK FREE | 1 | `0x4000000` | — | sin lector estático directo |
| 41 | SAVING FREE | 1 | `0x8000000` | — | sin lector estático directo |
| 42 | NET ST DISP | 1 | `0x10000000` | — | sin lector estático directo |
| 43 | L CMD FREE | 1 | `0x20000000` | `0x8c07c854` | **L CMD FREE**: LDM con cualquier personaje (probado) |
| 44 | MODE TIMEOFF | 1 | `0x40000000` | — | sin lector estático directo |
| 45 | DIR SPRITE | 1 | `0x80000000` | — | sin lector estático directo |
| 46 | PS GAI | 2 | `0x1` | `0x8c067658` | **PS xxx**: desbloquea el personaje (probado) |
| 47 | PS HAYATE | 2 | `0x2` | `0x8c067658` | **PS xxx**: desbloquea el personaje (probado) |
| 48 | PS ADELHIDE | 2 | `0x4` | `0x8c067658` | **PS xxx**: desbloquea el personaje (probado) |
| 49 | PS SILBER | 2 | `0x8` | `0x8c067658` | **PS xxx**: desbloquea el personaje (probado) |
| 50 | PS JAZU | 2 | `0x10` | `0x8c067658` | **PS xxx**: desbloquea el personaje (probado) |
| 51 | PS SHION | 2 | `0x20` | `0x8c067658` | **PS xxx**: desbloquea el personaje (probado) |
| 52 | PS MAGAKI | 2 | `0x40` | `0x8c067658` | **PS xxx**: desbloquea el personaje (probado) |
| 53 | PS SAME | 2 | `0x80` | `0x8c067658` | **PS SAME**: repetir personaje en el equipo (probado) |
| 54 | DAMAGE | 2 | `0x100` | `0x8c0ba748` | lector sin efecto probado |
| 55 | BILINAER 1P | 2 | `0x200` | — | sin lector estático directo |
| 56 | BILINAER 2P | 2 | `0x400` | — | sin lector estático directo |
| 57 | BEAR REVISE | 2 | `0x800` | — | sin lector estático directo |
| 58 | PIYO MUTEKI | 2 | `0x1000` | — | sin lector estático directo |
| 59 | GRAD MUTEKI | 2 | `0x2000` | — | sin lector estático directo |
| 60 | FIX OFF | 2 | `0x4000` | — | sin lector estático directo |
| 61 | COMMAND DISP | 2 | `0x8000` | `0x8c0bb05c` | lector sin efecto probado |
| 62 | COMMAND LIST | 2 | `0x10000` | `0x8c0bb05c` | lector sin efecto probado |

**Máscaras con lector que no coinciden con una opción nombrada**

| Grupo | Máscara | Lectores | Lectura |
|---:|---|---|---|
| 0 | `0x3` | `0x8C0857F4` | `MUTEKI` (`0x1`) y `No Life` (`0x2`) se consultan juntos aquí, en la misma función que `Stage Select`: es el flujo de etapas, no el combate |
| 0 | `0x01000000` | `0x8C060640` | bit sin nombre en la tabla, comparte función con `Pause` |
| 0 | `0xFFFFFEFF` | `0x8C05AFF8`, `0x8C060640` | «cualquier flag salvo Pause»: el código de pausa de debug mira si hay algo más encendido |
| 1 | `0x400` | `0x8C076870` | bit sin nombre, misma función que `S Max` |

## Módulos de depuración del binario (por cadenas)

| Cadena | Dirección | Función que la usa | Qué parece ser |
|---|---|---|---|
| `Debug Menu` | `0x8C10A4EC` | `0x8C05C9C4` (`dbgmenu_build_ui`) | el menú de debug; init en `0x8C05D0D0` |
| `STAGE SELECT` | `0x8C111804` | `0x8C0B9354` | pantalla de selección de etapa (la activa `Stage Select`, g0 `0x100000`; lectores `0x8C06CA7C`, `0x8C0857F4`) |
| `Stage Level` / `Game Level` / `GameTimer` / `TestPlayMode` / `TestPlayNo` | `0x8C1118C4..0x8C111928` | `0x8C0B9C2C` | pantalla de herramientas (`ACTION TOOL` g1 `0x1`, `SEQ TOOL` g1 `0x40`): nivel de etapa y de juego, temporizador, modo test |
| `Mode : TestPlay` / `Mode : Option` / `OptionD_Cond` / `GuardType` / `Level %s %d(%d)` / `PlayTimer` / `ActionTimer` | `0x8C11354C..0x8C1136D0` | `0x8C0E322E` | superposición de depuración de la pelea (`SEQ DISP`, g1 `0x20`): modo de prueba, tipo de guardia del maniquí, nivel de la CPU y temporizadores |
| `LEADER SEL DEBUG` | `0x8C1105A8` | `0x8C0698A8` | selección de líder de depuración |
| `DEBUG RANKING` | `0x8C112F58` | `0x8C0D9520`, `0x8C0D95BC` | pantalla de ranking de depuración |
| `STAGE DEBUG` | `0x8C1111C4` | `0x8C087DD4`, `0x8C087E48` | utilidades de etapa |

La superposición `SEQ DISP` y la pantalla `STAGE SELECT` son lo más prometedor para jugar con el
arcade (saltar a una etapa, ver y cambiar nivel/guardia del maniquí). **No** se ha comprobado cómo
se manejan ni qué variables escriben.

## Ajustes del test menu y de la flash

Cadenas del test menu: `GAME SETTINGS` (`PLAY TIME`, `DIFFICULTY`, `CONTINUE`, `CONT.SERVICE`, `BLOOD`,
`BGM VOLUME`, `SE VOLUME`, `BUTTON SETTINGS`, `RETURN TO FACTORY SETTINGS`), `TIME RELEASE SETTINGS`
(`RELEASE TYPE` 0 a 5, `RELEASE CHARA`), `SYSTEM SETTINGS` (`LANGUAGE`, `SOUND VOLUME`), `COIN SETTINGS`
(`GAME MODE FREE PLAY`, monedas por crédito). La flash solo guarda siete registros: `SXA_TOTAL_TIME`,
`SXA_CREDIT_CONF`, `SXA_COIN_NUM`, `SXA_SYSTEM_SETTING`, `SXA_CREDIT`, `SXA_MVSPTIME`, `SXA_MVSPINFO`;
`SXA_SYSTEM_SETTING` guarda los ajustes de arriba. Sin decodificar: sería la vía (por save) para
`DIFFICULTY`, `BLOOD`, `CONTINUE` y `RELEASE TYPE`.

## Pruebas en pelea (headless, versus, escenario de golpes del 10-nov)

Cada flag solo, con `KOFXI_RAM_POKE=<word>:<valor hex>:32@0+`, comparado con el control.

| Flag | Resultado |
|---|---|
| `Pause` (g0 `0x100`) | sin diferencia (no congela la pelea) |
| `Seq Stop` (g0 `0x8000`) | sin diferencia |
| `P Max` (g0 `0x2000`), `S Max` (g0 `0x4000`) | sin diferencia en vida, stun, guard, meter ni acción |
| g0 `0x01000000`, g1 `0x400`, `CONVERSION` (g1 `0x2`) | sin diferencia |
| **`Stage Select`** (g0 `0x100000`) | el versus **no llega a pelea** (`boot timeout before requested versus became ready`): inserta la pantalla de etapa |

Que no haya diferencia **no** prueba que sean inertes: muchos son de pantalla (superposiciones), otros pueden
necesitar el modo arcade, un combo de botones (`Pause` se alterna con una combinación) o la CPU como P2.

## Observaciones del usuario sobre las páginas DEBUG (10-nov, a mano en ventana)

Medidas por el usuario, no por mí:

- **`PAUSE`**: no sirve de nada (se quitó del menú).
- **`SEQ STOP`**: **la CPU no hace nada**. Muy útil para darle la vuelta al juego contra la máquina; ahora es la
  fila `CPU STOP` de CHEATS. Falta ver si pasa lo mismo en un versus de dos humanos.
- **`RECT`**: dibuja cosas pero se ve poco, salvo en movimientos con detección de eje horizontal, donde aparece un
  **rectángulo amarillo gigante**. Hipótesis del usuario (sin comprobar): los rectángulos se dibujan siempre, pero con
  los ejes multiplicados.
- **`DEBUG DISP0`**: dibuja rectángulos ligados al render y convierte las transparencias en grises, lo que ocupa mucho
  espacio (de acuerdo con el análisis del 20-sep: quads de sprite sin textura).
- **`CP`** y **`F PARA DISP`**: sin identificar qué hacen.

`DEBUG 2` incluye ahora `QUICK FREE` y `SAVING FREE` (sin efecto medible, por petición del usuario) y `DEBUG 3` y `DEBUG 4` las
28 banderas restantes (sin lector estático directo); `Soft Reset` y `Vs Reset` quedan fuera por reiniciar el juego.

Con eso se reorganizó el menú: `DEBUG 1` agrupa lo visual (CP, RECT, DEBUG DISP0, F PARA DISP, COMMAND BUFF/DISP/LIST,
DAMAGE, SEQ DISP, FRONT DISP, SHADOW) y `DEBUG 2` las herramientas y el flujo (STAGE SELECT, P MAX, S MAX, ACTION/SEQ/PAL
TOOL, CONVERSION, SHUTTER OFF y los dos bits sin nombre).

## STAGE SELECT: la pantalla amarilla y la etapa (10-nov, tarde)

El usuario vio que con `Stage Select` aparece, tras el order select, **una pantalla amarilla sin contenido** que se
pasa con A. Es la pantalla `STAGE SELECT` del código (`0x8C0B9354`):

- Elige entre **9 etapas**: `00_CAMBODIA`, `01_JAPAN`, `02_AMERICA`, `03_RUSSIAN`, `04_SOUTH`, `05_ITALY`, `06_SPAIN`,
  `07_BOSS1` y `08_BOSS2` (cadenas en `0x8C111814..`). Cada pulsación de dos bits del pad (`4` y `8`) resta o suma 1
  al byte **`0x8C2179A1`** (0 a 8, cíclico) y escribe el nombre con la rutina de texto de depuración `0x8C01401C`.
  Lo más probable es que el recomp **no dibuje** ese texto (por eso se ve amarilla y vacía); la elección se haría a ciegas.
- La etapa **real** la decide `0x8C0857F4` y la deja en el byte **`0x8C2179A0`**: con el flag `Stage Select` toma
  `0x8C2179A1`; si la escena es `0x102` o si `0x8C27CB5D & 3 == 3` (**dos humanos**) la elige **al azar** (en nuestra
  corrida de versus salió la 6, `SPAIN`); en arcade usa la tabla de progresión `0x8C2179E1[0x8C27CA9D]`.
  Hay 11 lectores de `0x8C2179A0` repartidos por el código (fondo, datos de etapa).
- **Prueba:** escribir `0x8C2179A0` en cada vblank con 1, 5 y 8 cambia lo que se carga del cartucho (39 a 51 DMAs
  distintos, ~1 MB, respecto a la etapa elegida al azar), sin errores, y la pelea llega igual (frames 7434 a 7438).
  Con `KOFXI_CHEATS=stage5` el byte vale 5 al final de la corrida.
- Por eso el menú tiene la fila **`STAGE`** (SYSTEM): `AUTO` o una etapa. Se salta la pantalla amarilla y funciona
  también en versus de dos humanos. No se comprobó visualmente que el fondo sea el esperado.

## SOFT RESET, VS RESET y RESET GAME (10-nov, tarde)

- **`Soft Reset` (g0 `0x20000`) y `Vs Reset` (g0 `0x40000`)**: puestos una vez a mitad de una pelea de versus (frame 6600) **no
  cambian nada**: la secuencia de escenas es idéntica a la del control y el juego no limpia el bit. No tienen lector en el
  código (ninguno apareció en el barrido), así que son banderas sin efecto fuera del contexto del propio menú de debug. Están en
  `DEBUG 3` por petición del usuario.
- **`RESET GAME`** (fila de `SYSTEM`, con confirmación de dos pulsaciones) es el reset real: reinicia el programa completo
  con los mismos argumentos. Verificado headless con `KOFXI_RESTART_AT=1000`: el proceso se relanza en el frame 1000, la
  segunda ejecución arranca de cero y completa 1500 frames, con un único código de salida 0. El camino del menú (ventana) no se
  pudo ejecutar aquí; sí compila, y la lógica de confirmación se probó aparte.

## Candidatos para probar a mano

Las páginas **DEBUG 1** y **DEBUG 2** del menú del host (y las claves `dbg0/dbg1/dbg2` de `settings.txt`)
encienden estos bits. Orden sugerido y qué esperar:

1. `STAGE SELECT`: debería aparecer una pantalla de etapa tras elegir equipo (útil para saltar etapas).
2. `SEQ DISP`: texto de depuración sobre la pelea (`PlayTimer`, `ActionTimer`, `GuardType`, `Level`).
3. `ACTION TOOL`, `SEQ TOOL`, `PAL TOOL`, `CONVERSION`: herramientas de autor; pueden abrir pantallas.
4. `PAUSE` (+ combinación de botones del juego), `SEQ STOP`, `P MAX`, `S MAX`: modo de pausa de debug y
   ajustes de barras; pueden requerir la combinación de botones.
5. `COMMAND DISP`, `COMMAND LIST`, `COMMAND BUFF`, `DAMAGE`, `F PARA DISP`, `DEBUG DISP0`, `CP`, `RECT`,
   `FRONT DISP`, `SHUTTER OFF`, `SHADOW`: visuales (texto y geometría).
6. `?? G0 B24` y `?? G1 B10`: bits sin nombre con lector; sin pista de su efecto.

Los flags de la tabla «sin lector estático directo» no tienen fila: se pueden encender con
`dbg0=0x...` (por ejemplo `dbg0=0x3` para `MUTEKI` + `No Life`).

## Límites

- El barrido es estático y heurístico; los sitios sin máscara y los accesos por rutas que no sigue (saltos,
  bases calculadas) pueden esconder lectores.
- Una prueba negativa depende del escenario (un golpe conectado, sin CPU, sin combo de botones).
- Muchas opciones pueden estar compiladas con la condición fija, como ya ocurre con 59 de las 63 en el
  barrido visual del 20-sep.
