# Sec18: registros globales de objetos en runtime

Fecha: 2026-09-23.

## Captura

Se ejecutó:

```sh
python3 scripts/probe_sec18_runtime.py \
  --slot 2 --chain-only --watch-registries --transition-input \
  --settle 6 --window 0.35 --gdb-port 3281 --quiet \
  --json-output /tmp/sec18_registries_slot2.json
```

La nueva opción `--watch-registries` lee, después de cada acción, las dos
tablas estáticas identificadas en Ghidra:

```text
selected = 0x8C27CBF8 + 0x1F8 * grupo
slots    = 0x8C27CC0C + 0x1F8 * grupo + 4 * slot
payload  = dword(record + 0x10)
```

Sólo se desreferencian punteros dentro de la RAM SH-4. Para cada payload se
guardan `+0xDC`, `+0xEA`, `+0xF7`, `+0x208` y `+0x250`.

## Resultado positivo

La tabla no es hipotética: en runtime aparecen registros y payloads válidos.
En las doce instantáneas obtenidas permanecieron estables y el puntero
seleccionado coincide con el slot 0 de cada grupo.

| grupo | registro seleccionado | payload seleccionado | descriptor `+0xDC` | `+0xEA` |
|---:|---:|---:|---:|---:|
| 0 | `0x8C1905D0` | `0x8C196D3C` | `0x100` | `0x00` |
| 1 | `0x8C190840` | `0x8C19978C` | `0x105` | `0x01` |

Los slots adicionales observados fueron:

| grupo | slot | registro | payload | descriptor `+0xDC` | `+0xEA` |
|---:|---:|---:|---:|---:|---:|
| 0 | 1 | `0x8C19066C` | `0x8C197B40` | `0x110` | `0x01` |
| 0 | 2 | `0x8C190708` | `0x8C198944` | `0x120` | `0x02` |
| 1 | 1 | `0x8C1908DC` | `0x8C19A590` | `0x115` | `0x02` |
| 1 | 2 | `0x8C190978` | `0x8C19B394` | `0x125` | `0x06` |

Todos los cursores `+0x208` y `+0x250` estaban en cero durante esta ruta.
Esto explica por qué leer sólo las estructuras base de P1/P2 no bastaba para
identificar el registro: ahora se demuestra que esas estructuras son los
payloads de los registros globales, pero el cursor Sec18 todavía no está
activo en esta escena.

## Qué queda demostrado

1. `CBF8` y `CC0C` contienen registros vivos, con stride `0x1F8`, y no son
   únicamente direcciones derivadas del análisis estático.
2. `record + 0x10` apunta a los mismos bloques que aparecen en la tabla de
   jugadores; por ejemplo, grupo 0/slot 0 llega a `0x8C196D3C`.
3. El descriptor runtime confirma la codificación esperada: grupo 0 usa
   `0x100/0x110/0x120` y grupo 1 `0x105/0x115/0x125`.
4. La captura no alcanzó `0x8C0E24E4` ni produjo una lectura Sec18 positiva.
   Por tanto todavía no se puede afirmar qué evento llena `+0x208`, ni qué
   registro de ocho bytes consume en una escena activa.

## Próximo experimento

Repetir el mismo snapshot mientras se fuerza una ruta que sí llame a
`0x8C074588`/`0x8C0E24E4`, manteniendo breakpoints en ambos puntos y anotando
el `r4` de entrada. La comparación decisiva será:

```text
r4 en 0x8C0E24E4 == payload seleccionado o payload de otro slot
```

Después, si aparece un `+0x208` no nulo, se puede resolver el registro Sec18
con `0x8C0BCD48` y asociar su byte bajo/alto con el cue concreto.

## Control upstream en estados no-combate

Se amplió `scripts/probe_sec18_runtime.py` con `--watch-object-upstream`, que
instala breakpoints en `0x8C0744E0`, `0x8C074502` y `0x8C074588`. Las corridas
sobre los estados de menú/atracción `slot 0` y `slot 1`, con navegación de
transición y `--watch-object-chain`, no alcanzaron ninguno de esos callers ni
`0x8C0E24E4`. En esos estados los registros `CBF8/CC0C` permanecieron en cero.

Este control separa dos casos: la ruta no está presente en esa escena, y una
ruta presente cuyo objeto sea rechazado más adelante. El resultado favorece
el primero para menú/atracción; no reemplaza una captura de combate o de
transición de ronda.
