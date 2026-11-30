# Sec18: resolvedor y consumidor confirmados en Ghidra — 2026-09-23

## Cadena de acceso

La familia `0x8C0BCxxx` ya permite separar Sec18 de las tablas de parámetros
runtime que se confundieron con Sec3:

```text
Character Descriptor / selector
  └─ 0x8C0BCBC8  uni_sec18_get_subtable_base(selector, subíndice)
       ├─ remap de selector
       ├─ stride de descriptor 0x98
       ├─ base de subtabla + u16(base + 2*índice)
       └─ fallback a la primera entrada cuando aparece el sentinel
            └─ 0x8C0BCD48  uni_sec18_get_record_base(...)
                 └─ segundo directorio u16
                      └─ registro de Sec18
```

Ambas funciones devuelven cero si la base intermedia es nula. La estructura
de dos niveles y el fallback están demostrados por decompilación, no sólo por
la forma de los bytes del archivo.

## Consumidor `0x8C0E82D0`

La rutina etiquetada `uni_sec18_consumer_82D0` invoca indirectamente el
resolvedor con un modo literal `2` y flags derivados del objeto. Cuando la
resolución es válida, recorre la tabla con:

```c
record = resolved_base + row_index * 8;
```

Cada word se usa en dos partes:

- el byte bajo se suma a un acumulador y se compara contra un umbral runtime;
- el byte alto selecciona un grupo de handlers:
  `0–1`, `2–7`, `8–9`, `10–19` o `>=20`.

El consumidor guarda el byte alto seleccionado en estado runtime y reinicia
los cursores auxiliares antes de despachar. Esto vincula Sec18 con un sistema
de selección/evento temporizado, pero todavía no permite llamarlo SFX, voz,
efecto visual o cue de animación sin una captura de la entrada que se active.

El consumidor está en la categoría 10 (`0x8C131D60`) de la tabla
`0x8C131D38`. La categoría se calcula en `0x8C0E4DF4(param)` comparando el
valor recibido contra un directorio de 20 umbrales y luego
`0x8C0E4660` llama a `table[category]`. Esto es una selección categórica,
no el bit `0x400` del dispatcher independiente `0x8C0DCAA8`.

El directorio está en `0x8C113468` y comienza:
`9, 15, 35, 47, 62, 73, 79, 121, 127, 175, 191, 193, ...`.
Por tanto, la categoría 10 requiere un valor de entrada entre `191` y `192`
(con el comparador exacto del ejecutable), una condición concreta que ahora se
puede vigilar en runtime.

La captura exploratoria del 2026-09-23 no observó ejecución de
`0x8C0E82D0` durante normales, movimiento y salto. Los primeros read-watches
se colocaron por error en el sexto bloque del archivo (Sec18.6), que no es una
prueba del modo 2; esa captura queda invalidada como experimento del
consumidor. La selección de categoría 10 y la ruta de eventos siguen abiertas.

## La cola que alimenta las categorías

El caller `0x8C0E84EA` (`uni_sec18_process_event_queue`) lee hasta nueve bytes
anteriores desde el puntero almacenado en `object + DAT_8c0e855c` y los pasa a
una secuencia de predicados. La función se usa desde dos entradas cercanas:

- `0x8C0E7F2A` primero consulta `0x8C0E8B8C(6, ...)` y luego entra con
  `param_3 = 1`;
- `0x8C0E7F64` actualiza el estado temporal y entra con `param_3 = 0`.

En el modo normal (`param_3 = 0`), el resultado de
`uni_sec18_select_category(byte)` desactiva el dispatch para las categorías
`3, 4, 6 y 8–18`; por tanto incluye explícitamente la categoría 10, que es la
que apunta a `uni_sec18_consumer_82D0`. Antes de despachar también se rechazan
los bytes que caen en las categorías `19`, `6` o `7`, mediante
`0x8C0E604C(byte, category)`. Esto explica por qué enviar botones comunes no
es un experimento suficiente: la entrada debe proceder de la cola correcta y
además atravesar el modo/ruta que no la filtre.

La función `0x8C0E604C` es la implementación del predicado de rangos que usa
el mismo directorio de umbrales de `0x8C113468`; no es una tabla separada de
eventos. La continuación `0x8C0E46C4` vuelve a calcular la categoría, obtiene
un valor auxiliar con `0x8C0E4E4A` y llama a una tabla secundaria de handlers
en `PTR_PTR_8c0e470c`. Esta segunda llamada es una ruta de post-proceso y no
debe confundirse con la tabla primaria `0x8C131D38`.

También hay un caller directo adicional desde `uni_sec18_consumer_27AC` hacia
la tabla primaria, además del caller `uni_sec18_consumer_82D0`. La sonda
runtime debe observar ambos puntos y, preferentemente, el byte escrito en la
cola antes de intentar atribuir una lectura a un slot concreto de Sec18.

