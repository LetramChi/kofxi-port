# El bloqueo de K' en el versus: diagnóstico y desbloqueo (20-oct-2026)

> El frente de K' está **cerrado en su diagnóstico**: la pelea no arrancaba
> porque el **reloj de ronda se agota durante la fase de selección**, no por un
> fallo de la entrada del luchador. Con el arnés ampliado la pelea ya arranca.

## 1. El mecanismo: el reloj de ronda tiene 99 segundos

Tres piezas del motor:

| pieza | dirección | qué hace |
|---|---|---|
| arranque de ronda | `fn_8c0ca158` (`0x8C0CA158`) | pone el reloj de ronda a **99** (`0x8C27CB78`) |
| actualización | `fn_8c0a7964` (`0x8C0A7964`) | lo decrementa 1 cada ~93 frames; al desbordar, `0x8C0A7C7C` pone el bit `0x00040000` de `0x8C35BF24` |
| tarea TimeOver | `0x8C0CB596` | consume ese bit y **cierra la ronda** |

Con eso el reloj dura `99 s × 93 frames = 9207 frames`. Si la pelea no ha
empezado cuando el reloj llega a cero, la ronda se cierra en el mismo instante
en que empieza.

## 2. La medición: con K' la pelea llega tarde

Con la sonda nueva del reloj (`KOFXI_UNI_CLOCK_TRACE=1`, que muestrea el reloj y
su flag frame a frame desde el arranque):

| | reloj a 99 | pelea empieza | frames desde el arranque de ronda |
|---|---:|---:|---:|
| Kula (funciona) | frame 5475 | frame 6034 | **559** |
| K' (no funcionaba) | frame 5474 | frame 15328 | **9854** |

**9854 > 9207**: con K' el reloj se agota **647 frames antes** de que empiece la
pelea. El bit de fin por tiempo ya está puesto cuando la ronda arranca, y la
tarea TimeOver cierra la pelea en el frame 123 (los dos jugadores entran en la
acción 266 y desaparecen).

Con la traza de disponibilidad (`KOFXI_VERSUS_READINESS_TRACE=1`) se ve dónde
se va el tiempo: con K' el P1 entra en la **acción 216** en el frame 5700 y
**sigue ahí hasta el 15180** (9480 frames), mientras que con Kula el P1 pasa por
la 256 y sale en 300 frames.

## 3. Por qué la entrada de K' tarda tanto

La acción 216 es la entrada del luchador, y su script es el `Sec4 141` de cada
personaje. La duración de su animación:

| personaje | entrada (acción 216) | animación | ticks |
|---|---|---:|---:|
| Ash | `Sec4 0` | 0 | 50 |
| Kula | `Sec4 140` | — | — |
| Oswald | `Sec4 140` | 190 | 51 |
| Shen Woo | `Sec4 141` | 168 | 69 |
| Elisabeth | `Sec4 137` | 177 | 214 |
| **K'** | **`Sec4 141`** | **226** | **404** |
| Kyo | `Sec4 141` | 184 | 66 |
| Iori | `Sec4 141` | 189 | 90 |

**K' tiene la entrada más larga del roster con diferencia**: 404 ticks frente a
los 50-90 de los demás (6,7 s frente a ~1 s). Y su script tiene un opcode
**`0xa075`** (handler `0x8C09C6B8`) que **no tiene ningún otro personaje** en
esa entrada; `0xa070` (handler `0x8C09C190`) tampoco está levantado en C, así
que los dos siguen la ruta original del guest.

La animación 226 de K' explica la duración: 31 frames, 404 ticks, con **dos
frames de duración anómala** — el frame 14 con `dur=64` y el frame 27 con
`dur=160` y `flags=0x20` (el byte de fin de animación). Los frames largos no son
exclusivos de K' (hay 232 frames de `dur>=64` en el corpus, en los 40
personajes), pero la **combinación** en la animación de entrada sí lo es.

