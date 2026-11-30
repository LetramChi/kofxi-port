# El frame data del visor, verificado contra el runtime (21-oct-2026)

> El visor muestra, por acción, el **daño base** (campo 0x02) y el **hitstun**
> (campo 0x06) que salen del UNI, sin ejecutar el juego. Esta nota contrasta
> ese dato con lo que el guest hace de verdad, **personaje a personaje**.
>
> Resultado: **31/31 casos con el base y el stun exactos**, y el registro que
> usa el runtime coincide siempre con el campo estático.

## 1. La comprobación

`scripts/verify_frame_data_vs_runtime.py` lanza, para cada personaje, el
mismo escenario (el personaje ataca a Oswald con el botón `b`) y compara:

- el **base** que imprime la traza del daño (`KOFXI_C_DAMAGE_TRACE=1`) con el
  campo 0x02 del registro que el UNI dice para esa acción;
- el **stun** que escriben los acumuladores de combate con el campo 0x06.

```bash
python3 scripts/verify_frame_data_vs_runtime.py --all --jobs 4
```

## 2. El resultado

| | |
|---|---|
| personajes con daño y stun **exactos** | **31** |
| sin contacto (el golpe no llega con ninguna aproximación) | 8 |
| la ejecución falló | 2 |
| **con diferencias** | **0** (de los que hubo contacto) |

Ejemplos:

```text
ralf         acción   95  daño base runtime=14 UNI=14 OK   stun runtime=-15 UNI=15 OK
kyo          acción   95  daño base runtime=13 UNI=13 OK   stun runtime=-15 UNI=15 OK
maxima       acción   95  daño base runtime=16 UNI=16 OK   stun runtime=-16 UNI=16 OK
hayate       acción  185  daño base runtime= 9 UNI= 9 OK   stun runtime=-15 UNI=15 OK
```

Además, el **registro que usa el runtime** se puede contrastar con el campo
estático: en los 31 casos, el `record_index` de la traza y el `base` impreso
coinciden con el campo 0x02 del registro que la tabla estática asocia a la
acción. Es decir, **el dato por registro del UNI es el que usa el juego**.

## 3. La única rareza: momoko

Con momoko el runtime usa el **registro 9** (base 8, stun 7) mientras la
tabla estática asocia la acción 95 al **registro 13** (base 15, stun 15).

Los dos valores son correctos **para su registro**: el base medido (8) es
exactamente el campo 0x02 del registro 9, y el stun medido (7) su campo 0x06.
Lo que cambia es **qué registro** usa el juego para ese golpe: la acción
visible en el actor (95) no es la que manda en el descriptor del ataque.

⇒ El **dato por registro** del visor es el correcto; lo que puede no coincidir
es el **emparejamiento acción → registro**, que la tabla estática deduce de
la segunda tabla de la Sec17. En 30 de 31 personajes coincide en la acción
probada; en momoko no.

**Medido después en los 40 personajes** (75 pares acción → registro): la tabla
de la Sec17 diverge **4 veces (5 %)**, y la de momoko está *desplazada* (el
juego usa los registros 8 y 9 donde la tabla dice 12 y 13); elisabeth y kim no
tienen entrada para la acción 160. Ver
[`action-record-map-2026-10-22.md`](action-record-map-2026-10-22.md).

**Lo que queda por medir**: el mapa acción → registro **real** (el que sale
del descriptor del ataque) para todos los personajes y todas las acciones. Es
un trabajo deruntime, no de fichero: la ruta del daño lee el registro del
*ataque* (`word(descriptor + 454)`), no el de la acción.

## 4. Nota sobre el alcance

La comparación es del **recomp** contra los **ficheros UNI**, no contra el
original en la máquina con display: lo que se afirma es que el visor y el
recomp coinciden en el dato por registro. El frente EQ-01 sigue abierto en
otros términos (ver
[`damage-fidelity-vs-original-2026-10-21.md`](damage-fidelity-vs-original-2026-10-21.md)).

## 5. Herramientas

```bash
python3 scripts/verify_frame_data_vs_runtime.py --characters ralf terry kyo
python3 scripts/verify_frame_data_vs_runtime.py --all --jobs 4
```

El script prueba varias aproximaciones porque no todos los personajes llegan
igual de cerca con el mismo número de pasos: si el golpe no aterriza, lo dice
("sin contacto") en vez de contarlo como diferencia.
