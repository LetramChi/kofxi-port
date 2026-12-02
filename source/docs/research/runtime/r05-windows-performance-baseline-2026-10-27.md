# R05: baseline reproducible y control de presentación en Windows — 27-oct-2026

## Resultado

Se ejecutó antes de modificar código un baseline repetido y después un control
de presentación inmediata. El control inmediato mejora el tiempo host del tramo
medido, pero no alcanza tiempo real sostenido; no se cambia el modo por defecto
ni se declara cerrado R05. No se modificó código, audio, ciclos guest, dispositivos
ni saves del usuario.

## Receta e identidad

Desde la raíz del repositorio, repetir con un directorio de salida nuevo:

```powershell
python scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261026T121123.952556Z `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --host-frame-times --out artifacts/performance/r05-baseline-20261027-run1

python scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261026T121123.952556Z `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --present-mode immediate --host-frame-times `
  --out artifacts/performance/r05-immediate-20261027-run1

python scripts/analyze_host_frame_times.py `
  artifacts/performance/r05-baseline-20261027-run1 `
  --out artifacts/performance/r05-baseline-20261027-run1/host-frame-summary.json
```

Se hicieron dos ejecuciones seriales por modo y se analizaron ambas. Fuente:
632 frames del juego libre, RTC seed 1, `KOFXI_C_FUNCS=none`, mismo ejecutable,
ROM, flash inicial e inputs; VSync en baseline y únicamente `--present-mode
immediate` como variable del candidato. Ventana 640×480 y audio habilitado; no se
usaron `--unthrottled`, perfilado ni capturas gráficas en las mediciones de
tiempo. Cada run usó `KOFXI_SAVE_DIR` y flash de consola propios bajo su directorio
de artefactos, sin cargar ni escribir `recomp/saves/`.

- Ejecutable SHA-256: `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`.
- Inputs SHA-256: `f3566364db58b78e912be2968439d6ffde81d4820ae038b99643c520b13a0157`.
- Flash de consola inicial SHA-256: `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.
- Flash AW BIOS inicial SHA-256: `b5a41c3758763bbec72769fab4a2533bf2db0b6312d93d25a695f9e4b9e02260`.
- Los SHA-256 de cada ROM descifrada constan en `session.json` de cada ejecución
  y coinciden con la grabación fuente.
- WAV final y flash final coinciden byte a byte en las cuatro ejecuciones.
- Equipo: Windows, Intel Core i7-9750H (6C/12T), NVIDIA GeForce RTX 2070 Max-Q.

Artefactos completos, incluidos `session.json`, CSV de tiempo por frame, eventos,
WAV, flashes aisladas, reporte y snapshots: `artifacts/performance/` con prefijos
`r05-baseline-20261027-run{1,2}`, `r05-immediate-20261027-run{1,2}` y
`r05-profile-20261027`.

## Métricas

El analizador coteja los ciclos de cada ancla vblank con `events.ndjson`; los
intervalos host incluyen scheduling, renderer/presentación, reproducción,
captura y pacing. Los intervalos locales sobre plazo no equivalen por sí solos a
frames perdidos.

| Modo / corrida | Host (631 intervalos) | Guest medido | guest/host | p50 | p95 | p99 | Sobre presupuesto guest |
|---|---:|---:|---:|---:|---:|---:|---:|
| VSync 1 | 19,757 s | 10,534 s | 0,5332× | 31,144 ms | 49,427 ms | 77,890 ms | 571/631 |
| VSync 2 | 19,760 s | 10,534 s | 0,5331× | 31,180 ms | 49,481 ms | 70,260 ms | 578/631 |
| Immediate 1 | 14,531 s | 10,534 s | 0,7249× | 19,861 ms | 41,528 ms | 55,733 ms | 540/631 |
| Immediate 2 | 14,614 s | 10,534 s | 0,7208× | 20,788 ms | 38,545 ms | 53,764 ms | 528/631 |

Media descriptiva de las dos corridas: VSync 19,759 s, 0,5331× y 574,5/631
intervalos sobre plazo; Immediate 14,573 s, 0,7229× y 534/631. Immediate reduce
el tiempo host aproximadamente 26,3 % en esta muestra (35,6 % más guest por
segundo host), preservando el resto de la receta. La comparación de eventos
registra igualdad en 632/632 frames y los 23 campos; WAV y flash final también
son iguales. Por tanto, cambiar la presentación no alteró los resultados
observados del guest/audio en este replay.

