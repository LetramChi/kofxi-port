# R02 — airthrow normal de Duck King (10-nov-2026)

**Resultado:** **PASS dirigido/headless**, no aceptación R02. Con ambos en el
aire y cerca, el airthrow normal (`C/D + dirección ≠ arriba`) selecciona el
**actionID 178** en los cuatro inputs medidos, hace **10 de daño** y deja al
rival en **436 → 437** (agarre/slam). **No** selecciona 233/234/235: esos solo
aparecen con `j.63214,63214+E` (LDM) y no comparten ni input, ni coste de
medidor, ni actionID. Con P2 en el suelo, el mismo input selecciona el ataque
aéreo normal **106** (C) o **109** (D), nunca 178.

## 1. Montaje

- Binario: `build/recomp-docker/games/kofxi/kofxi_boot`,
  SHA-256 `b29a6175da81d6220943110a040d8eb9c3fd0ee8718cc7064a6cb698bf7d6fc3`
  (mismo que el gate 233).
- Base: escenario PASS `recomp/scenarios/r02-gate-233-air-grab.toml`
  (`KOFXI_C_FUNCS=none`, seed 1, P1 Duck King/Athena/Oswald, P2 Kula/Athena/
  Oswald, líder slot 1, 360 frames de pelea, medidor 336/336 en frame 20,
  `ready` global 6091).
- Se conservan el paseo de P1 (40–83), el salto de P1 `up+right` (90–100) y el
  de P2 `up+left` (92–102); se **sustituye** el motion 63214×2+E por una sola
  pulsación de `C/D + dirección` en **122–125**.
- Traza: `KOFXI_UNI_ACTION_SELECTOR_TRACE=1`. Todos los runs terminan
  `complete`, 0 errores, 360/360 muestras.
- En la pulsación (pelea 122) P1 está en `(885, 529)` y P2 en `(932, 533)`:
  **dx 47 px, dy 4 px**, ambos en acción 12 (salto).

## 2. Matriz con P2 en el aire

Pulsación en frames **122–125**; el selector resuelve en la pelea **126**
(global 6217).

| Input | held | actionID P1 | frames P1 | P2 | daño P2 |
|---|---:|---:|---|---|---:|
| `hp+left` (C+izq) | 66 | **178** | 126–173 (48 muestras) | 436: 126–159; 437: 160–173 | **10** (en 169) |
| `hk+left` (D+izq) | 576 | **178** | 126–173 | 436: 126–159; 437: 160–173 | **10** |
| `hp+right` (C+der) | 130 | **178** | 126–173 | 436: 126–159; 437: 160–173 | **10** |
| `hk+right` (D+der) | 640 | **178** | 126–173 | 436: 126–159; 437: 160–173 | **10** |

Detalles medidos (idénticos en las cuatro corridas):

- P1 sigue en acción 12 hasta 125; **178 empieza en 126** y termina en 173.
- P2 entra en **436** en 126 y pasa a **437** en 160 (ambos ya en `y=672`);
  la vida de P2 cae **112 → 102 en el frame 169** (10 de daño).
- Medidor de P1: **336 antes y después** (126–173). El airthrow normal **no
  cuesta medidor**, a diferencia de los 224 de 233.
- Las series de 360 muestras (actionID/x/y/health de ambos) son **idénticas**
  entre los cuatro inputs; solo cambian los bits `held` (66/576/130/640).
- Traza del selector: `stored_index=0, status=178` en global **6217**
  (pelea 126). En toda la traza de estos runs: `status:178` = 1,
  `status:233/234/235` = **0**.

## 3. Control con P2 en el suelo (misma cercanía)

Geometría corregida: P1 salta recto (`up`, 90–100) y P2 camina a la izquierda
(90–109) hasta quedar **debajo** de P1. En la pulsación (122): P1 `(838, 529)`,
P2 `(830, 672)`, **dx 8 px**, P1 en el aire y P2 en acción 0 (suelo).

| Input | actionID P1 | frames P1 | P2 | daño P2 |
|---|---:|---|---|---:|
| `hp+left` | **106** | 126–133 | 0 (sin reacción) | 0 |
| `hk+left` | **109** | 126–143 | 314: 134–157 | **12** (en 134) |
| `hp+right` | **106** | 126–133 | 0 | 0 |
| `hk+right` | **109** | 126–143 | 314: 134–157 | **12** (en 134) |

- La **dirección no cambia** el resultado: `hp` da 106 y `hk` da 109 en
  izquierda y derecha (las series completas son idénticas por botón).
- **178 no aparece** en ninguna corrida de suelo (`status:178` = 0;
  `status:106`/`109` = 1). El airthrow exige rival **en el aire**; con el rival
  en el suelo el mismo input cae en el ataque aéreo normal, que incluso puede
  conectar (109 → 314, 12 de daño) sin ser agarre.
- Control adicional con cruce (`r02-airthrow-hp-left-p2-ground.toml`, P2 idle):
  P1 cruza a `x=1033` en 122 y el input da **107** (126–133), 0 daño. Es un
  aviso de geometría, no el control principal.

## 4. Separación de la LDM 233/234/235

| Corrida | entrada | 178 | 233 | 234 | 235 | medidor P1 |
|---|---|---:|---:|---:|---:|---|
| airthrow `hk+right` (este informe) | `D+der`, frames 122–125 | **48** | 0 | 0 | 0 | 336 → 336 |
| gate 233 PASS (`r02-gate-233-air-grab-01`) | `j.63214,63214+E`, 100–123 | 0 | **29** | **87** | **110** | 336 → 112 |

