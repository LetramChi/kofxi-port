# Sec17: lector y rutas confirmadas en Ghidra — 2026-09-23

Esta nota separa lo que el ejecutable demuestra de los nombres de gameplay que
todavía no se pueden asignar a los registros de Sec17.

## Cadena de direccionamiento

Ghidra confirma la siguiente cadena para el descriptor de personaje:

```text
Character Descriptor +0x38
  └─ 0x8C0BC748  uni_sec17_get_row_base(selector)
       ├─ remap: tabla de bytes 0x8C35B058
       ├─ stride de descriptor: 0x98
       └─ tabla de bases: 0x8C35B230
            └─ 0x8C0BD2BA  uni_sec17_get_row(base, subíndice)
                 └─ base + u16(base + 2*subíndice)
                      └─ registro/payload seleccionado
```

`0x8C0BD2BA` devuelve cero si la base seleccionada es nula. Por tanto, la
fórmula de dos niveles está confirmada estáticamente y no es una inferencia
por similitud con Sec1/Sec2.

## Lector común

`0x8C0BD116` consume la fila seleccionada con dos familias de rutas:

| modo | condición de descriptor | fila usada | resultado |
|---:|---|---|---|
| 0 | flags del descriptor permiten ruta directa | `get_row(param_2, 0)` | byte signed en `row[param_4]` |
| 0 | ruta alternativa | `get_row(param_2, 1)` | byte signed en `row + param_4` |
| 1 | flags permiten ruta directa | `get_row(param_2, 2)` | byte signed en `row[param_4]` |
| 1 | ruta alternativa | `get_row(param_2, 3)` | byte signed en `row + param_4` |

En las rutas directas, si el puntero de la subfila coincide con el sentinel
configurado, el lector sustituye la subfila por la primera entrada de la tabla
anidada. En las rutas alternativas, el resolvedor retorna cero y el lector
devuelve cero cuando faltan los datos. Esto explica por qué la ausencia de una
subtabla no implica necesariamente un crash ni una entrada válida.

El resultado no es un `u16` ni un índice de animación: el decompilador muestra
una lectura de byte y conversión signed. El tamaño exacto y el significado de
cada fila siguen dependiendo del `param_4` que entregue el caller.

## Consumidor observado

`0x8C06EAE4` llama al lector en una rutina que prepara estado de combate.
La lectura en modo 1 devuelve un byte signed que se usa como selector para dos
campos de una tabla de parámetros externa (`0x0A` y `0x0C`). Luego la lectura
en modo 0 devuelve flags: `bit 0x01` activa un estado, `bit 0x02` activa otro
efecto, `bit 0x08` decide una bandera adicional y `bit 0x20` participa en una
transición de estado; los bits altos también se reducen a un valor pequeño de
estado. La misma rutina lee el campo externo `0x0E` y lo acumula multiplicado
por 100.

Esto demuestra la ruta:

```text
Character Descriptor +0x38
  → Sec17 nested row
  → signed byte / flags
  → selector y estado de combate
  → parámetros externos y acumulador de efecto
```

La captura estática demuestra que Sec17 participa en esa preparación, pero no
permite llamar a ningún byte `daño`, `stun`, `guardia` o `cancel` sin una
comparación runtime controlada. La función quedó nombrada en Ghidra como
`uni_sec17_apply_combat_state`.

### Argumentos concretos del caller

Los dos call sites dentro de `uni_sec17_apply_combat_state` pasan la misma
estructura de objeto y sólo cambian `mode`:

```text
uni_sec17_read_signed_byte(
    object + 0xDC,   // flags/base del descriptor usado por el lector
    object + 0xEA,   // selector de descriptor/slot
    object + 0xF7,   // subíndice de fila, byte
    object + 0xEC,   // desplazamiento de byte; actionID en esta estructura
    mode             // 1 primero, 0 después
)
```

Los offsets salen de los pools literales `0x8C06ECE8–0x8C06ECEF` y de las
cargas inmediatamente anteriores a `0x8C06EC4A`/`0x8C06ECAE`. Esto demuestra
que Sec17 se consulta en una ruta parametrizada por el estado y el actionID
del objeto, aunque todavía falta capturar qué valores concretos selecciona
cada acción en una pelea.

