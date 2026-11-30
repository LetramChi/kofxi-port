# Triadas de frame data de Ash medidas en el recomp (2026-10-19)

> Mide, headless y de forma reproducible, los contadores de combate de una
> acción de Ash en tres condiciones controladas (whiff / hit / bloqueo) y
> documenta una **divergencia del daño** entre el recomp actual, el recomp del
> 1 de octubre y el original.

## Tubería

`scripts/run_frame_data_triad.py` genera los tres escenarios de versus, los
corre con la sonda UNI nativa, deriva el `analysis.json` de cada traza y llama
al analizador de triadas (`scripts/analyze_recomp_versus_trials.py`), que exige
que la acción pedida aparezca en las tres corridas, que no aparezca ninguna
otra y que las condiciones compartidas (equipos, orden, líder, semilla, binario,
UNI y contadores iniciales) coincidan.

```sh
KOFXI_VERSUS_SAMPLE_OBJECTS=1 TMPDIR=$HOME/.cache/kofxi-tmp \
python3 scripts/run_frame_data_triad.py --action 88 --button a --approach 44 \
  --defender kim --label fd-ash-88-kim-a44 --out /tmp/triad88.json
```

Los botones del escenario nombran el mando de Dreamcast, no la placa: `a`=LP,
`x`=LK, `b`=HP, `y`=HK, `c`=E (medido con el escenario `ash-button-map`).

## Lo medido

| Acción | Botón | Aproximación | Receptor | whiff | hit | bloqueo |
|---|---|---:|---|---|---|---|
| 88 · 5A cerca | `a` | 44 | Kim | 0/0/0 | vida −4, stun −5 | guardia −3 |
| 91 · 5B cerca | `x` | 42 | Oswald | 0/0/0 | vida −7, stun −8 | **no bloqueó** (golpe) |
| 91 · 5B cerca | `x` | 42 | Kim | — | vida −7, stun −8 | — |
| 91 · 5B cerca | `x` | 42 | Benimaru | — | vida −7, stun −8 | — |
| 91 · 5B cerca | `x` | 42 | Gato | — | vida −7, stun −8 | — |

(vida/stun/guardia = disminución del contador del defensor).

El bloqueo de la 91 contra Oswald **falló por la puesta en guardia**: el rival
seguía en acción 2 (caminar atrás) en el frame del golpe y el motor no lo pasó
a la acción 39 de guardia, que es lo que se ve en el bloqueo correcto de la 88
(acción 39 en el frame del impacto, guardia 112→109). Con la 88 el rival entra
en guardia un frame antes del impacto; con la 91 llega tarde. Queda como
problema de escenario, no de daño.

## La divergencia del daño

### La fórmula, descompuesta

El cálculo de daño del motor (`uni_combat_compute_damage_effect`, `0x8C0A5378`
y sus subhelpers, recuperado en `decomp/kofxi/src/uni.c`) es:

```text
daño = base × (parameter_byte + random_term) / 100 × receiver_scale × bucket_scale
```

| término | de dónde sale | valor en las corridas medidas |
|---|---|---|
| `base` | parámetro escalado del atacante (`0x8C0A500C`) | 4 (acción 88), 7 (acción 91) |
| `parameter_byte` | byte del parámetro del **receptor** (tabla externa del `charID` del receptor) | 100 (Kim, Oswald, Gato), 103 (Benimaru) |
| `random_term` | LCG de `0x8C1327EC`: `(rand & 0x7FFF) × 9/32768` truncado, menos 4 | −4 … +4 (una tirada por golpe) |
| `receiver_scale` | clase del receptor (`0x8C27CBAB + clase×0x1F8`) | 1.0 (la clase leída es ≤ 2) |
| `bucket_scale` | valor del receptor en `0x8C27CCA0` (su vida) | 1.0 (a vida completa) |

Con eso, la acción 88 (base 4) puede dar **3 o 4** según la tirada, y la 91
(base 7) **6 o 7**. El daño tiene, por diseño, un margen aleatorio de ±4 %.

