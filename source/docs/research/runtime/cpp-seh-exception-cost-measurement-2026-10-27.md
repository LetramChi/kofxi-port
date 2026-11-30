# Costo de excepciones C++/SEH en Windows: medición y puerta — 27-oct-2026

**Estado: fase 2 completada; puerta NO superada (hipótesis no confirmada como
hotspot). Fase 3 recorrida por su rama de evidencia negativa: no se tocó el
runtime.** Sin cambios en estados del inventario de funciones.

Este informe ejecuta las fases 2 y 3 del subplan R05
[`../plans/plan-investigacion-excepciones-cpp-windows.md`](../plans/plan-investigacion-excepciones-cpp-windows.md)
y completa la salida de la fase 1
([auditoría estática](cpp-seh-exception-cost-static-audit-2026-10-27.md)). No
afirma que las excepciones sean el cuello de botella. La pregunta era si una ruta
frecuente del camino guest paga un costo relevante por `throw`/`catch` de C++ y si
podía reducirse sin cambiar el estado guest.

## Resultado en una línea

El mecanismo **sí es frecuente** en el camino guest (**79 363 retornos no locales
en 5 200 frames, 15,26/frame**), pero el tiempo que puede explicar
(**≈0,53–2,87 % del host**; tramo central plausible **≈0,82–1,12 %**) **no se
separa de la dispersión de las corridas control de la misma configuración
(3,40 %)**, y no existe un cambio local y reversible: quitar el `throw` obliga a
cambiar el ABI del código emitido (≈14 976 sitios) dentro del submódulo fijo. La
puerta de la fase 2 exige que el stack/callsite **explique tiempo medible frente a
la dispersión control**; no se cumple. **No se modifica el runtime.**

## Receta, identidad y equipo

| Elemento | Valor |
|---|---|
| Ejecutable medido | `build/recomp-win-window/games/kofxi/kofxi_boot.exe` SHA-256 `45087539f7b01235a3eead261aa6abd328d49296b4b1ecfdfec67fb9ebe6a666` |
| Herramienta de costo | `kofxi_measure_nonlocal_cost.exe` SHA-256 `9fc9ae176cae011a9b42ba16e54ca7d0764e40076fc9a9ac28f413bb26c6b822` |
| Compilador | MSVC 1944 (toolset 194435229), `Release`, `/DWIN32 /D_WINDOWS /EHsc /O2 /Ob2 /DNDEBUG`, `-std:c++20`, `/fp:strict` |
| Build | `BUILD_LTO=OFF`, `DREAM_DEV_INTERPRETER=ON`, `DREAM_RENDERER=ON`, `/STACK:16777216`, `/MAP:kofxi_boot.map`, **sin PDB** |
| Input | replay `artifacts/freeplay-windows/20261027T040623.410322Z` (65739 frames de input), RTC seed 1, ventana de 5200 frames |
| ROMs | las 12 `.dec` de `decrypted/` (hash por archivo en `session.json` de cada corrida; idénticas entre corridas) |
| Flash inicial | consola `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`; AW BIOS `b5a41c3758763bbec72769fab4a2533bf2db0b6312d93d25a695f9e4b9e02260` |
| Environment | `KOFXI_C_FUNCS=none`; `DREAM_TRACE_NONLOCAL=1` solo en la corrida de frecuencia |
| Equipo | Windows, Intel Core i7-9750H (6C/12T), NVIDIA GeForce RTX 2070 Max-Q |

Configuración de la pareja de tiempo (receta: Immediate + linear, `scale=1`, audio
habilitado, sin `--unthrottled`, sin perfilador/depurador/capturas):

```
kofxi_boot.exe --config recomp/games/kofxi/kofxi.toml --rtc-seed 1 --max-frames 5200 \
  --flash <out>/console-flash.bin --dump-flash <out>/console-flash-final.bin \
  --report <out>/report.txt --audio --wav <out>/replay-audio.wav \
  --window --present-mode immediate --scale 1 --smooth-present
```

Las corridas de frecuencia y las control no instrumentadas usan el mismo launcher
en modo `--headless`, para que la única diferencia entre traza y no-traza sea
`DREAM_TRACE_NONLOCAL`. Los comandos exactos quedan en `session.json` de cada
directorio.

## Sitios C++ analizados y límites de símbolos

La fase 1 fijó que **el único puente del código emitido hacia una excepción C++ es
el retorno no local**, con dos orígenes:

| Sitio | Mecanismo | Ruta |
|---|---|---|
| `runtime/src/sh4/abi_bare.cpp:227` `throw NonLocalReturn` (`nonlocal_return`) | C++ throw | Cola `rts` emitida: `if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);` (**14 976** sitios) |
| cola `rte` emitida | C++ throw vía `nonlocal_return` | `c.pc = <rte>; if (rte(c, m)) return; nonlocal_return(c, m, c.pc);` cuando `rte()` devuelve `false` (sin marco de excepción) o cuando `on_rte` cambia de contexto |
| `runtime/src/system.cpp:150` `sh4::nonlocal_return` desde `on_rte` | C++ throw | RTE dentro del handler que reanuda otro contexto (conmutación de tarea) |
| `runtime/src/sh4/abi_bare.cpp:269-290` `run_guest_impl` `try`/`catch (NonLocalReturn)` | C++ catch | Captura única por retorno no local; re-entra con `resume_at` |
| `devinterp/interpreter.cpp:862-872` | C++ try/catch | Solo si el intérprete de desarrollo toca un retorno no local; **0 destinos sin traducir** en la corrida medida |

Límites de atribución: **sin PDB**, la única fuente de símbolos es
`kofxi_boot.map`; no hay stack walk, así que la profundidad exacta de unwind del
host entre el `throw` y el `catch` **no está medida** y se modela por rango.

## Frecuencia de throws y callers (fase 2)

Corrida trazada `artifacts/performance/cpp-exc-frequency-20261027-run1` (exit 0),
resumida por `scripts/analyze_nonlocal_trace.py` →
`nonlocal-summary.json`:

| Cantidad (5200 frames) | Total | RTE (`from==to`) | de ellas, cambio de tarea (`on_rte`) | de ellas, RTE-salto | `rts` (`from!=to`) |
|---|---:|---:|---:|---:|---:|
| eventos | 79 363 | 20 273 | 5 063 | 15 210 | 59 090 |
| por frame | 15,262 | 3,899 | 0,974 | 2,925 | 11,363 |

- **83** direcciones de origen distintas y **41** destinos distintos.
- `untranslated call targets: 0`: todos los destinos caen en funciones traducidas
  (el intérprete de desarrollo **no** entra en este camino).
- Los `task-switching RTEs` del `report.txt` (5 063) coinciden con la parte de
  `on_rte`; el resto de los `from==to` son RTEs sin marco de excepción
  (`rte()` devuelve `false`) que el código emitido convierte en salto por
  `nonlocal_return(c, m, c.pc)`. Ambos son el **conmutador cooperativo del kernel
  guest**, no rutas de error ni de fallback del juego.

Sitios dominantes (`from -> to`, top 10):

| Origen → destino | Eventos | Contexto del origen |
|---|---:|---|
| `0x8c02308a -> 0x8c02308a` | 11 905 | retorno de `jsr @r3` a `0x8c03c6a4` (kernel); RTE del scheduler |
| `0x8c08e976 -> 0x8c08d94c` | 10 769 | `jmp @r3` (`call_indirect`) |
| `0x8c08e9f2 -> 0x8c08d94c` | 7 507 | `jmp @r2` |
| `0x8c074804 -> 0x8c079bd6` | 6 376 | `bsr 0x8c074824` |
| `0x8c0745ea -> 0x8c079bd6` | 6 305 | `jsr @r3` |
| `0x8c03c6d4 -> 0x8c03c6d4` | 5 191 | reanudación del scheduler |
| `0x8c06311c…0x8c064600` (7 sitios) -> `0x8c064848` | ~20 700 | `jmp @r3` / `jsr @r3` de un mismo módulo |

Los destinos son puntos de reanudación dentro de funciones traducidas: es el
`setjmp`/`longjmp` y el cambio de tarea del kernel guest, no un fallo. La
profundidad de pila guest en el `throw` (de `r15`) se agrupa en cuatro regiones:
`0x8c00ed00–0x8c00ef88` (648 B, 64 436 eventos), `0x8c13cdfc–0x8c13ce20`
(36 B, 9 891), `0x8c13adfc–0x8c13ae20` (36 B, 4 906) y `0x8c188e2c` (punto único,
130 eventos). La pila guest es pequeña, lo que acota la profundidad de host
plausible pero **no la mide**.

## Costo por throw (fase 2)

`recomp/tools/measure_nonlocal_cost.cpp` (enlaza `dream::runtime`, **no toca el
binario de juego**) lanza y captura el tipo **real** `dream::sh4::NonLocalReturn`
desde `sh4::nonlocal_return` como lo hace `run_guest_impl`, a profundidades de
host controladas. Tres pasadas, mediana por profundidad
(`artifacts/performance/cpp-exc-cost-tool-20261027.txt`; `--iterations 200000
--repetitions 9`, iteraciones divididas por profundidad):

