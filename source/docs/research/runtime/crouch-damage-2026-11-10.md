# ¿El agachado recibe más daño? (10-nov-2026)

**Alcance:** comprobar si estar agachado aplica un multiplicador de daño o si
la diferencia que se percibe viene de otra parte. No es aceptación global.

## Respuesta corta

**No hay un multiplicador por estar agachado.** El mismo golpe, con el mismo
RNG, hace **exactamente el mismo daño** de pie que agachado. La diferencia que
se ve en combate viene de:

1. **Qué golpe conecta**: la hurtbox del agachado es distinta; los ataques
   altos pueden whiffear y conectar otros ataques con otra base de daño.
2. **El RNG de ±4%** del cálculo de daño, que puede mover el resultado ±1 en
   bases pequeñas, pero no depende de la postura.
3. Otros factores (counter hit, bucket de vida, escalado), que no se han
   metido en este control.

No es “100% de las veces” ni “totalmente random”: es que **la postura no entra
en la fórmula**.

## Receta

Mismo escenario, misma semilla, mismo ataque:

- P1 Shen, P2 Malin.
- P1 camina y hace **2B** (`down + B`) en los frames 170/215/260/305/350.
- P2 de pie vs P2 agachado (mantiene `down` desde el frame 140).
- `KOFXI_C_DAMAGE_TRACE=1` para leer los componentes del daño.

Escenarios: `recomp/scenarios/crouch-damage-stand.toml` y
`recomp/scenarios/crouch-damage-crouch.toml` (mismo 2B), y
`recomp/scenarios/crouch-combo-stand.toml` / `crouch-combo-crouch.toml`
(combo 2A ×3).

## Resultado

Los dos golpes que conectaron (frames 178 y 223) fueron el **mismo 2B**
(`actionID 93`, `record_index=11`, `base=5`):

| | De pie | Agachado |
|---|---|---|
| P2 acción al recibir | 304 | 310 |
| Daño frame 178 | **5** | **5** |
| Daño frame 223 | **5** | **5** |
| `base` | 5 | 5 |
| `parameter_byte` | 105 | 105 |
| `receiver_scale` | 1.0 | 1.0 |
| `bucket_scale` | 1.0 | 1.0 |
| `receiver_class` | 0 | 0 |
| `parameter_class` | 1 | 1 |
| `bucket_group` | 0 | 0 |
| `bucket_raw` | 112 | 112 |
| `record_index` | 11 | 11 |
| `category` | 0 | 0 |
| RNG antes/después | **idéntico** | **idéntico** |
| `effect` | **−5** | **−5** |

La traza de daño es byte a byte la misma. El RNG también, porque el mismo
golpe conecta en el mismo frame y consume la misma secuencia.

## Combo de 3 hits

También se probó un combo completo con **Oswald 2A ×3** (`actionID 90`,
`record_index=5`), el mismo input contra P2 de pie y agachado:

| Hit | Frame | De pie | Agachado | Base | `parameter_class` | `receiver_scale` |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 150 | **4** | **4** | 4 | 1 | 1.0 |
| 2 | 166 | **4** | **4** | 4 | 2 | 1.0 |
| 3 | 182 | **2** | **2** | 4 | 3 | **0.7** |
| **Total** | | **10** | **10** | | | |

Las tres trazas de daño son **idénticas** de pie y agachado, incluido el RNG.
El tercer hit baja a 2 por el **escalado del combo** (`parameter_class` 1→2→3
y `receiver_scale` 0.7), no por la postura: el escalado ocurre igual en los dos
casos. La curva completa está en
[`combo-scaling-2026-11-10.md`](combo-scaling-2026-11-10.md). `parameter_byte` (105), `bucket_scale` (1.0), `bucket_group` (0) y
`bucket_raw` (112) también son iguales.

## Por qué parece que el agachado recibe más

En una primera prueba con los inputs manuales de una corrida anterior, P2 de
pie recibió un **5A** (base 5) y un **2C** (base 16), mientras que P2 agachado
**whiffeó el ataque alto** y recibió otros golpes (base 13 y 8). El daño
cambió porque **cambiaron los golpes que conectaron**, no porque el agachado
tenga un multiplicador.

Ese es el mecanismo de la ilusión: la hurtbox agachada evita ciertos ataques
altos y hace que conecten otros con otra base; el número final parece “más
daño por agachado”, pero es “otro golpe”.

## La fórmula, para dejarlo claro

```text
daño = base × (parameter_byte + random_term) / 100
       × receiver_scale × bucket_scale
```

- `base` y `record_index`: del **ataque** (tabla del atacante).
- `parameter_byte`: de la tabla del **receptor** por `charID` (Sec3).
- `receiver_scale` y `bucket_scale`: del descriptor del receptor
  (`object+0xDC`, clase/grupo de equipo), no de la postura.
- `random_term`: LCG de ±4% (`((rng>>16 & 0x7FFF) * 9/32768) - 4`).

No hay ningún término de `crouching`.

## Límites

- Un solo ataque (2B de Shen) contra un solo receptor (Malin). Otros ataques
  pueden tener hurtboxes/ángulos distintos, pero el término de postura no
  existe en la fórmula.
- La prueba es del recomp, no del original; la ruta de daño está recuperada y
  los componentes coinciden con el fichero.
- No se ha medido el bucket de vida baja ni el counter hit en este control.
