# Próximas sondas de frame data de Ash

Este documento aplica la prioridad de combate definida en
[`plan-uni-secciones-abiertas.md`](../../plans/plan-uni-secciones-abiertas.md).
Las secciones del UNI solo se vuelven objetivo cuando aportan a una fila de la
matriz de frame data.

## Orden de captura

| Grupo | actionID | Movimiento | Control requerido | Resultado que cerraría una celda |
|---|---:|---|---|---|
| Normales | 89, 90–99 | 5A/2A/5B/2B/5C/2C/5D/2D | mismo ataque: whiff, hit y block | HP delta del defensor; estados de hitstun/blockstun; primer/último frame de caja |
| Aéreos | 100–135 | j/sj/lj A–D | repetir con hit y block cuando sea posible | daño/stun por variante y timing separado del salto |
| Command normals | 184–187 | 6A, 4B, 4D | standalone contra dummy y cancelado desde normal | diferencia de startup y `cancel_flags`, con control sin cancel |
| Specials | 188–192 | proyectiles, golpes y command grab | whiff, hit, block y estado inválido | separar daño/stun de spawn, agarre e invulnerabilidad |
| Supers | 193–194 | Thermidor y super de patadas | barra suficiente, hit/block/whiff | daño, hitstun y coste; no atribuir extras por proximidad |
| Sans-Culottes | 195–208 | install y variantes SC | standalone/cancelado, con y sin install | confirmar qué actionID y flags cambian la cancelabilidad |
| Defensa | 40, 43, 305/otros observados | blockstun/hitstun | mismo golpe contra pie/agachado | duración del estado del defensor, separada de `Sec10.duration` |

## Registro mínimo

Cada corrida debe guardar NDJSON sincronizado para atacante y defensor. Por
frame: `actionID`, `frame_id`, `player+0x3F8`, `player+0x3FC`, posición, vida,
barra, `hitboxesActive`, los siete slots de hitbox, y una ventana de al menos
20 frames antes y después del contacto. Los campos de daño y stun no tienen
offset asumido: sus candidatos se obtienen por diferencias entre whiff, hit y
block.

La instrumentación estática puede anclar la acción con `player+0x0EC`, el
cursor de Sec4 con `+0x3F8/+0x3FC` y la geometría con la matriz de hitboxes,
pero esos campos no son por sí mismos daño ni stun. Para cada candidato nuevo
se registra la sección, offset, tipo y rutina lectora antes de darle nombre.

## Criterio de confirmación

- **Daño confirmado:** la misma acción produce un delta de vida reproducible en
  hit, cero en whiff y el delta esperado en block/chip, con control de combo.
- **Hitstun/blockstun confirmado:** el defensor entra en un estado identificable
  y su contador o duración se repite en varias corridas; `Sec10.duration` solo
  cuenta como candidato visual.
- **Startup/active/recovery confirmado:** el primer contacto posible, la
  persistencia de la caja ofensiva y el fin de la acción coinciden con los
  frames observados, incluyendo herencia de cajas.
- **Cancel confirmado:** el input en una ventana concreta cambia a la acción
  destino y el mismo input fuera de esa ventana no lo hace; se repite con
  standalone y cancelled como controles separados.
- **Control negativo:** un movimiento equivalente que no impacta, una ventana
  fuera de tiempo o un estado sin recurso suficiente debe fallar de forma
  reproducible.

Hasta cumplir estas condiciones, la celda permanece `candidate` o `unknown`.

## Captura 2026-09-23

La primera repetición de close LK en rama `--block` se conserva en
[`ash-close-lk-block-2026-09-23.json`](ash-close-lk-block-2026-09-23.json).
Es un control negativo inconcluso, no una medición de block: la vida del
defensor permaneció en 112 y su `actionID` permaneció en 0 durante las 50
muestras. El defensor tampoco entró en un estado de guardia observable, por lo
que no se promueven `block_damage` ni `blockstun`. La siguiente repetición debe
verificar primero que el input defensivo mantenga al defensor dentro del alcance
y que cambie su estado antes de interpretar los deltas.

Una segunda repetición con `--block-delay 0.18` sí mantuvo al defensor en
`actionID 39` durante 80 muestras, mientras Ash permaneció en `actionID 91`;
la vida siguió en 112 y no hubo delta de stun/guardia. Está conservada en
[`ash-close-lk-block-delay180-2026-09-23.json`](ash-close-lk-block-delay180-2026-09-23.json)
y refuerza el candidato de contacto bloqueado. Aun así, `block_damage` y
`blockstun` permanecen `unknown`: falta observar la transición posterior a
`actionID 40` y separar el resultado del modo 1 del aplicador de parámetros.

La repetición de alta resolución
[`ash-close-lk-block-highres-2026-09-23.json`](ash-close-lk-block-highres-2026-09-23.json)
registró 220 muestras a 5 ms: las 220 fueron `actionID 39`; no apareció
`actionID 40`. Esto descarta que la transición simplemente se estuviera
perdiendo por el muestreo de 20 ms, pero todavía no demuestra que 39 sea el
estado de blockstun numérico.

### Control de liberación — 2026-09-23

Se añadió `--block-release-after` a `capture_damage_trial.py` y se repitió la
prueba con `--block-delay 0.18`, liberando P2 a los 400 ms y muestreando 240
veces a 10 ms. La captura está en
[`ash-close-lk-block-release400-2026-09-23.json`](ash-close-lk-block-release400-2026-09-23.json).
El control no resolvió la transición: las 240 muestras conservaron atacante
`actionID 91`, defensor `actionID 39`, vida 112 y sin cambios en los
contadores observados. Por ello sigue siendo evidencia inconclusa, no una
medición de blockstun; la siguiente corrida debe partir de un estado que
confirme avance de VBlank/acción después del input antes de interpretar 39.
