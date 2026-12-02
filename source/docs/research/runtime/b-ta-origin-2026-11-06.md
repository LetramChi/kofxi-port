# B: origen del sentinel TA — continuación del handoff

**Continuado en el [lote de liberación guest](b-guest-texture-release-2026-11-06.md):**
se observa el intento de registro y su fallo de reserva gráfica. Este informe
conserva el diagnóstico previo; el nuevo lote documenta el opt-in que elimina
el sentinel, sus diferencias de lógica y los bloqueos visuales que siguen.

## Resultado y alcance

Se localiza la cadena que genera los rectángulos blancos, **sin corregir aún B**:

```text
descriptor de recurso → tabla (12 bytes/entrada)
  → cabecera de textura aún sin resolver
  → 8C01307C / store 8C0130A6
  → material 8C13D6AC, tcw en +0x0C
  → SQ a buffer TA en RAM → renderer
```

`01307C` obtiene la tabla desde `material+0x28`, selecciona `index*12`, lee el
puntero en `record+8` y copia `header+4` al `tcw`. En la directa ese puntero
puede ser un ID pequeño; leerlo en el área BIOS devuelve `0xFFFFFFFF` sin
producir un acceso sin mapear. No se cambia esa lectura ni se oculta el fallo.

| Recurso | Índices sin resolver | Cabeceras leídas | Casos en 3 frames |
|---|---|---|---:|
| `8C12A914`, tabla `8C217B2C`, count=6 | 4/5 | `0x25/0x26` | 33 |
| `8C12B598`, tabla `8C359F04`, count=4 | 0–3 | `0x0B..0x0E` | 87 |

Los índices están **dentro** del count declarado. Son records sin convertir a
punteros de cabecera, no un desbordamiento del índice. Los callers incluyen
PR `094318`, `092E9C` y `0868D6`. El SQ observado usa, por ejemplo,
`E0FBFBC0 → 0CFBFBC0`: prepara un buffer en RAM, no entrega necesariamente el
header directamente al FIFO. Un watch de RAM ordinario o MMIO escalar no basta.

## Referencia y dependencia pendiente

Ventana 7400–7402, ROM original, RTC=1, Arcade, sin audio, sin límite:

| Ruta | Headers SQ texturados | `tcw=FFFFFFFF` | Bindings sin resolver | Etapa cargada |
|---|---:|---:|---:|---:|
| Directa del handoff | 330 | 120 | 120 | 2 |
| Replay Arcade de inputs | 201 | 0 | 0 | 3 |

La natural atraviesa selección. No es la misma etapa ni el mismo equipo de P2
(directa 7/6/9, natural 3/4/5): **no demuestra equivalencia** ni permite copiar
direcciones entre rutas. En la natural `12A914` tiene count=7 y punteros válidos
en los bindings observados; `12B598` no se usa en esa ventana. Los nombres
`ST_%02X_DT.pk`, `ST_%02X_GP.lz` y `ST_EFF_GP.lz`, en `8C11122C` y siguientes,
relacionan la carga con escenario, no sólo con HUD. La captura directa sigue
teniendo grandes zonas blancas.

En la traza directa quedan seis nodos de carga en frame 6000 (`0818B0/081954`);
el salto borra las listas y en 6060 no quedan. Es una dependencia pendiente,
**no prueba por sí sola** de que cada record provenga de esos seis nodos.
La carga de escenario pasa por `087F86→0886AC`, con fase en `217E44` y
construcción de records mediante `0129C0`. `12B598` tiene construcción/registro
en `0A611C` y `091F22`. Falta correlacionar esas rutas con los IDs observados
y capturar una referencia de la misma etapa.

Experimentos negativos, no opciones de producto:

- Constructor retrasado a frame 3000: sigue 120/330 inválidos.
- Cabecera Arcade antes del constructor: 114/345 inválidos; no resuelve.
- Retrasar sólo el salto a frame 9000: cero headers observados en la ventana
  final, **no es PASS**, aunque avance el reloj. Ausencia de peticiones no es
  arreglo. Los flags temporales de los dos primeros ensayos se retiraron;
  sus recetas requieren aquel diff experimental, no el código final.

## Cambios conservados

- `recomp/patches/0066-sq-flush-observer.patch`: callback opt-in tras traducir
  SQ y antes de entregar sus ocho palabras; submódulo intacto.
- `KOFXI_TA_LIST_TRACE=archivo.ndjson`, `KOFXI_TA_LIST_FRAMES=inicio:fin`:
  registros de lista (`043EA2`), stores sentinel con PC exacto, bindings
  `01307C` y headers SQ texturados con registros/fuentes RAM. Máximo de 20 000
  eventos por fuente, truncación explícita. Requiere ventana válida.
- `KOFXI_TA_LIST_WATCH=0x8C13D6B8`: restringe stores a una palabra y omite
  listas/SQ, manteniendo bindings. Fuentes leídas desde RAM cruda, sin MMIO ni
  recursión de observadores. No modifica RAM/CPU ni carga recursos.
- `scripts/analyze_ta_list_trace.py`: resume headers/bindings inválidos y
  truncación; sólo relaciona stores con palabras efectivamente capturadas de
  una lista, sin inventar su longitud.