Y el script de la entrada lleva un opcode **que no espera la animación**:

```text
K'   sec4 141 (acción 216): A001 226, a010, a029, a070, 0, 0, 3, a01a, 0, ff, a075, 0, 0, 5, a028
Whip sec4 132 (acción 208): A001 140, a010, a029, a01a, d1, 3, a075, d1, 0, 5, a028
```

### El mecanismo real: `0xa075` mira el reloj de ronda

El handler de `0xa075` es `0x8C09C6B8` (102 bytes). Descompilado:

```text
0x8c09c6f6: r4 = 0x8C27CB78          ; el reloj de ronda
0x8c09c6f8: r4 = u16[r4]
0x8c09c6fa: r3 = 0x8C097D7C          ; el comparador
0x8c09c6fc: jsr @r3                  ; compara (reloj, w1) con el modo w2
0x8c09c704: tst r0,r0                ; ¿se cumple?
0x8c09c708: r0 = u16[@(6,r15)]       ; w0
0x8c09c70c: r4 = u32[@(12,r15)]      ; el actor
0x8c09c710: jsr 0x8C097D08           ; actor+0xF2 = w0
0x8c09c714: r0 = 3                   ; return 3 -> el cursor avanza 6 bytes
```

O sea: **`0xa075` compara el reloj de ronda con un valor y, si se cumple,
encola un estado en `actor+0xF2`** (el estado actual del actor). No bloquea, no
consume ticks y no espera ninguna animación.

El comparador `0x8C097D7C` tiene siete modos: `==`, `!=`, `>`, `<`, `>=`, `<=`
y "siempre cierto" (modo 6) / "siempre falso" (>= 7). Con los operandos de
K' (`a075 0, 0, 5`) el modo 5 es `<=`, así que la condición es **"el reloj de
ronda es <= 0"**.

**Eso es la causa del atasco.** La entrada de K' no termina por la animación
(404 ticks), sino porque su script **espera a que el reloj de ronda se agote**:
el actor se queda en la acción 216 hasta que `0x8C27CB78` llega a 0, y entonces
`a075` encola el estado siguiente. Los 99 segundos del reloj son exactamente
los 9480 frames que la entrada de K' lasted.

Y aquí está el nudo: cuando el reloj llega a 0, el propio motor pone el bit de
fin por tiempo (`0x8C0A7C7C` → `0x8C35BF24 |= 0x40000`) y la tarea TimeOver
cierra la ronda. **El opcode de la entrada de K' dispara el mismo reloj que
mata la pelea.** No es un bug del reloj: es que el script del personaje
*necesita* el reloj a cero para terminar.

### El desbloqueo: `rearm` en vez de `hold`

Sostener el reloj a 99 (modo `hold`) deja a K' clavado en su entrada para
siempre, porque `a075` nunca ve el 0. El modo **`rearm`** deja correr el reloj
y lo repone a 99 **en el frame en que llega a 0**:

```toml
[[clock]]
at = 0
value = 99
hold = 1
boot_at = 5400
rearm = 1

[[flags]]
at = 0
clear = 0x40000
```

El `a075` ve el 0 (el rearm ocurre en el frame siguiente), encola el estado y K'
sale de su entrada. Medido: con `rearm` el reloj llega a 0 en el frame 15147, se
repone, y **la pelea arranca en el frame 53799 con los dos luchadores
funcionando** (acciones reales, no 65535).

## 4. El desbloqueo

El arnés ya tenía un control de reloj (`[[clock]]`), pero sólo se aplicaba
**durante la pelea**, que es justo cuando ya no sirve. Se ha ampliado:

- `[[clock]]` acepta `boot_at`: un frame **absoluto de invitado** desde el que
  el control empieza a aplicarse, también en la fase de selección. Sólo escribe
  cuando el reloj ya vale el valor pedido (antes del arranque de ronda vale 0, y
  escribirlo impediría que la ronda lo pusiera a 99).
