# F7 — Build headless en macOS arm64 (5 noviembre 2026)

> **Origen del ROM (corregido el mismo día):** esta corrida usó el payload
> construido desde el zip modificado de la comunidad. El decomp, el manifiesto
> y el runtime canónico corresponden al ROM original (`6374d8cf…`); véase
> [incidente del ROM modificado](rom-mod-incident-2026-11-05.md).

> **Actualización posterior del mismo día:** el renderer Vulkan/MoltenVK, la
> ventana y la captura de un frame ya funcionan. Véase
> [`f7-macos-window-2026-11-05.md`](f7-macos-window-2026-11-05.md). Este informe
> conserva el corte headless y sus límites.

Primera viabilidad real de macOS como destino de escritorio. Se configura,
compila y ejecuta `kofxi_boot` **sin renderer** en un Mac arm64, se pasan los
tests sintéticos y se completan dos corridas headless. No se abre ventana, no se
valida audio de dispositivo y no se acepta ningún lote R01–R05.

## Alcance y resultado

| Comprobación | Resultado |
|---|---|
| Configuración CMake con Apple clang y Ninja | **OK** (1,2 s) |
| Build de `kofxi_boot` (109 pasos, 16 unidades generadas + relocaciones) | **OK** |
| `make recomp-build` (configuración por defecto; Vulkan se omite solo) | **OK** |
| `kofxi.devices` y `kofxi.resume` con CTest | **2/2 PASS** |
| Corrida headless de 3651 frames | **OK**: 5,0× tiempo real, 0 destinos sin traducir, 0 accesos sin mapear, 0 traps |
| Corrida con `--press` (1500 frames) | **OK** de ejecución, pero **0 pad polls**: no valida la ruta de entrada |

La cifra de 5,0× es **solo headless y sin renderer**. No se compara con el
0,70–0,75× con ventana de Windows ni demuestra fullspeed sostenido (R05).

## Identidad

- Equipo: macOS 26.5, `arm64` (`arm64-apple-darwin25.5.0`).
- Compilador: Apple clang 21.0.0 (`clang-2100.1.1.101`); CMake 4.4.4; Ninja;
  Python 3.15.1 (Homebrew).
- Repo: `029741db59330df79954b6995e51fa4ce0e33902` más los cambios de este
  informe (sin commit).
- Submódulo `third_party/dream-recomp`:
  `51a148c7bf9191fa8593e707c4996cf887076b33`. La copia local no lo tenía
  inicializado; se ejecutó `git submodule update --init --recursive` y quedó en
  ese SHA, sin cambios en el submódulo.
- Payload extraído (`recomp/games/kofxi/extracted/kofxi_payload.bin`):
  SHA-256 `2993cac4c764aff866e8836d688433469dc54a9c54b94e1e72992819cc309da0`.
- ROM de referencia declarada por el manifiesto:
  SHA-256 `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657`.
- Binario `build/recomp-macos/games/kofxi/kofxi_boot`:
  SHA-256 `9678a7bd0e4b4a86ac2df357c2586ea23612b45096b5f92a6c6d0953b1957c32`.
- Reporte de 3651 frames:
  SHA-256 `84055aef072fbfd31c201b3d478bac40c9823bf176a0ad9e50fda1b61107f492`.

## Bloqueo encontrado y corrección

Parte de los 53 archivos de `recomp/patches/` usa CRLF (entre ellos
`0032-aica-host-timing.patch`). El `patch` de macOS no empareja esos hunks
contra fuentes LF y fallaba en el primero de la serie con *«No aplica el
parche»*. Esto no dependía del código del juego: impedía siquiera configurar.

`recomp/CMakeLists.txt` ahora copia cada parche a
`<build>/patch_src/`, normaliza `\r\n` a `\n` y aplica esa copia. La serie fijada
del repositorio no se modifica y el comportamiento es el mismo en macOS, Linux
y Windows. Verificado con configuración desde cero, sin envoltorios externos.

Además se añadió el preset `darwin-arm64-clang-release` (headless,
`DREAM_RENDERER=OFF`) y la receta en `recomp/README.md`.

## Receta reproducible

Requiere Xcode Command Line Tools, CMake, Ninja, Python 3 y el submódulo
inicializado. Desde la raíz:

