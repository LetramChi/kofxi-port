# R01 — candidato combinado headless de overrides (10-nov-2026)

**Alcance:** ejecutar en headless todos los overrides R01 opt-in registrados y
compararlos contra `KOFXI_C_FUNCS=none` en el escenario Oswald de 600 frames.
**Resultado:** 670 muestras EQUAL en RAM/VRAM/`Ctx`/ARAM; `0C6338` 17/17,
`0A2060` 189/189 y `0939B0` 6/6 ejecutados. `0C3B34`, `0C6200`, `0C62D6` y
`BF808` se seleccionaron pero no se ejecutaron en esta escena.

## Receta

```sh
SC=recomp/scenarios/a029-resource-oswald-active-input-600.toml
BIN=build/recomp-docker/games/kofxi/kofxi_boot

KOFXI_C_FUNCS=none KOFXI_STATE_HASH=/tmp/all-base.state \
KOFXI_STATE_HASH_EVERY=10 python3 scripts/run_recomp_versus.py --headless \
  --scenario "$SC" --binary "$BIN" --out /tmp/all-base

KOFXI_C_FUNCS=uni_a029_0c6338_regs,uni_a029_0c3b34_regs,uni_a029_0c6200_regs,\
uni_a029_0a2060_regs,uni_a029_0c62d6_regs,uni_a029_0939b0_regs,\
uni_a029_0bf808_regs \
KOFXI_STATE_HASH=/tmp/all-cand.state KOFXI_STATE_HASH_EVERY=10 \
python3 scripts/run_recomp_versus.py --headless --scenario "$SC" \
  --binary "$BIN" --out /tmp/all-cand

python3 scripts/compare_state_hash.py /tmp/all-base.state /tmp/all-cand.state \
  --min-shared 2
```

## Resultado

```text
shared frames: 670
ram: 0 differing
vram: 0 differing
cpu: 0 differing
aram: 0 differing
EQUAL
```

Los dos logs tienen el mismo SHA-256
(`d0a8cfd7…ad0541`). Contadores del candidato:

| Override | Entradas |
|---|---:|
| `0C6338` | 17 |
| `0C3B34` | 0 |
| `0C6200` | 0 |
| `0A2060` | 189 (90 desde `08258C`) |
| `0C62D6` | 0 |
| `0939B0` | 6 |
| `BF808` | 0 |

## Límites

- Un escenario, un seed y 600 frames; no cubre el roster ni el flujo arcade.
- Cuatro overrides se seleccionaron pero no se ejecutaron; su evidencia sigue
  siendo sintética o natural-like.
- Es un diferencial del mismo runtime (regresión), no referencia independiente.
- No sustituye el replay Mac ni la aceptación runtime; R01 sigue abierto.
- No mide IRQ ni reanudación.

## Evidencia

- JSON: [`r01-combined-headless-2026-11-10.json`](r01-combined-headless-2026-11-10.json).
- Escenario: `recomp/scenarios/a029-resource-oswald-active-input-600.toml`.
- Informes por cuerpo: `r01-0c6200-integration`, `r01-0a2060-integration`,
  `r01-c3b34-callees`.
