# Launcher offline 2P versus de KOF XI

## Uso

Desde la raíz del repositorio, con las ROM `.dec`, el payload y las dependencias
habituales del recomp instaladas:

```sh
make recomp-versus

make recomp-versus VERSUS_ARGS='--player1 ash,oswald,shen-woo --player2 kim,terry,ryo --frames 3600'

# Reutilizar el binario ya compilado:
python3 scripts/run_recomp_versus.py --player1 kyo,iori,shingo --player2 kula,k-prime,maxima

# Acciones y capturas del ejemplo, sin ventana:
python3 scripts/run_recomp_versus.py --headless --scenario recomp/scenarios/ash-vs-kim.toml

python3 scripts/run_recomp_versus.py --list-characters
```

El launcher inserta créditos y pulsa Start, navega Player Select con inputs
normales y elige el orden y líder en Order Select. Ambos lados son humanos;
P2 permanece neutral si no recibe controles o acciones del escenario.
No se fuerza una pelea escribiendo objetos o equipos directamente en RAM.

`--order1 BAC --leader1 2` coloca primero al segundo personaje elegido y lo
marca como líder. `leader` identifica el slot **original**, de 1 a 3; `order`
usa A/B/C para esos mismos slots. Hay cuarenta IDs del roster Atomiswave,
incluidos los personajes ocultos cuando el save los habilita. Los personajes
exclusivos de PS2 no están incluidos. No se permiten duplicados dentro de un equipo.

### Controles en ventana

| Jugador | Movimiento | A / B / C / D / E del juego |
|---|---|---|---|
| P1 | Flechas | Z / A / X / S / C |
| P2 (teclado inicial) | I / K / J / L | U / O / P / N / M; Start: 2; coin: 6; service/test: F4/F5 |

Correspondencia funcional: **A = `lp`, C = `hp`, E = `blowback`, B = `lk`,
D = `hk`**. El menú F1 muestra esos nombres; la [tabla de botones](../specs/botones.md)
fija los bits físicos y las claves guardadas.

P1 y P2 tienen perfiles separados. F1 abre el menú de controles: cambia `PLAYER`
con izquierda/derecha, elige `KEYBOARD` o `GAMEPAD 1/2` en `DEVICE`, y selecciona
una fila para asignarla. El primer joystick SDL queda en P1 y el segundo en P2;
ambos perfiles también aceptan teclado. P2 incluye botones, Start, coin,
service y test. Los
bindings se guardan en el mismo archivo de usuario que los de P1, en secciones
`[keyboard2]` y `[gamepad2]`; archivos antiguos conservan sus valores y reciben
los defaults de P2. Los inputs manuales se habilitan al declarar lista la pelea
y se combinan con las acciones programadas. Escape o cerrar la ventana termina
la sesión; una sesión cerrada antes de su duración aparece como incompleta. Por
defecto dura 3600 frames aproximadamente un minuto a 60 Hz; aumentar `--frames`
para sesiones largas.

Este launcher ofrece una partida Versus aislada. No inicia ni recorre Arcade, y
las entradas manuales de teclado/gamepad no se guardan como replay. Para una
repetición reproducible deben describirse como acciones con frame y duración en
el escenario TOML; el formato admite acciones independientes para ambos lados.

## Escenarios TOML

Ver [ejemplo](../../recomp/scenarios/ash-vs-kim.toml). La CLI puede reemplazar
los equipos, orden, líderes, duración, timeout y seed del archivo.

```toml
version = 1
seed = 1
duration_frames = 600
boot_timeout_frames = 12000

[p1]
team = ["ash", "oswald", "shen-woo"]
order = "BAC"
leader = 2

[p2]
team = ["kim", "terry", "ryo"]
order = "ABC"
leader = 1

[[actions]]
player = 1
at = 30
frames = 8
buttons = ["down", "lp"]

[[actions]]
player = 2
at = 120
frames = 20
buttons = ["left"]

[[captures]]
at = 60
label = "primer-golpe"
```

Los frames son relativos al evento `ready`, empezando en cero. `buttons` admite
`up/down/left/right`, `lp/hp/blowback/lk/hk/coin` y `start`. Nombres canónicos:
`lp` = A (puñetazo leve), `hp` = C (fuerte), `blowback` = E, `lk` = B (patada
leve) y `hk` = D (fuerte). Por ejemplo, el golpe B usa `buttons = ["lk"]`.
La [tabla completa](../specs/botones.md) fija los bits y los nombres históricos.
Las acciones de un mismo lado se combinan cuando se solapan. Duración y timeout
cuentan frames del guest, no segundos del host. Headless corre sin pacing de
ventana; la ventana conserva el pacing normal también durante los menús.
El seed fija el RTC inicial; los inputs manuales cambian los resultados.

`--dry-run` prepara la configuración y muestra el comando sin ejecutar el juego.
`--out ruta/nueva` elige la carpeta de resultados; debe ser una carpeta nueva.

## Artefactos y diagnóstico

Cada corrida crea `artifacts/versus/<timestamp>/` con:

- `scenario.native`: protocolo normalizado del adaptador nativo.
- `scenario.json`: equipos, órdenes, líderes (índices desde cero), seed, comando,
  SHA-256 del ejecutable y resultado.
- `events.ndjson`: navegación, estados de arranque cada 60 frames, `ready`, muestras
  de los jugadores por frame, errores y `complete`.
