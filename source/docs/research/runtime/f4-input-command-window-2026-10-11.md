# F4 input de combate: ventanas de los movimientos de comando (11 octubre 2026)

Cierra el pendiente del lote de input que estaba sin medir: «los movimientos de comando tienen
ventanas propias» (`f4-input-window-2026-10-11.md`, y la fila correspondiente de la matriz). Mide el
comando de **Ash** que lanza proyectil, que es un **cargado** y no un cuarto de circulo.

## 1. Que comando y como se observa

El escenario de control ya validado (`recomp/scenarios/projectile-control-ash.toml`) lanza el
proyectil con: `down+left` (atras) **70 frames** y despues `right`+`a` (3 frames). O sea: **carga
atras, suelta y hacia delante + boton**. Un cuarto de circulo (`down+right`, luego `right`, luego
`a`) **no** lo lanza: se probo con separaciones 1..8 frames y en los ocho intentos la accion fue la
**89**, la pulsacion normal de `a` medida con el guion sin cambio.

Observable: el objeto controlado de P1 (`table_index` 0, `char_id` 0 = Ash) leido con
`KOFXI_VERSUS_SAMPLE_OBJECTS=1`. El proyectil es la accion **188**; cuando el cargado no es
suficiente o esta caducado, la accion es **184**. Ocho intentos por corrida, separados 60 frames
para que el estado vuelva a neutro.

## 2. Resultado

| regla | valor medido | evidencia |
|---|---|---|
| **Umbral de cargado** (frames aguantando `down+left`) | **40 frames** | 39 -> accion 184 (no sale); 40 -> accion 188 (proyectil) |
| **Ventana de retencion** (frames entre soltar atras y pulsar adelante+boton) | **17 frames** | 17 -> accion 188; 18 -> accion 184 |

Barridos que acotan cada valor:

- Umbral: 4, 8, 12, 16, 20, 24, 30 -> sin proyectil; 40, 50, 60, 70 -> proyectil; despues 32, 34, 36,
  38 -> sin proyectil y 39 -> sin proyectil, 40 -> proyectil.
- Retencion (con cargado de 70): 0, 1, 2, 3, 4, 6, 8, 12 -> proyectil; 16 -> proyectil; 24, 32, 48,
  64, 96, 128, 200 -> sin proyectil; despues 17 -> proyectil y 18, 19, 20, 21, 22, 23 -> sin proyectil.

Es decir: el cargado necesita **40 frames** de atras y el estado del cargado sobrevive **17 frames**
despues de soltarlo; pasados esos 17, la pulsacion adelante+boton ya no lo convierte en proyectil y
el intento cae en la accion 184.

## 3. Celdas

Dos celdas en `f4-mechanic-matrix-spec.toml`, con instrumentacion por objeto en ambos lados y la
linea base obligatoria (`KOFXI_C_FUNCS=none`):

- `f4-input-charge-threshold`: umbral del cargado (39 vs 40).
- `f4-input-charge-retention`: ventana de retencion (17 vs 18).

Las dos conservan los intentos de barrido completos, no solo el par frontera: la corrida del umbral
recorre 39 y 40 despues de haber recorrido 4..70, y la de retencion recorre 17..23 despues de
0..200. Escenarios: `recomp/scenarios/f4-input-charge-{threshold,retention}.toml`.

## 4. Limites

- Dos comandos de dos personajes y de dos familias distintas (el cargado de Ash y el cuarto de
  circulo de Iori) estan medidos y con celda; los dos dan ventanas distintas (17 y 10 frames), asi
  que la ventana es una propiedad del comando. **El resto del roster no esta medido**: el plan de F4
  pide generalizar con el mismo criterio (mismos comandos aceptados y rechazados y con el mismo
  momento logico), y eso sigue abierto como item propio.
- El cuarto de circulo no se logro por guion (ocho intentos, ocho veces la accion normal): si Ash
  tiene un comando de cuarto de circulo, hace falta otra forma de pulsarlo o confirmar que no existe.
- La medida es de **frames de la pelea** (frames del conductor), no de ciclos de CPU, y no distingue
  si la ventana la aplica el decodificador de input o el propio personaje.

## 5. Nota de metodo (dos trampas)

