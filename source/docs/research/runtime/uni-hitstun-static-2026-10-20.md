# El hitstun también es un dato estático del UNI (20-oct-2026)

> Continúa [`uni-combat-tables-static-2026-10-20.md`](uni-combat-tables-static-2026-10-20.md).
> Con esta pieza, **daño base y hitstun se leen de los ficheros UNI**, sin
> runtime y sin la máquina con display.

## El dato

En el registro de 18 bytes por acción, el **campo 6** (byte `+0x07`, con el
contrato de bytes cruzados `campo ^ 1`) es el **hitstun**:

```text
hitstun(acción) = campo_6( registro[ Sec17_tabla[acción] ] ) − 1
```

El "−1" es la forma en que el motor descuenta el stun del contador del
defensor: el decremento observado en el muestreo es el valor efectivo.

## Verificación

15 golpes medidos en el recomp (headless) contra el valor leído del UNI:

### Ash (10 acciones)

| acción | registro | daño medido | stun medido | campo 6 | campo 6 − 1 |
|---:|---:|---:|---:|---:|---:|
| 88 close LP | 0 | 4 | 5 | 6 | **5** ✓ |
| 89 LP lejos | 1 | 7 | 8 | 9 | **8** ✓ |
| 90 crouch LP | 5 | 4 | 5 | 6 | **5** ✓ |
| 91 close LK | 6 | 7 | 8 | 9 | **8** ✓ |
| 93 crouch LK | 11 | 4 | 5 | 6 | **5** ✓ |
| 94 close HP | 12 | 12 | 13 | 14 | **13** ✓ |
| 95 HP lejos | 13 | 13 | 14 | 15 | **14** ✓ |
| 96 crouch HP | 17 | 12 | 13 | 14 | **13** ✓ |
| 97 close HK | 18 | 12 | 13 | 14 | **13** ✓ |
| 98 HK lejos | 19 | 14 | 14 | 15 | **14** ✓ |
| 99 crouch HK | 23 | 13 | 13 | 14 | **13** ✓ |

### Shen Woo (4 acciones, con su propia Sec3 seq0)

| acción | registro | daño medido | stun medido | campo 6 | campo 6 − 1 |
|---:|---:|---:|---:|---:|---:|
| 89 | 1 | 5 | 6 | 7 | **6** ✓ |
| 92 | 7 | 8 | 10 | 11 | **10** ✓ |
| 95 | 13 | 16 | 19 | 20 | **19** ✓ |
| 98 | 19 | 14 | 17 | 18 | **17** ✓ |

**15/15** coinciden.

## El stun no depende del receptor

Los mismos golpes de Ash contra **Gato** dan el mismo stun que contra Oswald:

| golpe | contra Oswald | contra Gato |
|---|---:|---:|
| 91 close LK | 8 | **8** |
| 94 close HP | 13 | **13** |

El registro del stun es el del **atacante**, no el del receptor (al contrario
que el `parameter_byte` del daño, que sí es del receptor y es lo que explica
la divergencia 6/4/5 del original).

## Consecuencia: frame data estática

Las tres piezas juntas dan la tabla de frame data **sin tocar el juego**:

```text
registro  = Sec17_tabla[acción]                     # del UNI
daño      = campo_2( registro )                      # del UNI
hitstun   = campo_6( registro ) − 1                  # del UNI
```

`scripts/uni_combat_tables.py` lo publica en `base_damage_per_action` y
`stun_per_action` para los 40 personajes.

## Lo que sigue abierto

- El **stun de bloqueo** (`blockstun`): la rama guardada (`modo 1` del
  resolvedor `0x8C0AD8AE`) lee otro campo, y las capturas de bloqueo
  disponibles hasta ahora no han producido un contacto.
- El **daño de bloqueo** (`block_damage`): misma rama, mismo problema.
- El **valor de `category`** por acción: la fórmula escala el campo 2 con
  `field = 3` para `category=1` y `field = 8` para `category=2|3`; con
  `category=0` (el caso medido) el campo es el 2.

## Nota sobre la divergencia con el original

El original daba 6/4/5 para la 91 según el receptor y el recomp da 7
siempre. Con este hallazgo la causa queda mucho más acotada: **el `base` y el
stun del UNI son los mismos que usaría el original** (7 y 8), así que la
divergencia del daño **no** está en la tabla de parámetros del atacante, sino en
el término `parameter_byte` del receptor o en las escalas
(`receiver_scale`, `bucket_scale`), que en el recomp salen a 1,0.