- `stdout.txt`, `stderr.txt` y `report.txt`: salida del runtime y estadísticas.
- `failure.ram`, si falla la comprobación nativa: RAM al detenerse. Los eventos
  `order_mismatch` muestran los personajes, órdenes y flags observados.
- `console-flash.bin`, `console-flash-final.bin` y `save/aw_bios_flash.bin`:
  persistencia aislada. La flash de consola parte del seed desbloqueado del repo;
  la flash AW comienza borrada. El launcher elimina del entorno las opciones
  heredadas `KOFXI_*`, conservando únicamente `KOFXI_DECRYPTED_DIR` para localizar
  las ROM, antes de instalar las opciones de esta sesión.

Cada captura genera `.bin` (TA), `.bin.vram`, `.bin.vram.regs` y `.ram`.
Los cuatro se toman en el callback de render, antes de dibujar en el host.
Se captura el primer render observado desde el frame solicitado; el registro
incluye el frame efectivo. No son savestates restaurables ni PNG automáticos.
Se puede renderizar la captura con la herramienta existente:

```sh
make recomp-render-capture INPUT=artifacts/versus/FECHA/capture-60-primer-golpe.bin OUTPUT=/tmp/golpe.ppm
```

Un código distinto de cero o un escenario sin `complete` se reporta como
incompleto. Consultar `stderr.txt` y los últimos eventos `boot`: un personaje
bloqueado, un estado de menú inesperado o un fallo del recomp debe quedar visible.
No reutilizar la carpeta de una corrida: evita sobrescribir su evidencia.

Si `stderr.txt` dice `kofxi cart: ... no se puede abrir ...; sin cartucho`, el
juego arranca sin ROM y el versus muere con `boot timeout` aunque la escena
siga en 0. El binario compilado dentro del contenedor hornea
`/work/recomp/../decrypted`, que no existe fuera de Docker. El launcher ahora
usa `KOFXI_DECRYPTED_DIR` si está definido y, si no, el `<repo>/decrypted`;
también falla pronto con un mensaje claro si falta
`ax3201p01.fmem1.dec`. Si usas un binario viejo o lo lanzas a mano, exporta:

```sh
export KOFXI_DECRYPTED_DIR="$PWD/decrypted"
```

## Implementación y evidencia

- Adaptador: `recomp/devices/versus.cpp`; lectura de RAM y pulsos de ocho frames,
  con separación entre pulsos de 24 frames. En el menú de orden se liberan
  los botones y se esperan 90 frames estables al aparecer la tarea o cambiar
  su contador, para dejar terminar las transiciones. La comprobación final
  también espera ese intervalo; `order_transition` y `order_mismatch` registran
  los cambios y los valores que discrepan.
- Integración: parche `0018` aplicado a copias en el build; el submódulo no se edita.
- Player Select: tareas con callback `0x8C067C98`, fase `0x8C18F184 == 17`,
  cursor en datos de tarea `+4`, cantidad elegida `+6`. La navegación usa la
  tabla original `0x8C128198`, stride 10, y las reglas de `0x8C0679F0`/`0x8C06779C`.
  Flags ocultos: `0x8C18F09A`; override de depuración: `0x8C35AB40`.
- Order Select: tareas `0x8C06D89C`, fase byte `0x8C18F1FE == 4`, cantidad
  elegida en datos `+1`. A/B/C seleccionan slots. E junto a la selección marca
  bit `0x80` en el byte de orden del miembro; evidencia en `0x8C06D966..06D96E`
  y `0x8C06DB60..06DB6C` del desensamblado original.
- Antes de `ready`, se comprueban los tres personajes, los tres slots de orden
  y las marcas de líder observadas al completar Order Select. Los botones
  de selección son `lp/lk/hp` (A/B/C del juego); el líder se marca con
  `blowback` (E). Después se exige
  control humano en ambos lados, actores válidos con el personaje inicial
  solicitado y acción cero durante 180 frames consecutivos (tres segundos), dejando
  margen al anuncio del round que todavía bloquea input después de crear actores.

La condición anterior incluye una espera conservadora para comenzar el escenario;
no equivale todavía a identificar el flag exacto que desbloquea el combate tras
el anuncio del round. Las muestras son observaciones de RAM en vblank, no una
interpretación completa de UNI ni una comprobación de efectos de cada ataque.

Estado verificado el 2026-10-01: `kofxi_boot` compila y la corrida headless
Ash/Oswald/Shen contra Kim/Terry/Ryo completa 600 frames de escenario con
ataque de P1, movimiento de P2 y captura de combate. También se comprobó la
selección de órdenes BCA/CAB y líderes en slots originales 2/3 durante la
corrección de botones. No se comprobó interacción manual de ventana en esta
revisión. Evidencia y causa del fallo: [nota de investigación](../research/runtime/offline-versus-transition-2026-10-01.md).

## Sonda UNI explícita

`--uni-probe fs_extracted/0004_0000.UNI --uni-first 0 --uni-last 90`
prepara las secciones originales y habilita una ventana relativa al inicio del
versus. Ambos límites deben estar dentro de `--frames`. Los eventos y metadata
van a `uni-probe/`; se analizan con `scripts/analyze_recomp_uni.py`.
Ver [el primer experimento de Ash](../research/animation/ash-versus-uni-2026-10-01.md).
