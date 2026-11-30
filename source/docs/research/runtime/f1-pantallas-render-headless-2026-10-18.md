# F1 · Nombres de pantalla por render headless (2026-10-18)

Base: `9e3ec37`. Estado: **F1 cerrado** para las pantallas pedidas; quedan
variantes de contenido, no identidades pendientes. Los tres puntos que §6 dejó
abiertos se cerraron el 19 de octubre en
[obs01-pantallas-pendientes-2026-10-19.md](obs01-pantallas-pendientes-2026-10-19.md).
Cierra el frente F1 de [frentes abiertos](f4-frentes-abiertos-2026-10-18.md) y
aporta la evidencia visual de OBS-01 del
[plan de validación](../../plans/plan-validacion-original-y-recuperacion.md).

No hizo falta ventana ni la máquina con display: el binario de arranque vuelca la
lista de dibujo del TA y el repo ya trae un rasterizador sin ventana. Las capturas
están en `docs/research/images/f1-2026-10-18/`.

## 1. Resultado: word → pantalla

El campo `scene` que reportan los runners es `(anterior << 16) | actual`; por eso
los valores altos (`328193`, `50724869`). La tabla da el word **actual** y, entre
paréntesis, el word empaquetado cuando aparece en la literatura del repo.

| Word | Dec | Pantalla observada | Captura | Corrida / frame |
|---|---|---|---|---|
| `0x0201` | 513 | Arranque / copyright (`© SNK PLAYMORE`) | `0201-arranque-copyright.png` | `boot70` / 70 |
| `0x0301` | 769 | Selección de personaje (rejilla de retratos, `timecount 20`) | `0301-seleccion-personaje.png` | `screen300` / 300 |
| `0x0302` | 770 | Preparación de combate: `ORDER SELECT` | `0302-order-select.png` | `select6500` / 6500 |
| `0x0302` | 770 | Preparación de combate: `LEADER SELECT` | `0302-leader-select.png` | `leader600` / 600 |
| `0x0302` | 770 | Preparación de combate: pantalla `VS` (emparejamiento) | `0302-vs.png` | `select20400` / 20400 |
| `0x0303` | 771 | **Combate** | `0303-combate.png` | `fighter3000` / 3000 |
| `0x0304` | 772 | `CONTINUE?` (cuenta atrás) | `0304-continue.png` | `continue9200` / 9200 |
| `0x0306` | 774 | `GAME OVER` (`thank you for playing`) | `0306-game-over.png` | `gameover10500` / 10500 |
| `0x0307` | 775 | Interludio de historia (diálogo; p. ej. `SHION`) | `0307-interludio-shion.png` | `victory07450` / 27450 |
| `0x0307` | 775 | Interludio de historia: carga (`PLEASE WAIT`) | `0307-carga-please-wait.png` | `victory07_27600` / 27600 |
| `0x0308` | 776 | Resultado del combate: `winner` + bonos/puntaje | `0308-winner.png` | `winner6100` / 6100 |
| `0x030A` | 778 | `HERE COMES A NEW CHALLENGER` (aviso de retador) | `030A-nuevo-retador.png` | `victoryA_20040` / 20040 |
| `0x030C` | 780 | `NAME ENTRY` (ingreso de nombre) | `030C-name-entry.png` | `defeat19150` / 19150 |
| `0x0201` | 513 | Arranque: destino de la ruta de timeout (`50724869`→`328193`) | `0201-arranque-copyright.png` | `boot70` / 70 |

Las dos pantallas que faltaban se capturaron el 19 de octubre y viven en
`docs/research/images/obs01-2026-10-19/` (ver
[obs01-pantallas-pendientes](obs01-pantallas-pendientes-2026-10-19.md)):

| Word | Dec | Pantalla observada | Captura | Corrida / frame |
|---|---|---|---|---|
| `0x0300` | 768 | `INSERT COIN(S)` / `CREDITS 0` (atractivo) | `0300-insert-coin.png` | `obs01-boot300-158` / 158 |
| `0x0005` | 5 | Transición **negra** (1 polígono, sin textura) | `0005-negro-transicion.png` | `obs01-final5` / 10660 |
| `0x0201` | 513 | Atractivo (logo + copyright), visto también desde la ruta de timeout de versus | `0201-atract-logo-vs.png` | `obs01-match-return` / 900 |

Lecturas que resuelven preguntas abiertas:

- **`771` = `0x0303` = combate.** El
  [estudio ORD-01](estudio-orden-readiness-2026-10-18.md) lo dejaba como
  «nombre visual sin confirmar»: la escena 771 donde se queda CAB/CBA **es** la
  pantalla de combate.
- **`328193` = `0x0005`→`0x0201`.** No es una pantalla final propia: el word es
  `(0x0005 << 16) | 0x0201`, es decir, tras el final (`0x0005`) el juego vuelve a
  la **pantalla de arranque/copyright** (`0x0201`, frame 70). Resuelve el pendiente
  de [f5-final-screens](f5-final-screens-2026-10-11.md) §«Qué pantalla es 328193».
- **`0x0302` no es una sola pantalla.** Comparte word entre la fase de preparación
  (`ORDER SELECT` entre combates, `LEADER SELECT` en el arranque) y la pantalla
  `VS` de emparejamiento. El contenido depende del sub-estado, no del word; por eso
  en 20150 se ve el fondo del `VS` con los círculos aún vacíos.