- **Analizar desde el fixtura, no recalculando.** El primer analisis de la corrida restaurada
  recalculo los frames de cada intento sumando duraciones y dio "sin proyectil" en los dieciséis,
  incluidos los que si lo lanzan. Hay que leer los `at`/`frames` del propio escenario (los intentos
  son dos acciones por intento: cargado y pulsacion) y muestrear desde el `at` de la pulsacion.
- **No leer un `events.ndjson` a medio escribir.** Una corrida en curso deja la ultima linea
  truncada y el parseo falla o devuelve datos parciales; hay que esperar a que el proceso termine.

Con el metodo correcto, la corrida completa de umbral (separacion de 60 frames entre intentos, no
30) reproduce el valor ya medido: 4, 8, 12, 16, 20, 24, 30, 32, 34, 36, 38 y 39 no lanzan; 40, 50,
60 y 70 si. El **umbral sigue siendo 40**, y la separacion entre intentos no altera el resultado.

## 6. Segundo personaje: las ventanas son propias de cada comando (12 octubre 2026)

Se repitio el metodo con **Iori**, cuyo proyectil es un **cuarto de circulo** (`abajo`,
`abajo+izquierda`, `izquierda+A`) y no un cargado como el de Ash. Observable: la accion del jugador
2 tras la pulsacion; el control (pulsar `izquierda+A` sin el movimiento) da la accion **184** y el
especial da la **191**, que coincide con el `actionID` que las pruebas del roster documentan para
Iori. Escenario `recomp/scenarios/f4-input-command-window-iori.toml`, corridas en
`artifacts/versus/iori-window2/` (barrido) y `artifacts/versus/iori-window3/` (frontera).

| separacion entre el movimiento y la pulsacion | accion | veredicto |
|---|---|---|
| 0, 1, 2, 3, 4, 6, 8, 9, 10 | 191 | especial |
| 11, 12, 16, 24 | 184 | normal |

**Ventana de Iori = 10 frames**, frente a los **17** del cargado de Ash. Las dos cifras son
propiedades de cada comando, no un valor del juego: el cargado guarda su carga y el cuarto de
circulo guarda su ultimo movimiento, y la retencion no coincide.

### Hallazgo de metodo: en comandos de movimiento los intentos tienen que ir separados

La primera corrida del barrido separaba los intentos 60 frames, como en el cargado de Ash, y salio
**no monotona**: la separacion 4 daba accion normal entre la 3 y la 6, que daban especial. Con los
intentos a 200 frames la frontera sale limpia (10 si, 11 no). La explicacion coherente con el resto
de medidas es que el movimiento de un intento se filtra al siguiente cuando van juntos, cosa que no
pasa con un cargado porque su estado es una cuenta que se consume. Se deja escrito porque afecta a
cualquier barrido futuro sobre comandos de movimiento: los intentos que se solapan no miden el
comando, miden la mezcla.

## 7. La ventana es del comando, no del personaje (12 octubre 2026)

Tercer personaje: **Kyo**, con el mismo cuarto de circulo que Iori (abajo, abajo+derecha,
derecha+A, en espejo porque es el jugador 1). Observable: la accion del jugador 1; el control sin
movimiento da **89** y el especial da **198**. Escenario
`recomp/scenarios/f4-input-command-window-kyo.toml`, corridas en `artifacts/versus/kyo-window/`
(pasada gruesa) y `kyo-window2/` (frontera).

| separacion entre el movimiento y la pulsacion | accion | veredicto |
|---|---|---|
| 0, 2, 4, 8, 9, 10 | 198 | especial |
| 11, 12, 14, 16 | 89 | normal |

**Ventana de Kyo = 10 frames**, identica a la de Iori, y distinta de los 17 del cargado de Ash. La
conclusion que sale de los tres:

| personaje | comando | ventana |
|---|---|---|
| Ash | cargado (atras 40 frames + adelante+A) | **17** |
| Iori | cuarto de circulo | **10** |
| Kyo | cuarto de circulo | **10** |

**La ventana la fija el comando, no el personaje**: dos personajes distintos con el mismo movimiento
dan la misma retencion, y un movimiento de otra familia (el cargado) da otra. Es la forma que el
plan pide para generalizar («mismos comandos aceptados y rechazados y con el mismo momento logico»).

Celda nueva: `f4-input-command-window-kyo`.
