# Validación de la tabla del Judgement Indicator (10-nov-2026)

**Alcance:** contrastar la tabla del JI (2/8 no-líder, 3/12 líder, KO 32+valor,
reducción de heavy, excepciones) con el recomp. No es aceptación global.

## Método

Score en `0x8C27D392`, traza por frame (`KOFXI_RAM_TRACE=8C27D380:8C27D3A0`),
escenarios con P1 y P2. Los deltas del score son los puntos de JI.

## Resultados

| Afirmación | Medido | Estado |
|---|---|---|
| JI empieza en 0 | 0 al inicio | **confirmado** |
| Rango ±90 | clamp −90/+90 en `fn_8c0a7964` | **confirmado** |
| No-líder: light 2 / heavy 8 | **3 / 12** incluso con el punto no-líder (`leader=2`) | **no reproducido** |
| Líder: light 3 / heavy 12 | **3 / 12** con el punto líder | **confirmado** |
| KO: 32 + valor del ataque | 5C que KO: **+35 = 32 + 3** | **confirmado** |
| Heavy 8/12 reducido por daño a 2/3 | 5C bajo vida <15% (bucket 0.5): JI **3**, KO +35 | **confirmado** |
| Light no afectado por reducción | 5A bajo vida <15%: JI **3**; 2A combo: **+3/+3**; cartas JOKER: **+3** cada una | **confirmado** |
| Oswald 5C/5D solo dan 2/3 | 5C (acción 94): **+3**; 5D (acción 98): **+12** | **parcial** |
| LDM 3/12 × N | JOKER: **+3 × 6** y luego 0 (tope +18) | **parcial** |
| Install supers: 0 | no probado | pendiente |
| Throws / guard cancel / saving shift | no probado | pendiente |
| Draw: gana el que tiene líder; si ambos/ninguno, empate | `fn_8c0cc254`: score 0 → compara dos bytes de lado; iguales → draw (2) | **código consistente; falta runtime** |

## La discrepancia del no-líder

Repetí el mismo escenario con `leader=1` (punto Shen líder) y `leader=2`
(punto Shen no-líder, líder Ash en el slot 1). Los dos dieron **+3 (5A) y +12
(5C)**, idénticos. `scenario.json` confirma `leaders [1,0]` en el segundo, así
que el punto sí era no-líder.

Conclusión: **en este build el bonus de líder del JI no se reproduce**; la ruta
del peso (que alimenta `[actor+0x4EC]` y luego el score) entrega 3/12 sin mirar
el flag de líder. No se puede usar el recomp para validar la columna 2/8; huele
a gap de implementación del hit handler, no a que la tabla esté mal.

## La reducción de heavy

El caso KO lo deja claro:

- P2 a 5 de vida (<15% → `bucket_scale` 0.5).
- 5A (light) pega: JI **+3**, no baja por la reducción de daño.
- 5C (heavy) pega y KO: JI **+35 = 32 + 3**. El 12 del heavy se redujo al valor
  light 3 por la reducción de daño; el KO suma 32.

Eso valida a la vez el **KO 32 + valor** y la **reducción del heavy**.

## Oswald 5C/5D

Inputs `b` (5C) y `y` (5D):

- 5C → `actionID 94`, JI **+3** (excepción confirmada).
- 5D → `actionID 98`, JI **+12** (no reproduce la excepción de la tabla).
- El segundo 5D también dio **+12**.

Posibilidades: la tabla se refiere a una versión/entrada distinta, o el 5D del
recomp usa el dato heavy. Queda como discrepancia a revisar, no como fallo de
la fórmula.

## JOKER y el tope de LDM

El card shower da **+3 por carta durante 6 cartas** (0→18) y luego **0**,
aunque el move siga golpeando. La tabla dice LDM 3/12 × N; aquí hay un tope
efectivo de **18** (o las cartas posteriores llevan peso 0). El detalle está en
[`judgement-score-2026-11-09.md`](judgement-score-2026-11-09.md).

## Draw / líder

`fn_8c0cb596` (TimeOver) escribe `0x8C27D394=3` y llama a `fn_8c0cc254`:

- Si el score es 0, compara dos bytes de lado; si son iguales devuelve **2**
  (draw); si no, devuelve 0/1.
- Si el score no es 0, decide por el signo.

La estructura encaja con “draw → gana el que tiene líder; ambos/ninguno →
empate”, pero falta la corrida forzada de time-over con líder KO para
confirmar qué representan exactamente esos dos bytes.

## Artefactos

- Escenarios: `recomp/scenarios/ji-leader.toml`, `ji-nonleader.toml`,
  `ji-ko.toml`, `ji-oswald.toml`, `ji-heavy.toml`.
- Traza: `KOFXI_RAM_TRACE=8C27D380:8C27D3A0`.
