# Rendimiento del runtime: retornos RTE

La medición del 9 de octubre de 2026 en Linux/aarch64 encontró el cuello de
botella de KOF XI en las transferencias de contexto: alrededor del 80% de las
muestras de CPU caían en libstdc++/libgcc y el manejo de excepciones. En dos
segundos guest se registraron 396.933 transferencias no locales; 396.528
restauraban `0x8C02308A` con SP `0x8C13CDFC`.

La rutina `0x8C023040` llama a `0x8C03C6A4`, que guarda/restaura contexto y
termina en RTE. Frecuentemente restaura la misma llamada todavía activa. El
runtime anterior lanzaba `NonLocalReturn` incluso en ese caso y reconstruía las
continuaciones mediante `resume_at`.

`0023-returning-rte-fastpath.patch` distingue JSR/BSR de los saltos de cola y
registra su continuación nativa. Un RTE fuera de un handler puede retornar
normalmente únicamente si coinciden la instancia de Ctx, PC de retorno, SP y
GBR de la llamada inmediata. Los cambios reales de tarea conservan la ruta de
excepciones. Se conservan también los polls y el PC de las continuaciones para
mantener el mismo orden de eventos y escrituras guest.

## Archivos y alcance de cada cambio

Los cambios se aplican a copias en el build; el submódulo fijado de DreamRecomp
se conserva. Los parches se aplican en orden después de `0020`.

| Archivo | Cambio |
|---|---|
| `recomp/patches/0023-returning-rte-fastpath.patch` | Corrección principal: seguimiento de llamadas reales y retorno RTE directo cuando restaura el mismo contexto. |
| `recomp/tests/test_returning_rte.cpp` | Regresiones de PC, SP, GBR, Ctx, llamadas anidadas, saltos de cola y polls tras retornos directos/indirectos. |
| `recomp/patches/0021-no-audio-performance.patch` | Histograma ARM7 solo bajo `--aica-profile`; omite el mezclador cuando no se pide reproducción ni WAV. El ARM7 sigue ejecutándose. |
| `recomp/patches/0031-aica-mixer-always-runs.patch` | Corrige lo anterior: el mezclador **siempre** corre (es el dispositivo: ejecuta el DSP y devuelve la mezcla al ARAM que lee el ARM7). Saltárselo cambiaba el estado de audio que ve el guest y con él la temporización de la máquina: el mismo golpe llegaba un frame más tarde y con otro daño. La salida de host (sink, WAV, histograma) sigue siendo opcional. |
| `recomp/patches/0022-fast-main-ram-reads.patch` | Lecturas inline de RAM principal; los otros espacios de memoria conservan su ruta normal. Su ganancia aislada no fue medida de forma concluyente. |
| `recomp/scripts/split_generated_unit.py` y `recomp/games/kofxi/CMakeLists.txt` | Divide el C++ generado en 16 unidades equilibradas para compilar en paralelo, conservando `-O3`. |
| `recomp/CMakeLists.txt` | Aplica parches en staging y copia únicamente contenidos modificados para conservar timestamps y builds incrementales. |
| `Makefile` y `scripts/run_recomp_arcade.py` | Audio por defecto en ventana y opciones explícitas para silenciar; el grabador conserva la configuración del mezclador para el replay. |

Dividir el código generado resuelve el trabajo de compilación de una unidad
enorme; el arreglo de RTE resuelve el coste de ejecución. El número de
instrucciones SH-4 traducidas no era por sí mismo la causa de ejecutar a 0,5×.

## Mediciones

Comparación del mismo binario, con y sin la optimización, seed RTC 1, diez
segundos guest, sin ventana, audio generado en WAV y hashes de escrituras:

| Configuración | Tiempo host | Velocidad |
|---|---:|---:|
| `DREAM_DISABLE_RTE_RETURN_FASTPATH=1` | 27,10 s | 0,4× |
| Optimización activa | 3,36 s | 3,0× |

Los hashes de escrituras por frame y los WAV fueron idénticos. El reporte
coincidió salvo el tiempo host. Esta corrida cubre arranque/attract; no es una
medición de una partida completa.

En ventana, con audio reproducido, una corrida de veinte segundos guest tomó
19,97 segundos host (1,0×). Se reprodujeron 882.031 muestras sin descartes y hubo
652.921 muestras no nulas. El usuario confirmó full speed jugando.

Para reproducir la comparación con saves aislados y la misma flash inicial:

```sh
perf_dir=$(mktemp -d /tmp/kofxi-perf.XXXXXX)
mkdir -p "$perf_dir/before/save" "$perf_dir/after/save"
DREAM_DISABLE_RTE_RETURN_FASTPATH=1 KOFXI_SAVE_DIR="$perf_dir/before/save" \
  build/recomp/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --unthrottled \
  --flash recomp/defaults/kofxi_unlocked_console_flash.bin \
  --rtc-seed 1 --max-seconds 10 --wav "$perf_dir/before/audio.wav" \
  --write-hash "$perf_dir/before/writes.txt" --report "$perf_dir/before/report.txt"
env -u DREAM_DISABLE_RTE_RETURN_FASTPATH KOFXI_SAVE_DIR="$perf_dir/after/save" \
  build/recomp/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --unthrottled \
  --flash recomp/defaults/kofxi_unlocked_console_flash.bin \
  --rtc-seed 1 --max-seconds 10 --wav "$perf_dir/after/audio.wav" \
  --write-hash "$perf_dir/after/writes.txt" --report "$perf_dir/after/report.txt"
cmp "$perf_dir/before/writes.txt" "$perf_dir/after/writes.txt"
cmp "$perf_dir/before/audio.wav" "$perf_dir/after/audio.wav"
```

