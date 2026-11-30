# Estado: PC con Windows

**Host:** PC con Windows. **Rol:** lidera P1 (build, grabación, replay).
**Titular de hoy:** Windows; build Vulkan/SDL3, hash VBlank y replay de 24.000 frames verificados. El boost host `damage1x8` gana el primer combate en replay headless; falta capturar manualmente KO/resultado para P1.

## Cola (de la [lista de la semana](../semana-2026-11-16.md))

| Orden | Punto | Modo | Estado |
|---|---|---|---|
| 1 | Hash en VBlank (P2 tarea 5) con sus tests | secuencial (base de todo P1) | completado: callback `on_vblank_out`, test C++ dirigido PASS |
| 2 | Compilar `kofxi_boot` con `scripts/windows/build.ps1` | secuencial, después de 1 | completado: build con ventana Vulkan/SDL3 en `build/recomp-win-window` |
| 3 | Ejecución corta con `credit_events` y hashes en VBlank | secuencial, después de 2 | completado: 600 frames headless con hashes 0–599 y smoke de ventana de 120 frames |
| 4 | Grabación hasta el KO/resultado (`record_p1.ps1`, requiere persona) | secuencial, después de 3 | nueva captura con `damage1x8,cpustop`: KO observado en frame 1840, escena de resultado en 2809 y segundo combate en 3064 |
| 5 | `expected.json` de la captura nueva | secuencial, después de 4 | PASS: 7/7 anclas, 9 transiciones de escena y 7 checkpoints |
| 6 | Replay en Windows (`replay_p1.ps1`) y envío del resumen | secuencial, después de 4 | PASS: 3.276/3.276 eventos y hashes idénticos a la captura nueva |

Los puntos 2 y 3 son los que más riesgo tienen (toolchain y ROM). Si el build falla, no se avanza a 4.

## Bloqueos y notas

- Build headless actual en `build/recomp-win` (SHA-256 `4EDCF5D9…B1F8993`) y build de ventana separada en `build/recomp-win-window` (SHA-256 `CCB4157F…E7EE851`). Vulkan, SDL3 y glslc se detectaron; `SDL3.dll` se copió junto al ejecutable. El arranque con ventana pasó smoke automatizado de 120 frames y produjo screenshot. El submódulo permanece limpio.
- El ROM local está presente (los ocho `.dec`). Existe un ejecutable/CMakeCache de 18-oct; no se considera build actual.
- Grabación `win-p1-full-20261116T141841-15bd9d`: 24.000 frames, crédito frame 5; llegó hasta Shion según el usuario. Los cierres de pelea contienen resultado por tiempo; los nueve tienen `timeover=1`, y no aparece salud cero en luchadores activos. `expected.json` parcial se valida contra el replay: 6 anclas observadas; falta el KO explícito. `record_p1.ps1` ahora usa 48.000 frames por defecto.
- Primer replay sobrescribió por error `state-hash.txt` de la captura al reutilizar la ruta de hash registrada; guardado el prefijo en la carpeta del replay parcial. Corregido el runner para redirigir hashes de replay a su propia salida; suite enfocada, 11 tests, PASS. El segundo replay terminó y coincide en los 24.000 frames. Hash completo reconstruido (no original) en `state-hash-reconstructed-from-replay.txt`; `inputs.csv`, eventos y keyframes fuente permanecen intactos.
- Informe con receta, resultado y límites: [smoke check Windows P1](../../research/runtime/p1-windows-script-smoke-2026-11-16.md).

## Último resumen

- 16-nov: hash movido al callback VBlank y test dirigido PASS; smoke headless 600 frames (hashes consecutivos 0–599, créditos) y smoke con ventana 120 frames más screenshot PASS. Captura humana de 24.000 frames llega a Shion; replay Windows completo coincide en eventos y hash reconstruido. `expected.json` parcial valida 6/7 anclas; todas las peleas terminaron por tiempo, falta capturar un KO real. Ver informe enlazado arriba.
- 16-nov, vida baja: variante con P2 en 1 HP via `cap`, sin `time10`, termino por derrota de P1 en frame 13.517 (`timeover=0`); P2 conservo 1 HP. Acelero el resultado, pero no sirvio para una victoria con las entradas grabadas. Ver informe enlazado arriba.
- Replay `damage1x8`: Windows build recompilado; 16.000 frames sin `cap` ni `time10`. La perdida amplificada lleva a cero a los tres miembros de P2 en el primer combate y Arcade entra al segundo (fight 2 desde frame 10.510). No es captura manual ni cierra P1. Ver informe enlazado arriba.
- Verificacion de exclusion de `cap`: en 3.000 frames, tres escrituras de vida host y cero eventos de boost; no se confunde la intervencion con dano.
- Captura manual `win-p1-full-20261116T220300-78adfc`: 3.276 frames completos; crédito frame 5; con `damage1x8,cpustop`, P2 llega a cero en frame 1840 (línea de boost registrada), Arcade entra a escena de resultado `0x03030308` en frame 2809 y al siguiente combate `0x03080302` en frame 3064. `expected.json` y gate estricto pasan 7/7 anclas. No hace falta pedir más juego para esta ancla.
- Replay Windows `20261117T011736.077379Z`: completo; 3.276/3.276 eventos y hashes idénticos, gate estricto PASS. P1 sigue abierto solo por replay/comparación de esta misma sesión en macOS arm64 y Linux x86-64.
- Replay desde el fixture Git `20261117T012841.893088Z`: completo; 3.276/3.276 eventos y hashes idénticos a la fuente, gate estricto PASS 7/7. Confirma que el fixture mínimo no depende de la carpeta de captura ignorada.
- `report.txt` de la captura mide 187.98 s de host para 54.659 s de tiempo guest (0.3x real-time); sesión sin métricas de perfil, así que no identifica una causa única de la lentitud.