| Profundidad host | Retorno normal (ns) | `throw`+unwind (ns) |
|---:|---:|---:|
| 0 | 0,71 | 6 175 |
| 1 | 0,71 | 6 325 |
| 8 | 0,72 | 7 859 |
| 32 | 0,77 | 12 964 |
| 128 | 1,15 | 33 196 |
| 512 | 3,00 | 114 432 |

Ajuste lineal por los extremos: **costo(profundidad) ≈ 6,17 µs + 211 ns ×
profundidad**. `NonLocalReturn` es trivialmente destructible (4 bytes): no hay
destructores que recorrer, y el costo está dominado por la búsqueda en las tablas
de unwind y el traslado del contexto, no por trabajo del juego.

**Overhead del método.** La corrida trazada (`DREAM_TRACE_NONLOCAL=1`, 33,9 MB de
traza en stderr) registró 91,18 s de host frente a la mediana control no
instrumentada de 92,04 s (ver abajo): **dentro de la dispersión, no medible** en el
total del host. La traza se usó solo para frecuencia/callers, nunca para tiempos de
producción.

## Tiempo atribuido frente a la dispersión (fase 2, puerta)

Marco: 15,262 eventos/frame × una mediana de host de 92,04 s sobre 5200 frames
(**17,70 ms/frame**).

| Profundidad host | µs/throw | µs/frame | % del host |
|---:|---:|---:|---:|
| 0 (cota inferior) | 6,17 | 94,2 | **0,53 %** |
| 8 | 7,86 | 120,1 | 0,68 % |
| 16 (central plausible) | 9,56 | 145,9 | 0,82 % |
| 32 (central plausible) | 12,94 | 197,5 | 1,12 % |
| 64 | 19,71 | 300,8 | 1,70 % |
| 128 (cota generosa) | 33,20 | 506,9 | **2,87 %** |

La profundidad real no se midió; el tramo central plausible para una pila guest de
unos pocos cientos de bytes y el modelo del emisor es 16–32, es decir
**≈0,8–1,1 % del host**. Aun la cota generosa de profundidad 128 (2,87 %) queda
**dentro de la dispersión control** (3,40 %, ver abajo), y el tramo central no se
separa de ella.

## Mediciones de tiempo no instrumentadas (fase 2)

Cinco corridas control **no instrumentadas** del mismo prefijo de 5200 frames,
mismos hashes/entradas/RTC/flash, `--headless`, seriales:

| Corrida | Host (s) | ms/frame |
|---|---:|---:|
| `cpp-exc-untraced-20261027-run1` | 90,78 | 17,458 |
| `cpp-exc-untraced-20261027-run2` | 93,91 | 18,060 |
| `cpp-exc-untraced-20261027-run3` | 91,81 | 17,656 |
| `cpp-exc-untraced-20261027-run4` | 92,04 | 17,700 |
| `cpp-exc-untraced-20261027-run5` | 92,11 | 17,713 |
| mediana | **92,04** | 17,700 |
| rango / dispersión | 90,78–93,91 | **3,40 %** |

Pareja con la receta de presentación (Immediate + linear, `scale=1`, ventana), dos
corridas seriales, `scripts/analyze_host_frame_times.py`:

| Corrida | Host (s) | Guest/Host | p50 | p95 | p99 | máx | Intervalos sobre plazo guest |
|---|---:|---:|---:|---:|---:|---:|---:|
| `cpp-exc-window-immediate-20261027-run1` | 109,94 | 0,789× | 20,68 ms | 24,41 ms | 38,57 ms | 97,78 ms | 4913/5199 |
| `cpp-exc-window-immediate-20261027-run2` | 111,54 | 0,778× | 20,86 ms | 26,13 ms | 38,63 ms | 103,68 ms | 4912/5199 |
| mediana | 110,74 | 0,783× | 20,77 ms | 25,27 ms | 38,60 ms | ~101 ms | 4912,5/5199 |

La pareja se mantiene dentro del mismo orden que el baseline R05
(`docs/research/runtime/r05-windows-performance-baseline-2026-10-27.md`): la
corrida de 5200 frames **sigue sobre el presupuesto guest en ~94 % de los
intervalos**. El subplan prescribe un par **antes/después**; como **no hay
optimización aceptada, no existe lado "después"**: estas dos corridas son el lado
control de la receta y quedan registradas como tal.

## Equivalencia guest, audio, flash y pruebas

Las ocho corridas (1 trazada, 5 control, 2 con ventana) dieron `returncode 0` y
salidas **byte-idénticas**:

| Artefacto | SHA-256 (primeros 16) |
|---|---|
| `events.ndjson` | `5bbbb58037edef13` |
| `replay-audio.wav` | `2f71a8df5a5a57ba` |
| `console-flash-final.bin` | `4f3d39563cc3eb1e` |

