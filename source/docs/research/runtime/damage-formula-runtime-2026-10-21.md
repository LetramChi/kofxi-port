# La fórmula de daño del UNI, medida en runtime (21-oct-2026)

> Cierra el frente que quedaba abierto en
> `block-damage-blockstun-2026-10-21.md`: **el factor del receptor** y **qué
> es exactamente el "block damage"**. La fórmula completa queda así:
>
> ```text
> daño = trunc( base × (P_receptor + R) / 100 )
>
> base  = campo 0x02 (byte 3) del registro que usa la acción en el contacto
> P     = byte 0 del registro 1 del receptor   (su "campo 0x00"; 97..105)
> R     = término aleatorio del LCG global, entero en [-4, +4]
> ```
>
> Verificada **15/15** con traza de runtime, y el `base` contra el UNI en
> **6 acciones** de Ralf.

## 1. El instrumento: la traza de la fórmula

`uni_combat_compute_damage_effect` (`0x8C0A5378`) está reimplementada en C
(`decomp/kofxi/src/uni.c`) y se sustituye en el recom, así que el guest que
corre es el código de C. Con `KOFXI_C_DAMAGE_TRACE=1` el sustituto imprime
los componentes de cada golpe:

```
kofxi damage components: base=13 parameter_byte=100 receiver_scale_bits=1065353216 bucket_scale_bits=1065353216
kofxi damage trace: selector=261 flags=1 record=0 receiver=256 parameter=15 parameter_flags=0
                    record_index=12 category=0 rng_before=2720956524 rng_after=4168468021 effect=-13 cycles=985
```

`receiver_scale_bits` y `bucket_scale_bits` son los bits de los `float` de
salida: `1065353216` = `0x3F800000` = **1.0** en los dos casos.

```bash
python3 scripts/measure_damage_formula.py --attacker ralf --defender oswald
```

## 2. Las dos escalas que el código tiene (y que NO son el factor del receptor)

El guest tiene dos funciones de escala además de la del daño:

| función | qué lee | valor medido |
|---|---|---|
| `uni_combat_receiver_scale` (`0x8C0A522C`) | `byte(0x8C27CBABu + clase×0x1F8)` del bloque del receptor | **1.0** |
| `uni_combat_damage_bucket_scale` (`0x8C0A52CA`) | `s16(0x8C27CCA0 + fila×0x1F8 + grupo×32 + 8)` y la tabla de 3 tramos de `0x8C111494` | **1.0** |

La de la receptor tiene un early-return: `parameter_class <= 2` → 1.0. En todos
los casos medidos `parameter_class` vale **0**, así que devuelve 1.0 siempre.
La del cubo elige el primer tramo cuyo `breakpoint` **no** supere el umbral
(`valor/112×100`); con el valor 112 que trae el receptor, el umbral es 100 y
cae en el tramo 0 (breakpoint 40, escala 1.0).

**Conclusión: el factor del receptor en el daño no es ninguna de las dos.**
(La nota anterior lo atribuía a `uni_combat_receiver_scale`; era incorrecto.)

## 3. El factor del receptor es `P` (el byte 0 del registro 1 del receptor)

El guest lee el byte del receptor con `0x8C0BCF8C(selector, flags, 0)`: la
tabla 1 del receptor, y según el bit 8 del selector el byte alto o el bajo del
primer word del registro 1. En la práctica es el **byte 0 del registro 1 del
receptor**, que en los personajes medidos vale:

| receptor | byte 0 (y 1) del registro 1 |
|---|---:|
| Oswald | 100 |
| Terry | 97 |
| Kyo | 100 |
| Iori | 100 |
| Shingo | 100 |
| King | 105 |
| B. Jenet | 102 |
| Gato | 100 |
| Ralf | 97 |

Es el "campo 0x00" del personaje (el lector intercambia bytes: campo *f* ↔ byte
*f* ^ 1). El resto de campos del registro 1 va duplicado en los dos bytes
(100,100 / 99,99 / 35,35 / 1,1 / 102,102 / 16,16 / 1,1 / 12,12).

## 4. El término aleatorio `R`

En el guest (`0x8C0A5378`):

```
0x8c0a53ba: jsr 0x8C0FC8B8          ; LCG: estado en 0x8C1327EC
0x8c0a53c8: fmul fr2,fr3            ; × la constante de 0x8C0A53EC
0x8c0a53ca: ftrc fr3,fpul           ; trunca
0x8c0a53ce: add #-4,r0              ; -4
```