Esto **corrige la lectura anterior de esta nota**: el "3 el 1-oct contra 4 hoy"
de la 88 no era una regresión de la fórmula, sino el resultado de la tirada
aleatoria: el parche de audio cambió la temporización, la temporización cambia
cuántas veces avanza el LCG antes del golpe y la tirada sale distinta.

### Lo que sí es una divergencia

| | original (Flycast, 21-sep) | recomp (19-oct) |
|---|---|---|
| 91 contra Oswald | 6 | 7 |
| 91 contra Benimaru | 4 | 7 |
| 91 contra Gato | 5 | 7 |

Con `base = 7` y las escalas a 1.0, el recomp da 6 o 7 a cualquiera. El
original dio 6/4/5: los valores **sí dependen del receptor**, y esa
dependencia no aparece en el recomp. En la fórmula el término que puede
variar con el receptor es `parameter_byte` (la tabla externa del `charID` del
receptor) y `receiver_scale`; en el recomp el `parameter_byte` sale 100/103
para todos los receptores y `receiver_scale` sale 1.0 porque la clase leída en
`0x8C27CBAB` es ≤ 2.

El `base` sí coincide con el original (7 = el valor de la wiki para el 5B
cercano) y la ruta está validada contra el SH-4 con la RAM capturada
(`ash-88-receiver-scale-manual-c-2026-10-09.md`), así que la diferencia está
en los **datos**: las tablas de parámetros que el juego construye al arrancar
tienen otros valores en el recomp, o la clase del receptor se lee de otra
tabla. Queda abierto.

### Cómo se mide

`KOFXI_C_DAMAGE_TRACE=1` imprime los componentes de cada cálculo de daño:

```text
kofxi damage components: base=7 parameter_byte=100 receiver_scale_bits=1065353216 bucket_scale_bits=1065353216
kofxi damage trace: selector=261 flags=7 record=0 receiver=256 parameter=0 parameter_flags=0 \
  record_index=6 category=0 rng_before=... rng_after=... effect=-7 cycles=985
```

`selector` es el descriptor del receptor (0x105 = Oswald, 0x105 = Benimaru…) y
`flags` su `charID`; `receiver` es el del atacante (0x100 = Ash).
`scripts/recompute_receiver_scale.py` reproduce en Python la lectura de
`receiver_scale` y del parámetro externo sobre una imagen de RAM.

| build | 88 contra Kim | 91 contra Oswald | 91 contra Benimaru | 91 contra Gato |
|---|---:|---:|---:|---:|
| **original** (Flycast, 21-sep) | — | **6** | **4** | **5** |
| recomp 1-oct (`5c700d4f`) | **3** | — | — | — |
| recomp 19-oct (`93b80d69`) | **4** | **7** | **7** | **7** |

Fuentes: el original en `ash-close-lk-trial-2026-09-21.json` y
`ash-damage-tables-2026-09-21.md`; el recomp del 1 de octubre en
`ash-88-receiver-map-2026-10-01.json`; el actual en esta nota.

Lo que se ve:

1. **El recomp no reproduce la dependencia del receptor.** La 91 da 7 contra
   cualquiera de los cuatro receptores, donde el original dio 6, 4 y 5. La
   ruta que la explica (`uni_combat_receiver_scale`, `0x8C0A522C`, y
   `uni_combat_damage_bucket_scale`, `0x8C0A52CA`) sale a escala 1.0 en el
   recomp, y el `parameter_byte` del receptor sale 100 (o 103) en vez de un
   valor propio de cada personaje. Con `base` = 7 eso da siempre 6 o 7.
2. **El stun y el blockstun no se mueven**: 5 y 3 para la 88, 8 para la 91.
3. **El +1 de la 88 entre builds es la tirada aleatoria**, no un cambio de
   fórmula: con `base` = 4 y `random_term` entre −4 y +4, el resultado es 3 o
   4 según el estado del LCG en el momento del golpe.
4. **No es una regresión de la transcripción en C.** La corrida con
   `KOFXI_C_FUNCS=none` (todo SH-4, sin sustituciones) da el mismo resultado
   que la corrida con las sustituciones C activadas.

