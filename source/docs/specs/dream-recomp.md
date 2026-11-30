# Especificación de la integración DreamRecomp

[Mapa general](README.md) · [C propio](decompilacion-propia.md) ·
[Recetas de ejecución](../../recomp/README.md)

Contrato formal en revisión: [dream-recomp-runtime](../../openspec/changes/adopt-repository-specifications/specs/dream-recomp-runtime/spec.md).

## Responsabilidad y arquitectura

DreamRecomp traduce estáticamente SH-4 a C++ y aporta runtime/dispositivos de
base. Este repositorio adapta Atomiswave y KOF XI, mantiene parches e integra
C recuperado. No equivale a obtener automáticamente código semántico mantenible.

El gitlink inspeccionado de `third_party/dream-recomp` apunta a
`51a148c7bf9191fa8593e707c4996cf887076b33`. No se edita upstream dentro del
submódulo; los cambios de integración viven en `recomp/patches/` y se aplican
durante la configuración a copias de fuentes/cabeceras.

El build de escritorio está verificado en Linux, Windows y —desde el
5-nov-2026— macOS arm64, tanto **headless** como con **ventana Vulkan/MoltenVK**:
compila, pasa los tests sintéticos, presenta frames y produce capturas. Audio de
dispositivo, input, sesión completa y comparación por frame siguen abiertos;
matriz y límites en los informes F7, en particular
[macOS headless](../research/runtime/f7-macos-headless-2026-11-05.md) y
[macOS ventana](../research/runtime/f7-macos-window-2026-11-05.md).

```text
payload SH-4 + kofxi.toml + symbols.tsv
                ↓ translator
          C++ emitido + runtime upstream parcheado
                ↓
     kofxi_boot + dispositivos Atomiswave + overrides C opt-in
                ↓
   ventana/audio/input/persistencia o captura headless + evidencia
```

## Superficies mantenidas aquí

| Ruta | Contrato |
|---|---|
| `recomp/CMakeLists.txt`, presets | Dependencias, parches, targets de herramientas/pruebas e integración |
| `recomp/games/kofxi/` | TOML de imagen/relocaciones/semillas/exclusiones, símbolos y build del juego |
| `recomp/scripts/extract_payload.py` | Extraer payload desde la EPR descifrada |
| `recomp/devices/aw_rom.*`, `aw_cart.*` | Imágenes ROM y registros/modos del cartucho AW |
| `g1_dma.*`, `dma_source.h` | DMA G1 y fuente de datos del cartucho |
| `aw_flash.*`, `aw_board.*` | Flash AMD persistente e I/O de placa |
| `aw_pad.*`, `aw_input.h`, `live_input.cpp` | Mandos AW, guiones e input vivo |
| `register_devices.cpp` | Conexión de dispositivos al sistema |
| `uni_manual.*`, `uni_*_abi.h` | Selección de C propio y adaptación de contexto guest |
| `uni_probe.*`, `host_sampler.*` | Instrumentación de UNI/calls/lecturas/capturas y perfil host |
| `versus.*`, `versus_resource_control.h` | Orquestación de escenarios y controles diagnósticos |
| `recomp/scenarios/` | Recetas TOML de arcade, versus, mecánicas y capturas dirigidas |
| `recomp/tools/` | Verificadores de CPU/memoria/dispositivos y cuerpos C, estudios y captura render |
| `recomp/tests/` | Pruebas sintéticas de dispositivos, reanudación e integración |
| `recomp/defaults/` | Seed de flash de consola; los saves vivos se mantienen aparte |

El renderer usa Vulkan/SDL3 en esta vía, diferente de la HAL SDL2 propia.
PVR/AICA/ARM7/scheduler proceden del runtime y sus parches, no de una HAL C
propia ya completada. El [plan especializado](../plans/plan_dream_recomp.md)
conserva el spike y estimaciones históricas; no fija el estado actual.

## Requisitos y escenarios