- `KOFXI_ARCADE_FLOW_TRACE`: faltaban los placeholders de los tres miembros
  por lado. Se añade `team:[…]` al JSON y se realinean los argumentos de P2.
  **Las cifras antiguas de P2 de esa traza no son fiables.** Ahora da salud
  112, contrastada con RAM del frame 7400 y flujo de 7380; no cambió entre
  muestras. No se han revalidado todos los informes históricos que la usaron.

## Receta

Crear directorios nuevos de salida, saves y dumps. Desde la raíz:

```sh
KOFXI_DIRECT_ENTRY=6000 KOFXI_DIRECT_SELECT=1 KOFXI_DIRECT_NO_STEPS=1 \
KOFXI_MODE_SEED=1 KOFXI_SAVE_DIR=<dir>/save \
KOFXI_TA_LIST_TRACE=<dir>/ta.ndjson KOFXI_TA_LIST_FRAMES=7400:7402 \
KOFXI_TASK_TRACE=<dir>/tasks.ndjson KOFXI_FRAME_DUMP_VALUE=7400 \
KOFXI_FRAME_DUMP_DIR=<dir>/dump KOFXI_ARCADE_FLOW_TRACE=<dir>/flow.ndjson \
build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --mode arcade \
  --max-frames 7404 --unthrottled --flash recomp/saves/kofxi_console_flash.bin \
  --settings <dir>/settings.txt --report <dir>/report.txt

python3 scripts/analyze_ta_list_trace.py <dir>/ta.ndjson
```

Para la natural, quitar `DIRECT_*`/`MODE_SEED` y `--mode`; añadir
`KOFXI_ARCADE_REPLAY_INPUTS=artifacts/modes-perf/20261106-arcade-match/replay-inputs.csv`
y `KOFXI_ARCADE_REPLAY_OUT=<dir>/replay` (directorio existente). No se aplican
escrituras de salud. Para captura añadir `--window --present-mode immediate
--screenshot-at 7400`: `screenshot-000.ppm` se guarda en el directorio de trabajo.
Las recetas exactas están en `recipe.json` de cada carpeta de artefactos.

## Verificación

Base de artefactos locales: `artifacts/modes-perf/20261106-ta-origin/`.

Identidad final: base `5731ade1594d5aa4a0ff57eb68688ac1be23bfa7` más diff local;
submódulo `51a148c7bf9191fa8593e707c4996cf887076b33`, Apple clang 21.0.0,
macOS arm64 Release. `identity.json` conserva hashes de los builds finales,
ROM descifrada (`6374d8cf…`) y flash inicial (`bcaace16…`). SHA-256 ejecutable
Vulkan final: `2137318dfed30dfbd89604072c1d44c9969807453aad0c9f8822a18352353bc6`.
Las capturas A/B se hicieron antes de retirar los dos flags experimentales,
ambos desactivados en esos pares; no se conservó hash del ejecutable intermedio.
Es una limitación de identidad de esos artefactos, no aceptación runtime de B.

- `parity-off/` frente a `parity-on/`: headless, mismas sondas de tarea/flujo
  salvo el observador nuevo. RAM completa (16 MiB), CPU y flujo **idénticos**.
  SHA-256 RAM `19a06cd4a686d446ccc203583e86b81e2bbe02d2bebe6f1cd607a01f8c6f6fd2`;
  CPU `4a3fafba2f05483d2105bd8fbbd7de00b77597cd336e7d640a84e51191e347d3`.
- `direct-control/` frente a `direct-window/`: ventana, captura idéntica.
  SHA-256 PPM `d9d3c0f5195ec55452788aad263b9dc04a4a08ef740ecb64327e0fb007c0504f`.
- `natural-window-complete/`: corrida completa, 0/201 inválidos, captura y RAM.
  `natural-window/` fue interrumpida por timeout a 496 frames: **no** es
  evidencia de combate. `*-material/` saturó el límite temprano; para combate
  se usa `*-material-late/`, `*-bind/` y las corridas finales.
- Python: **46 tests PASS**, cuatro nuevos con rojo/verde durante ejecución.
  `python-tests-final.log`.
- CTest `^kofxi\.`: **8/8 PASS**, sin SKIP. Incluye `kofxi.sq_observer`
  (SQ0→RAM, SQ1→MMIO, desactivación y fallo de traducción sin doble entrega).
  `ctest.log`. Ese test falló primero al faltar el callback.
- `kofxi_verify_sq_translation`: 542 060 flushes; digest `0ec385de42ac569b`.
  Regresión del modelo SQ actual, no MMU global.
- Builds `kofxi_boot` macOS headless y Vulkan: **PASS**;
  `build-macos-final.log` / `build-regression.log`. Persisten warnings previos
  ajenos al formato corregido. No se tocó C decompilado ni manifiesto: ningún
  estado por función cambia. No hay commits automáticos.

## Siguiente incremento

1. Alinear una referencia de etapa 2 y capturar IDs→cabeceras de `217B2C` y
   `359F04`, incluidos `0129C0`/`091F22`.
2. Reconstruir esa secuencia y verificar finalización **antes** de retirar
   tareas. No reejecutar toda `081CE0`, copiar tablas, forzar `tcw` ni filtrar
   polígonos en el renderer.
3. Aceptar B sólo con bindings/header válidos, imagen completa, reloj/paleta;
   después movimiento/golpes P1 y revancha idéntica D. R01–R05 no cambian.