- En la traza del selector, el airthrow produce `status:178` (índice 0) y
  **cero** `status:233/234/235`; el gate 233 produce `status:233`, `234` y
  `235` (índice 4 en la tabla de 21 al inicio) y **cero** `status:178`.
- Daño: airthrow normal **10** (un solo evento, 169); cadena 233→234→235
  **61** repartidos en varios frames (112 → 51).
- Conclusión: **178 es el airthrow normal** y es un actionID distinto de la
  LDM; la cercanía y el estado aéreo del rival son comunes, pero el input y el
  coste de medidor separan ambos caminos.

## 5. Overrides C y hash de estado

Corrida `hk+right` (P2 en el aire) con
`KOFXI_C_FUNCS=uni_script_a031,uni_script_a03a`:

- 0 líneas `kofxi C override entered` (solo 2 `override selected`, que el
  runner imprime al registrar el nombre). Es decir, **A031/A03A no se ejecutan**
  en el airthrow normal; el script de la acción 233 no se alcanza.
- Las 360 muestras de `events.ndjson` (actionID/x/y/health de ambos) son
  idénticas a la corrida `none`.
- `KOFXI_STATE_HASH` con ventana global **6210–6260** (pelea 119–169, cubre
  inicio del agarre y el daño): **51/51 muestras iguales** en RAM, VRAM, `Ctx`
  y ARAM contra la corrida `none`
  (`python3 scripts/compare_state_hash.py ... --json` → `"equal": true`,
  `differing: 0` en los cuatro componentes). Es igualdad del mismo runtime, no
  referencia independiente.

## 6. Receta

```sh
# Matriz con P2 en el aire (repetir para hp-left/hk-left/hp-right/hk-right).
KOFXI_C_FUNCS=none KOFXI_UNI_ACTION_SELECTOR_TRACE=1 \
  python3 scripts/run_recomp_versus.py \
    --binary build/recomp-docker/games/kofxi/kofxi_boot \
    --scenario recomp/scenarios/r02-airthrow-hk-right-p2-air.toml \
    --headless --out artifacts/versus/r02-airthrow-hk-right-p2-air-01

# Control con P2 en el suelo (repetir para las otras tres combinaciones).
KOFXI_C_FUNCS=none KOFXI_UNI_ACTION_SELECTOR_TRACE=1 \
  python3 scripts/run_recomp_versus.py \
    --binary build/recomp-docker/games/kofxi/kofxi_boot \
    --scenario recomp/scenarios/r02-airthrow-hk-right-p2-ground-near.toml \
    --headless --out artifacts/versus/r02-airthrow-hk-right-p2-ground-near-01

# Contraste con overrides C + hash de estado (mismo escenario aéreo).
KOFXI_C_FUNCS=uni_script_a031,uni_script_a03a \
KOFXI_STATE_HASH="$PWD/artifacts/versus/r02-airthrow-hk-right-p2-air-a031a03a-01/state-hash.txt" \
KOFXI_STATE_HASH_FROM=6210 KOFXI_STATE_HASH_TO=6260 KOFXI_STATE_HASH_EVERY=1 \
  python3 scripts/run_recomp_versus.py \
    --binary build/recomp-docker/games/kofxi/kofxi_boot \
    --scenario recomp/scenarios/r02-airthrow-hk-right-p2-air.toml \
    --headless --out artifacts/versus/r02-airthrow-hk-right-p2-air-a031a03a-01
```

Verificación PASS: `actionID=178` en `events.ndjson` (48 muestras) con P2 en el
aire; `status:178` y **0** `status:233/234/235` en
`action-selector-trace.ndjson`; con P2 en el suelo, `106`/`109` y 0×178.

## 7. Límites

- Una sesión, seed 1, P2 guionizado, versus headless; no es aceptación R02 ni
  sustituye la partida/IRQ/registros volátiles.
- Un solo personaje (Duck King vs Kula), una distancia (dx≈47 px en el aire,
  mismo nivel) y una sola ventana de pulsación (122–125). No se barrió el
  umbral de distancia ni la tolerancia vertical.
- El nombre «N-Release Breaker» sale de la FAQ; el actionID 178 se identifica
  por input, reacción 436/437 y daño medidos, no por una tabla estática del
  ROM.
- No se midió el airthrow **whiff** (rival en el aire pero lejos) ni escape/
  throw-break; el control de suelo usa otra geometría (P2 caminando debajo).
- La igualdad `none` vs A031/A03A es del mismo runtime, no una referencia
  independiente.

## 8. Evidencia

- JSON: [`r02-airthrow-normal-2026-11-10.json`](r02-airthrow-normal-2026-11-10.json).
- Escenarios aéreos: `r02-airthrow-{hp-left,hk-left,hp-right,hk-right}-p2-air.toml`
  (`1a9a3e79…`, `7cff7ab9…`, `c3d121d9…`, `056f7f61…`).
- Escenarios suelo cerca: `r02-airthrow-{hp-left,hk-left,hp-right,hk-right}-p2-ground-near.toml`
  (`f126791b…`, `9ea197b3…`, `90ce310d…`, `6ef9e03f…`).
- Control con cruce: `r02-airthrow-hp-left-p2-ground.toml` (`f1ac6be5…`).
- Corridas: `artifacts/versus/r02-airthrow-{hp-left,hk-left,hp-right,hk-right}-p2-air-01/`,
  `...-p2-ground-near-01/`, `...-hk-right-p2-air-a031a03a-01/`,
  `...-hk-right-p2-air-hash-control-01/`, `...-hp-left-p2-ground-01/`.
- Trazas del selector: `action-selector-trace.ndjson` de cada corrida
  (global 6217 = pelea 126 para 178).
- Hash: `state-hash.txt` de las dos corridas de la sección 5.
