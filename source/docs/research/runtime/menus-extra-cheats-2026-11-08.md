# Menús extra del host — M0/M1: páginas y CHEATS (08-nov-2026)

**Alcance:** primera entrega del
[plan de menús adicionales](../../plans/plan-menus-extra-host.md). Implementa la
base de páginas y la página **CHEATS/TRAINING** del menú del host (F2/P). No
integra pantallas dentro del Option/Pause del juego y no cambia R01–R05.

## Identidad

| Dato | Valor |
|---|---|
| Repo | `c19a3c5` + cambios locales del lote |
| Parche nuevo | `recomp/patches/0067-menus-extra.patch` |
| Fuente de dispositivos | `recomp/devices/register_devices.cpp` + `kofxi_cheats.h` |
| Compilador | gcc 12.2.0, preset `linux-x86_64-release`, Docker |
| Binario probado | SHA-256 `8c1181545b389ee9a61a439011dcc948b7f29634cc13695bfcff1fb5cf8ab49f` |
| ROM runtime | fmem1 `6374d8cf…`, payload `fba042d3…` |
| Escenario | `a029-resource-oswald-active-input-600` (600 frames de combate) |

## Qué se implementó

### Páginas del menú

`SystemMenu` pasa a tener dos páginas:

- **SYSTEM** — modo, equipos, escala, filtro, presentación, FPS, salida.
- **CHEATS** — toggles opt-in:
  - P1/P2 vida infinita (pin del punto activo a `0xFFFF`);
  - P1/P2 super a 224 (`team+0x88`);
  - P1/P2 tag a 224 (`team+0x8C`);
  - P2 con 1 de vida (prueba de KO).

La fila `PAGE` cambia de página con izquierda/derecha. Arriba/abajo mueve,
Enter/Start activa, Escape/B cierra. Las opciones se guardan en `settings.txt`
con claves `cheat_p1_health`, `cheat_p2_health`, `cheat_p1_super`,
`cheat_p2_super`, `cheat_p1_tag`, `cheat_p2_tag` y `cheat_p2_ko`. Un archivo
viejo sigue cargando: las claves ausentes quedan en off.

### Aplicación en runtime

Los cheats se aplican al final de cada frame, desde el hook `on_vblank_out` de
`boot_main`, no desde un timer nuevo. Así no se añaden eventos al scheduler ni
se altera el camino normal cuando están off. Las escrituras usan PC 0 para
marcarlas como intervención del host.

Para pruebas headless, sin abrir ventana:

```sh
KOFXI_CHEATS=health1,super1,tag1,ko2
KOFXI_CHEAT_TRACE=/tmp/cheats.csv   # frame,h1,super1,tag1,h2,super2,tag2
```

La traza es opt-in y se corta a 20 000 líneas.

## Evidencia

### Captura del menú

La página CHEATS se dibujó desde el árbol parcheado con un test de host
(`overlay.cpp` + `input_menu.cpp`, sin Vulkan) a un búfer de 640×480:

![Página CHEATS](../images/menus-extra-cheats-2026-11-08.png)

La imagen es la prueba de dibujo/navegación, no una captura de la ventana del
juego.

### A/B con el mismo binario

Escenario `a029-resource-oswald-active-input-600`, 600 muestras de combate
(frames 6092–6691). Control sin variables; cheat con
`KOFXI_CHEATS=health1,super1,tag1`.

| Run | P1 vida (min–max) | P1 super final | P1 tag final | P2 vida (min–max) |
|---|---|---|---|---|
| Control | 107–112 | 39 | — | 88–112 |
| Cheat | **65535–65535** | **224** | **224** | 88–112 |

El control confirma que el daño normal sigue ocurriendo; el cheat mantiene a P1
fijo y deja a P2 con su daño normal. La traza del cheat muestra los valores
leídos después de escribir en cada frame:

```text
6092,65535,224,224,112,0,8
6691,65535,224,224,88,12,98
```

Prueba de KO: con `KOFXI_CHEATS=ko2`, P2 se mantiene en 1 de vida durante los
601 frames de combate (`h2 unique = [1]`). No se observó un KO porque el guion
del escenario no conecta un golpe en esa ventana; la escritura está probada, el
cierre de ronda no.

Todas las corridas terminaron con **0 destinos sin traducir** y **0 accesos sin
mapear**. `kofxi.devices` (incluye el nuevo `recomp/tests/test_cheats.cpp`),
`kofxi.resume` y `kofxi.launch_profile` pasan: 3/3.

### Ficheros

En `artifacts/menus-extra-2026-11-08/` (ignorado por git):

| Fichero | SHA-256 |
|---|---|
| `menu-cheats.png` | `d3c154c1…` |
| `final-control-events.ndjson.gz` | `2314b578…` |
| `final-cheat-events.ndjson.gz` | `e9c3ab00…` |
| `final-cheat-trace.csv.gz` | `2fe95888…` |
| `final-ko-events.ndjson.gz` | `8a75c551…` |
| `final-ko-trace.csv.gz` | `bb7e05e5…` |

## Límites

- No se probó dentro de una ventana: el menú se dibujó con un test de host y el
  runtime se probó headless. Falta la prueba con Vulkan/SDL3 y una navegación
  real por teclado/mando.
- La carga/guardado de `settings.txt` está compilada y el esquema es compatible,
  pero no se ejercitó desde una sesión de ventana.
- Los cheats son intervenciones del host, opt-in y off por defecto. No son
  aceptación de gameplay, no validan el entrenamiento completo ni el KO, y no
  sustituyen R01–R05.
- El pin de vida a `0xFFFF` es el mismo valor que usa el perfil de training; no
  se midió su interacción con todas las rutas de KO, continue o time-over.
- La página CHEATS no está integrada en el Option/Pause del juego (M4).

## Reproducción

```sh
# build
docker run --rm -v "$PWD":/work -w /work/recomp kof02um-build:bookworm \
  bash -lc 'cmake --preset linux-x86_64-release && \
            cmake --build --preset linux-x86_64-release --target kofxi_boot --parallel 8'

# test headless (escenario ya preparado por run_recomp_versus.py --dry-run)
KOFXI_DECRYPTED_DIR="$PWD/decrypted" \
KOFXI_VERSUS_SPEC=<out>/scenario.native KOFXI_VERSUS_OUT=<out> \
KOFXI_SAVE_DIR=<out>/save \
KOFXI_CHEATS=health1,super1,tag1 KOFXI_CHEAT_TRACE=<out>/cheats.csv \
build/recomp/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --rtc-seed 1 --max-frames 7000 --no-audio \
  --flash <out>/console-flash.bin --report <out>/report.txt
```

## Siguiente

- M2 (DISPLAY/CRT/fullscreen) con build Vulkan/SDL3 y prueba en ventana o
  Lavapipe.
- M3 (INFO/diagnóstico) y acceso a CONTROLS desde el menú.
- M4 (integrado en el juego) como estudio aparte.