La constante de `0x8C0A53EC` es `0.000274658203125` (= 2.25/8192) y el LCG es
`estado = estado×0x41C64E6D + 0x3039` sobre `0x8C1327EC`, del que se toma
`(estado >> 16) & 0x7FFF`. Como `32767 × 2.25/8192 = 8.999…`, el entero
`trunc(rv × 2.25/8192)` va de 0 a 8, y **R = ese entero − 4 ∈ [−4, +4]**.

O sea: el daño tiene un **componente aleatorio de ±4 %** que depende del estado
del LCG en ese instante, es decir de todo lo que ha pasado en la pelea hasta
entonces (no sólo del defensor). Con la misma semilla de escenario el término
sale igual, pero cambia si cambia el historial de la pelea.

## 5. La fórmula, verificada 15/15

`trunc` es `FTRC` (truncación hacia cero). El resultado es el **daño
efectivo**; el guest lo devuelve con signo negativo.

| # | atacante | acción | registro | base (campo 2) | P | R | `base×(P+R)/100` | medido |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | Ralf | 94 | 12 | 13 | 100 | +4 | 13.52 | **13** |
| 2 | Ralf | 95 | 13 | 14 | 100 | +4 | 14.56 | **14** |
| 3 | Ralf | 160 | 28 | 16 | 100 | −1 | 15.84 | **15** |
| 4 | Ralf | 88 | 0 | 6 | 100 | +4 | 6.24 | **6** |
| 5 | Ralf | 97 | 18 | 15 | 100 | +4 | 15.60 | **15** |
| 6 | Ralf | 91 | 6 | 7 | 100 | +4 | 7.28 | **7** |
| 7 | Ralf | 94 | 12 | 13 | 97 (Terry) | −2 | 12.35 | **12** |
| 8 | Ralf | 94 | 12 | 13 | 100 (Kyo) | −2 | 12.74 | **12** |
| 9 | Ralf | 94 | 12 | 13 | 100 (Iori) | −2 | 12.74 | **12** |
| 10 | Ralf | 94 | 12 | 13 | 100 (Shingo) | 0 | 13.00 | **13** |
| 11 | Ralf | 94 | 12 | 13 | 105 (King) | −3 | 13.26 | **13** |
| 12 | Ralf | 94 | 12 | 13 | 102 (B. Jenet) | +3 | 13.65 | **13** |

más, con otros atacantes contra Oswald:

| # | atacante | acción | registro | base | P | R | raw | medido |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 13 | Iori | 94 | 12 | 12 | 100 | +2 | 12.24 | **12** |
| 14 | Kyo | 94 | 12 | 12 | 100 | +4 | 12.48 | **12** |
| 15 | Shingo | 94 | 12 | 8 | 100 | +4 | 8.32 | **8** |

**15/15 exactos** con una sola fórmula.

## 6. El `base` sale de la acción, no de un "campo del atacante"

El guest elige el registro a partir de la **acción que tiene el atacante en el
frame del contacto**: `damage_record_table[acción]` (la segunda tabla de la
Sec17) da el índice del registro de 18 bytes, y de ahí sale el campo 0x02
(byte 3) como daño base.

Verificado con seis acciones distintas de Ralf:

| botón | acción | `damage_record_table[acción]` | campo 2 | base medido | campo 0x06 | stun medido |
|---|---:|---:|---:|---:|---:|---:|
| a | 88 | 0 | 6 | 6 | 7 | 7 |
| x | 91 | 6 | 7 | 7 | 8 | 8 |
| b | 94 | 12 | 13 | 13 | 14 | 14 |
| y | 97 | 18 | 15 | 15 | 15 | 15 |
| c | 160 | 28 | 16 | 15 | 12 | 12 |
| b (lejos) | 95 | 13 | 14 | 14 | 15 | 15 |

Esto explica por qué el mismo "campo 0x02" valía 13 en la nota anterior: la
acción que se midió era la 94 y su registro es el 12. **El dato del UNI es
correcto; lo que estaba mal era la interpretación.**

De paso, la **última columna** cierra el stun con la misma tabla: el stun
acumulado es el **campo 0x06 del mismo registro, sin escalar**, mientras que
el daño sí lleva el factor `(P+R)/100` (en el registro 28 el daño baja de 16
a 15 y el stun se queda en 12, no en 11).

## 7. El stun: el campo 0x06 del mismo registro, crudo

El guest lo calcula en `0x8C0A5464`:

```
0x8c0a5478: mov #2,r6             ; campo 2 del registro (el daño base)
0x8c0a54ac: fdiv fr2,fr3          ; fr3 = campo2 / 100.0
0x8c0a54b6: fmul fr1,fr3          ; fr3 = (campo2/100) * otro
0x8c0a54b8: ftrc fr3,fpul         ; trunca
```

