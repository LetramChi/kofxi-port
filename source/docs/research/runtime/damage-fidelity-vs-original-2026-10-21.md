# ¿Es fiel el daño del recomp? Contraste byte a byte con el original (21-oct-2026)

> El frente EQ-01 (original vs recomp) no se puede cerrar entero sin la
> máquina con display, pero **las capturas del original que hay en el repo sí
> permiten contrastar las estructuras que el daño usa**. Resultado: el recomp
> es **fiel** en todo lo contrastable, y el "6/4/5" del original queda
> aislado a **una sola medida** (el 5 contra Gato) que ningún dato disponible
> explica.

## 1. Lo que se contrasta

El daño se calcula en `uni_combat_compute_damage_effect` (`0x8C0A5378`), que
en el recomp está sustituido por la versión en C. Para que el recomp diga la
verdad, la C tiene que ser el guest. Hay tres cosas que se pueden comprobar
sin la máquina del original:

| # | qué | contra qué |
|---|---|---|
| A | la C de la fórmula | el SH-4 del guest (0x8C0A5378, 0x8C0A500C, 0x8C0BCF8C, 0x8C0BCFEE, 0x8C0FC8B8) |
| B | el bloque del receptor (`0x8C27CBAB`, 512 B) | el `receiver_state_map` de las capturas del original del 21-sep |
| C | las tablas de parámetros | los registros que guardaron esas mismas capturas |

## 2. A — la C es fiel al guest en lo que toca al daño

**El generador aleatorio** (`0x8C0FC8B8`):

```text
0x8c0fc8b8: r4 = 0x8C1327EC          ; el estado
0x8c0fc8ba: r3 = 0x41C64E6D
0x8c0fc8be: r2 = *r4
0x8c0fc8c0: r1 = 12345              ; 0x3039
0x8c0fc8c2: macl = r2 * r3
0x8c0fc8c8: r3 = macl + r1
0x8c0fc8ca: r0 = r3
0x8c0fc8cc: r0 >>= 16
0x8c0fc8ce: r0 &= 32767
0x8c0fc8d0: *r4 = r3                ; guarda el estado
```

El incremento es 12345 (= 0x3039) y el valor devuelto es
`((estado×A + 12345) >> 16) & 0x7FFF`, un **entero** que el llamante
convierte a float (`lds r0,fpul` + `float fpul,fr3`) antes de multiplicarlo
por la constante de `0x8C0A53EC` (0.000274658203125). Es exactamente lo que
hace la C, así que **el término aleatorio va de −4 a +4 en el original también**.

**El lector del byte del receptor** (`0x8C0BCF8C`): resuelve el registro 1 de
la tabla del receptor (`0x8C0BCF20` con índice 1), lee la **palabra** en su
inicio y toma el byte alto si el selector tiene el bit 8 puesto, o el bajo si
no. La C hace lo mismo (`resolve(flags,1)`, `packed>>8` o `packed&0xFF`).

**El lector genérico** (`0x8C0BCFEE`): `base = resolve(selector, 0)`,
`dirección = base + registro×18`, y el campo se lee con una tabla de saltos
(byte `campo^1`, con signo a partir del campo 10). Es el modelo de la C.

## 3. La tabla de la ruta del daño **es la Sec3 del personaje copiada**

La tabla apuntada por el directorio (`read32(0x8C35B21C + fila×0x98)`) tiene
un directorio de offsets u16 **idéntico al de la Sec3 del UNI**, y sus
registros de 18 bytes son las Sec3 del personaje una a una:

```text
tabla de Ash   = 0x8CBF18A0   (fila 3)
  offset[0] = 26    -> [1, 0, 5, 4, 0, 0, 7, 6, 5, 0, 6, 0, ...]   = Sec3 seq 0
  offset[1] = 1178  -> [100, 100, 0, 0, 100, 100, 35, 35, ...]     = Sec3 seq 1
  offset[2] = 1202  -> [21, 3, 65, 10, 32, 246, ...]                 = Sec3 seq 2
  ...
```

O sea: **"registro N" = "Sec3 secuencia N"**, y el `parameter_byte` del daño es
la **Sec3 secuencia 1 del receptor** (su byte 1, el "campo 0x00"), que vale
97..105 según el personaje.

## 4. B — el bloque del receptor es idéntico en el original y en el recomp

Las capturas del original guardan 512 bytes de `0x8C27CBAB`
(`static_globals.receiver_state_map`), que es justo el bloque del que salen
las dos escalas por receptor:

| captura | `parameter_class` (fila 0) | valores de *bucket* (grupos 0..3) |
|---|---:|---|
| slot 2 (Oswald) | 0 | 112, 112, 112, 0 |
| slot 3 (Benimaru) | 0 | 112, 112, 112, 0 |
| slot 4 (Gato) | 0 | 112, 112, 112, 0 |
| **recomp** (medido) | 0 | 112, 112, 112, 0 |

**Coincide byte a byte.** Consecuencia directa: en el original la escala de
clase (`parameter_class ≤ 2` → 1.0) y la de *bucket* (umbral 100 → tramo 0 →
1.0) **ya eran 1.0**, igual que en el recomp. Las dos escalas **no** explican
la dependencia del receptor.

## 5. C — los datos del recomp son los del original

Buscando en la RAM del recomp los patrones exactos que guardaron las
capturas del original:

