# Captura de contexto CPU para F3 — avance interrumpido (2026-10-09)

Esta nota registra el estado al pausar el estudio a petición del usuario. No
cierra F3 ni atribuye la discrepancia temporal a una instrucción concreta.

## Evidencia obtenida

Se repitió la matriz reproducible de 200 frames de
`f3-action-trace-matrix-comparison-2026-10-09.json`, con el mismo escenario
(`scenario.native`), la misma flash inicial
(`7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`) y el
binario actual (`5404578f2a932324391abec57c5f307c62ed811767d9a95f3912855875aa78b6`).
La corrida base SH-4 terminó correctamente y guardó 200 muestras de eventos,
ciclos, RAM de ambos luchadores y contexto CPU. Los dumps `sample-N.cpu.bin`
miden 92 bytes: PC, PR, SR, R0–R15, contador de ciclos y `next_event`. Por
ejemplo, en el frame 60 se capturaron PC `0x8C07731A`, PR `0x8C076F2E` y
`cycles=20116813837`.

Artefactos: `artifacts/versus/f3-cpu-matrix-base-2026-10-09/`.

## Intento candidato y límite

Se preparó una segunda corrida con las mismas entradas y las 16 funciones C
que aparecen en `scenario.json` de la captura candidata anterior. Se detuvo
antes de alcanzar el primer frame muestreado: su `scenario.json` quedó en
`status=prepared`, con cero archivos CPU/ciclos y cero eventos `sample`.
Artefactos parciales: `artifacts/versus/f3-cpu-matrix-candidate-2026-10-09/`.
No hay, por tanto, una comparación CPU base/C nueva ni evidencia de que esta
captura explique los deltas de ciclos anteriores.

## Próximo paso al reanudar

Repetir la corrida candidata con `KOFXI_C_FUNCS` registrado en ese
`scenario.json`, comprobar que complete 200 frames, y comparar por frame PC,
PR, SR, R0–R15, ciclos, RAM de ambos actores y eventos contra la base. La
base se lanzó con:

```sh
KOFXI_VERSUS_SAMPLE_RAM=1 python3 scripts/run_recomp_versus.py \
  --scenario /tmp/f3-action-trace-matrix.toml --headless \
  --out artifacts/versus/f3-cpu-matrix-base-2026-10-09
```

La especificación normalizada persistida está en `scenario.native`; el TOML
temporal original estaba en `/tmp/f3-action-trace-matrix.toml`.
