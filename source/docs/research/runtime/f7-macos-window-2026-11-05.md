# F7 — Ventana Vulkan/MoltenVK en macOS arm64 (5 noviembre 2026)

> **Origen del ROM (corregido el mismo día):** esta corrida usó el payload
> construido desde el zip modificado de la comunidad. El decomp, el manifiesto
> y el runtime canónico corresponden al ROM original (`6374d8cf…`); véase
> [incidente del ROM modificado](rom-mod-incident-2026-11-05.md).

> **Actualización posterior del mismo día:** el input `--press`, el teclado
> físico (moneda, Start, selección de equipo y VS) y la progresión hasta el
> título con créditos ya están verificados. Véanse
> [`f7-macos-input-2026-11-05.md`](f7-macos-input-2026-11-05.md) y
> [`f7-macos-physical-input-2026-11-05.md`](f7-macos-physical-input-2026-11-05.md).
> Este informe conserva el corte de ventana/presentación.

Segundo paso de macOS: además del build headless, se habilitó el renderer
Vulkan, se abrió la ruta de ventana/presentación y se capturó un frame real.
No se validó gameplay, input ni audio de dispositivo.

## Resultado

| Comprobación | Resultado |
|---|---|
| Configuración con `DREAM_RENDERER=ON` | **OK**: `Vulkan backend enabled (glslc /opt/homebrew/bin/glslc)` |
| Build de `kofxi_boot` + `kofxi_render_capture` | **OK** (134 pasos) |
| Corrida con `--window` | **OK**: 130 frames, exit 0, 0 destinos sin traducir, 0 accesos sin mapear |
| Captura de pantalla | **OK**: `screenshot-000.ppm` 640×480, aviso de SEGA |
| Renderer offscreen | **OK**: 81 polígonos, 324 vértices, 80 texturas decodificadas, 0 fallos |
| Igualdad ventana/offscreen | **Sí**: el PPM de ventana y el de `kofxi_render_capture` tienen el mismo SHA-256 |
| `kofxi.texture_cache` con MoltenVK | **1/1 PASS** (1,51 s) |

La corrida con ventana marca **1,0× tiempo real** porque el presentador está
paced a la pantalla; no es una medición de rendimiento ni fullspeed.

## Identidad y entorno

- Equipo: macOS 26.5, Apple M2 Pro, `arm64`.
- Compilador: Apple clang 21.0.0; CMake 4.4.4; Ninja.
- Vulkan: loader 1.4.363; instancia 1.4.357; **MoltenVK 1.4.2**;
  `driverName=MoltenVK`.
- SDL3 3.4.18; shaderc 2026.4 (`glslc`); vulkan-headers 1.4.363.
- Submódulo `dream-recomp`: `51a148c7bf9191fa8593e707c4996cf887076b33`.
- `kofxi_boot` (renderer): SHA-256
  `cca030568bb59a350f3a9a12c9ef1f0a900336c6ab94e20b84022892097c61f5`.
  El [informe de input](f7-macos-input-2026-11-05.md) usa un binario posterior
  con la traza del `AwPad`; por eso su hash es distinto.
- `kofxi_render_capture`: SHA-256
  `7362d72d5ea6bdebc3382cda341335a404f9c2397e804289dc97e3c4a1518eb7`.
- Screenshot de ventana: SHA-256
  `d08688d690b87288ccd0c38ed48bb22b4d10fd92a45e73e00d9b6d69dbdc9189`.
- Render offscreen del frame 100: mismo SHA-256.
- Reporte de ventana: SHA-256
  `6d75642724ffef04f0c6025f537954fe819eadd425e90a1f3ef9708566f90ab6`.

## Receta reproducible

```sh
brew install sdl3 shaderc vulkan-loader vulkan-headers vulkan-tools molten-vk
git submodule update --init --recursive
python3 recomp/scripts/extract_payload.py
cd recomp
cmake --preset darwin-arm64-vulkan-release
cmake --build --preset darwin-arm64-vulkan-release \
  --target kofxi_boot kofxi_render_capture kofxi_texture_cache_tests --parallel 8
ctest --test-dir ../build/recomp-vk -R '^kofxi\.texture_cache$' --output-on-failure
```

Ventana y screenshot en el frame presentado 100:

```sh
../build/recomp-vk/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --window --no-audio --rtc-seed 1 \
  --max-frames 130 --screenshot-at 100 --report /tmp/vk-window-report.txt
```

Renderer offscreen del mismo frame:

```sh
../build/recomp-vk/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --max-frames 130 \
  --dump-ta ../artifacts/macos-vk/frame.bin --dump-ta-at-frame 100 \
  --dump-vram ../artifacts/macos-vk/frame.vram
../build/recomp-vk/kofxi_render_capture \
  ../artifacts/macos-vk/frame.bin ../artifacts/macos-vk/frame.ppm
```

El preset `darwin-arm64-vulkan-release` usa `build/recomp-vk` y no fija rutas
absolutas; CMake encuentra `glslc`, Vulkan y SDL3 en Homebrew.

## Límites

- En este corte solo se vio el **aviso de SEGA** del arranque; el input y la
  progresión al título se documentan en
  [`f7-macos-input-2026-11-05.md`](f7-macos-input-2026-11-05.md). Siguen sin
  validarse menús, combate, audio, flash ni sesión completa.
- `--no-audio` en todas las corridas: el mixer corre, pero no se probó salida
  del host.
- No se inspeccionó la ventana en vivo de forma interactiva; la evidencia es el
  screenshot del presentador y el render offscreen, no una sesión manual.
- **MoltenVK no es un driver Vulkan nativo**: traduce a Metal. No demuestra el
  mismo comportamiento que Windows/Linux con Vulkan nativo.
- El 1,0× es pacing de presentación, no un presupuesto de rendimiento.
- No cambia R01–R05, no acepta PVR ni cierra F7; el corpus completo por
  plataforma sigue pendiente.

## Archivos

- `recomp/CMakePresets.json`: preset `darwin-arm64-vulkan-release`.
- `recomp/README.md`: receta macOS de ventana y offscreen.
- `docs/research/runtime/f7-macos-window-2026-11-05.md`: este informe.
- Artefactos locales en `artifacts/macos-vk/` (ignorados por Git):
  `screenshot-000.ppm`, `frame.ppm`, `frame.bin`, reportes.
