# Resistencia de combate y audio tras parones (6-nov-2026)

## Qué se probó

Primera corrida larga del port: 12 000 frames de combate (unos 200 s de reloj
guest) con ventana, vsync, audio de dispositivo, escenario de equipos y reloj
fijado para que la ronda no termine. Cada corrida usa flash, settings y
directorio nuevos; no hay input manual.

Escenario: `recomp/scenarios/f4-soak-12000.toml`.
Resumen reproducible: `python3 scripts/summarize_soak.py <directorio>`.

## Resultado 1: aparecieron descartes de audio

`artifacts/modes-perf/20261106-soak-12000b/`:

| Métrica | Valor |
|---|---|
| Frames de combate | 12 000 |
| p50 / p99 | 16,682 / 17,680 ms |
| Máximo | 27,72 ms |
| Frames >20 ms | 3 (0 >33 ms) |
| Muestras de audio | 13 264 972 |
| **Descartadas** | **38 400 (0,29 %)** |
| RSS máximo | 217 MB |
| Imágenes de textura | 26 584 704 B vivas = pico; 0 evicciones |

El log de frames lentos sólo registra parones **fuera del combate**, el mayor
de **1 036 ms** en el frame 759. El combate no tuvo renders lentos; los tres
frames >20 ms son jitter de entrega, no frames dobles.

## Causa: no era una fuga ni el decodificador

Una segunda corrida idéntica, mismo binario y escenario
(`artifacts/modes-perf/20261106-soak-audioq/`), dio **0 descartes** y **ningún
parón de 1 s**. La diferencia es que los parones son intermitentes (arranque:
primera compilación de shaders, I/O, etc.).

El mecanismo encaja: tras un parón, el guest va por detrás de su propio reloj y
el bucle de ritmo lo deja correr a máxima velocidad para alcanzarlo. Eso produce
frames y muestras de audio en ráfaga; la cola del dispositivo sube por encima
del agua alta (8192 muestras) y el sink tira bloques de 512 frames. 75 bloques ×
512 = 38 400 muestras, coherente con el parón de ~1 s.

La traza de cola (`KOFXI_AUDIO_QUEUE_TRACE=archivo.csv`, nuevo) lo confirma:
en la corrida sin parones la cola oscila entre 512 y 6144 muestras, sin acercarse
al agua alta.

## Corrección: reajustar el ritmo tras un parón

`0060-pace-rebase-after-stall.patch`: si el host llega más de 100 ms tarde, se
acepta el tiempo perdido y se reajusta el origen del ritmo en vez de correr para
recuperarlo. Los retrasos cortos siguen durmiendo como antes. No cambia la
emulación ni el estado del guest; sólo el ritmo de pared.

## Verificación provocando el parón

`artifacts/modes-perf/20261106-soak-stall/`: mismo escenario y binario con la
corrección, **SIGSTOP de 2 s** a los 45 s de host y SIGCONT:

| Métrica | Valor |
|---|---|
| Frames de combate | 12 000, escenario completo |
| Audio | 13 264 972 muestras, **0 descartadas** |
| Cola | mín. 512, mediana 1536, máx. 5120 |
| Muestras en cola al salir | 588 |

El parón sigue produciendo un silencio audible de 2 s (el dispositivo se queda
sin datos); lo que se evita es descartar muestras después por la carrera de
recuperación. No se ha comparado con el binario anterior en el mismo instante:
la atribución se apoya en la corrida con parón natural (38 400 descartes) y en
que la corrección elimina los descartes con un parón mayor.

## Límites

- No demuestra ausencia de fugas: RSS es máximo, no una serie temporal; no hay
  corrida de horas ni cambio de escenario.
- La causa del parón de ~1 s no se ha aislado. Es anterior al combate y no se
  reprodujo en la segunda corrida.
- El audio no se ha juzgado de oído; «0 descartadas» no mide underruns del
  dispositivo ni latencia.
- Sigue sin ser aceptación de F7 ni R05.

## Recetas

```sh
# Escenario de resistencia (12000 frames de combate, reloj fijado)
python3 scripts/run_recomp_versus.py --scenario recomp/scenarios/f4-soak-12000.toml \
  --headless --dry-run --binary build/recomp-vk/games/kofxi/kofxi_boot --out <dir-nuevo>

KOFXI_VERSUS_SPEC=<dir>/scenario.native KOFXI_VERSUS_OUT=<dir> \
KOFXI_SAVE_DIR=<dir>/save KOFXI_HOST_FRAME_TIMES=<dir>/frames.csv \
KOFXI_SLOW_FRAME_MS=20 KOFXI_AUDIO_QUEUE_TRACE=<dir>/queue.csv \
build/recomp-vk/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --rtc-seed 1 --max-frames 24202 --window --present-mode vsync \
  --flash <dir>/console-flash.bin --settings <dir>/settings.txt

python3 scripts/summarize_soak.py <dir>
```
