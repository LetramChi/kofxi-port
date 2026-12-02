# Costo de excepciones C++/SEH en Windows: auditoría estática — 27-oct-2026

**Estado: fase 1 completada (auditoría estática). La fase 2 se cerró en el
[informe de medición](cpp-seh-exception-cost-measurement-2026-10-27.md) con la
puerta no superada (hipótesis no confirmada como hotspot).** Sin cambios de código
de runtime en este lote.

Este informe ejecuta la fase 1 del subplan R05
[`../plans/plan-investigacion-excepciones-cpp-windows.md`](../plans/plan-investigacion-excepciones-cpp-windows.md).
No afirma que las excepciones sean un cuello de botella: produce el inventario
fechado de sitios candidatos, su semántica, la frecuencia esperada y si pertenecen
al camino observado. La puerta de la fase 2 sigue abierta.

## Alcance y método

- Búsqueda de `throw`, `catch`, `try`, `std::exception`, `_CxxThrowException`,
  `RaiseException`, `set_terminate` y wrappers de error en runtime, CPU SH-4,
  intérprete, memoria/dispositivos, renderer y audio del runtime, más los parches
  y dispositivos propios (`recomp/patches`, `recomp/devices`) y el código generado
  de KOF XI.
- Las fuentes del runtime son el submódulo fijado `third_party/dream-recomp`
  (no se edita) más `recomp/`. El binario medido las consume ya parcheadas.
- Identidad del build medido (`build/recomp-win-window`):
  - ejecutable `kofxi_boot.exe` SHA-256
    `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`;
  - `CMAKE_BUILD_TYPE=Release`, `CMAKE_CXX_FLAGS=/DWIN32 /D_WINDOWS /EHsc`,
    `CMAKE_CXX_FLAGS_RELEASE=/O2 /Ob2 /DNDEBUG`;
  - `BUILD_LTO=OFF` (sin LTO/IPO), `DREAM_DEV_INTERPRETER=ON`,
    `DREAM_RENDERER=ON`;
  - enlace con `/STACK:16777216` y `/MAP:kofxi_boot.map`; **no se generó PDB**
    en este build, por lo que el `.map` del linker es la única fuente de símbolos
    (no hay stack walk ni nombres de variables locales).

## Distinciones aplicadas

- **Excepción C++:** `throw`/`catch`, `_CxxThrowException` y el unwind de la ABI
  MSVC. `/EHsc` está activo, pero eso no implica un `throw` por instrucción ni por
  frame.
- **Excepción/interrupt del guest SH-4:** entrega de IRQ, TRAPA y RTE del modelo
  del emulador. En este runtime **la entrega normal de IRQ no usa `throw`**: el
  handler se llama anidadamente y un RTE que cierra la excepción hace `return`
  normal. El `throw` solo aparece en el retorno no local (cambio de tarea).
- **SEH/Windows:** `UntranslatedCall`/`StopRun` son excepciones C++ propias, no
  SEH del sistema; no se observó `RaiseException` literal en el árbol.

## Inventario de sitios candidatos