`make recomp-play` y la grabación en ventana tienen audio por defecto. Para
jugar o grabar sin sonido:

```sh
make recomp-play RECOMP_AUDIO_ARGS=--no-audio
make recomp-arcade-record ARCADE_ARGS=--no-audio
```

CMake aplica los parches en un directorio temporal y copia al build únicamente
los archivos cuyo contenido cambió. Una reconfiguración sin cambios deja de
forzar la traducción y compilación de todas las unidades del juego.

El grabador y replay se comprobaron con una sesión de 180 frames: coincidieron
los estados por frame y los cinco snapshots de RAM/CPU. Las suites
`kofxi.devices` y `kofxi.resume` también pasaron, incluyendo retornos con PC,
pila, GBR o Ctx diferentes y transferencias que saltan una llamada anidada.
Después de restaurar el audio por defecto, otra grabación en ventana y su
replay headless coincidieron en los 182 estados por frame y sus tres snapshots
de RAM/CPU. El replay generó WAV para conservar el mezclador sin reproducción.

## Si vuelve a bajar el rendimiento

1. Confirmar `CMAKE_BUILD_TYPE=Release` en el cache y comparar tiempo guest/host
   con las mismas ROM, seed, flash, inputs y configuración de audio. Una corrida
   headless con `--unthrottled` mide la capacidad de CPU; una ventana a 1× puede
   estar limitada correctamente por el reloj de emulación o la presentación.
2. Medir funciones del **host**. El histograma de PC guest y los millones de
   instrucciones ARM7 no dicen cuánto tiempo host consume cada subsistema.
   En esta medición ARM7 ocupó menos del 1%; desactivarlo no resolvía el problema.
3. Si dominan libgcc/libstdc++ y el unwinder, hacer una corrida corta con
   `DREAM_TRACE_NONLOCAL=1`, redirigiendo stderr a un archivo. Buscar retornos
   repetidos al mismo PC/SP y contrastarlos con cambios reales de tarea. Ese
   tracing produce mucho output; mantenerlo fuera de las mediciones normales.
4. Conservar la distinción entre JSR/BSR y saltos de cola, y comparar solo con
   la continuación de la llamada inmediata. Una transferencia hacia una llamada
   exterior sigue necesitando abandonar los frames intermedios.
5. Conservar los polls de cada continuación restaurada. La primera versión de
   la optimización fue rápida pero difería en los hashes: entregaba una IRQ más
   tarde. `GuestCallFrame::finish` y la propagación de `resumed` entre los frames
   conservan el orden original y corrigieron esa diferencia.
6. Validar hashes de escrituras, contexto CPU, snapshots y replay antes de dar
   la mejora por terminada. Ejecutar `make recomp-test`. Para comparar builds
   grabados, el launcher exige el mismo SHA del binario; `--allow-binary-mismatch`
   es una opción explícita para investigación, no una prueba de equivalencia.
7. Los hashes de escrituras y el WAV **no** detectan un cambio de juego. Un
   parche de rendimiento (`0021`) dejó el mezclador del AICA fuera en las
   corridas headless; eso cambia el estado de audio que ve el guest, la
   temporización de la máquina y el resultado de un golpe: el 5A cercano de Ash
   pasaba a hacer 4 de daño en vez de 3. Conviene añadir a la lista de
   comprobaciones un golpe controlado con contadores
   (`scripts/run_frame_data_triad.py`), que es lo que detectó el cambio.

Si lo lento es **compilar**, revisar si se están construyendo las 16 unidades
`kofxi_part_*.cpp` en paralelo. Tras una reconfiguración sin cambios no debería
aparecer otra traducción ni recompilar los archivos parcheados: comprobar el
staging y `COPY_FILE ... ONLY_IF_DIFFERENT` antes de bajar la optimización.

## Latencia de entrada

`0024-fresh-window-input.patch` mueve la espera del reloj antes del poll de
SDL. Antes se muestreaba el control y después se dormía hasta el siguiente
frame; ahora se lee al terminar esa espera. En captura arcade también se
actualizan los controles manuales antes del tick que los registra y entrega
al juego, eliminando el desfase de un frame de esa ruta. El reloj guest y
el audio conservan su configuración.

FIFO/VSync sigue siendo el modo por defecto y el recomendado para grabar.
El usuario probó `--present-mode mailbox` y reportó aceleración durante Quick
Shift y un segmentation fault en Linux/aarch64 con Apple M2 Pro. Ese modo queda
descartado para las sesiones actuales; la causa todavía no fue investigada.

No se ha medido la latencia física de botón a pantalla. Una prueba de 120 frames
con ventana y audio conservó los mismos estados por frame y cuatro snapshots
RAM/CPU al reproducir sin ventana. Las suites `kofxi.devices` y `kofxi.resume`
pasaron.

La sesión `20261010T020041.480546Z` posterior al cambio guardó 33.446 frames
consecutivos y 30 snapshots RAM/CPU, con cierre normal y velocidad media 1,0×.
Se registró Test por primera vez en el frame 33.042, cerca del final. Se comprobó
la estructura de esa captura; todavía falta comparar su replay completo.
