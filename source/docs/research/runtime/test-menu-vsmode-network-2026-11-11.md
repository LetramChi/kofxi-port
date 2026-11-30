# VS MODE, VERSUS LIMIT y los restos de «network/tournament» en el test menu (11-nov-2026)

**Alcance:** análisis estático del binario más pruebas en versus headless. Responde a «¿hay algo que probar con
`NETWORK PLAY MODE` o `TOURNAMENT P-TIMES`, y estaba pensado para un modo online?». No hay aceptación de gameplay.

## Respuesta corta

- **`VS MODE` (CONFIGURATION > GAME SETTINGS, página 2) sí cambia el gameplay del versus** y es lo más parecido a un «modo
  evento/torneo» que hay en el código: con `ON` el límite de victorias pasa a **1** y, según la rutina que lo lee, los lados se
  **alternan**. Se puede probar (selector `VS LIMIT` del menú del host).
- **Lo de «network» no tiene lógica de juego**: son restos de la librería de sistema compartida (`sx_*`, versión 0.90 de feb-2005).
  El juego no registra el manejador de `COMMUNICATION SETTINGS` ni contiene ninguna cadena de red. No se puede saber si KOF XI
  «iba a tener» online y se eliminó; lo que se puede decir es que **no hay código de red en este binario**.

## 1. El test menu: CONFIGURATION

Menú `CONFIGURATION` (tabla `0x8C114AE4`): `SYSTEM SETTINGS`, `CLOCK SETTING`, `GAME SETTINGS`, `COMMUNICATION SETTINGS`, `EXIT`.
La rutina que lo dibuja (`0x8C0FB68A`) elige para cada una de las cuatro primeras entradas la fila normal o la **atenuada**
(`FF606060`, segunda tabla `0x8C114B48`) según un array de «habilitada» en `0x8C132574` (1 = habilitada). Una entrada solo se puede
elegir si está habilitada.

- El juego registra **su** manejador de `GAME SETTINGS` (`0x8C05BB70`, desde `0x8C05B18C`) con la rutina `0x8C0FB608`, que además
  habilita esa entrada.
- Existe el equivalente para `COMMUNICATION SETTINGS` (`0x8C0FB652`, guarda el manejador en `0x8C38C72C`, y `0x8C0FB624` solo
  lo llama si no es nulo), pero **no tiene ningún llamador**: nadie lo registra. Tampoco hay llamadores de las rutinas que
  habilitan o deshabilitan la entrada de `CLOCK SETTING` (`0x8C0FB5A6`, `0x8C0FB5BC`).
- Cadenas de red en todo el binario: solo `NETWORK SETTINGS` (menú del sistema), `COMMUNICATION SETTINGS`, `NETWORK PLAY MODE.`
  (en el aviso de `CLOCK SETTING`: «los ajustes de fecha y hora no se pueden cambiar durante el modo de juego en red»),
  `NETWORK START1..4` y `NET ST DISP` (bandera de debug sin lector). No aparecen servidor, cliente, socket, lobby ni emparejamiento.
- `BOOKKEEPING` muestra `NORMAL START`, `CONTINUE START` y `NETWORK START1..4` (contadores de la librería, con las columnas
  `GAME_A..GAME_D`) y `TOURNAMENT P-TIMES`. Es la contabilidad genérica de la librería; **no se ha seguido quién incrementa
  cada contador**.

Lectura: el framework del test menu soporta cabinas en red y torneo, y KOF XI lo hereda sin usarlo (menú de comunicaciones sin
manejador, contadores de red sin llamadores conocidos). «Planeado y retirado» no se puede demostrar ni descartar con el binario.

## 2. GAME SETTINGS: dónde se guardan y cómo se aplican

Opciones (tabla `0x8C10F470`): página 1 `PLAY TIME` (SLOW..FAST, 5 valores), `HOW TO PLAY` (OFF/ON), `DIFFICULTY` (1..8),
`VERSUS LIMIT` (WITHOUT, BEAT BY 10/20/30), `CONTINUE`, `CONT.SERVICE`, `BLOOD` (OFF/ON); página 2 `FLASH` (OFF/ON),
**`VS MODE` (OFF/ON)**, `BGM VOLUME` y `SE VOLUME` (0..3), `BUTTON SETTINGS`.

