# Resistencia por vida baja (10-nov-2026)

**Alcance:** comprobar si un personaje con poca vida recibe menos daño. Los
datos salen del recomp; no es aceptación global.

## Respuesta corta

**Sí, tu memoria es correcta.** El motor aplica una escala de daño según la
**vida restante del receptor**:

| Vida restante | Escala de daño |
|---|---:|
| **≥ 40%** | **1.00** |
| **15% – <40%** | **0.75** |
| **< 15%** | **0.50** |

Es decir: a menos vida, **menos daño** recibe. No es random; es una tabla fija
con dos umbrales.

## Dónde está

`uni_combat_damage_bucket_scale` (`0x8C0A52CA`):

```text
health = u16[team + 0x150 + slot*0x20 + 4]
threshold = health / 112 * 100
tabla: (breakpoint 40.0, scale 1.0)
       (breakpoint 15.0, scale 0.75)
       (breakpoint  0.0, scale 0.50)
si breakpoint <= threshold: devuelve scale
si no: siguiente bucket; si ninguno, 1.0
```

La tabla está en `0x8C111494` (3 pares float breakpoint/scale). El divisor es
**112**, la vida máxima del punto.

## Medición

P1 Oswald 2A (`actionID 90`, `base 4`) contra Malin, forzando la vida de P2
con `health` a distintas ventanas:

| Vida forzada | % de 112 | `bucket_scale` | Daño |
|---:|---:|---:|---:|
| 112 | 100% | **1.00** | 4 |
| 56 | 50% | **1.00** | 4 |
| 45 | 40.2% | **1.00** | 4 |
| 44 | 39.3% | **0.75** | 3 |
| 28 | 25% | **0.75** | 3 |
| 17 | 15.2% | **0.75** | 3 |
| 16 | 14.3% | **0.50** | 2 |
| 11 | 9.8% | **0.50** | 2 |

Los umbrales quedan claros en 40% (45→1.0, 44→0.75) y 15% (17→0.75,
16→0.5). El `receiver_scale` de combo fue 1.0 en todos (sin combo), así que la
diferencia es solo el bucket de vida.

> Nota de diagnóstico: la línea `kofxi damage components` imprime
> `bucket_raw=112` siempre porque el override C lee el slot equivocado
> (`ctx.r[7]` en vez de `ctx.r[4]`). El `bucket_scale` que usa el motor sí es
> correcto y es el que se tabula arriba.

## Qué implica

- Un personaje al 30% de vida recibe **25% menos daño**.
- Uno al 10% recibe **50% menos daño**.
- Es una mecánica de comeback: “más resistente” cuando está bajo.
- El daño base, el RNG ±4% y el escalado de combo se aplican **además** de
  esta escala.

## Límites

- Un receptor (Malin) y un ataque (Oswald 2A); la tabla es del motor y debería
  aplicar a todos, pero no se probaron todos los personajes.
- La vida forzada por `health` es una intervención de host; reproduce la
  ventana, no una partida limpia.
- No se ha medido si el umbral usa la vida **visible** o la real cuando están
  desincronizadas; la prueba usa la palabra de vida que lee el bucket.

## Artefactos

- Escenario: `recomp/scenarios/hp-resistance.toml`.
- Traza: `KOFXI_C_DAMAGE_TRACE=1`.