## Perfil y elección del siguiente experimento

Una captura separada con muestreo de IP Windows (5964 muestras, misma build y
replay; instrumentada, no usada para tiempos de rendimiento) atribuye 29,8 % a
`ntdll.dll`, 19,5 % a código guest traducido, 13,1 % a memoria fuera de línea,
7,4 % a ARM7 y 6,8 % a mixer/DSP. Los símbolos principales incluyen
`decode_texture` (7,43 %), `DcMemory::write32` (7,26 %), rutina guest
`0x8C03C6E4` (6,74 %), `Arm7::step` (6,17 %), DSP (5,32 %) y rutina guest
`0x8C022EE8` (3,64 %). Son muestras de IP sin stack; incluyen posible espera,
helpers inlineados y no representan tiempos exclusivos ni causalidad. No se
justifica suprimir ejecución guest, AICA/DSP, MMIO, IRQ, accesos o trabajo de
texturas; la aceptación de un cambio de código requiere medirlo aislado y repetir
el corpus de fidelidad.

## Límites y estado

- Este es un único tramo libre de 632 frames (10,534 s guest medidos), no combate,
  sesión completa ni la traza larga de 3651 frames. No generalizar a todo el juego.
- Immediate conserva sincronización/pacing del guest; no se usó `--unthrottled`.
  Aun así, no alcanza fullspeed: >83 % de intervalos exceden el presupuesto en
  ambas variantes; podría haber tearing. No se cambió la configuración default.
- Perfilado y timing no son simultáneos: el profiler añade overhead y sus muestras
  no son tiempos exclusivos.
- La igualdad es del mismo runtime/build, no una referencia CPU independiente ni
  aceptación de F3. F3 no se ejecutó. Saves reales permanecen intactos.
- Sin optimización de código en esta iteración. R05 sigue abierto hasta medir
  cambios de ejecución y aceptar plazos/audio en escenas representativas.

## Seguimiento: presentación, filtro y experimento de código

Se ensayó una reutilización de `std::vector` para píxeles decodificados, el
hotspot de `decode_texture` del perfil. El build MSVC y `kofxi_texture_cache_tests`
pasaron, pero el replay VSync dio 19,793/19,747 s host (media 19,770 s) frente a
19,759 s de la base (dos corridas). No se midió una mejora; se retiró el parche
`0052-texture-decode-scratch-reuse.patch` y no se conserva ese cambio de código.
No se suprimieron dispositivos, audio, accesos ni trabajo guest.

### Filtrado y escala opt-in

El muestreador de la textura final del presenter era `nearest` por defecto;
`--smooth-present` activa el `linear` ya implementado en `Presenter`, únicamente
al magnificar la imagen final. El sampler por textura continúa obedeciendo los
bits guest de TSP. Se añadió `--scale 1..4`, ya soportado por boot, al runner de
replay; es supersampling de geometría y no crea detalle dentro de una textura
guest de baja resolución.

Se capturó la escena de selección del frame presentado 600, 960×720, mismo input:

- Nearest: `artifacts/performance/r05-image-nearest-scale1-20261027-run2/`.
- Linear: `artifacts/performance/r05-image-smooth-scale1-fixed-20261027/`.
- Scale 2 / nearest: `artifacts/performance/r05-image-nearest-scale2-20261027/`.

La salida nearest vs linear difiere en 251043 de 691200 píxeles de pantalla;
la imagen lineal suaviza bordes y texto, no recupera detalle del recurso. Scale 2
produce otra rasterización de geometría y algo de suavizado de bordes; HUD y
sprites de origen pequeño siguen limitados por la resolución de sus datos. No se
declara aceptación visual del juego completo: la muestra es una escena de menú.

### Capturas solicitadas: Character Select, Order Select y pelea

