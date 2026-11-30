# Fase 1 UNI: auditoría Ghidra de Sec1/Sec3/Sec17

Fecha: 2026-09-23  
Programa: `/ax3201p01.fmem1.dec`  
Objetivo: separar los getters reales de UNI de las tablas de parámetros
runtime que participan después en daño, stun y efectos.

## Resultado principal

La ruta de Sec1 está confirmada con una forma de dos niveles:

```c
descriptor = descriptor_table[slot_selector];
base = descriptor->sec1;
record = base + u16(base + 2 * subindex);
```

En Ghidra:

* `0x8C0BCE5C` obtiene el puntero base por selector de slot.
* `0x8C0BCE94` recibe `(slot_selector, subindex)` y devuelve la entrada
  relativa de Sec1.
* `0x8C07D494` fija los subíndices 0–3 en sus ramas.
* `0x8C07D114` decodifica el registro Sec1 seleccionado.

La ruta de Sec17 también conserva la forma de tabla anidada, pero sus bases
son tablas runtime externas seleccionadas por clasificación:

```c
row_base = runtime_rows[class_table[selector]];
record = row_base + u16(row_base + 2 * row_index);
```

* `0x8C0BC748` selecciona la base de fila.
* `0x8C0BD2BA` resuelve una entrada de la fila.
* `0x8C0BD116` consume el resultado en modos 0/1 y selecciona una de cuatro
  rutas de lectura según flags del objeto.
* `0x8C06EAE4` (`uni_sec17_apply_combat_state`) usa el modo 1 como selector
  de parámetros externos y el modo 0 como flags de estado.
  Sus argumentos estáticos son `object+0xDC`, `object+0xEA`, `object+0xF7` y
  `object+0xEC`; este último corresponde al actionID del objeto.

La ruta directa de Sec3 queda ahora confirmada en Ghidra y runtime:

```c
descriptor = descriptor_table[remap[selector]]; // stride 0x98
sec3 = *(undefined4 *)((byte *)descriptor + 0x24);
```

* `0x8C0BCA26` aplica la tabla de remapeo `0x8C35B058`, multiplica por `0x98`
  y carga el campo `+0x24` desde la tabla de descriptores `0x8C35B1FC`.
* El watchpoint sobre la entrada viva de Ash produjo lecturas en
  `0x8C0BCA44`, la instrucción `mov.l @(r0,r2),r0` dentro de esa función.
* En la captura, `r3=0x98`, `r1=0x8C35B058`, `r2=0x8C35B1FC` y la dirección
  leída fue `0x8C35B32C = descriptor(0x8C35B308) + 0x24`.

## Corrección sobre la etiqueta histórica de Sec3

Los informes anteriores llamaban a `0x8C0BCEE8 → 0x8C0BCF20` “getter de
Sec3”. La decompilación actual de Ghidra muestra una responsabilidad más
precisa:

```c
table = runtime_parameter_tables[class_table[selector]];
record = table + u16(table + 2 * record_index);
```

* `0x8C0BCEE8` selecciona la tabla runtime usando `0x8C35B058` y un stride.
* `0x8C0BCF20` obtiene un registro mediante un directorio de offsets.
* `0x8C0BD30E` obtiene registros de 6 bytes dentro de esa tabla.
* `0x8C0BCF8C` y `0x8C0BCFEE` leen lanes de registros de 18 bytes.

Esto demuestra consumo de parámetros externos, pero no demuestra por sí solo
que la fuente inmediata sea la Sec3 del UNI. La relación indirecta sigue
siendo posible —la tabla puede haber sido poblada durante la carga del
personaje—, pero debe probarse siguiendo su inicialización o con un watchpoint
que muestre una lectura de la dirección de Sec3.

Por ese motivo, `0x8C0BCF20` queda clasificado aquí como
`runtime_parameter_record_getter`, no como getter de Sec3. Los sidecars y
auditorías históricas que usan el nombre antiguo se conservan para no perder
trazabilidad, pero no deben contarse como cierre de Sec3.

## Estado por sección

