# Cobertura de PC en ejecución real — 2026-09-29

Primera medición dinámica del "conjunto que se ejecuta de verdad" (el paso 1
de `../reports/distancia-a-la-meta.md`).

## Método

- flycast-gdb parcheado: con `KOFXI_PC_TRACE=<archivo>` el intérprete marca un
  bit por cada slot de 2 bytes ejecutado en los primeros 32 MiB de SDRAM
  (delay slots incluidos). Vuelca el bitmap con `SIGUSR1` y al salir. Costo
  despreciable; solo modo intérprete.
- `scripts/kofxi/run_pc_coverage.py`: lanza flycast con XDG aislado, opcional
  `--slot N` y `--cpu-select` (bit debug CPU-vs-CPU).
- `scripts/kofxi/analyze_pc_coverage.py`: une bitmaps y los cruza con las
  funciones (Ghidra + `probable_new_entries`, 4 286). Salida por función en
  `docs/decomp/kofxi/pc_coverage.json`.

## Resultado (unión de 4 corridas)

| corrida | funciones tocadas |
|---|---:|
| arranque en frío, 90 s (attract) | 1 415 (33,0 %) |
| slot 4 + Cpu Select, 120 s | 783 (18,3 %) |
| arcade scripteado, 300 s (`--pad-drive`, cold boot, P1 aleatorio) | 2 053 (47,9 %) |
| manual (humano, ~12 min, 2 stages, murió en el 2.º) | 2 168 (50,6 %) |
| **unión de las 4** | **2 177 (50,8 %)** |

Por banda (unión): plataforma 904/2331 (39 %), **juego 969/1395 (69 %)**,
runtime 304/560 (54 %). Bytes realmente ejecutados: 367 KiB.
De las 94 funciones levantadas, 81 se ejecutan.

## Lectura y límites

- Es una **cota inferior** del conjunto necesario: solo attract y un trozo de
  pelea. Faltan selección de personajes, otros personajes/escenarios, menús,
  modos, victoria/continue. Cada corrida nueva solo suma; la unión es
  monótona.
- La banda de plataforma se satura pronto (878 → 886 → 904 al añadir pelea y
  arcade): el
  arranque ya toca casi todo lo que la plataforma usa. Eso apoya que la API
  de plataforma es acotada, coherente con `2026-09-28-api-surface.md`.
- "Bytes de cuerpo" incluye pools y datos entre funciones (el total de 995 KiB
  supera los 550 KiB reales); usar el conteo de funciones, no esos bytes.
- La pelea vino de un savestate con Cpu Select: no se validó qué personajes
  o escenario cubre.

- La corrida arcade es ciega: coin/start/botones aleatorios, sin verificar
  visualmente qué pantallas alcanzó. El salto de 783 a 2 053 funciones sugiere
  que pasó por selección y pelea, pero no está confirmado.

## Siguiente

Más corridas con otras semillas (`--seed`) y duraciones, y slots 1–3. La
unión crece por cada corrida nueva; interesa ver dónde se aplana. Reejecutar
el analizador con todos los `.bin`.