El `base` sí coincide con el original y la ruta está validada contra el SH-4
con la RAM capturada (`ash-88-receiver-scale-manual-c-2026-10-09.md`), así que
la diferencia está en los **datos**: las tablas de parámetros que el juego
construye al arrancar (la tabla externa de cada `charID`, resolta por el
clasificador `0x8C35B058`) tienen otros valores en el recomp, o la clase del
receptor se lee de otra tabla. En la emulación el clasificador sólo tiene fila
para los personajes presentes en la pelea (0 → 2, 1 → 3, 2 → 4, 6 → 6, 7 → 5,
8 → 7) y `0xFF` para el resto, igual que en el estado del original capturado
el 21-sep. **Queda abierto** qué tabla concreta difiere.

## Por qué el +1 de la 88 no es una regresión de la fórmula

El `git bisect` entre el commit del 1 de octubre (`4c84f00`, binario
`5c700d4f`, daño 3) y la cabeza actual (binario `93b80d69`, daño 4) deja un
único commit culpable:

```text
b71e768  Fix redundant RTE unwinding and document KOF XI performance
```

Ese commit no toca la lógica de juego: añade los parches `0021` (audio sin
render), `0022` (lecturas directas de la RAM principal) y `0023` (retorno
directo del RTE), parte el código generado en 16 unidades de compilación y
cambia el `CMakeLists`. Descartando partes:

| Experimento | Daño de la 88 contra Kim |
|---|---:|
| cabeza actual | 4 |
| parche `0022` desactivado (las lecturas vuelven al camino normal) | 4 |
| `DREAM_DISABLE_RTE_RETURN_FASTPATH=1` (parche `0023` desactivado) | 4 |
| **parche `0021` quitado** | **3** |

El culpable es el parche **`0021-no-audio-performance.patch`**: sin él el golpe
vuelve a hacer 3. Lo que cambia ahí es el AICA —`aica.render_audio` deja de
ser cierto y el muestreador `aica.on_sample` (que llamaba a
`aica.arm.next_pc()`) ya no se instala salvo con perfil o WAV—, o sea que el
CPU de sonido deja de correr y el dispositivo deja de gastar tiempo.

Con la fórmula de arriba, el mecanismo es este: el mezclador del AICA ejecuta
el DSP y devuelve la mezcla al ARAM que lee el ARM7; al saltarlo cambia el
estado de audio que ve el guest y con él la temporización de la máquina. El
impacto llega **un frame de combate más tarde** (frame de pelea 84 en el build
del 1-oct, 85 hoy) y, como el LGC de `0x8C1327EC` avanza una vez por cálculo
de daño, el número de avances antes del golpe cambia: la tirada aleatoria sale
distinta y el daño 4 en vez de 3. El stun (5) y el bloqueo (3) no se mueven.

Los volcados de RAM de los dos builds, tomados en el mismo frame (+90), difieren
en **un byte** de los registros de parámetro externo (`0x8C3654B8`: 03 → 04) y
en 16 bytes de una estructura de punteros que en el build viejo estaba vacía
(`0x8C116754..0x8C116763`): la tabla que el juego rellena al arrancar se
rellena en un momento distinto según la temporización emulada, y el AICA cambia
esa temporización.

**Consecuencia práctica:** el resultado de un golpe en el recomp depende de la
configuración de audio del host, porque el daño lleva una tirada aleatoria. Es
otra razón para que el mezclador sea fiel al hardware (parche `0031`) y para
que cualquier medición declare build y configuración.

## El arreglo

El parche `recomp/patches/0031-aica-mixer-always-runs.patch` deja el mezclador
del AICA siempre en marcha (es el dispositivo: ejecuta el DSP y devuelve la
mezcla al ARAM que lee el ARM7) y deja opcional sólo la salida de host (sink,
WAV e histograma de PC). Con él:

| Configuración | Daño de la 88 contra Kim | Tiempo de una corrida de 300 frames |
|---|---:|---:|
| sin el parche 0031 | 4 | 69 s |
| con el parche 0031 | **3** | 69 s |

El coste es nulo en esta escena, así que la ganancia de rendimiento del parche
`0021` no venía del mezclador sino del histograma de PC (que sigue siendo
opcional). `ctest --test-dir build/recomp` sigue verde (8/8).

El arreglo no arregla la divergencia de la 91: lo que arregla es que **el
resultado de un golpe no dependa de si el host quiere sonido**. Con el
mezclador fiel, la temporización es la del hardware y la tirada del daño es
la que corresponde a esa temporización.

## La divergencia de la acción 91 (anterior y de datos)

La 91 no se explica por lo anterior: da **7** contra Oswald, Kim, Benimaru y
Gato por igual, donde el original medía 6, 4 y 5 (Oswald, Benimaru, Gato). El
recomp ya daba 7 contra Gato el 9 de octubre
(`ash-action91-gato-manual-c-validation-2026-10-09.md`), así que esta
divergencia es **anterior** al commit de rendimiento.

Con la fórmula descompuesta, el término que puede dar esa variación es el
`parameter_byte` del receptor (la tabla externa de su `charID`, resuelta por
el clasificador `0x8C35B058`) y la `receiver_scale` (la clase en
`0x8C27CBAB`). En el recomp el `parameter_byte` sale 100 para Oswald, Kim y
Gato y 103 para Benimaru, y la `receiver_scale` sale 1.0 en todos los casos
porque la clase leída es ≤ 2. En el original, el mismo golpe daba 6, 4 y 5:
con `base` = 7, un resultado de 4 exige un factor ≤ 0.62 y uno de 5 un factor
≤ 0.75, así que el original aplicaba un factor por receptor que aquí sale
1.0.

**Dónde mirar:** la tabla que el juego construye al arrancar para cada
`charID` (el `record = table + u16(table + record_index*2)` de
`ash-damage-tables-2026-09-21.md`) y la clase en `0x8C27CBAB`, ambas ligadas
a la lectura de Sec3/Sec2 del personaje. El clasificador del recomp coincide
con el del estado original capturado (filas 2/3/4/6/5/7 para los personajes
en la pelea y `0xFF` para el resto), así que la diferencia está en el
contenido de la tabla, no en su selección.

## Las tablas de parámetros: original contra emulación

El detalle completo (fórmula, tablas, desplazamiento de memoria y qué falta
capturar) está en
[`damage-parameter-table-study-2026-10-19.md`](damage-parameter-table-study-2026-10-19.md).
Lo esencial:

- el clasificador `0x8C35B058[charID]` coincide con el del original (filas
  2/3/4/6/5/7 para los personajes en la pelea, `0xFF` para el resto);
- la entrada del directorio guarda en los dos casos un puntero a la tabla de
  registros de 18 B, pero **en el recomp esa tabla está 0x1800 bytes más
  arriba**, y el desplazamiento es idéntico en las cuatro filas comparables;
- el `parameter_byte` del receptor sale 100 (o 103) para cualquiera, cuando el
  original daba 6/4/5 para Oswald/Benimaru/Gato.

La captura del original del 21-sep guardó el directorio pero no el contenido de
las tablas, así que la comparación byte a byte queda pendiente de un volcamo
nuevo (las direcciones están en el estudio).

## Los normales de Ash, medidos uno a uno

`scripts/measure_ash_normal.py` corre las dos corridas (impacto y bloqueo) de un
mismo escenario y lee los contadores del defensor. Todas las medidas de esta
tabla son contra **Kim** (charID 7), semilla 1, en el recomp con el parche
`0031` (el mezclador fiel), y con la aproximación que hace que salga la versión
cercana o la lejana de cada normal:

| acción | botón | frames | versión | vida | stun | guardia |
|---|---|---:|---|---:|---:|---:|
| 88 · 5A cerca | `a` | 44 | 88 | −3 | −5 | −3 |
| 89 · 5A lejos | `a` | 34 | 89 | −6 | −8 | −5 |
| 91 · 5B cerca | `x` | 44 | 91 | −7 | −8 | (no bloqueó) |
| 92 · 5B lejos | `x` | 34 | 92 | −8 | −8 | −5 |
| 94 · 5C cerca | `b` | 44 | 94 | −11 | −13 | −9 |
| 95 · 5C lejos | `b` | 34 | 95 | — | — | −10 |
| 97 · 5D cerca | `y` | 44 | 97 | −11 | −13 | −9 |
| 98 · 5D lejos | `y` | 34 | 98 | — | — | −10 |

Lo que sale:

- **La versión lejana golpea más fuerte que la cercana** en los tres casos
  medidos (5A: 3 → 6; 5B: 7 → 8; 5C: 9 → 10 de guardia). No es un dato de
  wiki: es la medida del recomp.
- **El alcance depende del botón**: con 44 frames el HP y el HK ya salen en su
  versión cercana (94, 97) mientras que el LK necesita menos distancia para
  dar su versión lejana (92 a 34 frames).
- **El stun y el blockstun son estables** entre corridas (el 5A da 5 y 3 con el
  parche `0031`; el mismo valor que las capturas del 1-oct).
- **El daño también es estable**: cinco semillas distintas dan el mismo 3 (5A
  cerca) y el mismo 7 (5B cerca). La tirada de ±4 % no es ruido: el LGC de
  `0x8C1327EC` avanza con la lógica del juego, así que los mismos frames
  producen la misma tirada. Los valores medidos son por tanto exactos para
  esas condiciones, y la diferencia con el original (6 contra Oswald) es real.
- El **5B cercano no llegó a bloquearse** en el escenario (a 44 frames el rival
  no se puso en guardia a tiempo): su `blockstun` sigue sin medir.

Todo esto entra en la matriz (`ash-frame-data.json`) con estado
`candidate-recomp` y la evidencia apuntando aquí; el daño del original sigue
sin equivalente para estas acciones.

## Límites

- Todo es **recomp**: no acredita equivalencia con el original (EQ-01).
- Los contadores son observaciones de esas condiciones (receptor, distancia,
  estado del rival), no parámetros universales de la movida.
- La duración de la acción muestreada no es la duración del hitstun: el
  contador `stun` es un temporizador que se ve Sampling una vez por frame.
- La comparación de las tablas de parámetros mezcla dos capturas de momentos
  distintos: sirve para señalar la zona y el frente, no para afirmar que un
  byte concreto es un dato y no estado de runtime.
- La referencia del original son capturas de una sola partida y un solo
  receptor por golpe; el margen de ±4 % del daño hace que un golpe no
  discrimine.
- Las distancias de la 88/91 (cercana/lejana) se eligieron a ojo y no se
  calibraron: con 34 frames la 91 sale como 92 (lejana) y con 38+ como 91.
- La 92 (lejana) golpea con −8 de vida en el escenario medido: no se ha
  verificado contra el original.

## Receta

```text
# triada completa (3 corridas + analisis)
KOFXI_VERSUS_SAMPLE_OBJECTS=1 TMPDIR=$HOME/.cache/kofxi-tmp \
python3 scripts/run_frame_data_triad.py --action 88 --button a --approach 44 \
  --defender kim --label fd-ash-88-kim-a44 --out docs/research/runtime/ash-88-triad-2026-10-19.json

# un solo golpe, para barrer receptores
python3 scripts/run_recomp_versus.py --headless --scenario <hit>.toml --out <dir>

# bisect del +1 de daño (recompila y mide en cada commit)
git bisect start <malo> <bueno>
git bisect run <script que mide el golpe y devuelve 0 si el daño es 3>
```

El script del bisect compila `kofxi_boot`, corre el escenario del golpe contra
Kim y compara la vida del defensor con 112; con `--reuse` no hace falta nada
más. La escena del golpe se genera con `scripts/run_frame_data_triad.py`
(`--button a --approach 44 --defender kim`) y se deja en un fichero aparte
para que sobreviva a los cambios de checkout.