| registro del original | contenido | ¿en la RAM del recomp? |
|---|---|---|
| slot 2, P2 (Oswald) reg 0 | `[128,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,64,241]` | sí (0x8C35F0B4) |
| slot 2, P2 reg 1 | `[244,140,0,5,0,0,0,0,0,0,0,0,0,0,8,0,0,0]` | sí (0x8C3627E6) |
| slot 2, P2 reg 2 | `[128,0,…,64,243]` | sí (0x8C35F0D8) |
| slot 3, P2 (Benimaru) reg 2 | `[3,127,1,0,…]` | sí (0x8C369E18, la misma dirección) |

(El reg 1 de Benimaru no aparece porque Benimaru no estaba en esa pelea del
recomp.)

Ojo con una cosa que la nota anterior mezcló: **estas capturas no son de la
ruta del daño**. La ruta del daño usa la *tabla apuntada* por el directorio
(0x8CBxxxxx en el original), y la captura se leyó en la dirección de la
*entrada* del directorio (0x8C36xxxx), que pertenece al consumidor
`0x8C0A784E`. Son dos tablas distintas.

## 6. Qué implica para el 6/4/5 del original

Con todo lo anterior, la fórmula del daño queda:

```text
daño = trunc( base × (P + R) / 100 )     escalas = 1.0
```

Y con los datos de los tres golpes del original (Ash, acción 91, close LK):

| rival | daño | stun visible | base | P (Sec3 seq 1) | R posible | ¿encaja? |
|---|---:|---:|---:|---:|---|---|
| Oswald | 6 | 8 | 7 | 100 | −4..−1 | **sí** (6.72 → 6) |
| Gato | 5 | 8 | 7 | 100 | — | **no**: 7×(100+R)/100 da 6 o 7, nunca 5 |
| Benimaru | 4 | 5 | 4 (close LP) | 103 | −4..+4 | **sí** (4×1.03 = 4.12 → 4) |

El caso de Benimaru tiene **otro stun** (−5 en vez de −8), o sea otro golpe:
el close LP de Ash (base 4, campo 0x06 = 6 → 5 frames visibles) encaja
perfecto. El caso de Oswald encaja con la tirada mínima.

**⇒ Sólo queda el 5 de Gato.** Y para bajarlo de 6 a 5 con base 7 haría
falta `P ≈ 71..86` (o una escala de ~0.75), y ninguna de las dos cosas está
en los datos: el bloque del receptor del original es idéntico al del recomp
(§4) y la Sec3 de Gato en el UNI da 100.

La única estructura que podría dar ese valor es **la tabla de la ruta del
daño del original**, que las capturas no guardaron (guardaron la otra ruta,
§5). Con eso haría falta la máquina con display.

## 7. C vs guest: el diferencial directo

Hay una forma de no depender del original para auditar la C: con
`KOFXI_C_FUNCS=none` el recom arranca en **baseline sólo guest** (no
sustituye nada y corre el SH-4 del propio juego). Lanzando el mismo
escenario en los dos modos se comparan:

- los **acumuladores de combate** que escribe el guest (daño, hitstun,
  guardia);
- el **estado observable por frame** de los dos luchadores (acción, x, vida,
  stun, guardia).

`scripts/diff_c_overrides.py` hace las dos pasadas y las compara:

```bash
python3 scripts/diff_c_overrides.py --defender terry --buttons b c
```

Resultado medido (Ralf contra Oswald / Terry, botones `b`, `c` y `a`):

| escenario | acumuladores (C) | acumuladores (guest) | muestras distintas |
|---|---|---|---:|
| Oswald, botón `b` | health −14, stun −15 | health −14, stun −15 | **0/400** |
| Oswald, botón `c` | health −15, stun −12 | health −15, stun −12 | **0/400** |
| Terry, botón `b` | health −13, stun −15 | health −13, stun −15 | **0/400** |
| Terry, botón `c` | health −15, stun −12 | health −15, stun −12 | **0/400** |

**El daño y el hitstun del recomp son los del guest**, con las sustituciones
en C activas y sin ellas. Y como el guest es el juego, el recomp no está
"corrigiendo" al juego en esta ruta: el 5 de Gato del original no es un
artefacto de la C.

## 8. Conclusión

- El **recomp calcula el daño como el juego**: la fórmula, el RNG, el bloque
  del receptor y los datos son fieles (§2-§5), la C reproduce al guest
  (§7), y la fórmula está verificada 15/15 en runtime
  ([`damage-formula-runtime-2026-10-21.md`](damage-formula-runtime-2026-10-21.md)).
- El "6/4/5" del original **no es un bug del recomp**: con los datos del
  propio original, el 6 y el 4 encajan y el 5 no. Es una divergencia del
  *original* que queda apuntada al contenido de su tabla de receptor.
- El frente EQ-01 no se cierra, pero **la lista de sospechosos se reduce a
  una sola estructura** (la tabla de la ruta del daño del original) y a **una
  sola medida** (el 5 de Gato).

## Herramientas

- `scripts/recompute_receiver_scale.py <captura.ram> …` — reproduce la escala
  por receptor sobre una imagen de RAM.
- `scripts/measure_damage_formula.py` — la fórmula con traza de runtime.
- `scripts/diff_c_overrides.py` — el diferencial C vs guest (`KOFXI_C_FUNCS=none`).
- `KOFXI_C_DAMAGE_TRACE=1` — imprime los cinco términos de cada golpe
  (incluye `parameter_class` y el valor del *bucket*, añadidos el 21-oct).

## Nota de método

Todo lo anterior es del **recomp** salvo las tres capturas del original del
21-sep, que se leen tal cual. No es equivalencia de máquina: es un
contraste de datos y de código.
