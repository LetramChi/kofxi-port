# El mapa real acción → registro de daño (22-oct-2026)

> El visor muestra, por acción, el **daño base** y el **hitstun** que saca de
> la segunda tabla de la Sec17 (`damage_record_table`). Al verificar el frame
> data contra el runtime (40 personajes) apareció un caso en el que **no
> coincide**: con **momoko**, el juego usó el registro 9 (base 8) donde la tabla
> dice 13 (base 15).
>
> Esto no es un error de lectura del registro: el registro que usa el juego es
> el correcto, y su campo 0x02 es el que el visor enseña. Lo que difiere es
> **qué registro** le toca a cada acción: la tabla de la Sec17 es una
> **aproximación**, no el mapa del juego.

## 1. De dónde sale el registro, de verdad

El dispatcher de combate (`0x8C0A55A4`) no busca el registro en la Sec17: lo
toma del **descriptor del ataque** del propio actor.

```text
0x8c0a55dc: r2 = actor
0x8c0a55de: r0 = 1304
0x8c0a55e0: r3 = *(actor + 1304)        ; el descriptor del ataque
0x8c0a55e6: r0 = 220
0x8c0a55e8: r4 = r3 + 220               ; r4 = descriptor + 220
0x8c0a5642: r0 = 234
0x8c0a5644: r4 = word(r4 + 234)         ; el registro = word(desc + 454)
```

O sea:

```text
registro = word(*(actor + 1304) + 454)
```

El descriptor es **transitorio** (sólo existe mientras hay un ataque), así
que no se puede leer frame a frame: hay que leerlo **en el frame del golpe**.
Por eso la sonda lo publica en el evento del acumulador de combate, en
`formula_context.parameter_index` (que es ese mismo registro).

## 2. La tabla de la Sec17 es una heurística

`damage_record_table()` (en `src/pal_uni_parser.py`) extrae *la última
tirada de más de 100 bytes* de la Sec17. **No es la tabla de acciones → registros
del juego**: es una aproximación que *collecciona* bien en la mayoría de los
casos.

| | |
|---|---|
| la tabla de la Sec17 es por personaje | sí (cada UNI tiene la suya; la de Ash son 1.299 bytes y la de Gato 644) |
| **medido en 40 personajes** | **75 pares (acción, registro)**, **4 divergencias (5 %)** |

Las cuatro divergencias medidas:

| personaje | acción | registro del juego | tabla de la Sec17 |
|---|---:|---:|---:|
| elisabeth | 160 | 28 (base 20) | **0** (sin entrada) |
| kim | 160 | 28 (base 17) | **0** (sin entrada) |
| momoko | 94 | 8 (base 12) | 12 |
| momoko | 95 | 9 (base 8) | 13 |

Dos cosas distintas:

- **momoko tiene el mapa desplazado**: el juego usa el registro 8/9 donde la
  tabla dice 12/13. Los dos registros que usa tienen sus propios campos
  (base 12 y 8) y son los que el runtime midió ✓.
- **elisabeth y kim no tienen entrada para la acción 160**: la tabla devuelve
  0, y el visor no puede enseñar ni daño ni hitstun para esa acción, cuando el
  juego usa el registro 28.

Para **momoko**, el registro 9 es el de las acciones 104/116/128/140, y sus
campos dan base 8 y hitstun 7 — que es exactamente lo que midió el runtime.
El registro 13 (base 15, stun 15) es el que la tabla le asigna a la acción 95.

## 3. La herramienta

`scripts/measure_action_record_map.py` scripta normales a varias distancias
(cada distancia y botón da una acción diferente: la de cerca y la de lejos) y
recoge, de cada golpe, la acción del atacante y el registro que el guest usó.
Luego los compara con la tabla estática.

```bash
python3 scripts/measure_action_record_map.py --character ralf
python3 scripts/measure_action_record_map.py --all --jobs 3
```

La cobertura es la que dan los golpes que conectan: con los normales a
distintas distancias salen la acción de cerca y la de lejos de cada botón. Los
especiales (los motions) no se cubren todavía, porque a distancia de normal no
llegan: para eso hay que acercarse más o cambiar el guion.

## 4. Lo que implica para el visor

> **Actualización (22-oct-2026, tarde)**: el `dmg · stun` del visor ya **no**
> es la aproximación de la Sec17. El registro sale del **byte 0 de la caja de
> ataque del Sec10** (por hitbox, no por acción), ver
> [`hitbox-damage-record-2026-10-22.md`](hitbox-damage-record-2026-10-22.md).
> La tabla de la Sec17 queda como aproximación (columna `sec17_record`) y las
> cuatro divergencias de esta nota quedan explicadas.

El `dmg · stun` del visor es **el dato del registro que la tabla le asigna a
la acción**, y ese registro es el que el juego usaría *si* el mapa fuese el de
la Sec17. Cuando el mapa real difiere (momoko y, por medir, quien más),
el visor enseña un daño y un hitstun que **no son los del juego**.

Hay dos maneras de arreglarlo:

1. **Derivar el mapa real de los ficheros** (interpretando el script de
   acción, que es lo que fija el descriptor): es el frente abierto de Sec4.
2. **Medir el mapa en runtime** y corregir la tabla con lo medido: es lo que
   hace esta herramienta, pero necesita una pasada por acción.

Hasta que se elija una, el `dmg · stun` del visor hay que leerlo como
"el daño que el registro de la acción *sugiere*", no como el medido.

**El arreglo de fondo resultó ser el hitbox, no el script de acción (Sec4)**
(corrección del 22-oct-2026 por la tarde): el registro de daño es el **byte 0
de la caja de ataque** del Sec10, y el opcode **A01C** del script escribe en
`object + 0x442` otra cosa (en las 444 acciones donde ambos discrepan, la
Seg17 coincide con la caja 444/444 y con el A01C 0/444). Ver
[`hitbox-damage-record-2026-10-22.md`](hitbox-damage-record-2026-10-22.md) y
[`sec4-parse-and-a01c-2026-10-22.md`](sec4-parse-and-a01c-2026-10-22.md) (que
cierra el parseo estático del Sec4 y la tabla de operandos por opcode).

## 5. Nota de método

Todo es del **recomp**. La comparación usa el evento de la sonda (que trae el
registro que el guest usó) contra el valor estático de la Sec17.