| Sección | Direccionamiento | Consumo | Semántica |
|---|---|---|---|
| Sec1 | confirmado: descriptor + tabla de offsets | confirmado por `0x8C07D114` | campos parcialmente nombrados |
| Sec3 | estructura de offsets y getter directo `0x8C0BCA26` confirmados | consumo runtime positivo en [0], [2], [3], [4], [5] y [6]; negativos completos acotados en [1] y [7–11] | abierta por semántica de payload |
| Sec17 | tablas runtime y offsets confirmados | `0x8C0BD116` + `0x8C06EAE4` | ruta de status/efecto confirmada; nombres de campos abiertos |

## Próximo experimento

1. Correlacionar el selector de `0x8C0BCA26` con las lecturas de Sec3[0–6]
   durante intro, tag y victoria, además de combate normal.
2. Registrar el PC de cada lectura y el caller inmediato para los índices
   `[1]` y `[7–12]` todavía no observados.
3. Si una lectura de Sec3 precede la población de `0x8C35B21C` o de sus tablas
   derivadas, conservar esa arista como `Sec3 → runtime parameter table`.
4. Separar los consumidores de la tabla de parámetros externa de los
   consumidores directos del descriptor, sin reutilizar `0x8C0BCF20` como
   getter de Sec3.

La ausencia de una lectura positiva no convierte Sec3 en padding: sólo deja
abierta la ruta de consumo hasta encontrar el inicializador correcto.

## Captura de callers indirectos — 2026-09-23

La sonda `scripts/probe_sec3_context_entries.py` puso breakpoints en los dos
callers indirectos y en `0x8C0BCA26`. En el slot 2,
`uni_descriptor_context_classify` (`0x8C0B6388`) llegó dos veces al getter
con `r5=0`; su decompilación usa el resultado del getter como directorio y
lee `directory[r5]`, por lo que esto confirma Sec3[0] en ese estado. El slot 4
repitió el patrón con selector de personaje `0x0D`; incluso el intento de
tag-out sólo produjo `r5=0` en el clasificador.

`uni_descriptor_context_resolve` (`0x8C0B6440`) también llegó al getter, pero
su subíndice se deriva de una tabla asociada al objeto. Sus argumentos crudos
se conservan (`0`, `1`, `2`, `4`, `0x59`, `0x5C`, `0xFFFFFFFF`) sin convertirlos
en índices Sec3. Esto separa dos preguntas: el getter directo sí está en la
ruta de contexto, pero las entradas [1] y [7–12] todavía no han sido
alcanzadas en los estados de combate/tag probados.

Capturas: `docs/research/runtime/ash-sec3-context-entries-slot2-2026-09-23.json`,
`ash-sec3-context-entries-slot4-2026-09-23.json` y
`ash-sec3-context-tag-slot4-2026-09-23.json`.

Como controles de alcance, Order Select (slot 1) y una ventana boot/attract de
25 segundos desde reset no produjeron eventos en ninguno de los tres
breakpoints. Sus capturas son `ash-sec3-context-entries-slot1-order-select-
2026-09-23.json` y `ash-sec3-context-boot-attract-2026-09-23.json`. No se
interpretan como ausencia global: sólo demuestran que esas escenas no pasan
por este caller durante las ventanas probadas.

Se añadió un control de transición a KO en slot 4. La sonda escribió y leyó de
vuelta `01 00 01 00` en `0x8C27CEA0` (vida real/visible del slot 0 de P2) y
después envió un close-LK. Durante la acción `ko-close-lk` no apareció ningún
evento en `0x8C0B6388`, `0x8C0B6440` ni `0x8C0BCA26`; por tanto esta captura no
aporta una ruta nueva de Sec3. Es un control negativo acotado: no prueba que
la transición de victoria no use UNI, sólo que este intento y esta ventana no
la hicieron pasar por estos tres puntos.
La evidencia está en `docs/research/runtime/ash-sec3-context-ko-slot4-
2026-09-23.json`.

### Control de victoria forzada — 2026-09-23

