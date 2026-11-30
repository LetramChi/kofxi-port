# Consumidores históricos y evidencia dinámica de Sec3

Cruce histórico de `0x8C0BCF20` con la tabla de offsets de Sec3. Ghidra lo clasifica actualmente como ruta de parámetros runtime; el getter directo es `0x8C0BCA26` y las aristas positivas se documentan por separado.
El índice 12 se conserva aunque el corpus lo representa como el centinela `0xFFFF`.

## Getter directo del descriptor

`0x8C0BCA26` remapea el selector con `0x8C35B058`, usa filas de `0x98` bytes en `0x8C35B1FC` y carga `descriptor+0x24`. La captura de Ash confirmó la lectura en `0x8C0BCA44` sobre `0x8C35B32C`.

## Llamadas directas

| Call site | Índice pasado en `r5` | Operación observada | Evidencia local |
|---|---:|---|---|
| `0x8C0BCFA4` | 1 | lee u16 en base + 2*r6 y devuelve byte alto/bajo según flags | `8C0BCF9E: mov #1,r5` |
| `0x8C0BD00E` | 0 | selecciona registro base + 18*r6 y despacha campos byte | `8C0BD008: mov #0,r5` |
| `0x8C0BD294` | 11 | lee el primer u16 del payload devuelto | `8C0BD28E: mov #11,r5` |
| `0x8C0BD33A` | 3 | devuelve base + 6*r6 | `8C0BD334: mov #3,r5` |
| `0x8C0BD366` | 4 | devuelve base + 6*r6 | `8C0BD360: mov #4,r5` |
| `0x8C0BD3FA` | 7 | conserva puntero y luego recorre words u16 | `8C0BD3F4: mov #7,r5` |
| `0x8C0BD40E` | 8 | conserva puntero y luego recorre words u16 | `8C0BD408: mov #8,r5` |
| `0x8C0BD422` | 9 | conserva puntero y luego recorre words u16 | `8C0BD41C: mov #9,r5` |
| `0x8C0BD436` | 10 | conserva puntero y luego recorre words u16 | `8C0BD430: mov #10,r5` |
| `0x8C0BD680` | 12 | lee límite u16 y copia cinco words del registro acotado | `8C0BD67A: mov #12,r5` |
| `0x8C0BD72C` | 12 | lee el primer u16 del registro acotado | `8C0BD726: mov #12,r5` |

Índices resueltos por llamadas directas: **[0, 1, 3, 4, 7, 8, 9, 10, 11, 12]**.
Índices 0–12 sin llamada directa observada: **[2, 5, 6]**.

## Callers indirectos confirmados por Ghidra

| Índice | Caller | Operación | Evidencia |
|---:|---|---|---|
| 2 | `0x8C0A5A80` | resuelve el registro de tres words y aplica selección/signo/escala para transformar parámetros | Ghidra decompilation of caller; combat_get_parameter_record(param_1, 2) |
| 5 | `0x8C07FF10` | selecciona una de cuatro palabras del registro según flags y compara el umbral contra un valor runtime | Ghidra decompilation of caller; combat_get_parameter_record(object_selector, 5) |
| 6 | `0x8C0CF05C` | lee una tabla de bytes por selector, con fallback a una tabla local | Ghidra decompilation of caller; combat_get_parameter_record(param_1, 6) |
Índices con evidencia directa o Ghidra: **[0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]**.
Índices 0–12 sin evidencia directa ni Ghidra: **[]**.

## Evidencia dinámica