Se reutilizó la grabación libre `artifacts/freeplay-windows/20261027T040623.410322Z`
(65.739 frames, returncode 0; build de origen `2b914ad8…`). Cada pareja se volvió
a reproducir desde el mismo inicio, con `--allow-binary-mismatch` porque el
renderer probado es la build actual `45087539…`, playback silenciado y saves
aislados por sesión. Solo cambia `--smooth-present`; modo Immediate, scale 1,
ventana 960×720 e inputs son iguales. Los comparadores cotejan los campos de
estado registrados frame por frame sin diferencias en los 2600/5200 frames de
cada pareja.

| Escena/frame presentado | Nearest (antes) | Linear (después) | Píxeles distintos |
|---|---|---|---:|
| Character Select / 400 | [PNG](../../../artifacts/performance/r05-character-nearest-frame400-20261027/screenshot-000.png) | [PNG](../../../artifacts/performance/r05-character-linear-frame400-20261027/screenshot-000.png) | 255296/691200 |
| Order Select / 1000 | [PNG](../../../artifacts/performance/r05-order-nearest-frame1000-20261027/screenshot-000.png) | [PNG](../../../artifacts/performance/r05-order-linear-frame1000-20261027/screenshot-000.png) | 129792/691200 |
| Pelea / 4500 | [PNG](../../../artifacts/performance/r05-fight-nearest-frame4500-20261027/screenshot-000.png) | [PNG](../../../artifacts/performance/r05-fight-linear-frame4500-20261027/screenshot-000.png) | 425270/691200 |

Verificación de escena en `events.ndjson`: Character Select `0x3000301`,
Order Select `0x3010302` y combate `0x3020303` exactamente en los frames
seleccionados. Linear suaviza el muestreo final; como se ve en las parejas, no
reconstruye detalle perdido en arte/HUD de origen. El capture de pelea se eligió
en el frame 4500 porque el frame 2000 coincidía con una transición que tapaba
parte de la imagen con efectos blancos.

### Configuración aplicada al juego libre de Windows

Con el usuario pidiendo intentar una mejora, el launcher
`run_recomp_freeplay_windows.py` queda por defecto en `immediate` + `linear`,
`scale=1`; se puede regresar a `--present-mode vsync --no-smooth-present`. Esto
solo altera presentación, no la simulación. Para el mismo replay, build final
`45087539f7b01235a3eead261aa6abd328d49296b4b1ecfdfec67fb9ebe6a666`, inmediato
+ lineal obtuvo:

| Run | Host | guest/host | p50 | p95 | p99 | sobre presupuesto |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 13,985 s | 0,7533× | 19,979 ms | 37,401 ms | 48,202 ms | 538/631 |
| 2 | 13,998 s | 0,7525× | 20,082 ms | 37,291 ms | 48,274 ms | 540/631 |

Contra la base VSync del 27-oct (19,759 s media), el combo tarda unos 29,2 %
menos en este tramo. La prueba de estados observa 632/632 frames iguales y 23
campos sin diferencias; WAV y flash final coinciden. El filtro por sí solo no se
atribuye la ganancia: la variable de pacing relevante es `immediate`, y la
comparación histórica con inmediato sin filtro tuvo dispersión entre builds.

Immediate puede presentar tearing; no es fullspeed: 85 % de intervalos aún
exceden el plazo guest. El WAV prueba generación PCM determinista, no ausencia
de cortes audibles durante reproducción física. Dominio limitado a este replay
de menú de 632 frames y RTX 2070 Max-Q. El runner de laboratorio mantiene VSync
por defecto para que los controles sigan siendo explícitos.

Archivos de código/documentación de este seguimiento:

- `recomp/patches/0053-present-smooth-option.patch`: expone el sampler de
  presentación lineal como opción de boot, sin cambiar su default interno.
- `scripts/run_recomp_arcade.py`: opciones de escala/filtro y captura presentada
  en el directorio aislado de la sesión.
- `scripts/run_recomp_freeplay_windows.py`: default Windows `immediate` + lineal,
  con escala y `--no-smooth-present` configurables. Corrida smoke de 60 frames
  terminada con return code 0; el metadata confirma modo immediate/lineal/scale1.
- `recomp/README.md` y `docs/plans/plan-maestro-decomp-port.md`: receta, estado y
  límites R05 actualizados.

No se conserva el parche de scratch que no mejoró el perfil. Los artefactos de
runtime y las capturas quedan locales bajo `artifacts/`; no se tocaron saves ni
los cambios preexistentes ajenos a esta tarea.
