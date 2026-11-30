# F7 — Input y progresión en macOS (5 noviembre 2026)

> **Origen del ROM (corregido el mismo día):** esta corrida usó el payload
> construido desde el zip modificado de la comunidad. El decomp, el manifiesto
> y el runtime canónico corresponden al ROM original (`6374d8cf…`); véase
> [incidente del ROM modificado](rom-mod-incident-2026-11-05.md).

> **Ampliación del mismo día:** el teclado físico en ventana (moneda, Start,
> selección de equipo y VS) se documenta en
> [`f7-macos-physical-input-2026-11-05.md`](f7-macos-physical-input-2026-11-05.md).
> Este informe conserva el corte del camino scriptado `--press`.

Tercer paso de macOS: se aclaró el falso `0 pad polls`, se confirmó que el
`AwPad` recibe y traduce `--press`, y el juego avanzó de warning → SEGA → SNK →
título con créditos, tanto offscreen como en ventana.

## Hallazgo: `0 pad polls` no significaba “sin input”

El resumen de `boot_main` imprime `pad_ptr->condition_reads` del `Controller`
interno de dream-recomp. En la ruta AW, `AwPad` intercepta `GetCondition` y no
delega en ese `Controller`, así que el contador queda en cero aunque el juego
sondee el mando.

Prueba de control con `KOFXI_NO_INPUT=1` (pad DC estándar en el puerto A):

```sh
KOFXI_NO_INPUT=1 ../build/recomp-macos/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --max-frames 1500 \
  --press start@300,start@600,lp@900 --report /tmp/no-input.txt
```

Resultado: **1491 pad polls**. El juego sí sondea maple; el cero era del
contador interno, no del `AwPad`.

## Identidad

- `kofxi_boot` con renderer tras añadir la traza: SHA-256
  `549deee21967b95da0fae3510d6244f74a033a0157931c772b1b90c28f4f1a24`.
- `kofxi_boot` headless tras el mismo cambio: SHA-256
  `dc7427445f448f1de65dc97d49af6541636fa8bebfe6b84ad59adcdda57c6410`.
- Log de la traza AW: SHA-256
  `2221408d5fa5cb2144fdfb2ef7c040c2022f3394507d2f52c22b06e2cce1bd64`.
- Reporte del título offscreen: SHA-256
  `14bb4cb104dd3ec891c44f5b89c53199193cc4b2fcf510f5136b55968fa44d0d`.
- Reporte de la ventana en el título: SHA-256
  `f37aef9aa8948c9c4a7441241653d879bbffac5445c3c28c31c2d60deb3bb829`.

## Traducción AW confirmada

Se añadió a `AwPad` un contador `nonzero_buttons` y una traza opt-in
`KOFXI_INPUT_TRACE=1`; no cambia el mapeo de botones. Con el guion
`start@300,start@600,lp@900`:

| Botón | AW | Lecturas |
|---|---|---|
| Start (`start@300`, `start@600`) | `0xFFF7` (bit 3) | 292–299 y 592–599 |
| A (`lp@900`) | `0xFFFB` (bit 2) | 895–899 |

24 lecturas con botón no nulo, ocho por pulsación, exactamente la ventana de
`--press`.

## Progresión visual

Capturas offscreen del renderer Vulkan/MoltenVK con el mismo guion:

| Frame | Imagen | SHA-256 del PPM |
|---:|---|---|
| 100 | Warning de SEGA | `d08688d690b87288ccd0c38ed48bb22b4d10fd92a45e73e00d9b6d69dbdc9189` |
| 700 | Logo SEGA | `f0ad473a95441c275b23c0cf087e861596c6555ba1eca52272f08fb9130672b5` |
| 1000 | SNK Playmore | `25eba3c481970bb4021a6767d295fd31922040e84ce9ab7edb74edf9de0a1711` |
| 2500 | Título Ash/Oswald, `CREDITS 0` | `a7ee2d9340e91a5dab7929425fadf374064d6084b2531c6f96f76ff01fb34f8a` |

Ventana: corrida de 2600 frames con los mismos `--press`, screenshot en el
frame presentado 2500. La imagen es el mismo título (SHA-256
`48d78ba7ce07d76037cc8b92bbcbcf77377be756a0d27b4fc4a08e46f34aab92`); el hash
difiere del offscreen por el frame presentado, no por el contenido.

## Receta

```sh
# Probar la ruta AW y ver los botones traducidos
KOFXI_INPUT_TRACE=1 ../build/recomp-vk/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --max-frames 1500 \
  --press start@300,start@600,lp@900 --report /tmp/aw-input.txt

# Capturar el título offscreen
../build/recomp-vk/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --max-frames 2600 \
  --press start@300,start@600,start@1200,start@1800,start@2400 \
  --dump-ta /tmp/title.bin --dump-ta-at-frame 2500 --dump-vram /tmp/title.vram
../build/recomp-vk/kofxi_render_capture /tmp/title.bin /tmp/title.ppm

# Mismo recorrido en ventana
../build/recomp-vk/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --window --no-audio --rtc-seed 1 --max-frames 2600 \
  --press start@300,start@600,start@1200,start@1800,start@2400 \
  --screenshot-at 2500 --report /tmp/window-title.txt
```

## Límites

- Este corte solo cubre el camino **scriptado** `--press`; el teclado físico se
  verificó después (véase el informe enlazado). Siguen sin probarse mando real,
  reasignación, desconexión ni pérdida de foco.
- Se llegó al título; no se seleccionó personaje, no se jugó combate ni se
  validaron menús, audio, flash o sesión completa.
- `--no-audio` en todas las corridas.
- La ventana no se inspeccionó de forma interactiva; la evidencia es el
  screenshot del presentador y el render offscreen.
- El 1,0× de la ventana es pacing de presentación, no rendimiento.
- No cambia R01–R05, no acepta PVR y no cierra F7.

## Archivos

- `recomp/devices/aw_pad.cpp` y `aw_pad.h`: contador `nonzero_buttons` y traza
  opt-in `KOFXI_INPUT_TRACE`; el mapeo no cambia.
- `docs/research/runtime/f7-macos-input-2026-11-05.md`: este informe.
- Artefactos locales en `artifacts/macos-input/` (ignorados por Git).