En Ash, Sec3[2] en `0x8CD2FD72` produjo 14 lecturas en `0x8C0A5AD8`, dentro de `0x8C0A5A80`; Sec3[3] en `0x8CD2FD78` fue leída 36 veces por `0x8C0835A0`; Sec3[4] en `0x8CD2FDA8` fue leída 4 veces por `0x8C07D436`; Sec3[5]/[6] en `0x8CD2FE08`/`0x8CD2FE10` produjeron 20 lecturas cada una en `0x8C07FFA6`/`0x8C0CF09E`.
La evidencia es positiva para Sec3[0] y [2–6] en Ash; no convierte el helper en getter general de Sec3. Los controles [1] y [7–11] produjeron cero hits con cobertura completa en los slots 2/3 observados.
La captura de callers indirectos (`ash-sec3-context-entries-slot2-2026-09-23.json`) añadió una prueba más fuerte para Sec3[0]: `0x8C0B6388` llamó al getter y pasó `r5=0`, mientras Ghidra muestra que ese `r5` indexa el directorio Sec3. El segundo caller `0x8C0B6440` también llegó al getter, pero su subíndice se deriva de una tabla por objeto y sus argumentos se conservan sin renombrarlos.
La sonda separada de entradas de consumidores (`ash-sec3-consumer-entries-slot2-2026-09-23.json`) alcanzó `0x8C0BD39E`, pero Ghidra confirma que esa función usa `0x8C0BCF20` y por sí sola no prueba consumo de Sec3.
Dos capturas de callers indirectos ampliaron el control: slot 2 con transición y slot 4 con tag-out. En ambos, el clasificador `0x8C0B6388` sólo indexó Sec3[0] (`r5=0`); el tag produjo más eventos, pero no alcanzó Sec3[1] ni [7–12]. El slot 4 usó selector `0xD`, útil para separar selector de personaje de subíndice de payload.
El control KO de slot 4 (`ash-sec3-context-ko-slot4-2026-09-23.json`) escribió y verificó `01 00 01 00` en `0x8C27CEA0`, pero la acción `ko-close-lk` produjo cero eventos nuevos en los tres breakpoints. Es un negativo acotado: no prueba ausencia global de UNI en victoria.
La sonda de victoria forzada (`ash-win-sec3-slot2-2026-09-23.json`) confirmó `health=1 → 0`, `visibleHealth=0` y `actionID=0` después de la escritura; en 10 s hubo 30 pares resolver/getter Sec3 con selectores 0/1, cero `DECORD` y ningún subíndice distinto de `0/0xFFFFFFFF`. Esto confirma actividad de contexto alrededor del estado forzado, pero no una ruta de recurso o una entrada Sec3 de victoria.

## Tamaños por índice

| Índice | Distribución de tamaños (bytes) |
|---:|---|
| 0 | `{'1152': 41}` |
| 1 | `{'24': 41}` |
| 2 | `{'6': 41}` |
| 3 | `{'48': 41}` |
| 4 | `{'96': 41}` |
| 5 | `{'8': 41}` |
| 6 | `{'1': 1, '16': 40}` |
| 7 | `{'4': 7, '5': 1, '6': 11, '8': 9, '10': 2, '12': 5, '16': 1, '18': 1, '28': 1, '30': 1, '32': 1, '34': 1}` |
| 8 | `{'4': 39, '8': 2}` |
| 9 | `{'4': 30, '6': 7, '8': 3, '10': 1}` |
| 10 | `{'4': 40, '6': 1}` |
| 11 | `{'6': 2, '8': 6, '10': 3, '12': 6, '14': 9, '16': 7, '18': 2, '22': 1, '24': 1, '30': 2, '32': 1, '34': 1}` |
| 12 | `{}` |

## Lectura

El getter común permite afirmar qué índices tienen callers directos en el ejecutable examinado. La ausencia de una llamada directa no demuestra que el índice sea inútil: puede llegar por tablas, saltos indirectos u otra imagen.
El índice 4 tiene 96 bytes en los archivos compatibles y coincide con 16 registros de 6 bytes; los índices 0, 1, 3, 7–11 tienen payloads de tamaños distintos y requieren consumidores propios.

## Límite

El getter directo 0x8C0BCA26 lee descriptor+0x24 con stride 0x98; la asociación de cada subtabla con una acción sigue abierta. La proximidad de mov #N,r5 al bsr es evidencia estática local, no una prueba de alcanzabilidad runtime. Las aristas dinámicas [0] y [2–6] son positivas sólo para Ash y sus ventanas observadas; no generalizan a los demás índices. El nuevo probe confirma Sec3[0] por el caller 0x8C0B6388, pero los índices [1] y [7–12] aún no fueron alcanzados.
