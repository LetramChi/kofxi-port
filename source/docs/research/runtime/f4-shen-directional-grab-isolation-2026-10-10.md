# F4: aislar la secuencia de Shen 177/290/122

## Controles nativos nuevos

Tres escenarios de 240 frames, Shen contra Adelheid, con acercamiento normal
por pad (70 frames caminando) y ningún parche de posiciones o recursos:

| Entrada de Shen | Resultado | Adelheid |
|---|---|---|
| Adelante + C del juego (`right+b`) | Acción 176 | 413, pierde 18 en +152 |
| Izquierda + D del juego (`left+y`) | Acción 177 | 414, pierde 18 en +152 |
| Segunda entrada y respuesta C+D de P2 en +109..111 | Misma acción 177 | Mismo resultado, pierde 18 |

Las acciones se muestrean desde +108. La secuencia de la víctima sigue
413/414 → 366 → 298 → 0. En estos controles Shen no pasa a 290 ni a 122.
La respuesta ensayada no alteró el resultado; no demuestra que no exista
una defensa válida con otro timing/input.

Evidencia con hashes y transiciones:
`f4-shen-directional-grab-isolation-2026-10-10.json`. Escenarios versionados:
`shen-close-c-adelheid.toml`, `shen-left-d-adelheid.toml` y
`shen-left-d-adelheid-response.toml`.

## Diferencia con Arcade

El input Arcade 0x240 corresponde a izquierda + Dreamcast Y (D del juego).
Esta entrada basta para producir 177 y la respuesta 414 en el control.
Sin embargo, Arcade cambia Shen a 290 dos frames después y posteriormente
a 122; el control permanece en 177 hasta completar su secuencia.

Por ello, acción 177 por sí sola no identifica un command grab con motion
ni acredita los dos impactos o su supercancel. Hace falta recuperar las
condiciones que explican 290: estado previo y respuesta del rival, contexto
del actor y ramas del resolver. La terminología del jugador queda como
referencia del caso, no como identificación confirmada desde estos controles.

Estos controles son SH-4 solamente. No cierran la equivalencia C de la
ruta Arcade ni permiten atribuir su daño al agarre o al super. El siguiente
paso es estudiar el cambio 177→290 en el contexto del replay y reproducirlo
antes de ejecutar la comparación completa con C.
