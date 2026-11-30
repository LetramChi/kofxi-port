# Escalado de combo: fórmula, curva y mínimo (10-nov-2026)

**Alcance:** extraer la escala de daño por combo, ver hasta dónde baja y qué
pasa con los multi-hit. Datos del recomp, no aceptación global.

## Respuesta corta

- El daño por hit se multiplica por una **escala de combo** que depende del
  **contador de hits** (`team+0x57`, el byte alto de la marca de último golpe).
- La escala es **1.0 para el 1.º y 2.º hit**. Desde el 3.º baja **5% cada dos
  hits**: 0.70, 0.65, 0.60, 0.55, …
- El resultado final se **clampea a 1 de daño mínimo**. La escala puede llegar
  a 0 (hit ~30) e incluso negativa, pero el daño nunca baja de **1**.
- En la práctica, con una base normal, el **1 de daño** aparece alrededor del
  **hit 11** y se queda ahí para el resto del combo.
- Los **multi-hit** usan el mismo contador: cada golpe del super incrementa el
  contador y se escala igual. JOKER es el caso extremo medido: 53 cálculos de
  daño, las cartas bajan de 5 a 1 y el resto hace 1.

## Fórmula

`uni_combat_receiver_scale` (`0x8C0A522C`):

```text
counter = u8[team + 0x57]          # contador de hits del combo
if counter <= 2: scale = 1.0
else:             scale = (75 - (counter >> 1) * 5) / 100
```

La comprobación `uni_read_external_combat_parameter(..., 1) == 0` hace que
algunos golpes (por ejemplo, los de base 0) no apliquen la escala y queden en
1.0. El daño final se calcula con `base × (parameter_byte + rng)/100 × scale`
y se clampea a **≥1**.

## Curva

| Hit (`counter`) | Escala |
|---:|---:|
| 1–2 | **1.00** |
| 3 | 0.70 |
| 4–5 | 0.65 |
| 6–7 | 0.60 |
| 8–9 | 0.55 |
| 10–11 | 0.50 |
| 12–13 | 0.45 |
| 14–15 | 0.40 |
| 16–17 | 0.35 |
| 18–19 | 0.30 |
| 20–21 | 0.25 |
| 22–23 | 0.20 |
| 24–25 | 0.15 |
| 26–27 | 0.10 |
| 28–29 | 0.05 |
| 30–31 | 0.00 |
| 32+ | negativa (el daño queda en 1) |

## Combo de 3 hits (control)

Oswald 2A ×3, Malin de pie y agachado:

| Hit | Daño | `counter` | Escala |
|---:|---:|---:|---:|
| 1 | 4 | 1 | 1.00 |
| 2 | 4 | 2 | 1.00 |
| 3 | 2 | 3 | 0.70 |
| **Total** | **10** | | |

Idéntico de pie y agachado. El tercer hit baja por el escalado, no por la
postura.

## Multi-hit: JOKER (53 cálculos)

Con `KOFXI_C_DAMAGE_TRACE=1`, el card shower de Oswald muestra la curva
completa. Las cartas (base 8, `record 62`) van en los `counter` impares; los
golpes de base 0 (`record 63`) no aplican escala y quedan en 1.0:

| `counter` | Escala | Daño |
|---:|---:|---:|
| 3 | 0.70 | 5 |
| 5 | 0.65 | 5 |
| 7 | 0.60 | 4 |
| 9 | 0.55 | 4 |
| 11 | 0.50 | 3 |
| 13 | 0.45 | 3 |
| 15 | 0.40 | 3 |
| 17 | 0.35 | 2 |
| 19 | 0.30 | 2 |
| 21 | 0.25 | 2 |
| 23 | 0.20 | **1** |
| 25–31 | 0.15 → 0.00 | **1** |
| 33–51 | negativa | **1** |
| 53 (golpe final) | 1.00 | **8** |

- El **primer 1** llega en el `counter` 23 (la carta ~11).
- La escala sigue bajando hasta 0 en el 30 y negativa después, pero el daño
  está clampeado a 1: **no hay menos de 1**.
- El golpe final (`record 61`) sale con escala 1.0 y 8 de daño: es un golpe
  aparte que no sigue la escala (o reinicia el contador para ese hit).

## Por qué los multi-hit “se comen” el daño

Cada hit del super incrementa el contador y aplica la misma curva. Un super de
10-20 hits hace que los últimos golpes valgan 1, aunque el total siga siendo
útil. En JOKER se ve clarísimo: las primeras cartas 5/5/4/4/3/3/3/2/2/2 y a
partir de ahí todo 1, mientras el resto del move sigue golpeando.

El **judgement es otro sistema**: JOKER suma +18 al indicador y luego se queda
plano, independientemente del daño/escala de las cartas.

## Límites

- Un super multi-hit (JOKER) y un combo de 3 hits; otros personajes/moves
  pueden tener bases distintas, pero la fórmula y el clamp son del motor.
- El contador se lee en `team+0x57`; el `counter` exacto por hit puede incluir
  golpes de base 0 (como los `record 63` de JOKER), que no aplican escala.
- No se ha medido el reinicio exacto del contador al terminar el combo, pero
  la marca de último golpe vuelve a 0 cuando el combo se corta.

## Artefactos

- Escenarios: `recomp/scenarios/crouch-combo-stand.toml` /
  `crouch-combo-crouch.toml` (combo 2A ×3) y
  `recomp/scenarios/oswald-joker.toml` (multi-hit de 53 golpes).
- Traza: `KOFXI_C_DAMAGE_TRACE=1`.
