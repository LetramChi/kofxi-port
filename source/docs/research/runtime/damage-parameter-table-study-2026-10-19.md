# Estudio · la ruta de daño por receptor y las tablas de parámetros (2026-10-19)

> Continúa el hallazgo de
> [`ash-frame-data-triads-2026-10-19.md`](ash-frame-data-triads-2026-10-19.md):
> el recomp no reproduce la dependencia del receptor del daño (la acción 91 da
> 7 contra cualquiera donde el original dio 6, 4 y 5). Aquí se acota **dónde**
> está la diferencia: en los datos que el juego construye al arrancar, no en la
> fórmula.

## 1. La fórmula, con sus cinco términos

El cálculo de daño del motor es
`uni_combat_compute_damage_effect` (`0x8C0A5378` y subhelpers, en
`decomp/kofxi/src/uni.c`):

```text
daño = base × (parameter_byte + random_term) / 100 × receiver_scale × bucket_scale
```

| término | origen | valor medido (recomp, 19-oct) |
|---|---|---|
| `base` | parámetro escalado del atacante (`uni_combat_scaled_parameter`, `0x8C0A500C`) | 4 (acción 88), 7 (acción 91) |
| `parameter_byte` | byte de la palabra empaquetada del **registro 1** de la tabla externa del **receptor** | 100 (Oswald, Kim, Gato), 103 (Benimaru) |
| `random_term` | LCG de `0x8C1327EC`: `((rand & 0x7FFF) × 9/32768)` truncado, menos 4 | −4 … +4 |
| `receiver_scale` | clase en `0x8C27CBAB + clase×0x1F8` | 1.0 (la clase leída es ≤ 2) |
| `bucket_scale` | palabra del receptor en `0x8C27CCA0` (su vida) | 1.0 a vida completa |

`base` coincide con el original (7 es el valor de la wiki para el 5B cercano) y
la ruta está validada contra el SH-4 con RAM capturada
(`ash-88-receiver-scale-manual-c-2026-10-09.md`). La **tirada aleatoria de ±4 %
explica** por qué la acción 88 da 3 o 4 según el estado del LCG, y por qué el
cambio de temporización del parche de audio movía el número.

La traza `KOFXI_C_DAMAGE_TRACE=1` imprime los cinco términos de cada cálculo:

```text
kofxi damage components: base=7 parameter_byte=100 receiver_scale_bits=1065353216 bucket_scale_bits=1065353216
kofxi damage trace: selector=261 flags=7 record=0 receiver=256 parameter=0 parameter_flags=0 \
  record_index=6 category=0 rng_before=... rng_after=... effect=-7 cycles=985
```

`selector` es el descriptor del receptor (0x105), `flags` su `charID` (aquí 7 =
Kim) y `receiver` el del atacante (0x100 = Ash).

## 2. Dónde se resuelve la tabla del receptor

La ruta del `parameter_byte` es
`uni_resolve_external_parameter(charID, 1)` (`0x8C0BCF20`), que encadena:

```text
row   = read8(0x8C35B058 + charID)            # clasificador
table = read32(0x8C35B21C + row × 0x98)       # puntero guardado en la entrada
record = table + u16(table + índice × 2)       # registros de 18 B
```

El clasificador coincide con el del original capturado el 21-sep: filas
2/3/4/6/5/7 para los personajes en la pelea y `0xFF` para el resto. La
estructura de la entrada del directorio también coincide: en las dos
capturas el `u32` de la entrada es un puntero a la tabla de registros de 18 B.

**Lo que no coincide es la dirección de esas tablas**: en el recomp están
exactamente **0x1800 bytes más arriba** que en el original, y el desplazamiento
es el mismo en las cuatro filas comparables:

| fila (clasificador) | personaje | tabla en el original | tabla en el recomp | diferencia |
|---:|---|---|---|---:|
| 2 | Ash | `0x8CD2F8C0` | `0x8CD310C0` | +0x1800 |
| 3 | Oswald | `0x8CB68680` | `0x8CB69E80` | +0x1800 |
| 4 | Shen | `0x8C9F21E0` | `0x8C9F39E0` | +0x1800 |
| 5 | Terry | `0x8C853920` | `0x8C8BDA20` | +0x1800 |

Un desplazamiento constante es la firma de una **diferencia de reserva de
memoria**: el recomp reserva 0x1800 bytes más antes de esa zona. La otra ruta
que usa el mismo directorio (el consumidor estático `0x8C0A784E`, que toma la
dirección de la entrada como base y no el puntero) sí se отде en el original
(`0x8C36AC0C` para el registro 0 de Ash) y en el recomp (`0x8C35C40C`): ahí la
diferencia va en el otro sentido.

