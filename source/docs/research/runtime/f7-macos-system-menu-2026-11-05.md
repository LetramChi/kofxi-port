# F7 — Menú de sistema del runtime: modo, vídeo y salida (5 noviembre 2026)

Primera pantalla de configuración del port. Nace de dos peticiones: elegir
**Arcade / Versus / Training** y ajustar vídeo (bilineal, escala, presentación)
sin editar variables de entorno, más una forma limpia de **cerrar el juego**.

> **Nota de origen del ROM (mismo día).** La verificación de este menú se hizo
> primero sobre el payload construido desde el zip modificado. El menú no
> depende del binario del juego y se re-verificó sobre el ROM original
> (`clean-menu3.png`); el incidente está en
> [`rom-mod-incident-2026-11-05.md`](rom-mod-incident-2026-11-05.md).

No es un modo del juego: es UI del runtime. No cambia R01–R05 ni cierra F7.

## De quién es

- **La pantalla y el cambio de vídeo son genéricos del runtime**
  (`dream-recomp`): sirven a cualquier título y su sitio natural es el
  submódulo. Como el submódulo está fijado y no se edita en su lugar, aquí se
  porta como **`recomp/patches/0052-system-menu.patch`**, siguiendo la regla de
  `recomp/CMakeLists.txt` («apply integration patches to build-tree copies;
  never modify the pinned submodule»).
- **La semántica de los modos es de KOF XI** (perfil de entrenamiento y spec de
  versus) y por tanto vive en nuestra capa: el mismo parche carga
  `settings.txt` al arrancar y traduce el modo a las variables que ya usa
  `recomp/devices/` (`KOFXI_VERSUS_SPEC`, `KOFXI_POINT_HEALTH`).

## Qué hace

**Tecla:** `F2` o `P` (en Mac, F2 es tecla multimedia salvo que se pulse Fn; `P`
funciona siempre). `Escape` cierra la pantalla y devuelve el control al juego.

| Fila | Valores | Se aplica |
|---|---|---|
| MODE | ARCADE / VERSUS / TRAINING | al siguiente arranque |
| SCALE * | 1X / 2X / 3X (supersampling del offscreen) | al siguiente arranque |
| FILTER | SHARP / SMOOTH (bilineal de magnificación) | **en vivo** |
| PRESENT | VSYNC / IMMEDIATE / MAILBOX | **en vivo** (recrea el swapchain) |
| FPS COUNTER | OFF / ON | **en vivo** |
| EXIT GAME | — | cierra y guarda |
| CLOSE | — | vuelve al juego |

Mientras la pantalla está abierta el guest queda **congelado** (se reutiliza el
mismo bucle de pausa que la pantalla de bindings): 6,7 s de tiempo guest en
119 s de pared durante la prueba.

Las elecciones se guardan en **`settings.txt`**, por defecto junto al archivo de
bindings (`~/Library/Application Support/dream-recomp/…/settings.txt` en macOS)
y configurable con `--settings FILE`:

```
mode=versus
scale=2
filter=sharp
present=immediate
fps=off
versus_spec=/ruta/al/spec.txt   # opcional
```

## Cómo está hecho

| Archivo | Cambio |
|---|---|
| `render/include/dream/render/input_menu.h` / `src/input_menu.cpp` | `SystemMenu`: filas, navegación y dibujo con la misma tarjeta que la pantalla de bindings |
| `render/include/dream/render/vk/window.h` / `src/vk/window.cpp` | `Control::Options`, scancode `F2` y alias `P` |
| `render/include/dream/render/vk/present.h` / `src/vk/present.cpp` | `Presenter::set_smooth(bool)`: recrea el sampler y actualiza el descriptor sin recrear la ventana |
| `runtime/boot/boot_main.cpp` | carga/guarda `settings.txt`, variables de modo, F2 en `pump_menu()`, `apply_system()`, pausa y `EXIT GAME` |
| `recomp/CMakeLists.txt` | añade `present.{h,cpp}` a los archivos que se parchean y a los que se compilan desde `boot_tree` |

Para añadir otra fila: un valor en `SystemSettings`, un `Row` más, su etiqueta en
`draw()`, su rama en `adjust()` y, si se aplica en vivo, su línea en
`Live::apply_system()`. Nada de eso necesita dependencias nuevas: el texto y las
formas salen de `overlay.cpp`, el mismo que usa la pantalla de bindings.

## Verificación

| Comprobación | Resultado |
|---|---|
| Abrir/cerrar con `P` y con `Escape` | OK (capturas `menu-open.png`, `menu-final2.png`) |
| `Escape` devuelve el control | OK: el guest reanuda y completa 20 s de guest en 21,48 s de pared (incluye la pausa) |
| Navegación y cambio de valores | OK: MODE→VERSUS, SCALE→2X, PRESENT→IMMEDIATE |
| `EXIT GAME` | OK: el proceso termina y escribe `settings.txt` |
| Contenido guardado | `mode=versus scale=2 filter=sharp present=immediate fps=off` |
| Siguiente arranque aplica escala | OK: `drawing at 1280x960` |
| Versus sin spec | Aviso explícito y sigue en arcade (no finge el modo) |
| Training | OK: `kofxi arcade health: lado 1/2 frame 0 valor 65535 modo pin` |
| FILTER en vivo | OK: sin recrear ventana; dos capturas de la misma pantalla difieren en 12,7 % de píxeles (>12/255, media 17/255) |
| PRESENT en vivo | OK: `immediate` recrea el swapchain (present 0,67 ms, sin espera de vsync) |
| Build headless | OK: 600 frames, 0 sin traducir, 0 sin mapear; `settings.txt` se ignora sin ventana |
| `kofxi.devices` | Sin cambios en devices; no se reejecutó |

## Límites

- **Versus necesita un spec** (`KOFXI_VERSUS_SPEC`, el que prepara
  `run_recomp_versus.py`). Sin él, la fila guarda la intención pero el arranque
  avisa y se queda en arcade. Falta un selector de spec dentro del menú.
- **Training es un perfil del port**, no un modo del original: arcade con las
  dos barras de salud fijadas a 65535 (`KOFXI_POINT_HEALTH`). Si se quiere otra
  definición (infinito de barra, temporizador, daño), hay que decidirla.
- **SCALE sigue siendo de arranque**: el offscreen y los pipelines se crean una
  vez; cambiarlo en vivo exige recrearlos y no se hizo.
- **Sin test unitario todavía**: la pantalla es independiente del dispositivo y
  encaja en `render/tests/test_input_menu.cpp`, pero ese archivo no está en la
  lista de parcheados. Queda como deuda.
- **Etiquetas en inglés**, como la pantalla de bindings existente. No hay
  localización.
- El parche está **sin commit**.

## Artefactos

`artifacts/macos-perf/`: `menu-open.png`, `menu-final2.png`,
`menu-options.png`, `menu-scale2.png`, `filter-{sharp,smooth}.png`,
`settings-test.txt`, `settings-training.txt`, `menu-relaunch.log`,
`menu-training.log`. Ignorados por Git.
