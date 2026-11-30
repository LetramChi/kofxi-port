# Callers runtime del clasificador de contexto (slot 4, 2026-09-23)

La sonda integrada se amplió para conservar `PR` (`r17`) en cada entrada de
los callers de contexto. Esto permite identificar la instrucción inmediatamente
posterior al `jsr` en el desensamblado SH-4.

## Resultado

En una captura breve del slot 4 se observaron estos return addresses:

| Entrada | `PR` | Veces | Call instruction (`PR-4`) |
|---|---:|---:|---:|
| `uni_descriptor_context_resolve` (`0x8C0B6440`) | `0x8C078A40` | 5 | `0x8C078A3C` |
|  | `0x8C078A40` | 3 | `0x8C078A3C` |
|  | `0x8C078C34` | 1 | `0x8C078C30` |
| `uni_descriptor_context_classify` (`0x8C0B6388`) | `0x8C07DA8A` | 2 | `0x8C07DA86` |
|  | `0x8C06E6D8` | 2 | `0x8C06E6D4` |

La fila repetida de `0x8C078A40` suma ocho observaciones; la tabla conserva
las dos agrupaciones de la captura original (5 y 3) aunque comparten la misma
instrucción de retorno. El getter Sec3 mantuvo sus returns conocidos
`0x8C0B647C`/`0x8C0B63BE`.

## Lectura estática

- `0x8C078A3C` es un `jsr` de una función que comienza en `0x8C0789EC` y
  pasa `(object, 0, 0)` al resolvedor de contexto.
- `0x8C078C30` es un `jsr` dentro de la función que comienza en `0x8C078BEA`;
  pasa `(object, 1, 0)` al mismo resolvedor. Esto demuestra que el segundo
  argumento no está fijo a cero en toda la familia.
- `0x8C07DA86` es el `jsr` desde la función que comienza en `0x8C07DA5A` y
  conserva `r4..r7` como argumentos de la clasificación.
- `0x8C06E6D4` es el `jsr` desde la función grande que comienza en
  `0x8C06E348`; su resultado se guarda en un byte local y se usa para gates
  de estado antes de continuar.

Estos callers explican los hits del clasificador/resolvedor observados en los
probes anteriores: no proceden del `uni_runtime_update_dispatch` de
`0x8C0B9234` ni de `uni_sec1_event_builder` (`0x8C0BB05C`) durante los estados
probados. Por tanto, el nombre “clasificador de contexto” queda reforzado,
pero la relación de estos callers con la agenda Sec1 sigue abierta.

La extracción completa de máscaras y offsets quedó en [el análisis estático de
callers](../animation/uni-context-callers-static-2026-09-23.md).

## Límite

`PR` identifica el call-site, no nombra la función ni demuestra todavía qué
campos del objeto se modifican después. La siguiente revisión de Ghidra debe
crear nombres para `0x8C0789EC`, `0x8C078BEA`, `0x8C07DA5A` y `0x8C06E348`, y
seguir sus resultados hasta el consumidor de estado. No se promueve ninguno a
“Sec1 builder” sin un xref/call-chain adicional.