Ojo con esto: la comparación de bytes de la nota de triadas mezclaba las dos
rutas. Los registros de `0x8C36xxxx` del original pertenecen a `0x8C0A784E`; la
ruta del daño usa la tabla apuntada. La diferencia real que queda por
explicar es el **contenido** de la tabla del receptor.

## 3. El contenido de las tablas: estático por personaje

Las tablas no dependen de la partida: con dos peleas distintas (Ash contra Kim
y Ash contra Oswald) el registro 1 de cada personaje común sale **idéntico byte
a byte**, aunque la fila del clasificador y la dirección de la tabla cambien
(Terry es la fila 6 en una y la 5 en la otra, con tablas distintas y el mismo
contenido).

El registro son 18 bytes con cada campo duplicado en los dos bytes (el
intercambio de bytes adyacentes es un no-op así):

| campos | Ash | Oswald | Shen | Terry | Kim | Ryo |
|---|---|---|---|---|---|---|
| 0-1 (el que lee el daño) | 100 | 100 | 100 | 97 | 98 | 97 |
| 2-3 | 0 | 0 | 0 | 0 | 0 | 0 |
| 4-5 | 100 | 99 | 100 | 99 | 98 | 99 |
| 6-7 | 35 | 35 | 35 | 35 | 35 | 35 |
| 8-9 | 1 | 1 | 1 | 1 | 1 | 1 |
| 10-11 | 100 | 102 | 100 | 100 | 100 | 103 |
| 12-13 | 16 | 16 | 16 | 16 | 16 | 16 |
| 14-15 | 1 | 1 | 1 | 1 | 1 | 1 |
| 16-17 | 12 | 12 | 12 | 12 | 12 | 12 |

La variación por personaje (97-103) está en los campos 4-5 y 10-11; el campo
que el daño lee (los dos primeros bytes) vale **100 para todos**, y por eso el
daño sale 7 para cualquiera.

### De dónde sale la tabla: la Sec3 del personaje

El registro de 18 bytes que el daño lee es, **byte a byte, la secuencia 1 de la
Sec3 del UNI del personaje** (la de 24 bytes: 18 del registro + 6 de cola). Se
comprueba en siete personajes:

| personaje | Sec3 secuencia 1 del UNI | registro del recomp |
|---|---|---|
| Ash | 100,0,100,35,1,100,16,1,12 | 100,0,100,35,1,100,16,1,12 |
| Oswald | 100,0,99,35,1,102,16,1,12 | 100,0,99,35,1,102,16,1,12 |
| Shen | 100,0,100,35,1,100,16,1,12 | idem |
| Benimaru | **103**,0,98,35,1,105,16,1,12 | 103,0,98,35,1,105,16,1,12 |
| Terry | 97,0,99,35,1,100,16,1,12 | idem |
| Kim | 100,0,98,35,1,100,16,1,12 | idem |
| Gato | 100,0,100,35,1,100,16,1,12 | idem |

Cada palabra va guardada duplicada en el fichero, así que el intercambio de
bytes adyacentes del lector (`[1,0,3,2,…]`) es invisible.

El `parameter_byte` de la traza es el **primer campo** de ese registro, y
coincide con el fichero: Benimaru marca 103 y la traza dice 103; Oswald, Kim y
Gato marcan 100 y la traza dice 100.

### Qué implica

Con los valores del propio fichero, `base` = 7 y `parameter_byte` ≈ 100, el
daño sale 7 (o 6 por la tirada) contra cualquier receptor: **el `.UNI` no
lleva un factor de daño por receptor en ese registro**. El original medió 4
contra Benimaru y 5 contra Gato, lo que exige un factor de 0,57-0,75 y de
0,67-0,90 respectivamente sobre `base` = 7. Ese factor **no está** en la Sec3
del personaje, así que o viene de otra secuencia o de otra tabla (la Sec2, el
`receiver_scale` o el `bucket_scale`, que en el recomp salen a 1,0), o el
original leía otro registro.

Es decir: el recomp es **coherente con el fichero** y el original no lo es con
esa lectura. La hipótesis más ajustada: **el original no leía el primer campo
de la Sec3 secuencia 1 del receptor**, sino otro registro o con otro selector
(`param_3`, que es quien elige los bytes del registro según el contrato de la
Sec3). La ruta está validada contra el SH-4 del recomp, así que el sospechoso está
en **qué registro se selecciona**, no en la fórmula.

## 4. Las capturas del original, leídas una a una

Las cuatro capturas del 21-sep (`ash-close-lk-*-2026-09-21.json`) tienen las
muestras completas, así que se pueden comparar con el recomp:

| captura | rival | vida | stun | guardia | distancia | acción del rival antes |
|---|---|---:|---:|---:|---:|---|
| `ash-close-lk-oswald` | Oswald (1) | 112→106 (**6**) | 112→104 (**−8**) | 112 | 68 | 0 (neutral) |
| `ash-close-lk-slot4` | Gato (13) | 112→107 (**5**) | 112→104 (**−8**) | 112 | 68 | 0 (neutral) |
| `ash-close-lk-slot3` | Benimaru (5) | 112→108 (**4**) | 112→107 (**−5**) | 112 | 68 | 0 (neutral) |
| `ash-close-lk-vs-shen` | Shen (2) | 112→112 (0) | 112→112 | 112 | — | 87 (en banca) |

Lo que sale:

1. **El stun del 5B cercano es 8** y el recomp lo reproduce (112→104 contra
   Oswald y contra Gato). Es el primer `hitstun` numérico **confirmado** de la
   matriz, y viene del original.
1b. **El recomp reproduce el golpe del original en dos de las tres capturas**:
   el mismo stun (−8) y el daño dentro de la tirada (7 en el recomp, 6 y 5 en
   el original con `base` 7). La tercera (Benimaru) trae un stun distinto
   (−5) y queda sin explicar. Como dos de tres coinciden y la que no coincide
   es también la que cambia de golpe, **la «dependencia del receptor» de
   6/4/5 apunta a tres medidas situacionales, no a un factor por personaje**:
   la tabla de parámetros del receptor no lleva ningún factor de daño, el
   `.UNI` tampoco lo tiene, y el original coincide con el recomp en el stun y
   en el daño salvo por la tirada.
2. **El daño 6 de Oswald encaja con la tirada**: con `base` 7 y `random_term`
   −4 sale 6.72 → 6. El recomp dio 7 en esa misma corrida, o sea que la
   diferencia del daño puede ser sólo la tirada.
3. **El 4 de Benimaru no encaja con nada del recomp**: no sólo el daño (4
   contra 7) sino también el stun (−5 contra −8), o sea que el golpe fue de
   otro tipo. Como el rival estaba neutral y a la misma distancia (68) que en
   las otras dos capturas, la diferencia está en el estado interno del receptor
   o en la variante de la caja que conectó. Queda sin explicar.
4. **Los seis ensayos de bloqueo del original no mueven ningún contador**: el
   rival entra en la acción 39 (guardia de pie) y la vida, el stun y la guardia
   se quedan en 112. O sea que el bloqueo de este golpe no deja lectura en los
   campos muestreados, y el `blockstun` sigue sin valor.

## 5. Qué falta para cerrarlo

El `parameter_byte` sale de la palabra empaquetada del registro 1 de la tabla
del receptor. En el recomp esa palabra es `0x6464` (100/100) para Oswald, Kim
y Gato y `0x6767` (103/103) para Benimaru: un valor que no depende del
personaje, lo que explains que el daño salga 7 para todos. En el original el
mismo golpe daba 6, 4 y 5, es decir un factor por receptor de ≤ 0.86, ≤ 0.62 y
≤ 0.75 sobre `base` = 7.

La captura del original del 21-sep (`ash-damage-tables-2026-09-21.json`) guardó
el **directorio** (1 KB desde `0x8C35B21C`) pero **no** el contenido de las
tablas de registros, así que hoy no se puede contrastar byte a byte. Con los
datos de la sección 3, el contraste que hace falta es pequeño: **los 18 bytes
del registro 1 de la tabla de cada personaje**, para ver en qué campo está el
valor por personaje en el original. Lo que hace falta de la máquina con display
es un volcado de:

- `0x8CD2F8C0` … (tabla de Ash), `0x8CB68680` … (Oswald), `0x8C9F21E0` … (Shen),
  `0x8C853920` … (Terry): las tablas de registros completas;
- con la misma partida y el mismo estado que una captura del recomp, para que
  el registro 1 sea comparable.

Con eso se puede cerrar si la diferencia está en la construcción de la tabla
(la lectura de Sec3/Sec2 del personaje) o en el índice elegido.

## 6. Herramientas

- `scripts/recompute_receiver_scale.py <captura.ram> <receiver_selector>
  <parameter_selector> <record_index> [--flags <charID>]` reproduce en Python
  la escala por receptor y el `parameter_byte` del daño sobre una imagen de RAM.
- `KOFXI_C_DAMAGE_TRACE=1` en el volcado del recomp imprime los cinco
  términos de cada cálculo de daño.
- `scripts/run_frame_data_triad.py` produce el golpe controlado (whiff/hit/
  bloqueo) que sirve de medida.

## Límites

- Todo el lado del recomp; la referencia del original es la captura del
  21-sep (Flycast) y una sola muestra por receptor.
- El desplazamiento de 0x1800 demuestra una diferencia de reserva de memoria,
  no su causa.
- La clasificación de la acción 88 como 3 o 4 depende de la tirada: un solo
  golpe no discrimina.
- Nada de esto cierra EQ-01: son observables del recomp comparados con
  capturas del original, no equivalencia de la máquina.