- La cadena de derrota vista (`0x0303`→`0x0308`→`0x030C`) y la de victoria
  (`0x0303`→`0x0308`→`0x030A`) confirman las ramas de
  [f4-arcade-defeat-branch](f4-arcade-defeat-branch-2026-10-15.md).

## 2. Método: render sin ventana

`run_recomp_*.py` no guarda framebuffer, pero:

1. El arranque puede volcar la lista de dibujo del Tile Accelerator:
   `--dump-ta OUT.bin --dump-ta-at-frame N --dump-vram END.vram`.
   **Trampa:** `--dump-ta` y `--dump-vram` deben apuntar a archivos **distintos**;
   `--dump-vram` escribe VRAM en su ruta al terminar y pisaría el `.bin` del TA si
   coinciden. Junto al `.bin` quedan `.bin.vram` y `.bin.vram.regs`.
2. `kofxi_render_capture` (`recomp/tools/render_capture.cpp`) rasteriza ese TA con
   Vulkan. Con Lavapipe (CPU) no hay display:
   `LD_LIBRARY_PATH=<sdk>/usr/lib/x86_64-linux-gnu VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json kofxi_render_capture OUT.bin OUT.ppm`.
3. El PPM se convierte a PNG para inspección.

Límite del método: es un snapshot del TA + VRAM de **un** frame por corrida y no
acredita equivalencia de hardware (ver F4, equivalencia C-vs-SH-4). Sirve para
**nombrar** pantallas, que es el objetivo de F1.

## 3. Receta (sin root)

```sh
# Dependencias en un prefijo local (no toca el sistema)
mkdir -p /tmp/vk-sdk && cd /tmp/vk-sdk
apt-get download libvulkan-dev glslc libsdl3-dev libsdl3-0 libshaderc1
for d in *.deb; do dpkg-deb -x "$d" root; done

cmake -S recomp -B build/render -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/tmp/vk-sdk/root/usr \
  -DVulkan_INCLUDE_DIR=/tmp/vk-sdk/root/usr/include \
  -DVulkan_LIBRARY=/usr/lib/x86_64-linux-gnu/libvulkan.so.1 \
  -DVulkan_GLSLC_EXECUTABLE=/tmp/vk-sdk/root/usr/bin/glslc
LD_LIBRARY_PATH=/tmp/vk-sdk/root/usr/lib/x86_64-linux-gnu \
  cmake --build build/render --target kofxi_render_capture -j8

# Captura (una pantalla por corrida)
KOFXI_SAVE_DIR=$D/save KOFXI_ARCADE_CAPTURE_DIR=$D \
KOFXI_ARCADE_REPLAY_INPUTS=$INPUTS KOFXI_ARCADE_KEYFRAME_EVERY=0 \
  build/recomp/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --rtc-seed 1 --max-frames $MAX --flash $FLASH --no-audio \
  --wav $D/replay-audio.wav \
  --dump-ta $D/capture.bin --dump-ta-at-frame $FRAME --dump-vram $D/end.vram \
  --report $D/report.txt
```

Las corridas de la tabla usan los inputs de
`artifacts/arcade-runs/20261010T020041.480546Z/inputs.csv` (replay de control A) o
una variante idle, y `make_arcade_replay_variant.py --inert 1:13702` para la rama
de derrota (`defeat19150`). `--wav` reproduce el estado del mixer de la grabación
original; sin él las transiciones se adelantan (p. ej. `0x0308` en 5900 en vez de
5870), así que las capturas de arranque/combate usan `--wav`.

## 4. Cómo se verificó cada corrida

Las transiciones observadas (inicio de escena) coinciden con lo documentado:

- Arranque: `0x0201`@48, `0x0300`@101, `0x0301`@163, `0x0302`@485, `0x0303`@1044.
- Replay control A: `0x0308`@5870, `0x0302`@6238, `0x0303`@6786, `0x0308`@12792,
  `0x0303`@13702, `0x0308`@19570, `0x030A`@19845, `0x0302`@20078, `0x0303`@20653,
  `0x0308`@26992, `0x0307`@27276.
- Idle: `0x0308`@8503, `0x0304`@9049, `0x0306`@10372, `0x0005`@10660.
- Derrota (`--inert 1:13702`): `0x0308`@18542, `0x030C`@19086.

## 5. Evidencia y cruces

- Capturas: `docs/research/images/f1-2026-10-18/` (13 PNG).
- Ramas y frames: [f4-arcade-defeat-branch-2026-10-15.md](f4-arcade-defeat-branch-2026-10-15.md).
- Cadenas c1/c2/c3 y `328193`: [f5-final-screens-2026-10-11.md](f5-final-screens-2026-10-11.md).
- `771` en el estudio de orden: [estudio-orden-readiness-2026-10-18.md](estudio-orden-readiness-2026-10-18.md).

## 6. Pendientes de F1 — cerrados el 19 de octubre

Los tres puntos originales quedaron cerrados el 19 de octubre
([obs01-pantallas-pendientes](obs01-pantallas-pendientes-2026-10-19.md)):
`0x0300` = `INSERT COIN(S)`/`CREDITS 0`, `0x0005` = transición negra de dos
frames, y la ruta de timeout de versus (`f4-ai-match-return.toml`) llega a
`0x0201` y sigue el arranque `0x0201`→`0x0300`→`0x0301` con input, no a un menú
de Player Select.

- El detalle de *gameplay* de cada clase de `b2b` sigue abierto en F3; esto no lo
  toca.