donde `otro` lo lee `0x8C0A5148`. Medido, el resultado coincide **exacto** con
el campo 0x06 del atacante en los seis casos de la tabla (14, 15, 7, 8, 15,
12), sin aplicar el factor `(P+R)/100`. La equivalencia exacta entre `otro` y
el campo 0x06 **no está cerrada**: la fórmula del guest multiplica por
`campo2/100`, y para que dé el campo 0x06 tal cual, `otro` tendría que ser
`campo 0x06 × 100 / campo2`, que no es un valor del UNI que se haya
identificado. Queda abierto.

## 8. Corrección: el escenario "bloqueado" **no bloquea**

La nota `block-damage-blockstun-2026-10-21.md` afirmaba que el bloqueo quita
un punto de daño (13 bloqueado frente a 14 libre). **Eso no es lo que pasaba:**

1. El defensor del arnés está en el **lado derecho** de la pantalla y
   "sostiene atrás" con **`left`**, que en pantalla es **hacia el atacante**.
   En las capturas el defensor camina de x=928 a x=717: se acerca, no se
   guarda. Con `right` (la dirección correcta) camina al rincón y el golpe
   no llega.
2. La rama de bloqueo del guest es `0x8C0A55A4` con `modo = 1`; la de golpe
   es `modo = 0`. **Todas** las capturas del escenario "bloqueado"
   estaban en **modo 0**.
3. El guest marca el bloqueo con el **bit 7 del byte `actor+140`**
   (`0x8C0ADD58` lo pone, `0x8C0ADD2E` lo limpia, `0x8C0ADD26` lo consulta
   para elegir el modo). Con
   `KOFXI_UNI_OBJECT_TRACE_OFFSET=140` se ve que ese byte del defensor
   **vale 0 en todos los frames** de los tres escenarios probados (libre,
   `right` en el contacto y `left`): **la rama de bloqueo no se alcanza nunca**.
4. El **medidor de guardia tampoco se mueve** (112 → 112) y la reacción del
   defensor es la misma (acción 305) bloqueado y libre.
5. El "A/B" de 13 contra 14 comparaba **dos golpes distintos**: la distancia
   cambia (el defensor se acerca o no) y con ella el normal que elige el
   atacante: acción **94** (registro 12, base 13) con el defensor cerca y
   acción **95** (registro 13, base 14) con el defensor lejos. Con el mismo
   golpe (botón `c`, acción 160, registro 28) el daño medido es **15 en los
   dos escenarios**, que es lo que cabe esperar de la fórmula de golpe (modo
   0): no tiene ningún término de bloqueo.

O sea: lo que se midió como "block damage" era **daño normal**, y la
diferencia 13/14 era la diferencia entre dos golpes. El daño y el stun **de
un bloqueo de verdad** (modo 1) siguen sin medirse: la rama de bloqueo no se
ha ejecutado ni una vez en el arnés.

## 9. Lo que queda abierto

- **El blockstun**: la fórmula interna (`0x8C0A5464`) es
  `trunc(otro × campo2 / 100)`, donde `otro` lo lee `0x8C0A5148` y `campo2`
  es el campo 0x02 del registro. Medido, el valor coincide **exacto** con el
  campo 0x06 del atacante en 6/6 acciones de Ralf (y en 9/9 personajes en el
  barrido anterior), pero **la equivalencia exacta de `otro` con el campo
  0x06 no está cerrada**.
- **Cómo provocar un bloqueo de verdad** en el arnés: hace falta que el
  motor entre en el estado de guarda (bit 7 de `actor+140`), y con las
  direcciones del arnés no se consigue. Queda por averiguar qué condición de
  estado lo activa.
- **El daño y el stun de un bloqueo real** (el `modo = 1` de `0x8C0A55A4`):
  esa rama divide por 4 el valor del campo 0x0B antes de sumarlo, y no se ha
  podido ejecutar ni una vez, así que su fórmula sigue sin medir.
- **El `P` del receptor**: es el "campo 0x00" del registro 1. Qué representa
  en la terminología del juego (defensa, peso, potencia) no está afirmado:
  sólo se ha medido que multiplica al daño.

## Herramientas

```bash
# un golpe con la traza de la fórmula
python3 scripts/measure_damage_formula.py --attacker ralf --defender oswald

# el mismo golpe con el defensor en una dirección (para el A/B)
python3 scripts/measure_damage_formula.py --attacker ralf --defender oswald --hold right
```

## Nota de método

Todas las capturas son del **recomp**, no del original. Lo que se afirma aquí
es que la fórmula del UNI y los valores medidos coinciden; no dice nada sobre
el original, que sigue sin máquina con display.
