# R05 · Frente A: desglose diagnóstico de `write32` — 27-oct-2026

## Resultado

Se instrumentó `DcMemory::write32` con un contador diagnóstico reversible
(`DREAM_WRITE32_STATS`, off por defecto) y se ejecutó el replay corto de 5 200
frames. **El 88,66 % de las 2 734 098 741 llamadas a `write32` ya toma la hoja
rápida de RAM**; el 11,34 % restante va a la ruta lenta y **el 93,98 % de esa
ruta es el área de store queue** (`0xE0000000–0xE3FFFFFF`), almacenamiento
explícito del guest que `sq_flush` confirma después en VRAM. No aparece ninguna
escritura redundante en RAM (`ram_observed=0`, `unmapped=0`, `ocram=0`).

Conclusión: **no hay un no-op de memoria viable**. La hoja ya cubre el caso
común y lo que queda son accesos observables (SQ, VRAM, CCN, área 0, MMIO). R05
permanece abierto.

## Receta e identidad

```powershell
# build con el parche 0054 (aplica solo a build/<preset>/boot_tree)
$env:DREAM_WRITE32_STATS="1"
python scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261027T040623.410322Z `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --max-frames 5200 --headless --allow-binary-mismatch `
  --out artifacts/performance/r05-write32-stats-20261027
```

- Ejecutable instrumentado SHA-256: `650bafa4a73341a43ec652169a3af59502d6eef25ff5087424e3091af79c0b43`.
- Replay fuente: `artifacts/freeplay-windows/20261027T040623.410322Z`
  (grabación de 65 739 frames, build de origen `2b914ad8…`).
- Contador: `recomp/patches/0054-write32-split-stats.patch` (solo
  `runtime/src/mem/dc_memory.cpp`; la variable apagada deja el comportamiento
  intacto).
- Artefactos: `artifacts/performance/r05-write32-stats-20261027` (instrumentada)
  y `.../r05-write32-stats-off-20261027` (control con la variable apagada).
- Máquina: Windows, Intel Core i7-9750H, NVIDIA RTX 2070 Max-Q.

## Clasificación de llamadas

| Clase | Llamadas | % del total | % de la ruta lenta |
|---|---:|---:|---:|
| Hoja rápida de RAM | 2 424 113 859 | 88,662 % | — |
| Ruta lenta (total) | 309 984 882 | 11,338 % | 100,000 % |
| · store queue (`0xE0..`) | 291 325 636 | 10,655 % | 93,981 % |
| · VRAM (área 1) | 13 343 530 | 0,488 % | 4,305 % |
| · área 0 (BIOS/flash/AROM) | 3 249 041 | 0,119 % | 1,048 % |
| · CCN / sin handler | 1 919 291 | 0,070 % | 0,619 % |
| · dispositivo MMIO | 147 334 | 0,005 % | 0,048 % |
| · UTLB addr / data | 25 / 25 | ~0 | ~0 |
| · UTLB asociativa | 0 | 0 | 0 |
| · RAM observada | 0 | 0 | 0 |
| · OCRAM / no mapeada / otra | 0 | 0 | 0 |

## Interpretación

- La hoja del parche 0036 ya hace el trabajo común: casi nueve de cada diez
  stores de 32 bits son un `memcpy` acotado sin despacho de mapa.
- La ruta lenta medida es, casi en su totalidad, **escritura al búfer de store
  queues** del guest (ráfagas de 32 bytes que el juego confirma luego con
  `sq_flush` hacia VRAM). Es trabajo observable, no redundancia suprimible.
- `ram_observed=0` confirma que en una corrida normal no hay hash/watch/journal
  armados: las escrituras de RAM ya toman la hoja.
- Como no hay lecturas/escrituras RAM redundantes medibles, la hipótesis del
  no-op de memoria queda descartada por evidencia, no por argumento.

## Verificación de equivalencia

- Con la variable **apagada**, `events.ndjson`, `console-flash-final.bin` y
  `replay-audio.wav` coinciden byte a byte con la corrida instrumentada (SHA-256
  idénticos).
- Los 5 208 registros de `events.ndjson` de la corrida con la variable apagada
  coinciden línea a línea con la grabación fuente previa al cambio; la única
  diferencia es la cabecera (`mode: arcade-recording` → `arcade-replay`).
- El resumen `write32 stats:` solo aparece en `stderr.txt` con la variable
  activa; con ella apagada no se emite.
- Regresiones `kofxi.devices` y `kofxi.resume`: 2/2 PASS.
- `git diff --check`: limpio.

## Límites

- Un tramo libre de 5 200 frames, no combate ni sesión completa. Los conteos no
  son tiempos ni exclusividad; la ruta lenta puede pesar más por llamada que la
  hoja.
- La clasificación es por patrón de dirección; no sustituye una traza de
  lecturas/DMA ni prueba redundancia cruzada entre frames.
- La corrida es del mismo runtime: regresión, no equivalencia SH-4
  independiente.
- La instrumentación añade una rama por llamada; sus corridas no se usan para
  tiempos.

## Decisión y siguiente

Frente A **cerrado con evidencia negativa**: no hay no-op de memoria. Se
registra como candidato futuro, no aceptado, un **camino rápido para el área de
store queue** dentro de `write32` (evitar la llamada `noinline` a `write32_slow`
más `resolve`): es una optimización de la ruta lenta, no un no-op, y exigiría
medición aislada y verified equivalencia antes de conservarla. Corresponde
decidir si se prioriza tras el frente B (`decode_texture`).
