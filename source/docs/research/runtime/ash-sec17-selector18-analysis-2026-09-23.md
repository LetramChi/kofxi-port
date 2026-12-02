# Sec17: tercer selector runtime — 2026-09-23

La captura [`ash-sec17-return-slot3-2026-09-23.json`](ash-sec17-return-slot3-2026-09-23.json)
observó `r5=0x18`, `r6=0` y los modos `r3=0/1`. Los retornos siguen siendo
los mismos bytes ya correlacionados:

| modo (`r3`) | `r7` | retorno `r0` | fila confirmada |
|---:|---:|---:|---:|
| `0` | `0x10e` | `0x04` | `Sec17 + 0x18` |
| `1` | `0x10e` | `0x3e` | `Sec17 + 0x53c` |
| `0` | `0x7f` | `-120` (`0xffffff88`) | `Sec17 + 0x18` |
| `1` | `0x7f` | `0x08` | `Sec17 + 0x53c` |
| `0` | `0x62` | `-88` (`0xffffffa8`) | `Sec17 + 0x18` |
| `1` | `0x62` | `0x13` | `Sec17 + 0x53c` |

El resultado es un control negativo para la búsqueda de subíndices: cambiar
el estado guardado cambia el selector (`0`, `0x0d`, `0x18` en las tres
capturas), pero no activa un `r6` distinto de cero. La fórmula de remapeo y la
selección de fila se comportan de forma consistente; todavía falta provocar
una ruta que seleccione otra subtabla anidada.