| ID | Contrato / escenario | Fuente y verificación |
|---|---|---|
| REQ-REC-01 | Reconstruir desde payload/config/submódulo fijado y parches locales; registrar identidades | CMake, `.gitmodules`, `games/kofxi/`, README |
| REQ-REC-02 | Servir EPR/MPR y completar DMA sin inventar un disco equivalente | `aw_cart`, `aw_rom`, `g1_dma`, tests sintéticos de dispositivos |
| REQ-REC-03 | Recibir monedas/controles y persistir flash en rutas propias de la sesión | `aw_board`, `aw_pad`, `aw_flash`; nunca reutilizar saves reales en una prueba aislada |
| REQ-REC-04 | Mantener continuación, registros, stack, FPU, ciclos, polls e IRQ al sustituir un cuerpo | Adaptadores ABI, pruebas de resume y verificadores C/original |
| REQ-REC-05 | Un override explícito debe demostrar entradas/retornos reales y conservar observables del control | `uni_manual.cpp`, `scripts/compare_uni_override_replay.py`, informes de integración |
| REQ-REC-06 | Una captura conserva build/ROM/input/RTC/flashes, límites y dominio; mismatch explícito queda diagnóstico | Launchers y comparadores de arcade/versus, `tests/test_override_replay_identity.py` |
| REQ-REC-07 | H1 requiere corpus sin fallback y build probado con intérprete desactivado | `DREAM_DEV_INTERPRETER=OFF`, reportes de destinos/instrucciones/tiempo; puerta F6 abierta |
| REQ-REC-08 | La aceptación temporal/independiente exige referencia alineada, no solo igualdad entre dos rutas del mismo runtime | R04/EQ-01 del maestro, comparación Flycast |
| REQ-REC-09 | Fullspeed se mide con ventana/audio y plazos por frame en hardware declarado | R05, perfil host, comparadores de frames/audio/render; no usar solo media headless |

## Contrato de selección de C

La fuente de selección es [uni_manual.cpp](../../recomp/devices/uni_manual.cpp).
No asumir que `all` incluye overrides experimentales o todas las direcciones.

| Selección | Qué compone | Límites |
|---|---|---|
| `KOFXI_C_FUNCS=none` | Control sin los overrides C seleccionables | Sigue usando el runtime/traducción y sus parches |
| `uni_a029_context_regs` / `0x8c0991be` | Caller A029 y cadena de registros, colas, movimiento/coordinadores recuperados | Opt-in explícito; callees y resumes pendientes continúan originales; cinco bridges semánticos no se cuentan retirados |
| `uni_a029_event_dispatch` / `0x8c08258c` | Cola `08258C` y dispatcher C `0A2060` mediante `ComposeEvent` | Opt-in explícito, no default/`all`; no registro directo autónomo de `0A2060`; 38 callees directos y transformación tipo5 conservados |

La selección del caller no activa automáticamente la composición separada del
dispatcher ni los overrides propios de `0C6338/0C3B34`. Distinguir cuerpo C
presente, C anidado alcanzado y override independiente aceptado.

## Evidencia disponible y límites

- [Replay de composición del 25-oct](../research/runtime/a029-event-dispatch-replay-2026-10-25.md):
  3651 frames, 245 entradas C al dispatcher, igualdad del control/candidato
  en los observables publicados; no cierra temporalidad independiente.
- [Saving Shift, artefactos 20261102-01](../research/runtime/a029-saving-shift-dispatch-replay-audit-2026-10-26.md):
  3000 frames, cola 21097 entradas/retornos y dispatcher 20/20. No atribuir a esas
  entradas los callsites de otra traza hecha con dispatcher original.
- Las capturas de `0A2424→0A377A` y `0A242E→0C6338` no cubren
  `0A23FE/0A24C8/0A24EE/0A24F8`. La ausencia de eventos no prueba inalcanzabilidad.
- El maestro conserva diferencias de calendario/polls entre motores. Igualar
  C con emitido no las elimina ni valida hardware independiente.
- El último perfil Windows citado por el maestro ronda 0,70–0,75× con ventana;
  otro bloque headless ronda 1,07× medio. No son una comparación controlada ni
  fullspeed sostenido aceptado.

Son resultados históricos consultados, **no ejecutados en esta consolidación**.

## Operación y datos

Los atajos de raíz incluyen `make recomp-build`, `recomp-play`, `recomp-versus`,
`recomp-report`, `recomp-test` y `recomp-video-test`. Requieren las dependencias
y recursos descritos en el README. Los `.cmd` son launchers Windows, no otro motor.

Variables principales: `KOFXI_DECRYPTED_DIR`, `KOFXI_SAVE_DIR`, `KOFXI_AW_BIOS`,
`KOFXI_PRESS_P2`, `KOFXI_C_FUNCS` y variables `KOFXI_UNI_*` de sondas. Las
trazas de cartucho/flash y flags de desactivación son diagnósticos; no tratarlos
como la configuración normal de aceptación. Las opciones de cada receta deben
preservarse junto con hashes y resultados.

Pruebas con ROM/fixtures solo se registran en CTest cuando se configuran sus
rutas explícitas. Un test no registrado o saltado no es PASS. El objetivo final
incluye servicios completos, paquetes fuera del repositorio y aceptación por
plataforma; ni el spike ni una pelea breve lo satisfacen.
