# Contratos de payload de Sec3

Fecha: 2026-09-23

Este documento describe la forma que consume el ejecutable. No asigna nombres
de gameplay ni convierte los valores en `animID` sin una captura de acción.

| Índice | Consumidor | Contrato observado | Estado |
|---:|---|---|---|
| 0 | `0x8C0BCFEE` | registros de `0x12` bytes; `param_3` selecciona lanes byte intercambiados o un `u16` en `+0x0E/+0x10` | Ghidra + runtime |
| 1 | `0x8C0BCF8C` | directorio de `u16`; devuelve byte alto/bajo según flags | Ghidra + runtime |
| 2 | `0x8C0A5A80` | tres `u16`; lee `+0x02/+0x04` y aplica selección, signo y escala | Ghidra + runtime |
| 3 | `0x8C0BD30E` | registros de 6 bytes, modo 0 | runtime |
| 4 | `0x8C0BD30E` | registros de 6 bytes, modo 1 | runtime |
| 5 | `0x8C07FF10` | cuatro `u16`; comparación de umbral dependiente del selector | Ghidra + runtime |
| 6 | `0x8C0CF05C` | tabla de bytes firmados, con fallback local/personaje | Ghidra + runtime |
| 7, 9, 10 | `0x8C0BD39E` | `u16 count` seguido de una lista contada de palabras `u16`; filtros por flags/clase | Ghidra; runtime aún no asignado |
| 8 | `0x8C0BD39E` | `u16 count` seguido de una lista contada de palabras `u16`; filtros por flags/clase | Ghidra + runtime |
| 11 | `0x8C0BD284` | primer `s16` del registro, cero si no existe | Ghidra; runtime no alcanzado |
| 12 | `0x8C0BD718` | primer `s16` del registro; el índice coincide con la entrada centinela del directorio | Ghidra; runtime no alcanzado |

## Evidencia runtime

El getter general es `0x8C0BCA26`: remapea el selector mediante
`0x8C35B058`, usa filas de `0x98` bytes en `0x8C35B1FC` y carga
`descriptor+0x24`. En Ash, el campo fue leído por `0x8C0BCA44` en
`0x8C35B32C`.

Las lecturas de payload confirmadas en `kofxi_2.state` son:

- Sec3[0]: 7 lecturas en `0x8C0BD0C8`, `0x8C0BD0D8` y `0x8C0BD0EE`.
- Sec3[2]: 14 lecturas en `0x8C0A5AD8`.
- Sec3[3]: 36 lecturas en `0x8C0835A0`.
- Sec3[4]: 4 lecturas en `0x8C07D436`.
- Sec3[5]: 20 lecturas en `0x8C07FFA6`.
- Sec3[6]: 20 lecturas en `0x8C0CF09E`.

Sec3[1] y Sec3[7–11] no produjeron lecturas directas con cobertura completa en
las ventanas probadas de los slots 2 y 3. Sin embargo, el breakpoint de la
entrada compartida `0x8C0BD39E` sí se alcanzó dos veces en `kofxi_2.state`
durante la secuencia de arranque/confirmación. En ambas entradas los registros
fueron `r4=1`, `r5=0x100`, `r6=0`, `r7=0`. Como `0x8C0BD39E` sirve para
Sec3[7], [8], [9] y [10]. El desensamblado guarda el `r4` de entrada y
convierte `r4=0→7`, `r4=1→8`, `r4=2→9` y `r4=3→10` antes de llamar al getter.
Por ello las dos entradas con `r4=1` confirman específicamente Sec3[8].
Sec3[1], [7], [9], [10], [11] y [12] siguen sin entrada runtime asignada. La
ausencia restante es acotada:
las rutas de intro, tag, victoria y otras variantes de escena aún deben
capturarse.

La secuencia de KO controlado de `kofxi_2.state` alcanzó dos veces el
consumidor de Sec3[1], `0x8C0BCF8C`. La primera entrada tuvo
`r4=0x105, r5=1, r6=0, r7=0`; la segunda, `r4=0x105, r5=1, r6=5,
r7=0x100`. El valor `0x105` coincide con el descriptor runtime del objeto P2
observado en los registros globales, pero no se usa para dar nombre de
gameplay al parámetro.

Los datos reproducibles están en `uni-sec3-consumers.json` y en los sidecars
de `docs/research/uni-mapped/`.

## Contrato refinado en Ghidra — 2026-09-23

La exportación directa de `0x8C0BD39E` confirma que el byte de categoría no es
un índice de registro libre: sus cuatro valores válidos seleccionan estas
ramas antes de entrar al getter de parámetros:

| `r4` | subíndice solicitado | tratamiento adicional |
|---:|---:|---|
| `0` | `7` | filtro normal de flags/clase |
| `1` | `8` | filtro normal de flags/clase |
| `2` | `9` | activa la ruta alternativa de máscara/selección |
| `3` | `10` | filtro normal de flags/clase |

La función lee primero una lista contada de `u16`; cada palabra puede estar
condicionada por flags globales, clase del objeto o un selector secundario.
Después de encontrar la primera entrada compatible, calcula el resultado desde
los bits seleccionados. Esto explica por qué observar `r4=1` dos veces sólo
confirma Sec3[8], y por qué prolongar la misma transición no puede revelar
[7], [9] o [10]. El decompilado también muestra que la llamada indirecta al
resolvedor de registros permanece separada del getter directo de
`Character Descriptor+0x24`; no se eleva a una prueba de procedencia UNI sin
una lectura runtime del payload.

El caller `0x8C07F724` prepara esa llamada mediante el literal
`0x8C07FCA4 = 0x8C0BD39E`; en el callsite `0x8C07FC16`, `r4` es la categoría,
`r5` el segundo parámetro, `r6` el desplazamiento y `r7` el modo. La captura
del slot 2 observó `r4=0`, `r5=4`, `r6=0x10E`, `r7=0`, por lo que ya existe
una arista runtime de entrada a la rama Sec3[7].