Los valores viven en bytes consecutivos desde **`0x8C189128`** (identificados por el orden de referencia y el número de valores de
cada fila; sin ver el menú dibujado): `+1` PLAY TIME, `+2` HOW TO PLAY, `+3` DIFFICULTY, `+4` VERSUS LIMIT, `+5` CONTINUE, `+6`
CONT.SERVICE, `+7` BLOOD, `+8` FLASH, `+9` VS MODE, `+10` BGM, `+11` SE. La rutina **`0x8C0D9F10`** los copia a un bloque de
ejecución en `0x8C369E10..0x8C369E19`:

| Destino | Origen |
|---|---|
| `0x8C369E10` | PLAY TIME |
| `0x8C369E11` | DIFFICULTY |
| `0x8C369E13` | VERSUS LIMIT; **si VS MODE = 1 se sobrescribe con 4** |
| `0x8C369E17`, `0x8C369E18` | BGM, SE |
| `0x8C369E19` | máscara: BLOOD `1`, FLASH `2`, CONTINUE `4`, CONT.SERVICE `8`, (HOW TO PLAY) |

(`0x8C369E19` es el `gate` que el muestreo de versus ya publicaba: `127` por defecto.)

## 3. VERSUS LIMIT y VS MODE: qué hace el código 4

Lectores de `0x8C369E13`: `0x8C0941BC`, `0x8C0D277C`, `0x8C0D3104` y `0x8C0DA0DC`.

- `0x8C0941BC` traduce el código al límite `0x8C27CA96` (s16): 0 -> **-1 (sin límite)**, 1 -> 10, 2 -> 20, 3 -> 30 y **4 -> 1**.
- `0x8C0D277C` (fin de partida): compara el contador de victorias seguidas `0x8C3689B0` con 10, 20, 30 y, para el código 4, con **1**.
  Si lo alcanza llama a `0x8C06154C` (con 3, 1, 0) y enciende la bandera `0x8C3689B5`.
- `0x8C0DA0DC`: con el código 4 y `0x8C27CB5D & 1` en cero **conmuta el lado** del jugador (`(x+1) & 1`) y llama a `0x8C0DACF4`.

Es decir, `VS MODE = ON` se comporta como «cada partida es independiente»: no gana quien se queda en la máquina (límite de 1
victoria) y los jugadores cambian de lado. Es una lectura del código, no una observación de una partida real de dos humanos.

**Medido (versus headless, `time10,judge1`, misma semilla):**

| Caso | Contador `0x8C3689B0` | Bandera `0x8C3689B5` |
|---|---|---|
| normal | 1 (frame 9207) | **0** siempre |
| código 4 (`8C369E13=4` o el cheat `vsmode`) | 1 (frame 9207) | **1** a los 97 frames (9304), y vuelve a 0 en el 13142 |

Qué hace exactamente esa bandera (cerrar la sesión de dos jugadores, mandar a la pantalla de fin...) **no se determinó**.

## 4. Cómo probarlo

- En el menú del host: `SYSTEM` > `VS LIMIT` (`AUTO` / `NONE` / `10 WINS` / `20 WINS` / `30 WINS` / `EVENT (1)`), o los tokens `vsmode` y
  `vslimit0..vslimit3` en `KOFXI_CHEATS` / el archivo de cheats en caliente. Escribe el byte `0x8C369E13` en cada vblank.
- Persistente, por el camino del juego: test menu > `CONFIGURATION` > `GAME SETTINGS` > página 2 > `VS MODE` = `ON` > `SAVE&EXIT`
  (con `--flash-persist`). No se pudo ejercitar ese camino completo aquí.

## 5. Límites

- Los mapas de bytes se infirieron del código y de las tablas del menú; no se vio la pantalla. Un cambio hecho desde el test menu
  no se pudo localizar en la flash (las pruebas de navegación no aislaron el byte).
- La rama del código 4 se vio en un versus con la escalera del arcade, no con dos humanos.
- Queda por seguir: el llamador del contador `TOURNAMENT P-TIMES`, los de `NETWORK START1..4`, y el efecto de `0x8C06154C(3,1,0)`.
