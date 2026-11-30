# Ash: control de escrituras de los gates de contexto

Fecha: 2026-09-23  
Archivo: `0004_0000.UNI`  
Captura: slot 4, transición de menú, 32 stops de watchpoint

## Pregunta

Las auditorías estáticas localizaron dos rutas que clasifican el contexto y
pueden consultar o modificar campos del objeto de jugador:

- `0x8C07DA5A`, que consulta `object+0x49C` después de clasificar el contexto.
- `0x8C06E348`, que usa el resultado del clasificador para modificar bits de
  `object+0x490`.

La prueba vigila escrituras de cuatro bytes en `+0x490` y `+0x49C` de ambos
objetos para separar una mutación real de una lectura o normalización general.

## Resultado reproducible

La sonda `scripts/probe_sec3_context_entries.py --watch-context-gates` produjo
32 eventos durante la secuencia de transición. Cada acción generó dos stops y
todos los stops ocurrieron en el mismo PC:

```text
0x8C0768EA
```

Los valores observados antes y después de cada instrucción fueron constantes:

| Campo | Antes | Después |
|---|---:|---:|
| P1 `object+0x490` | `0x00000000` | `0x00000000` |
| P1 `object+0x49C` | `0x00000800` | `0x00000800` |
| P2 `object+0x490` | `0x00000000` | `0x00000000` |
| P2 `object+0x49C` | `0x00000800` | `0x00000800` |

La captura raw está en `/tmp/context_gates_slot4.json` y la ejecución se hizo
con una sola instancia integrada de Flycast.

## Interpretación estática

El PC observado pertenece a la rutina que comienza en `0x8C076870`. En
`0x8C0768EA` se ejecuta, usando la base de imagen `0x8C00FF00`:

```c
object[0x49C] = object[0x49C] & 0xFBFFFFFF;
```

Por tanto, el watchpoint no alcanzó una escritura producida por el clasificador
de contexto. Sólo encontró un normalizador genérico que limpia los bits 26/27
de `+0x49C`; en esta captura esos bits ya estaban limpios. No hay evidencia de
una transición de `+0x490`, ni de una modificación de gates asociada a las
acciones de menú observadas.

## Conclusión y límite

Este resultado es un control negativo útil: mirar únicamente los campos no
basta para identificar al consumidor del contexto, porque una rutina común
puede escribir uno de ellos en cada actualización. No demuestra que la ruta de
`0x8C06E348` sea inactiva; la secuencia usada no ejecutó una acción de combate
o una transición que provocara ese caso.

El siguiente experimento debe apuntar al call-site de `0x8C06E348` y a su
instrucción de escritura de `+0x490`, usando una acción sostenida en combate o
un estado conocido que cambie de clase. La sonda actual queda como herramienta
de control y no promueve ningún gate a semántica confirmada.

## Seguimiento: ruta exacta en slot 2

La sonda se amplió con breakpoints en el `jsr` del clasificador (`0x8C06E6D4`),
la instrucción posterior que conserva su retorno (`0x8C06E6D8`) y las dos
instrucciones de store (`0x8C06E708` y `0x8C06E71A`). La captura limpia de
combate/KO produjo nueve eventos de la ruta:

| Acción | `actionID` (`r6`) | retorno | store | objeto |
|---|---:|---:|---|---|
| back | `0x01` | `0x00` | limpia bit `0x02` | `0x8C196D3C` (P1) |
| jump | `0x04` | `0x00` | limpia bit `0x02` | `0x8C196D3C` (P1) |
| close-LP | `0x00` | `0x00` | limpia bit `0x02` | `0x8C196D3C` (P1) |

En cada store, `object+0x490` fue `0x00000000` antes y después. El PC de
escritura observado fue `0x8C06E708`; `0x8C06E71A`, que pondría el bit para las
clases `0x20..0x60`, no apareció. Esto confirma dinámicamente la ruta estática
`0x8C06E348 → context_classify → gate +0x490`, pero sólo para la clase `0x00`
en esta captura. El JSON transitorio es
`/tmp/context_gate_route_slot2_ko_result.json`.

El KO fue un disparador de estado y no prueba una animación de combate
completa; por eso no se usa para afirmar que las clases altas sean inalcanzables.
La siguiente captura debe conservar un golpe/especial real con ambos jugadores
activos y registrar la misma pareja `classifier_result → store`.

## Seguimiento: primera clase alta con inputs de combate

La sonda añadió `--combat-inputs`, que ejecuta normales de pie/agachados,
salto y command normals dentro de la misma sesión. En la captura de slot 2
apareció una segunda rama:

| PC | clase observada | argumento | objeto | gate antes | gate después |
|---|---:|---:|---|---:|---:|
| `0x8C06E6D8` | `0x20` | `0x59` | `0x8C196D3C` (P1) | `0x00000001` | `0x00000001` |
| `0x8C06E71A` | — | `0x59` | `0x8C196D3C` (P1) | `0x00000001` | `0x00000003` |

La segunda fila es el store `or #2` de la rama para clases `0x20..0x60`.
Así quedan demostradas las dos operaciones previstas por Ghidra:

```c
class == 0x00 || class == 0x10: object[0x490] &= ~2;
class == 0x20 .. 0x60:          object[0x490] |=  2;
```

La captura también conservó la rama de limpieza para clases `0x00`. El JSON
está en `/tmp/context_gate_route_slot2_combat.json`. Las etiquetas de acción
son ventanas de input: el stop del store puede aparecer en la siguiente
etiqueta porque el emulador sigue ejecutando entre pulsos. La relación fuerte
es el PC, el argumento `0x59`, el puntero de objeto y la transición del gate.

Esto cierra el consumidor de `+0x490` y su decisión de bit para las clases
observadas. Sigue abierto qué estados producen cada clase y si `0x40/0x50/0x60`
tienen diferencias relevantes en `+0x49C`.

La repetición con lectura directa de ambos campos mantuvo `object+0x49C` en
`0x00000800` antes y después tanto para la clase `0x00` como para la clase
`0x20`. La transición observada es, por tanto, específica de `+0x490` en esta
ruta; no hay base para atribuir a `+0x49C` el cambio de clase sin otra captura.
