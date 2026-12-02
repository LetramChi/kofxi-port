# Flycast vs dream-recomp: RAM y CPU en macOS arm64 (5 noviembre 2026)

Comparación medida, no estimada, entre el runtime recompilado y Flycast 2.6
ejecutando el mismo contenido en la misma máquina.

> **Actualizado tras corregir el ROM.** La primera versión de este informe usó
> el zip modificado (el mismo que corría Flycast). Las cifras de abajo están
> re-medidas **con el ROM original** en ambos lados
> (`roms/kofxi_original.zip`, fmem1 `4131ec97…`); el detalle del incidente está
> en [`rom-mod-incident-2026-11-05.md`](rom-mod-incident-2026-11-05.md).
> El mod anulaba dos funciones y hacía a los dos emuladores más baratos, así que
> los valores anteriores (570 MiB / 0,24 núcleos y 163 MiB / 0,36) ya no valen.

No es una comparación de fidelidad ni de velocidad de emulación, y no cierra
R05: mide una sola escena y sin instrumentar los frames de Flycast.

## Condiciones

- Apple M2 Pro, 12 núcleos, 16 GB, macOS 26.5 (25F71), panel de 120 Hz.
- Contenido idéntico: `kofxi_original.zip` (recomp y Flycast), con `awbios.zip`
  junto al zip para Flycast.
- Escena idéntica: **pantalla WARNING de SEGA**, estática, sin input. Flycast
  identificó `[THE KING OF FIGHTERS XI]` en su log; la captura confirma la
  pantalla en el runtime.
- Ventana: 1280×960 en ambos (Flycast escala 640×480 por DPI; el runtime con
  `--scale 2`).
- vsync activo en ambos; audio de dispositivo activo en ambos.
- Medición: muestreo de `ps` cada segundo durante 60 s, con RSS instantáneo y
  **tiempo de CPU acumulado** (`ps -o time=`), no el `%cpu` promedio de `ps`.
  Los núcleos medios son `ΔCPU / Δpared`.

## Resultados

| Runtime | Escena | Ventana | RSS medio | RSS máx. | CPU (núcleos) |
|---|---|---:|---:|---:|---:|
| **Flycast 2.6** (OpenGL 4.1 / Metal) | WARNING | 1280×960 | **582 MiB** | 601 MiB | **0,329** |
| **dream-recomp** (Vulkan / MoltenVK) | WARNING | 1280×960 | **158 MiB** | 175 MiB | **0,461** |

Configuración de Flycast usada (la del perfil del usuario, no una copia):
`pvr.rend=4`, `rend.Resolution=480`, `rend.vsync=yes`,
`rend.ThreadedRendering=yes`, `pvr.AutoSkipFrame=0`, sin frameskip.

## Lectura

1. **Memoria: el recomp usa ≈3,7 veces menos.** 158 MiB frente a 582 MiB en la
   misma ventana y escena. Es la ventaja más clara del enfoque AOT.
2. **CPU: Flycast usa ≈1,4 veces menos** en esta escena (0,329 frente a 0,461).
   Con el ROM original ambos suben respecto al mod; la proporción se mantiene.
3. **Hipótesis del mayor coste de CPU** (no demostradas): Flycast reparte el
   render en otro hilo (`ThreadedRendering=yes`) y usa OpenGL; nuestro runtime
   es monohilo, decodifica texturas y barre VRAM por frame, y paga los ayudantes
   de acceso a memoria del código emitido en cada lectura/escritura. Medirlo
   requeriría un perfil (`sample`/Instruments) de ambos.

## Límites

- **Una sola escena y una sola muestra de 60 s por runtime.** La pantalla de
  aviso es el caso más barato: no representa combate, ni menús, ni cambio de
  escena.
- **API gráfica distinta** (OpenGL/Metal frente a Vulkan/MoltenVK): el coste de
  renderer no es directamente trasladable.
- **No se instrumentó el contador de frames de Flycast.** Corre con vsync y sin
  frameskip y su log confirma el juego; la captura confirma la escena, pero no
  hay un `59,94 fps` medido en su lado.
- Flycast se ejecutó con el perfil del usuario (no se editó `emu.cfg`; sí pudo
  escribir su `nvmem` habitual en `data/`).
- El RSS es del proceso completo, con ROM, driver y ventana; no separa guest de
  host.
- La corrida de combate del recomp es guionada; la de Flycast no existe.

## Reproducir

```sh
# Flycast (perfil del usuario, sin tocar emu.cfg), con el ROM original
mkdir -p /tmp/kofxi-test
cp roms/kofxi_original.zip /tmp/kofxi-test/kofxi.zip
cp "/Users/paulosandoval/Documents/Tortita.net/Juegos/Dreamcast/atomiswave/awbios.zip" /tmp/kofxi-test/
/Applications/Flycast.app/Contents/MacOS/Flycast /tmp/kofxi-test/kofxi.zip
# muestrear con ps -o rss=,time= -p PID cada 1 s durante 60 s

# recomp, misma ventana y escena
./build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --window --scale 2 \
  --rtc-seed 1 --max-seconds 70 \
  --report artifacts/macos-perf/clean-window-scale2-warning-70.txt
```

## Artefactos

`artifacts/macos-perf/`: `clean-window-scale2-warning-70.{txt,log}` y las
capturas de Flycast. Los artefactos sin prefijo son de la tanda con el payload
mod. Ignorados por Git.