### Ruta secundaria confirmada

La tabla secundaria `0x8C131D88` contiene en su entrada 4 a
`uni_sec18_consumer_8962`. Esta rutina llama indirectamente a
`uni_sec18_secondary_mode_from_byte` (`0x8C0E72CE`), que examina el byte del
cursor secundario contra el rango/categoría 8 y convierte sus subcódigos
`0..5` en modos `6, 1, 2, 3, 4, 5`. Si el handler acepta el estado, la ruta
continúa en `uni_sec18_secondary_consumer_helper` (`0x8C0E71B0`), que despacha
otra tabla y actualiza el estado temporal del objeto.

Esto aporta una segunda familia de consumidores reales y explica por qué la
tabla `0x8C131D88` no debe mezclarse con la primaria `0x8C131D38`: ambas usan
el mismo índice categórico, pero sus handlers realizan etapas distintas.
Todavía no se ha demostrado que este camino lea un bloque físico concreto; por ahora la
asociación con Sec18 se limita a la cadena de dispatch estática.

En la tabla primaria, las categorías 6 y 7 apuntan respectivamente a
`uni_sec18_category6_entry` (`0x8C0E7F2A`) y
`uni_sec18_category7_entry` (`0x8C0E7F64`). La primera aplica un gate con
selector 6 y entra a la cola en modo 1; la segunda actualiza el estado
temporal y entra en modo normal 0. Son los dos únicos entry points primarios
que llaman directamente a `uni_sec18_process_event_queue`, por lo que son el
objetivo estático prioritario para una futura captura positiva.

## Cobertura de los seis modos del resolvedor

La búsqueda de referencias a `uni_sec18_get_record_base` (`0x8C0BCD48`)
resolvió los modos que faltaban:

| Modo | Consumidor confirmado | Forma observada |
|---:|---|---|
| 0 | `0x8C0E532C`, `0x8C0E54BC`, `0x8C0E5658`, `0x8C0E5798` | filas compactas de 6 bytes; buckets de distancia y checks de ventana |
| 1 | `uni_sec18_mode1_payload_consumer` (`0x8C0E806C`) | lee un byte/registro y lo aplica por la ruta de salida de Sec1 |
| 2 | `uni_sec18_consumer_82D0` (`0x8C0E82D0`) | registros stride 8, suma de bytes bajos y dispatch por byte alto |
| 3 | `uni_sec18_modes345_state_resolver` (`0x8C0E44AE`) | segunda etapa de resolución, después de obtener un índice desde modo 4 |
| 4 | `uni_sec18_modes345_state_resolver` (`0x8C0E44AE`) | selecciona una fila de 8 bytes y obtiene el índice de la siguiente etapa |
| 5 | `uni_sec18_modes345_state_resolver` (`0x8C0E44AE`) | resuelve la tabla final y calcula el puntero de estado |

La misma rutina `0x8C0E44AE` llama explícitamente al getter con modos `4`, `3`
y `5`, en ese orden. Por ello ya no es correcto describir Sec18 como seis
subtablas sin consumidores: todas tienen al menos un consumidor estático. Lo
que sigue abierto es qué selector/descriptor concreto alimenta cada objeto en
runtime y qué nombres externos corresponden a los resultados.

La sesión de Flycast con `kofxi_2.state`, usando el antiguo conjunto de
direcciones de Sec18.6, `--watch-queue --watch-category --watch-consumer` no observó una entrada en
la cola, una selección de categoría, el consumidor `0x8C0E82D0` ni una lectura
de los registros vigilados. Es un control negativo reproducible para esa
escena y ese protocolo; no invalida la ruta estática ni permite concluir que
Sec18.6 esté inactiva globalmente; además, no era una prueba del modo 2.

La repetición sobre `kofxi_3.state`, que sí resolvió una pelea activa, produjo
el mismo resultado negativo con el primer conjunto de direcciones erróneas de
Sec18.6[17]/[91]. En una sesión separada, la sonda corregida para modo 2 vigiló los candidatos
`0,1,8,15` del tercer bloque físico y tampoco obtuvo hits. `kofxi_0.state` y
`kofxi_1.state` fueron descartados por `locate_sections` porque
`player+0x200` era nulo (no eran escenas de pelea válidas); `kofxi_4.state`
alcanzó la prueba pero Flycast sufrió un SIGSEGV durante el teardown, sin
hits previos. La cobertura útil queda así: dos escenas de pelea válidas,
mismo protocolo y mismo conjunto de breakpoints, sin evidencia positiva.