La captura de Ash ya había demostrado los dos niveles de memoria: lectura del
offset en `Sec17_base + 0`/`+8` y lectura posterior del registro en
`Sec17_base + 8`, con PCs `0x8C0BD2E6` y `0x8C0BD166`. Esta nota añade la forma
completa del lector y sus cuatro modos; no cambia el alcance de aquella
evidencia dinámica.

## Estado

- **Confirmado:** getter, remapeo, stride `0x98`, tabla anidada, fórmula de
  offsets, cuatro rutas, tipo de lectura signed-byte y consumidor de estado
  `uni_sec17_apply_combat_state`.
- **Pendiente:** qué selector/subíndice corresponde a cada acción, límites de
  cada registro en todas las variantes y significado de gameplay de los bytes.
- **No promovido:** nombres de daño, hitstun, blockstun, cancel o animación.

## Captura runtime de argumentos — 2026-09-23

La sonda reproducible
[`probe_sec17_runtime.py`](../../../scripts/probe_sec17_runtime.py) colocó
breakpoints en `0x8C06EAE4` y `0x8C0BD116` durante una sesión de Ash con
transiciones de menú, movimiento y ataques. El resultado completo está en
[`ash-sec17-runtime-slot2-2026-09-23.json`](../runtime/ash-sec17-runtime-slot2-2026-09-23.json).

Resultado: **26 entradas positivas en `0x8C0BD116`** y ninguna parada en
`0x8C06EAE4` durante esta ventana. El lector se activó durante transición,
movimiento, close LK/LP y especiales. Las tuplas observadas fueron:

```text
r4 = 0x100, r5 = 0, r6 = 0,
r7 ∈ {0, 1, 2, 4, 5, 6, 8, 0x0e, 0x17, 0x5f, 0x70, 0x10e}
```

Esto confirma consumo dinámico del lector, pero no confirma todavía que
`r7` sea el `actionID`: los valores no coinciden de forma directa con todos
los IDs de las acciones que se intentaron. Tampoco se observó el caller
nombrado, por lo que los valores en `r4–r7` se conservan como argumentos
crudos y queda abierta la identificación del entry/call-site exacto que
alimenta la ruta. La captura no promueve ningún byte a daño, stun, guardia o
cancelación.

Una segunda corrida añadió breakpoints en los dos puntos estáticos
`0x8C06EC4A` y `0x8C06ECAE`, documentados como call-sites de los dos modos.
El lector volvió a activarse, pero ninguno de esos dos puntos ni
`0x8C06EAE4` produjo una parada. En esta corrida, la acción etiquetada
`close-lk` entregó `r7=0x5c`, compatible con el ID de acción observado para
esa transición; se mantiene como **candidato** porque todavía no tenemos el
retorno del lector ni la ruta de llamada exacta. La captura está en
[`ash-sec17-callsite-slot2-2026-09-23.json`](../runtime/ash-sec17-callsite-slot2-2026-09-23.json).

La corrida final añadió breakpoints temporales en el `PR` de retorno y
confirmó la correlación byte a byte para dos filas y cinco offsets. El
análisis detallado está en
[`ash-sec17-return-analysis-2026-09-23.md`](../runtime/ash-sec17-return-analysis-2026-09-23.md).
En esta ruta, `r3` queda confirmado como selector de modo observado (`0` para
la fila `0x18`, `1` para la fila `0x53c`), mientras `r7` queda confirmado como
desplazamiento dentro de la fila, no como `actionID`.

La misma prueba en el estado guardado 4 observó `r5=0x0d` y reprodujo los
mismos cuatro retornos para `r7=0x10e` y `0x82`. Esto confirma una variante del
selector a través del remapeo sin promoverlo a personaje o archivo; el
detalle está en [`ash-sec17-selector13-analysis-2026-09-23.md`](../runtime/ash-sec17-selector13-analysis-2026-09-23.md).

El estado guardado 3 añadió `r5=0x18`, volvió a reproducir los retornos y
mantuvo `r6=0`; se conserva como control negativo en
[`ash-sec17-selector18-analysis-2026-09-23.md`](../runtime/ash-sec17-selector18-analysis-2026-09-23.md).
