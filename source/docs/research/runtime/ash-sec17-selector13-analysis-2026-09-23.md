# Sec17: variante de selector runtime — 2026-09-23

La captura [`ash-sec17-return-slot4-2026-09-23.json`](ash-sec17-return-slot4-2026-09-23.json)
repitió la sonda de retornos usando el estado guardado 4. En esta sesión el
lector recibió `r5=0x0d` y `r6=0`, frente a `r5=0` en el estado guardado 2.

Los retornos siguen coincidiendo con las mismas dos filas de Ash:

| modo (`r3`) | `r7` | retorno `r0` | byte de la fila | fila |
|---:|---:|---:|---:|---:|
| `0` | `0x10e` | `0x04` | `0x04` | `Sec17 + 0x18` |
| `1` | `0x10e` | `0x3e` | `0x3e` | `Sec17 + 0x53c` |
| `0` | `0x82` | `0x28` | `0x28` | `Sec17 + 0x18` |
| `1` | `0x82` | `0x0e` | `0x0e` | `Sec17 + 0x53c` |

La evidencia confirma una segunda selección runtime (`selector=0x0d`) sin
cambiar la geometría de fila en esta ruta. El valor `r5` debe pasar por el
remapeo/tabla de descriptores; no se interpreta como offset directo dentro de
la sección 17. `r6=0` permanece constante en esta sesión, por lo que todavía
no se ha cubierto un subíndice de fila distinto.

Esto amplía la cobertura del lector, pero no asigna todavía nombres de
gameplay a los bytes ni demuestra que el selector 13 represente otro
personaje: ambos puntos requieren una captura con descriptor/objeto conocido.
