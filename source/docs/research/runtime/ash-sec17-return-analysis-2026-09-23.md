# Sec17: correlación runtime de retornos — 2026-09-23

La captura [`ash-sec17-return-slot2-2026-09-23.json`](ash-sec17-return-slot2-2026-09-23.json)
colocó un breakpoint temporal en el `PR` de cada entrada al lector
`0x8C0BD116`. Esto permite comparar el byte firmado devuelto en `r0` con las
filas del `0004_0000.UNI`, en lugar de inferirlo sólo desde la geometría.

## Correlaciones confirmadas

Para todas las entradas de esta ventana se observó `r4=0x100`, `r5=0` y
`r6=0`. El registro `r3` separa las dos rutas que el lector usa para este
objeto:

| modo observado (`r3`) | fila UNI comparada | `r7` | retorno runtime `r0` | byte UNI | resultado |
|---:|---:|---:|---:|---:|---|
| `0` | `Sec17 + 0x18` | `0x10e` | `0x04` | `0x04` | confirmado |
| `0` | `Sec17 + 0x18` | `0x73` | `-120` (`0xffffff88`) | `0x88` (`-120`) | confirmado |
| `1` | `Sec17 + 0x53c` | `0x10e` | `0x3e` | `0x3e` | confirmado |
| `1` | `Sec17 + 0x53c` | `0x73` | `0x08` | `0x08` | confirmado |
| `1` | `Sec17 + 0x53c` | `0x62` | `0x13` | `0x13` | confirmado |
| `0` | `Sec17 + 0x18` | `0x62` | `-88` (`0xffffffa8`) | `0xa8` (`-88`) | confirmado |

La fila `0x18` es la primera subfila del primer span principal y `0x53c` es
la primera subfila del segundo span principal. Los offsets se expresan dentro
de la sección 17 de Ash. La igualdad de cuatro lecturas independientes
confirma que `r7` funciona como desplazamiento de byte en esta ruta y que
`r3` selecciona la familia de fila observada; no es necesario suponer que
`r7` sea un `actionID`.

## Alcance y límites

Esto cierra la decodificación runtime de dos filas y cinco offsets para
`selector=0` y `subíndice=0`. No prueba aún el significado de gameplay de los
bytes ni las otras filas/variantes del lector. Los valores se mantienen como bytes de
Sec17: la función los consume como signed-byte según Ghidra, por lo que un
valor mayor que `0x7f` debe interpretarse con signo sólo cuando una captura
lo demuestre en esa ruta.