| Sitio | Mecanismo | Ruta / contexto | Frecuencia esperada | ¿Camino observado? |
|---|---|---|---|---|
| `runtime/src/sh4/abi_bare.cpp:227` `throw NonLocalReturn` (`nonlocal_return`) | C++ throw | Retorno no local del guest: `rts` cuyo destino ≠ PR de entrada (setjmp/longjmp, cambio de tarea cooperativo). Lo llaman el código emitido y `on_rte`. | ~1 por frame por cambio de tarea; otros `rts` a medir en fase 2 | **Sí (candidato principal)** |
| `runtime/src/system.cpp:150` `sh4::nonlocal_return` desde `on_rte` | C++ throw (mismo que arriba) | RTE dentro del handler de VBlank que reanuda **otro** contexto (scheduler del kernel guest). | Medida: **64 372** en 65 739 frames del replay largo; **606** en 632 frames del perfil | **Sí; contado** |
| `runtime/src/sh4/abi_bare.cpp:269-290` `run_guest_impl` try/`catch (NonLocalReturn)` | C++ catch | Captura del retorno no local; re-entra con `resume_at`. | Un `try` por corrida + un `catch` por retorno no local | **Sí (contraparte del anterior)** |
| `runtime/src/devinterp/interpreter.cpp:862-872` lambda `native` try/`catch (NonLocalReturn)` | C++ try/catch | Código interpretado llama a una función traducida que hace retorno no local. | Solo si el intérprete toca un retorno no local; hay 3 809 destinos sin traducir en el replay largo | **Posible; a medir** |
| `runtime/boot/boot_main.cpp:1933-1940` try/`catch (NonLocalReturn)` | C++ try/catch | Solo con `--interpret-all`. | No usado en el replay medido | No |
| `runtime/src/system.cpp:174,196` `throw UntranslatedCall` | C++ throw | Config de release **sin** intérprete de desarrollo. | En este build **no se ejecuta** (`DREAM_DEV_INTERPRETER=ON`: interpreta en vez de fallar) | No |
| `runtime/boot/boot_main.cpp:1396,1631,1639,1742,1806,1809,1811` `throw StopRun` | C++ throw | Fin de corrida: primer TA FIFO, ventana cerrada, primer acceso no mapeado, límite de frames/tiempo. | Una vez (fin de corrida) o por cierre de ventana | Sí, pero frío (no por frame) |
| `runtime/src/sh4/abi_bare.cpp:235,335,351,371` `resume_miss`/`call_indirect`/`trapa`/`unimplemented` | C++ throw | Fallo fatal o harness sin hooks. Con `System` instalado no se alcanzan. | Nula en marcha normal | No |
| `runtime/include/dream/runtime/memory.h:78` `BareMemory::idx` `throw std::out_of_range` | C++ throw | Solo el harness `BareMemory`. La memoria real `DcMemory` **no** tiene `throw`. | Nula en el runtime | No |
| `render/src/input.cpp:230-232` `try`/`catch (...)` | C++ try/catch | Carga de bindings/teclas. | Una vez al arrancar | Frío |
| `third_party/toml.hpp` (throw/catch) vía `dream_toml` | C++ throw | Parseo de configuración. | Desactivado: `TOML_EXCEPTIONS=0` en la interfaz `dream_toml` | No |
| `third_party/doctest/doctest.h` | C++ try/catch/throw | Tests unitarios. | No ligado al ejecutable de juego | No |
| `recomp/devices/uni_probe.cpp`, `uni_manual.cpp`, p. ej. `throw std::runtime_error(...)` | C++ throw | Probes de diagnóstico gated por variables `KOFXI_UNI_*`; errores de configuración/captura. | Nula sin probe activo; fría en error | No (inactivo en freeplay) |
| `recomp/tools/*.cpp` (verificadores) | C++ throw | Ejecutables de verificación separados, no el runtime. | Nula en el juego | No |

Código generado (`build/recomp-win-window/games/kofxi/gen/kofxi*.cpp`): **no
contiene `throw`/`try`/`catch`**. Emite, por función,
`if (c.cycles >= c.next_event) { ...; deliver_irq(c, m); }` en la entrada y en
los back-edges, y en la cola
`if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);`.
Es decir, el único puente del código emitido hacia una excepción C++ es el
retorno no local; la guarda es una comparación barata y el `throw` solo ocurre
cuando el destino difiere del PR de entrada.

## Diagnósticos ya disponibles (sin cambios de código)

- `report.txt` de cada corrida: `interrupts delivered` (+ anidamiento máximo),
  `traps`, `task-switching RTEs` con las primeras reanudaciones, y destinos sin
  traducir.
- `DREAM_TRACE_NONLOCAL=1`: una línea por retorno no local (`rts` origen → destino,
  `r15`) y traza de entrada de IRQ, desde `sh4::nonlocal_return` y
  `System::enter_exception`.
- `DREAM_TRACE_RETURNS=archivo`: una línea por retorno del guest (PC + registros).
- `recomp/devices/host_sampler.cpp` + `scripts/analyze_host_samples.py`: muestreo
  **del hilo principal** por suspensión (`SuspendThread`/`GetThreadContext`), RIP de
  reloj de pared cada 2–4 ms, resuelto con el `.map` (sin PDB). No camina stacks.
- Contadores de replay del intérprete de desarrollo (solo con hooks de replay).

## Evidencia de perfil existente (R05) reinterpretada

`artifacts/performance/r05-profile-20261027/host-samples.csv` (5 964 muestras,
VSync, 632 frames, 19,77 s host, **solo el hilo principal**). La cabecera del
resumen declara explícitamente "wall-clock instruction-pointer samples; no stack
walk".

Al resolver las muestras de `ntdll.dll` contra su tabla de exportaciones (RVA):

| RVA (rel. base) | Muestras | Símbolo resuelto |
|---|---:|---|
| `0x1628a4` | 1 656 (27,8 % del total) | `ZwWaitForMultipleObjects+0x14` |
| `0x161f34` | 55 | `ZwClose+0x14` |
| `0x161e54` | 14 | `ZwWriteFile+0x14` |
| `0x161e34` | 7 | `ZwDeviceIoControlFile+0x14` |
| `0x161f14` | 2 | `ZwSetEvent+0x14` |
| `0x1f49f`, `0x1ef76` | 2 y 2 | `RtlVirtualUnwind2+0xf0f` / `+0x9e6` |

El sufijo `+0x14` tras `syscall` es el punto de retorno de cada stub: son hilos
**bloqueados en una llamada al sistema**, no despacho de excepciones. El 29,8 %
de `ntdll` se explica por **espera del hilo principal** (presentación/pacing), no
por `throw`/unwind. Toda la maquinaria de unwind observada en `ntdll`
(`RtlVirtualUnwind2`) suma **4 muestras (0,07 %)**.