```sh
git submodule update --init --recursive
python3 recomp/scripts/extract_payload.py
cd recomp
cmake --preset darwin-arm64-clang-release
cmake --build --preset darwin-arm64-clang-release --target kofxi_boot --parallel 8
```

Tests y corrida headless:

```sh
cmake --build ../build/recomp-macos --target kofxi_devices_tests kofxi_resume_tests --parallel 8
ctest --test-dir ../build/recomp-macos -R '^kofxi\.(devices|resume)$' --output-on-failure

../build/recomp-macos/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --no-audio --rtc-seed 1 \
  --max-frames 3651 --report ../artifacts/macos-smoke/report-3651.txt
```

El preset usa `DREAM_RENDERER=OFF` porque el equipo no tiene SDK de Vulkan ni
`glslc`. Configurar con el valor por defecto también funciona: el submódulo
detecta Vulkan ausente y omite el backend (`Vulkan FALSE SDL3 1`). `make
recomp-build` queda utilizable en macOS, pero `make recomp-play` no puede abrir
ventana en esta configuración: `--window` responde `this build has no renderer:
configure with -DDREAM_RENDERER=ON and make sure Vulkan, SDL3 and glslc are
found`.

## Resultados de la corrida de 3651 frames

- `stop: frame limit`.
- Guest: 60,914 s, 12 182 781 689 ciclos, 3651 frames.
- Host: 12,14 s (5,0× tiempo real).
- Interrupciones: 33 840, anidamiento máximo 1, **0 traps**.
- PVR: 1 335 920 chunks TA, 7104 list inits, 3552 renders (3551 terminados),
  3551 swaps; 0 palabras de textura y 0 YUV (no hay renderer).
- Maple: 3643 transferencias, 14 572 frames, 7286 a puertos vacíos,
  **0 pad polls** (sin input).
- AICA: ARM7 en `pc 0x1d2c`, 2 686 390 muestras, 175 670 272 instrucciones ARM,
  60 848 FIQs, 81 868 IRQ de timer; el mixer produce señal no nula
  (1 514 718 de 2 686 390 muestras).
- **0 destinos de llamada sin traducir; 0 accesos de memoria sin mapear.**

La corrida de 1500 frames con `--press 5@600,start@700` terminó con 0 traps y
los mismos ceros de fallback, pero también con 0 pad polls: el guion no activó
la ruta de mando en esta configuración headless. No se usa como evidencia de
entrada ni de menús.

## Límites

- **Sin renderer:** no hay ventana, captura de pantalla, comparación visual ni
  aceptación PVR. `DREAM_RENDERER=OFF` y ausencia de Vulkan/`glslc` impiden
  siquiera construir el backend.
- **Sin dispositivo de audio:** `--no-audio` en todas las corridas; el mixer se
  ejecuta, pero no se prueba salida del host.
- **Sin input validado:** 0 pad polls en las dos corridas; no se probó teclado,
  mando, monedas ni selección.
- **Un solo sistema/arquitectura:** no hay comparación con Windows/Linux ni
  x86-64; no se ejecutó el corpus de aceptación por frame.
- **Sin identidad de ROM completa:** solo se cita el hash del manifiesto y el
  payload extraído; no se revalida la copia local contra la fuente original.
- **Sin aceptación:** no cambia estados por función, no retira bridges, no
  cierra R01–R05 ni F7. El 5,0× headless no es un presupuesto de rendimiento
  con presentación/audio.
- **Alcance de la evidencia:** dos corridas de arranque/attract; no demuestran
  combate, menús, entrada ni sesión completa.

## Pendiente para cerrar macOS como destino

1. ~~Instalar SDK de Vulkan (o cadena equivalente) con `glslc`, construir el
   renderer y probar ventana, presentación y captura con MoltenVK/SDL3.~~
   **Hecho:** ver [`f7-macos-window-2026-11-05.md`](f7-macos-window-2026-11-05.md).
2. Validar entrada, audio de host, flash persistente y sesión completa.
3. Comparar estado lógico por frame contra el corpus de Windows/Linux en el
   mismo escenario, sin normalizar diferencias de gameplay.
4. Medir rendimiento con ventana y audio en hardware declarado; no extrapolar
   el 5,0× headless.
5. Decidir si el preset debe ser `darwin-arm64` únicamente o cubrir también
   `darwin-x86_64` con un equipo/toolchain real.