Se ejecutó `scripts/probe_win_runtime.py --force-win` sobre `kofxi_2.state`,
con breakpoints adicionales en los dos callers indirectos y en el getter. La
sonda confirmó que P2 partía con vida `1`, quedó en `0` tanto en vida real como
visible, y conservó `actionID=0` inmediatamente después de la escritura. En
los 10 segundos siguientes hubo 30 eventos de
`uni_descriptor_context_resolve` y 30 del getter, con selectores `0/1` y
argumentos `r5=0/0xFFFFFFFF`; no hubo eventos del clasificador
`0x8C0B6388`, ni cargas `DECORD`, ni una entrada Sec3 nueva. Esto no demuestra
que el juego no tenga una ruta de victoria distinta: el estado forzado no llegó
a la transición normal de combate/recurso dentro de la ventana. La captura es
`docs/research/runtime/ash-win-sec3-slot2-2026-09-23.json`.

La repetición con posición controlada (`P1=0x370`, `P2=0x3A0`) y vida `1`
conservó la escritura verificada, pero tampoco produjo eventos durante
`ko-close-lk`; la captura es
`docs/research/runtime/ash-sec3-context-real-ko-slot2-2026-09-23.json`. Se
mantiene como control de alcance: el input no puede considerarse un golpe
conectado sólo por haber sido enviado.

## Auditoría estática adicional

El barrido de callers se repitió después de corregir las etiquetas históricas:

| Dirección | Rol observado en Ghidra | Callers directos estáticos |
|---|---|---:|
| `0x8C0BCA26` | getter directo de descriptor+0x24 (Sec3) | callers indirectos; confirmado por watchpoint en `0x8C0BCA44` |
| `0x8C0BCE94` | getter confirmado de Sec1 | 5 cargas literales con `jsr` |
| `0x8C0BCE5C` | selector/base de Sec1 | 1 `bsr` |
| `0x8C0BCEE8` | selector de tabla de parámetros runtime | 2 `bsr` |
| `0x8C0BD30E` | helper de registros runtime de 6 bytes | 3 cargas literales con `jsr` |

También se revisaron los getters vecinos de la familia `0x8C0BCxxx`. Los
patrones confirmados son:

* `0x8C0BCA26`: Sec3 directo, campo `+0x24`, remapeo por clase y stride `0x98`.
* `0x8C0BC7F0`: Sec2, base seleccionada y directorio de offsets.
* `0x8C0BC748`: Sec17, selección de fila runtime y offsets anidados.
* `0x8C0BCBC8` → `0x8C0BCD48`: tabla de descriptores runtime de 0x98 bytes,
  consumida por la ruta de Sec18; no es el getter directo de Sec3.
* `0x8C0BCDA8` y `0x8C0BCE14`: otros directorios de offsets consumidos por
  rutinas de tablas externas en `0x8C0E...`.

La consecuencia es concreta: el getter directo ya está aislado; lo que sigue
abierto es qué ramas seleccionan cada subtabla y qué campos de sus payloads
alimentan las animaciones. La auditoría reproducible quedó en
`docs/research/animation/uni-sec1-call-targets.md` y su JSON asociado.

## Validación dinámica parcial — Sec3[0], [2–6]

El 2026-09-23 se ejecutó Flycast con `kofxi_2.state` (Ash/Oswald), se
relocalizaron las secciones desde `player+0x200` y se aislaron watchpoints de
lectura. Sec3[3], en `0x8CD2FD78`, produjo 36 hits en `0x8C0835A0`, después de
la llamada `0x8C08358E` con `param_2=0`. Sec3[4], en `0x8CD2FDA8`, produjo
cuatro hits en `0x8C07D436`, después de la llamada `0x8C07D42C` con
`param_2=1`. Ambos pools apuntan a `0x8C0BD30E`.

La sonda independiente del descriptor localizó la fila de Ash en
`0x8C35B308` y vigiló `descriptor+0x24 = 0x8C35B32C`. Produjo lecturas durante
neutral, movimiento, agachado, salto y ataques; todas llegaron a
`0x8C0BCA44`, dentro del getter `0x8C0BCA26`. El resultado completo está en
`docs/research/runtime/ash-descriptor-sec3-slot2-2026-09-23.json`.

