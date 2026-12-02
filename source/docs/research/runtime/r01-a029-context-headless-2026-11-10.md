# R01 — replay headless del caller A029 completo (10-nov-2026)

**Alcance:** ejecutar por primera vez en Linux headless el caller compuesto
`uni_a029_context_regs`, que ejercita los cinco puentes R01 en una corrida
versus, y contrastarlo con `KOFXI_C_FUNCS=none`. **Resultado:** PASS de estado
en 670 muestras compartidas; entradas=retornos en cada componente. No retira
puentes ni sustituye el replay Mac ni la aceptación runtime.

## Identidad y receta

| Dato | Valor |
|---|---|
| HEAD | `e28ddd8` |
| Binario | `build/recomp-docker/games/kofxi/kofxi_boot` |
| Escenario | `recomp/scenarios/a029-resource-oswald-active-input-600.toml` |
| Semilla / frames | 1 / 600 de pelea |
| Hash | `KOFXI_STATE_HASH_EVERY=10` (670 muestras compartidas) |

```sh
SC=recomp/scenarios/a029-resource-oswald-active-input-600.toml
BIN=build/recomp-docker/games/kofxi/kofxi_boot
KOFXI_C_FUNCS=none KOFXI_STATE_HASH=/tmp/a029-base.state KOFXI_STATE_HASH_EVERY=10 \
  python3 scripts/run_recomp_versus.py --headless --scenario "$SC" \
    --binary "$BIN" --out /tmp/a029-base
KOFXI_C_FUNCS=uni_a029_context_regs KOFXI_STATE_HASH=/tmp/a029-cand.state \
KOFXI_STATE_HASH_EVERY=10 python3 scripts/run_recomp_versus.py --headless \
  --scenario "$SC" --binary "$BIN" --out /tmp/a029-cand
python3 scripts/compare_state_hash.py /tmp/a029-base.state /tmp/a029-cand.state \
  --min-shared 2
```

## Resultado

```
shared frames: 670
ram: 0 differing, first none, missing left 0/right 0
vram: 0 differing, first none, missing left 0/right 0
cpu: 0 differing, first none, missing left 0/right 0
aram: 0 differing, first none, missing left 0/right 0
EQUAL
```

Contadores del candidato (`stderr.txt`), todos con entradas=retornos:

| Componente | Entradas |
|---|---:|
| `a029_context` | 6967 |
| `082616` | 6967 |
| `082664` | 109 |
| `0829AC` | 6967 |
| `0824B8` | 6967 |
| `0B1804` | 6967 |
| `079230` | 6967 |
| `08258C` | 6967 |
| `076808` | 6967 |
| `078F80` | 6967 |
| `0844FC` | 6967 |
| `084142` | 6943 |
| `0840FA` | 0 |

`0840FA` no registra entradas en este escenario aunque `084142` sí; se anota
como cobertura no ejercitada, no como fallo.

## Variante con el dispatcher dentro de la cola

Se repitió el candidato añadiendo `uni_a029_event_dispatch` y
`uni_a029_0a2060_regs` (el caller `context` deja `0A2060` guest porque
`ComposeEvent=false`):

```sh
KOFXI_C_FUNCS=uni_a029_context_regs,uni_a029_event_dispatch,uni_a029_0a2060_regs \
KOFXI_STATE_HASH=/tmp/a029-cand2.state KOFXI_STATE_HASH_EVERY=10 \
  python3 scripts/run_recomp_versus.py --headless --scenario "$SC" \
    --binary "$BIN" --out /tmp/a029-cand2
python3 scripts/compare_state_hash.py /tmp/a029-base.state /tmp/a029-cand2.state --min-shared 2
```

Resultado: **EQUAL**, 670 muestras, 0 diferencias RAM/VRAM/`Ctx`/ARAM.
Contadores: `a029_event_dispatch` 189/189, **90 con `origin_08258c`** y
`expected_pr=8c0825ba`; `a029_context` 6967/6967. Esto ejercita el dispatcher
C dentro de la cola en el escenario headless.

## Qué demuestra y qué no

- **Demuestra:** el caller compuesto ejecuta los cinco puentes en Linux
  headless sin divergencia observable de RAM 16 MiB, VRAM, `Ctx` completo ni
  ARAM, durante 600 frames y con 6.967 entradas por componente.
- **No demuestra:** aceptación runtime ni equivalencia independiente; el
  oráculo es el mismo runtime con `none`. No cierra los cinco puentes: siguen
  delegando callees y el criterio 3/4 del plan exige el replay Mac y una
  sesión natural con overrides.
- **No cubre:** `0A2060` C dentro de `08258C` (`ComposeEvent=false` deja el
  dispatcher original); `0840FA` no ejecutada; registros volátiles fuera de
  `Ctx`; IRQ real; variantes FPSCR; reanudación interna.

## Límites

- Una semilla, un escenario y un binario; no es matriz de personajes.
- Hash de estado, no comparación instrucción a instrucción.
- El replay Linux de la grabación Mac sigue en `scene=0`; esto no lo sustituye.

## Evidencia

- Estado base/candidato: `/tmp/a029-base.state`, `/tmp/a029-cand.state`
  (artefactos temporales de la corrida).
- Logs: `/tmp/a029-base.log`, `/tmp/a029-cand.log`, `stderr.txt` del candidato.
- Guía Mac pendiente: [`r01-replay-overrides`](../../guides/r01-replay-overrides-2026-11-10.md).