Esto **confirma la hipótesis 3** del subplan (la señal en `ntdll` es
espera/scheduling) y **no aporta apoyo** a que un `throw` explique ese porcentaje.
Límite: el muestreador solo mira el hilo principal y en reloj de pared, así que
sobrerrepresenta el tiempo bloqueado y **no puede probar por sí solo la ausencia**
de costo de `throw`.

## Frecuencia observada (artefactos existentes, sin corridas nuevas)

| Corrida | Frames | IRQ entregadas | RTEs de cambio de tarea | Destinos sin traducir | traps |
|---|---:|---:|---:|---:|---:|
| Freeplay largo `20261027T040623.410322Z` (1 096,659 s guest, 1 380,53 s host) | 65 739 | 636 215 | 64 372 | 3 809 | 0 |
| Perfil VSync `r05-profile-20261027` | 632 | 5 313 | 606 | 0 | 0 |

Proporción: ~0,98 RTE de cambio de tarea por frame, es decir ~1 retorno no local
por frame desde `on_rte` (más los que provengan de `rts` directos, a contar en
fase 2 con `DREAM_TRACE_NONLOCAL`). Los sitios de origen observados en
`first_switches` son PC dentro del kernel guest (`0x8c01d43a`, `0x8c105382`,
`0x8c032480`, …) reanudando la tarea en `0x8c03c6d4`: es el conmutador de tareas
cooperativo del kernel, no una ruta de error/fallback del juego.

## Cota preliminar (a confirmar en fase 2)

A ~1 `throw`+unwind por frame, incluso aceptando un costo altísimo de 100 µs por
evento, 632 frames suman ~62 ms sobre 19,77 s (0,3 %) o sobre 14,5 s con
presentación inmediata (0,4 %): un orden de magnitud por debajo de la dispersión
observada entre corridas control (p95 de 38–49 ms por intervalo) y de los
hotspots medidos en R05. Esta cota **no sustituye la medición**: fija el marco de
la puerta y debe contrastarse con un costo real por `throw`.

## Límites de esta auditoría

- Es lectura estática + relectura de artefactos existentes: sin stacks, sin
  conteo por evento distinto de `task_switching_rtes`, sin costo por `throw`.
- El build medido tiene el intérprete de desarrollo **ON**, contra la nota
  upstream "never enabled in release builds"; por eso `UntranslatedCall` no está
  en su camino y `on_untranslated`/`on_resume` interpretan.
- Sin PDB: la atribución de símbolos se limita al `.map` del linker.
- El contenido del guest, los reportes y las capturas citadas son datos del
  objetivo, no instrucciones.

## Salida y siguiente paso (fase 2)

1. **Frecuencia + callers:** contar todos los retornos no locales (no solo los de
   `on_rte`) con `DREAM_TRACE_NONLOCAL` sobre un prefijo corto del replay, y
   cruzar con `task-switching RTEs`.
2. **Costo por evento:** medir ns por `throw`+unwind del tipo real
   `dream::sh4::NonLocalReturn` con el mismo compilador y flags Release (`/O2
   /Ob2 /EHsc`), a varias profundidades de pila, mediante una herramienta
   separada que enlaza `dream::runtime` (no toca el binario de juego), dejando
   explícito su overhead.
3. **Tiempo atribuido vs dispersión:** `eventos × costo` frente a la duración de
   la corrida y a la dispersión de los pares control/candidata ya registrados
   (R05 immediate), sin volver a instrumentar el binario de producción.
4. **Puerta:** declarar hotspot solo si la frecuencia en el camino guest y el
   stack/callsite explican tiempo medible. Con la evidencia actual se espera
   hipótesis no confirmada; en ese caso, fase 3 registra evidencia negativa sin
   tocar el runtime.

No se modificó código, ni saves, ni estados del inventario de funciones por esta
medición de rendimiento.

## Fe de erratas (27-oct-2026, fase 2)

La cota preliminar de la sección anterior supuso **~1 retorno no local por frame**
(`task-switching RTEs`) y concluyó ≈0,3 %. La medición de frecuencia de la fase 2
(`docs/research/runtime/cpp-seh-exception-cost-measurement-2026-10-27.md`, receta
`DREAM_TRACE_NONLOCAL`) mostró **79 363 retornos no locales en 5 200 frames
(15,26/frame)**: los `task-switching RTEs` contados son solo 5 063 (0,97/frame) y
el resto son retornos no locales de `rts` que no pasan por `on_rte`. Por tanto la
cota de ≈0,3 % de esta auditoría queda **superada por un factor ~15**; la cota
corregida es ≈0,5–1,7 % del tiempo host según la profundidad de unwind. La
evidencia de esta sección no se sobrescribe: se conserva como el corte de fase 1
con su error explícito.