La cobertura completa de Sec3[0], serializada en rangos de nueve bytes, produjo
7 lecturas en `0x8CD2F8DA`. Ghidra identifica `0x8C0BCFEE` como un dispatcher
de registros con stride `0x12`; los PCs `0x8C0BD0C8`, `0x8C0BD0D8` y
`0x8C0BD0EE` seleccionan campos byte/u16 del registro. Esto confirma consumo
runtime de Sec3[0] durante movimiento, posturas, salto y ataques.

La misma sonda produjo 14 lecturas de Sec3[2]
en `0x8CD2FD72`, desde `0x8C0A5AD8` dentro de `0x8C0A5A80`, durante salto y
ataques. Ghidra muestra que esa función recibe el registro mediante un
resolver indirecto, y lee sus palabras `+0x02` y `+0x04` para aplicar selección,
signo y escalamiento; por tanto, la arista es positiva aunque el getter no
aparezca como `bsr` directo.

La misma sesión produjo además 20 lecturas de Sec3[5] en `0x8CD2FE08`, con
reader `0x8C07FFA6` después del caller `0x8C07FF10`, y 20 lecturas de Sec3[6]
en `0x8CD2FE10`, con reader `0x8C0CF09E` después del caller `0x8C0CF05C`.
Ghidra confirma que [5] selecciona uno de cuatro `u16` y compara un umbral,
mientras [6] devuelve un byte firmado con fallback por selector. Como
controles, se probaron por separado Sec3[1] (`0x8CD2FD5A`), Sec3[7–11]
(`0x8CD2FE20`–`0x8CD2FE42`) y la base de Sec17
(`0x8CDBDFA0`): no produjeron hits durante la ventana serializada de
`kofxi_2.state`. La conclusión
segura es:

```text
Sec10 hitbox decoder (0x8C082D78)
  └─ helper 0x8C0BD30E(param_1, 0, ...)
      └─ Sec3[3] runtime → lectura 0x8C0835A0

Sec1 decoder (0x8C07D114)
  └─ helper 0x8C0BD30E(param_1, 1, ...)
      └─ Sec3[4] runtime → lectura 0x8C07D436

Sec3[0] → dispatcher 0x8C0BCFEE (stride 0x12, selección de campos)
Sec3[2] → lectura 0x8C0A5AD8 (registro de tres words, selección/signo/escala)
Sec3[5] → lectura 0x8C07FFA6 (umbral)
Sec3[6] → lectura 0x8C0CF09E (parámetro byte firmado)
```

Esto corrige la clasificación anterior sin convertir todos los consumidores
de `0x8C0BD30E` en consumidores de Sec3: las aristas Sec3[0] y Sec3[2–6]
están confirmadas para este estado y estas ramas; Sec3[1] y Sec3[7–12] siguen
pendientes de capturas aisladas, con Sec3[11] confirmado sólo estáticamente.
La sonda reproducible y sus 14 eventos de Sec3[2] están en
`scripts/probe_sec3_reads.py` y
`docs/research/runtime/ash-sec3-reads-slot2-2026-09-23.json`.
Una repetición en `slot 3` tampoco encontró lecturas para `[1]` ni
`[7–11]`; queda como segundo negativo acotado en
`docs/research/runtime/ash-sec3-reads-slot3-2026-09-23.json`.
Además, la cobertura completa de Sec3[1] en `slot 2` no produjo hits; el
resultado está en
`docs/research/runtime/ash-sec3-reads-slot2-sec3-1-2026-09-23.json`.
El getter general ya no es una incógnita: es `0x8C0BCA26`; lo pendiente es
atribuir sus subíndices a rutas de acción y semántica de payload.
Los contratos estáticos de todos los índices están resumidos en
[`uni-sec3-payload-semantics.md`](uni-sec3-payload-semantics.md).
La ruta `0x8C0BCEE8 → 0x8C0BCF20` continúa
sin prueba directa como fuente general de Sec3.