La repetición final sobre `kofxi_3.state` extendió el read-watch a los 16
candidatos del bloque (`0xB8C..0xC0B`, 16 registros de 8 bytes). Tampoco hubo
lecturas, ejecución de los entry points 6/7, selección categórica ni llegada a
`0x8C0E82D0`; Flycast volvió a emitir un SIGSEGV sólo durante el teardown.
Esto fortalece el control negativo de esa escena, pero no sustituye una
captura en la transición que construye el descriptor runtime.

Se repitió después con el bloque corregido y los 16 registros sobre
`kofxi_2.state`, que carga la misma tabla auxiliar de Ash. La base fue
`0x8CDBEA00`, los registros se validaron byte a byte y tampoco hubo lecturas,
llamadas al consumidor, selección de categoría ni entrada en la cola. El
SIGSEGV volvió a aparecer únicamente durante el teardown. Esto suma una
segunda escena/estado válido al control negativo, pero no cierra la asociación
runtime.

También se ejecutó `--resolver-only --watch-resolver --transition-input` sobre
`kofxi.state`, con `GDBWaitForConnection=yes` para armar el breakpoint antes
del boot y la carga del savestate. La secuencia coin/start/confirmación no
produjo llamadas a `0x8C0BCD48`; es un control negativo del estado 0 y no
demuestra que el inicializador del descriptor no se ejecute en otra escena.

## Relación con el archivo

En `0004_0000.UNI`, el tercer bloque estructural (entre los offsets `0xB8C` y
`0xC0C`) mide 128 bytes: tiene exactamente 16 candidatos de 8 bytes, la forma
que coincide con el `* 8` de `0x8C0E82D0`. Esta es una correspondencia
estructural fuerte, pero todavía no una lectura runtime positiva: el descriptor
runtime puede copiar o transformar el bloque antes de entregarlo al getter.
Sec18.6, en cambio, contiene un directorio de 256 entradas y registros de
longitud variable; su consumidor estático confirmado es la cadena de modos
3/4/5 en `0x8C0E44AE`, no el consumidor stride 8 de modo 2.

Las sondas anteriores vigilaron Sec18.1 y, por error, Sec18.6. La sonda
corregida vigila ahora los candidatos del bloque 3 (`0, 1, 8, 15`) y tampoco
produjo lecturas en la pelea activa probada. Es un control negativo acotado.
El experimento pendiente debe disparar una ruta que
entre a `0x8C0E82D0` y vigilar tanto la dirección del registro resuelto como
el cursor/estado que cambia después del dispatch.

## Estado

- **Confirmado:** resolvedores, dos niveles de offsets, fallback, stride 8 del
  registro consumido y clasificación por byte alto.
- **Pendiente:** asociación runtime entre los seis slots de modo, los bloques
  físicos del archivo y el descriptor/objeto concreto; índice de entrada
  activado por cada acción y significado externo de los grupos.
- **No promovido:** nombres de audio, VFX, sincronización o animación.

## Capturas adicionales — 2026-09-23

La sonda se hizo configurable por puerto GDB y ROM (`--gdb-port`, `--rom`), y
puede ocultar el log MPR con `--quiet` para conservar un JSON completo. Dos
estados adicionales cargaron y localizaron correctamente la sección 18, pero
no produjeron lecturas CPU ni entradas en los breakpoints observados:

| Estado | Base Sec18 | Registros vigilados | Resultado |
|---:|---:|---|---|
| `slot 3` | `0x8CE52180` | `0xB8C`, `0xB94`, `0xBCC`, `0xC04` | `hits=[]` |
| `slot 4` | `0x8CE185E0` | `0xB8C`, `0xB94`, `0xBCC`, `0xC04` | `hits=[]` |

En ambos casos también se vigilaron `0x8C0BCD48`, `0x8C0E82D0`,
`0x8C0E4660`, `0x8C0E84EA` y las entradas `0x8C0E7F2A/0x8C0E7F64`. El bloque
de 128 bytes sigue coincidiendo estructuralmente con el consumidor stride 8,
pero estos estados no recorren la ruta. El resultado amplía el control
negativo; no demuestra que Sec18.3 sea inactivo globalmente ni cambia la
prioridad de buscar la transición que construye o activa el descriptor.
Los datos reproducibles están en
[`sec18-slots-3-4-2026-09-23.json`](../runtime/sec18-slots-3-4-2026-09-23.json).

También se instaló una sonda de escritura antes de `AutoLoadState`, para
distinguir una copia CPU durante la restauración de un estado de una tabla ya
presente o transferida por DMA. En `slot 3` y `slot 4` vigiló los mismos cuatro
registros y obtuvo `events=[]` en ambos casos. Esto no prueba que no exista una
copia: sólo descarta stores CPU a esas direcciones durante esos dos autoloads.
Los JSON completos están en
[`sec18-load-slot3-2026-09-23.json`](../runtime/sec18-load-slot3-2026-09-23.json)
y [`sec18-load-slot4-2026-09-23.json`](../runtime/sec18-load-slot4-2026-09-23.json).