- `[[flags]]` (nuevo) limpia bits de la palabra de banderas `0x8C35BF24`; con
  `clear = 0x40000` quita el bit de fin por tiempo.

```toml
[[clock]]
at = 0
value = 99
hold = 1
boot_at = 5400

[[flags]]
at = 0
clear = 0x40000
```

**Resultado:** la pelea **arranca**. Los dos jugadores entran en la acción 266
(la entrada) en el frame 40 de pelea, el reloj se sostiene a 99
(`clock_real=99`, `timeover=0`) y la ronda dura 142 frames en lugar de cerrarse
al instante.

## 5. La pelea ya es jugable

Con el modo `rearm` la pelea de K' **arranca y se mantiene**: el reloj se
repone cada vez que llega a 0, el bit de fin por tiempo se limpia, y los dos
luchadores hacen sus acciones (el normal, el super, la entrada) con normalidad.
La ventana de cancelación ya se puede medir con
`scripts/measure_cancel_window.py --character k-prime ... --hold-clock`.

## 6. El "segundo efecto" era el mismo bug (cerrado)

Con el modo `hold` (que **sostiene** el reloj en 99) la ronda con K' se cerraba
en el frame 142 de pelea: los dos objetos de luchador desaparecen a la vez (el
muestreo pasa de `char_id 27 / 1` a `255 / 65535`) y la escena salta a la
transición de fin de ronda (50529030) en el frame 168. Con Kula la pelea llega
al frame 200 sin que eso ocurra.

Parecía un segundo problema, con su propia pista (la acción 266 con
`anim_ptr = 0`). **No lo era: era el mismo reloj.** Sostenerlo a 99 **impide**
que `a075` (que exige «reloj <= 0») dispare, así que la entrada de K' no
terminaba nunca y la ronda se quedaba en un estado inconsistente que el juego
cerraba por su cuenta.

Con el modo `rearm` (el reloj se repone en 0) la pelea de K' dura los **400
frames** completos, sin transición de escena y sin `timeover`:

```
fight    0 scene=50463491 timeover=0 ((27, 0), (1, 0))
```

— idéntico al control de Kula. Las dos pistas quedan por tanto **descartadas**:

- el `anim_ptr = 0` de la acción 266 no es un fallo de carga: el `Sec4` de esa
  acción es **idéntico** en los cuatro personajes
  (`A001 344, A029, A01A, FFFF, 1, A028, A001 345, A06B, A029, A028`), y el
  puntero a cero es lo que hace esa acción de *anuncio* (no lleva animación
  propia, lo dice el propio Sec4);
- la tabla de Sec4 del personaje tiene 16 entradas, pero el índice que se usa
  no es el `actionID` sino el **slot** del script, que sí cabe.

## 7. Lo que queda abierto (ya sin el bloqueo de K')

- El **nibble 5** de los extras de Sec10, el único sin semántica (4.871
  registros en 40 personajes).
- El **blockstun / block_damage**: la rama guardada (modo 1, `0x8C0A5464`,
  campo `0x02`) no tiene ninguna captura de bloqueo con contacto real.
- La **categoría por acción** de los registros de Sec17 (el campo 3 o el 8
  según la categoría) y la **1ª tabla de Sec17** (índice por acción con
  valores {0, 4, 8, 16, 40, 41, 71, 72, 80, 136, 168, 169, 200}).


## Herramientas

```bash
# el reloj de ronda y su flag, frame a frame desde el arranque
KOFXI_UNI_CLOCK_TRACE=1 python3 scripts/run_recomp_versus.py \
    --headless --scenario s.toml --uni-probe fs_extracted/0058_001B.UNI \
    --uni-first 0 --uni-last 199 --out artifacts/versus/x

# por qué la pelea no está lista
KOFXI_VERSUS_READINESS_TRACE=1 python3 scripts/run_recomp_versus.py \
    --headless --scenario s.toml --out artifacts/versus/y
```