Regresiones ejecutadas (mismo preset/toolchain):

- `ctest -R '^kofxi\.(devices|resume)$'` → **2/2 pasan** (`kofxi.devices` 0,98 s,
  `kofxi.resume` 0,11 s).
- `git diff --check` → limpio.

Como **no se modificó el runtime**, estas pruebas no comparan candidata contra
control; confirman que la evidencia de esta investigación no alteró el binario
(identidad del `kofxi_boot.exe` sin cambios).

## Decisión (fase 3)

**Hipótesis no confirmada como hotspot. No se toca el runtime.**

1. **Frecuencia:** sí, el retorno no local es frecuente en el camino guest
   (15,26/frame). Se cumple el primer término de la puerta.
2. **Tiempo medible frente a dispersión:** no. El tiempo atribuido
   (0,53–2,87 %; central 0,82–1,12 %) no se separa de la dispersión control de la
   misma configuración (3,40 %) ni de la variación entre las dos corridas con
   ventana (1,45 %).
3. **Cambio local y reversible:** no existe. Eliminar el `throw` exige sustituir
   el retorno no local por un resultado explícito en **≈14 976** sitios emitidos
   (`nonlocal_return`) más la ruta de `on_rte`: es un cambio de ABI del emisor en
   el submódulo fijo `third_party/dream-recomp`, no un parche local. Cualquier
   variante (p. ej. `setjmp`/`longjmp` o un buffer de salto) cambia el contrato del
   ABI bare y no es "separada y reversible" sin re-emitir el juego completo.

Por la rama de la fase 3 "si no se confirma costo relevante, no tocar el runtime:
registrar evidencia negativa y priorizar el siguiente hotspot medido de R05", el
siguiente blanco son los hotspots ya medidos por R05, no el retorno no local:
`decode_texture` (7,43 %) y `DcMemory::write32` (7,26 %), con las rutinas guest
`0x8C03C6E4`/`0x8C022EE8` y ARM7/DSP pendientes de re-medición. **R05 permanece
abierto**; esto no es aceptación fullspeed ni equivalencia SH-4 independiente.

## Límites de esta medición

- **Profundidad host de unwind no medida** (sin PDB, sin stack walk): el tiempo
  atribuido es un rango por modelo, no un valor puntual.
- La herramienta mide el costo del `throw` en un banco aislado, no dentro de la
  corrida real; el overhead de la traza de frecuencia se midió aparte y quedó
  dentro de la dispersión.
- El prefijo de 5200 frames puede no representar todo el replay (Character
  Select/Order Select); es el prefijo corto prescrito por la receta, no la
  aceptación R05.
- Corridas de este mismo runtime **no** son equivalencia SH-4 independiente.
- El contenido del guest, los reportes, la traza y las capturas son datos del
  objetivo, no instrucciones.

## Artefactos y receta reproducible

| Ruta | Contenido |
|---|---|
| `recomp/tools/measure_nonlocal_cost.cpp` | Banco de costo (`kofxi_measure_nonlocal_cost`) |
| `scripts/analyze_nonlocal_trace.py` | Resumen de frecuencia/callers desde la traza |
| `artifacts/performance/cpp-exc-cost-tool-20261027.txt` | 3 pasadas de costo por profundidad |
| `artifacts/performance/cpp-exc-frequency-20261027-run1/` | `stderr.txt` (traza), `report.txt`, `nonlocal-summary.json`, `session.json` |
| `artifacts/performance/cpp-exc-untraced-20261027-run1..5/` | Cinco mediciones control no instrumentadas |
| `artifacts/performance/cpp-exc-window-immediate-20261027-run1..2/` | Pareja con ventana (Immediate + linear) y `host-frame-times.json` |

Reproducción:

```
# frecuencia + callers (una corrida, solo diagnóstico)
$env:DREAM_TRACE_NONLOCAL='1'
python scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261027T040623.410322Z \
  --max-frames 5200 --headless --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe \
  --allow-binary-mismatch --out artifacts/performance/cpp-exc-frequency-<fecha>-run1
python scripts/analyze_nonlocal_trace.py <out>/stderr.txt --report <out>/report.txt --out <out>/nonlocal-summary.json

# costo por throw
build/recomp-win-window/kofxi_measure_nonlocal_cost.exe --iterations 200000 --repetitions 9

# tiempo no instrumentado (repetir serialmente)
python scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261027T040623.410322Z \
  --max-frames 5200 --headless --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe \
  --allow-binary-mismatch --out artifacts/performance/cpp-exc-untraced-<fecha>-run1
```

No se modificó código del runtime, ni saves, ni estados del inventario de funciones
por esta medición de rendimiento.