## Control dirigido de cursores — 2026-09-23

La sonda [`probe_sec18_runtime.py`](../../../scripts/probe_sec18_runtime.py)
ahora registra, después de cada acción, `+0x208` y `+0x250` no sólo en los
objetos base P1/P2 sino también en todos los punteros válidos de la tabla
`0x8C217FD0`. La captura está en
[`ash-sec18-cursor-slot2-2026-09-23.json`](../runtime/ash-sec18-cursor-slot2-2026-09-23.json).

En el estado 2, los cursores permanecieron `0` para todos los objetos durante
menú, movimiento, salto, close LK/LP y especiales comunes. La misma captura
observó cambios de `actionID` en algunos objetos de la tabla, pero no una
dirección de cursor ni una entrada en los consumidores Sec18 vigilados.

Este es un negativo más dirigido que el read-watch original: muestra que la
ruta de acciones comunes no construye la cola en esos campos, incluso cuando
se inspeccionan todos los objetos activos. La próxima prueba debe usar una
transición/evento que escriba esos cursores (tag, round-end, escena auxiliar o
la ruta de categorías 6/7); no corresponde seguir ampliando la lista de
botones normales.

Se repitió el control en `slot 4` con la opción `--tag-input`, que mantiene un
segundo daemon de pad y envía South+East a P2. La captura
[`ash-sec18-tag-slot4-2026-09-23.json`](../runtime/ash-sec18-tag-slot4-2026-09-23.json)
recorrió ocho objetos válidos y tampoco observó cursores no nulos, entradas
en la cola o consumidores. Esto es sólo un negativo de alcance: la escena no
demuestra por sí sola que el tag haya sido aceptado por el juego. La sonda ya
permite repetirlo sin cambiar el protocolo de captura.

Finalmente se ejecutó la opción `--force-win` en `slot 2`, escribiendo cero en
la vida y la vida visible de P2 (`0x8C27CEA0`/`0x8C27CEA2`) antes de continuar
la sesión. El resultado está en
[`ash-sec18-force-win-slot2-2026-09-23.json`](../runtime/ash-sec18-force-win-slot2-2026-09-23.json):
la escritura se armó correctamente, pero la ventana no observó cursores,
cola, categorías ni consumidores Sec18. Es un control negativo de victoria
forzada; no prueba que la transición real de round-end no use Sec18.

La sonda se corrigió después para localizar el `point` activo de P2 desde
`team+0x03` y calcular `health = team+0x150+0x20*point+4`, igual que la sonda
de victoria independiente. La repetición usó `point_slot=0` verificado y está
en [`ash-sec18-force-win-active-slot2-2026-09-23.json`](../runtime/ash-sec18-force-win-active-slot2-2026-09-23.json).
Tampoco produjo hits Sec18. Esta segunda captura fortalece el negativo; la
primera queda como prueba histórica de la ruta fija y no se mezcla con ella.

## Cadena común de objetos — control 2026-09-23

La sonda añadió `--watch-object-chain` para vigilar
`0x8C0E24E4`, `0x8C0E27AC`, `0x8C0E2800` y `0x8C0E280E`, además de registrar
`+0x208/+0x250` en cualquier puntero válido que aparezca en sus registros. En
`slot 2`, con menú, movimiento y ataques, la captura
[`ash-sec18-object-chain-slot2-2026-09-23.json`](../runtime/ash-sec18-object-chain-slot2-2026-09-23.json)
no contiene ninguna entrada de esa cadena: sólo los snapshots de los objetos
de la tabla de jugadores.

Este resultado desplaza el límite de la investigación aguas arriba del
resolvedor Sec18. La escena probada no alcanza el objeto común que alimenta
los dispatchers, por lo que todavía no es válido inferir nada sobre la
asociación entre los bloques físicos y un cue. La próxima captura debe usar
una escena que sí ejecute la cadena común, aunque no active aún el getter.

Como variante se ejecutó `slot 1` en modo `--chain-only`, sin exigir una pelea
ni localizar Sec18. En ese contexto los campos de P1 cambiaron a
`+0x208=0x013900de` y `+0x250=0x43160000`, pero no son direcciones RAM SH-4
válidas y la cadena común tampoco produjo paradas. La captura está en
[`ash-sec18-object-chain-slot1-2026-09-23.json`](../runtime/ash-sec18-object-chain-slot1-2026-09-23.json).
Esto demuestra que esos offsets tienen otra interpretación durante ese estado
de menú; no es evidencia de un cursor Sec18 ni debe mezclarse con los valores
nulos de las peleas.
