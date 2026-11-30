# Mapeo UNI + Ghidra — 2026-09-21

Se conectó Ghidra MCP al proyecto `kofxi_atomis`, programa
`/ax3201p01.fmem1.dec`, lenguaje `SuperH4:LE:32:default`. El programa tiene
3.594 funciones y está autoanalizado.

> **Corrección 2026-09-23.** Las menciones antiguas de `0x8C0BCF20` como
> getter general de Sec3 deben leerse como una ruta histórica de parámetros
> runtime. La evidencia dinámica actual confirma, mediante `0x8C0BD30E`,
> Sec3[3] en la rama de hitboxes y Sec3[4] en el decoder de Sec1; todavía no
> demuestra un getter directo general ni el uso de los demás índices. Ver
> `uni-phase1-ghidra-2026-09-23.md` y `uni-sec3-consumers.md` para el estado
> vigente.

## Evidencia nueva

`0x8C07D114` decodifica un registro de Sec1 de 11 words. El índice se valida
contra el contador del bloque y los words alimentan una estructura de salida:
clasificación, flags, desplazamientos, índices y parámetros de estado. La
función no lee Sec8 y no es una tabla directa de daño.

El sidecar ahora conserva la expansión bit a bit de ese decoder para cada
archivo. En particular, `word[0]` y los campos derivados de `word[2]`,
`word[3]`, `word[7]` y `word[10]` quedan enlazados a offsets concretos de la
estructura temporal; `word[5]`, `word[6]` y `word[9]` conservan sus máscaras
como transformaciones, sin recibir nombres de gameplay. El selector posterior
puede devolver `out.u16[4]`, `out.u16[5]` u `out.u16[0]`, según el modo. Esto
convierte Sec1 en un mapa de campos consumidos, aunque todavía no prueba que
ninguno sea daño, stun o cancelamiento. La inspección directa de Ghidra de
`0x8C07D114` confirma que `word[10]` sí se lee al final de la rutina: su byte
alto va a `out+0x1F`, sus cinco bits bajos y la extensión asociada van a
`out+0x25`, y el bit `0x0080` contribuye a `out.u16[7]`. Por tanto, el límite
correcto es semántico, no de consumo: el campo tiene consumidor confirmado,
pero todavía no un nombre de gameplay.

`0x8C07CD44` llama a `0x8C07D114` dentro de un bucle que recorre la lista
seleccionada por `player+0xF7` y `player+0xEA`. Después pasa el registro a
`0x8C07DD38`, un dispatcher de validadores, y actualiza el estado de acción.
Esto vincula Sec1 con la selección de estado, pero todavía no permite dar
nombres físicos a los 11 words.

La tabla de validación de `0x8C07DD38` queda ahora recuperada directamente:
`[0x8C07DD90] = 9` y `[0x8C07DD94] = 0x8C12A440`; allí hay nueve punteros,
desde `0x8C07DD9C` hasta `0x8C07ECB6`. El dispatcher llama cada entrada con
`(objeto, registro_decodificado)` y rechaza al primer retorno cero; solo cuando
las nueve pasan devuelve uno. La primera rutina (`0x8C07DD9C`) ya muestra
pruebas sobre flags del registro en `+0x1C/+0x28`, selección de parámetros por
`+0x0C` y comparación de los campos `+0x06/+0x08/+0x0E`. La decompilación de
los nueve destinos permite separar sus contratos: `0x8C07DD9C` prueba
parámetros/flags; `0x8C07DEA8` comprueba coincidencias de índice;
`0x8C07DF88` valida rangos; `0x8C07E3A6` ejecuta un helper de efecto lateral;
`0x8C07E8FC` deriva y escribe `out.u16[13]`; `0x8C07E94C` compara coordenadas
derivadas de `+0x11/+0x15/+0x23`; `0x8C07EB0A` y `0x8C07EBE2` aplican
máscaras/flags de estado; y `0x8C07ECB6` selecciona por modo runtime. Esto
confirma que Sec1 no solo se decodifica: el registro temporal atraviesa una
cadena de validación antes de actualizar el estado. Estos son contratos de
consumo estático; los nombres de gameplay de cada validador siguen abiertos y
quedan separados en el sidecar.

`0x8C0BC8E8` selecciona uno de tres bloques de scripts a partir de flags:
Sec4 en `descriptor+0x08`, Sec6 en `descriptor+0x10` y Sec8 en
`descriptor+0x18`. La unidad de stride del descriptor es `0x98`. Sec8 forma
parte de la misma familia de scripts y no puede tratarse como una tabla plana
de daño sin seguir su dispatcher y sus lectores.

La selección quedó parametrizada en Ghidra: el clasificador de personaje está
en `0x8C35B058`, el stride de las tablas es `0x98`, y las tres máscaras
observadas son `0x00830000`, `0x00600C00` y `0x01803000`; sus tablas base son
`0x8C35B200`, `0x8C35B208` y `0x8C35B210`. Si ninguna máscara coincide, el
selector devuelve el byte clasificado directamente. Esto describe la selección
de la familia, no el significado de los argumentos A0xx.

`0x8C0BC748` y `0x8C0BC7F0` son getters de tablas de offsets de Sec17 y Sec2.
El primero selecciona una fila mediante un índice byte; el segundo resuelve
una tabla de offsets `base + u16[index*2]`. `0x8C081424` devuelve selectores
distintos de la estructura temporal producida por Sec1, confirmando que esos
campos tienen consumidores separados.

Los sidecars incorporan ahora ambas fórmulas como metadatos de runtime: Sec17
conserva `external_base[remap[selector]]`, y Sec2 conserva
`descriptor_base(selector) + u16(descriptor_base + row_index*2)`. Las fórmulas
resuelven direcciones de registros y tablas; no asignan por sí solas nombres de
movimientos ni valores de combate.

`0x8C096016` quedó identificado como resolvedor de una entrada individual de
script. Primero llama a `uni_select_script_table(player, descriptor)` y luego
calcula `tabla + tabla[0]*2 + 2 + tabla[index+1]`. Por tanto, la misma ruta
puede resolver entradas de Sec4, Sec6 o Sec8 según los flags del descriptor;
esta función sólo devuelve la dirección del script y todavía no asigna
semántica a sus palabras. El `bsr` observado en `0x8C0962EA` confirma un
caller estático, aunque esa región no quedó definida como función completa por
el análisis automático de Ghidra.

`0x8C0BA950` es el siguiente eslabón: resuelve una entrada de la tabla
seleccionada, lee comandos de tres `u16` y despacha según la tercera palabra a
handlers distintos. Esto confirma que Sec4/Sec6/Sec8 contienen comandos
ejecutables y que el significado debe obtenerse siguiendo esos handlers. Los
handlers observados escriben colas/estado de eventos; aún no hay una escritura
directa a vida, stun o guardia que permita llamar a un argumento “daño” o
“cancel”.

El exportador promovió por ello la alineación de tripletas en Sec6/Sec8 a
`interpreter-triplet-confirmed`: `word0` conserva los bits de clase, `word1`
el primer argumento y `word2` el selector de despacho/segundo argumento. La
selección de la familia queda enlazada a `0x8C0BC8E8`, y la entrada individual
a `0x8C096016`. Los nombres de gameplay de cada selector siguen separados
hasta analizar su handler concreto.

La tabla de punteros usada por ese intérprete apunta a descriptores de datos
(`0x8C1119B8` y siguientes), no a funciones de combate. Las entradas pasan a
un consumidor común en `0x8C0C88E4`, que Ghidra muestra como un lector de
flujo de bytes: trata `0x0A` como salto de línea, avanza la salida con stride
de 16 y entrega cada byte a `0x8C0C8F68`. No aparece una escritura de vida,
stun o guardia en esa función. Esto refuerza la separación entre
descriptor/script y aplicación de daño: los words `A0xx` vistos en el barrido
crudo de Sec4 no deben traducirse directamente a daño ni a los valores bajos
de dispatch del intérprete.

El sidecar conserva cada entrada como palabras crudas y añade una vista
marcada como candidata de tripletas `(word0, word1, dispatch_word)` basada en
este lector. La alineación debe confirmarse por familia de sección antes de
usar `dispatch_word` como opcode.

La tabla de casos de `0x8C0BA950` quedó recuperada completa: reconoce 23
valores (`0x0000, 0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040,
0x0080, 0x0015, 0x0029, 0x0031, 0x0046, 0x0054, 0x008A, 0x00A8, 0x00C2,
0x0100, 0x0200, 0x0400, 0x0800, 0x1000 y 0x2000`) y cada caso carga una
celda descriptor separada en `0x8C0BABEC–0x8C0BAFB0`. Las celdas apuntan a
datos consumidos por `0x8C0C88E4`; no son funciones y no reciben nombres de
combate sin seguir su payload.
La lectura de las 23 celdas resolvió además sus destinos: el dominio cubre
`0x8C1119B8–0x8C1119F0` en pasos de cuatro bytes, con varios dispatchers que
comparten descriptor. Los sidecars conservan tanto la celda como el destino
efectivo. La lectura little-endian de esos destinos resolvió 15 payloads de
cuatro bytes: `0x8C1119B8..0x8C1119F0` contiene respectivamente
`78, 114, 118, 116, 112, 115, 113, 117, 119, 65, 66, 67, 68, 69, 83`.
Los valores son datos crudos del descriptor; no se traducen todavía a nombres
de comando, daño, stun o cancelamiento. Los selectores que comparten destino
comparten también ese payload.

La descompilación de los bloques de caso permite precisar la forma del
consumidor: los 23 selectores cargan una celda de descriptor y llaman a
`0x8C0C88E4`. La familia `0x0000–0x00C2` usa el argumento de longitud `16`,
mientras que `0x0100–0x2000` usa `12`; ambas familias avanzan registros de
flujo para el mismo lector de bytes. Esta diferencia describe el formato que
recibe el consumidor y no asigna por sí sola una operación de combate, daño,
stun o cancelamiento.

Sec3 queda ahora enriquecida con los accesos confirmados por el getter
`0x8C0BCF20`: índice `0` usa registros de stride 18, `1` usa words indexados
por `2*r6`, `3/4` calculan `base + 6*r6`, `7–10` recorren words a través de un
puntero y `11/12` leen cabeceras acotadas. La entrada 4 se exporta además como
16 registros de 6 bytes cuando mide 96 bytes, conservando un `u16` y los cuatro
bytes restantes sin imponerles nombre. Los índices `2/5/6` permanecen como
payloads sin caller directo demostrado.

Para Sec4, el sidecar actualizado usa además el parser de comandos `A0xx`:
cada entrada conserva el offset, todos sus words, el offset de cada comando,
sus operandos observados y el terminador `A05C`. Esto cierra el mapeo de
fronteras y argumentos físicos del archivo; la semántica de gameplay de cada
opcode continúa marcada como `opcode-unresolved` hasta que un consumidor o una
captura runtime la confirme.

El cruce de Sec5 expone ahora por acción la cadena estática completa hasta los
sprites: `actionID → sec4_entry → animID → registros Sec10 → frame_id →
descriptor Sec11`. Los offsets de cada registro y los `frame_id` se conservan
en `animation_links`; una resolución parcial se marca como tal y no se
confunde con un nombre de movimiento.
`0x8C0BC664` devuelve el puntero de la tabla activa que consume este
intérprete, después de que la selección se haya hecho por el estado del jugador
y el descriptor.

Sec19 queda enlazada explícitamente con esa cadena mediante dos fórmulas. Para
una acción, el registro de categoría se resuelve como
`sec19_base + u16(sec19_base + 0x02 + actionID*2)`, y el puntero de datos de
animación como
`sec19_base + 0x10 + u16(sec19_base + 0x12 + actionID*2)`. La sonda verificó
la segunda ruta en 22/22 entradas conocidas de Ash y 23/23 de Oswald. Los
sidecars conservan ambos decodificadores, el terminador `0xFF` y los bytes
crudos de cada registro. La relación con fases concretas de gameplay y los
nombres de las categorías siguen sin consumidor confirmado.

`0x8C0BB05C` quedó nombrada como `uni_sec1_event_builder`: procesa los dos
jugadores, decodifica Sec1 y genera descriptores de status/evento. Esta ruta
explica cómo Sec1 participa en la actualización de acciones, mientras que la
ruta de colisión y la aplicación de daño siguen separadas.

La decompilación completa de esa función permite cerrar un detalle importante
de la frontera Sec1→script. Para cada registro elegible calcula
`FUN_8C0BB24C(player, 0, record_word0) & 0xF0`; las clases `0x00`, `0x10`,
`0x20`, `0x30` y `0x40` llaman a `uni_script_interpret_entry` con modo `0`,
`0x50` con modo `1` y `0x60` con modo `2`. Las clases restantes vuelven al modo
`0`. El valor retornado por el intérprete se suma al cursor del evento, y las
rutinas posteriores empaquetan descriptores de status/evento con ese resultado.
Esto confirma que los tripletes de Sec4/Sec6/Sec8 pueden entrar por una ruta
de eventos de Sec1, pero no convierte sus argumentos en daño, stun o guardia:
no se observó una escritura directa de esos campos en esta cadena.

También se recuperó la función que agenda esta ruta. `uni_runtime_update_dispatch`
(`0x8C0B9234`) era un hueco de Ghidra entre funciones existentes; su cuerpo
llama, en orden, a `0x8C0B94DC`, `0x8C0B9C2C`, a la actualización runtime de
`0x8C0BA748` y finalmente a `uni_sec1_event_builder`. Por tanto, el consumo de
Sec1 ocurre dentro de un dispatcher de actualización por frame y no sólo como
un caller estático aislado. La función se creó y comentó en Ghidra; los tres
primeros subpasos siguen sin nombres de gameplay.

### Corrección del origen de la clase de contexto — 2026-09-23

La función llamada por el literal `0x8C0BB24C` es `0x8C0B6388`, ahora nombrada
`uni_descriptor_context_classify`. No es el resolvedor genérico de parámetros
`0x8C0BCF20`: recibe el selector y subíndice del descriptor, obtiene una base
mediante una tabla indirecta, resuelve el segundo nivel con
`base + u16(base + 2*subíndice)`, aplica `row + u16(row)` (con fallback al
primer offset cuando aparece `0xFFFF`) y lee un byte en
`registro + 0x50 + record_word0`. El tercer argumento (`r6`) es el `word[0]`
del registro Sec1 decodificado por `uni_sec1_decode_record`, no un índice de
registro.
Finalmente devuelve una entrada de una tabla local indexada por
`(byte & 0xF0) >> 4`. La tabla está en `0x8C111630` y su contenido observado
es `[0x00,0x10,0x20,0x30,0x40,0x50,0x60,0x10,0x10,0x00,0x10,0x10,0x00,0x00,0x00,0x00]`.
Esto cierra la codificación de clases que llega al builder; no cierra todavía
el significado de gameplay de cada clase.

El primer nivel de esa ruta ya está identificado como
`uni_descriptor_select_base` (`0x8C0BCA26`). Su fórmula desensamblada es
`class = byte[0x8C35B058 + selector]` y
`base = u32(0x8C35B1FC + class * 0x98)`. Por tanto, el `r4` del clasificador
es un selector de la tabla de descriptores runtime, mientras que `r5` elige la
entrada de offsets y `r6` aporta el `word[0]` del registro a la dirección final. El stride
`0x98` y ambos literales están confirmados por Ghidra; todavía falta demostrar
qué bloque del `.UNI` se copia a cada fila en una sesión activa.

Esto fortalece la cadena `Sec1 → clase → modo de intérprete`: la lectura de
`+0x50 + record_word0` y la clasificación por nibble alto están confirmadas por Ghidra, pero
el significado de gameplay del byte sigue abierto. El sidecar conserva la
fórmula y el estado `context/script-mode selector confirmed; gameplay meaning
unresolved`; no se debe renombrar como daño, stun, guardia o facing sin una
captura que varíe el campo y el resultado.

Los xrefs también muestran que la misma clasificación se reutiliza fuera del
builder de Sec1. `0x8C0B7EC8` (`uni_context_distance_gate`) aplica umbrales de
distancia distintos según `0x00/0x10`, `0x20` y `0x30–0x70`; `0x8C07D8EC`
(`uni_context_flag_gate`) convierte las clases `0x00–0x70` en bits de una
máscara de habilitación. `0x8C0B374C` acepta específicamente `0x20` y
`0x8C0B4482` filtra clases con bits `0x70`, siempre después de sus propios
guards. Esto confirma que el byte es una clase de elegibilidad/estado usada
por varias rutas, pero todavía no permite llamarla “especial”, “salto” o
cualquier otro estado de gameplay.

### Asociación clase↔acción — 2026-10-19

La pregunta «qué acciones producen cada clase» se cerró en el recomp headless
(no en Ghidra ni en el original): con `objects[].ram_hex` del sample de versus
(byte `0x3EC`) y escenarios dirigidos, la clase se asocia a acciones reales
(`0x00` reposo/caminar/agacharse; `0x10` acciones propias del personaje; `0x20`
normales de pie y agarre; `0x30` un command normal; `0x40` proyectiles y
especiales). El **significado funcional** (modo de intérprete, gate `+0x490`,
umbrales de distancia) no cambia, y sigue **sin nombre de gameplay por valor**,
como exige esta nota. Detalle, contraejemplos y herramienta:
[sem01-clases-accion-2026-10-19.md](../runtime/sem01-clases-accion-2026-10-19.md).

La ruta de transición quedó acotada con `0x8C07E470` y `0x8C07E536`.
El matcher extrae de la segunda palabra una máscara de tiempo `0x0FE0`, un
campo bajo `0x001F` y una ruta alternativa marcada por `0x4000`; las palabras
siguientes se comparan como máscaras después de normalizar el estado runtime.
`0x8C07E806` selecciona las tablas alternativas por máscara. Esto permite
mapear la lógica genérica de cancelamiento, pero todavía no asignar a cada
`actionID` una lista final de cancelaciones porque el puntero de la tabla de
transición se llena en runtime.

Los helpers `0x8C07CC08` y `0x8C07CC50` quedaron identificados como parte del
mismo mecanismo: el primero lee el estado de dos bits de una entrada y la
marca como visitada; el segundo marca la entrada como consumida. Esto confirma
que la cola de transición mantiene estado por entrada, pero no revela por sí
solo qué acción produjo cada transición.

La selección de rutas de transición también quedó materializada. `0x8C07E806`
elige entre las máscaras `0x01`, `0x02`, `0x04`, `0x08`, `0x10`, `0x20`,
`0x40`, `0x80` y una ruta fallback; las tablas se consultan mediante celdas de
puntero en `0x8C07E870–0x8C07E8F8` y el índice de variante selecciona un puntero
con stride de cuatro bytes. `0x8C07E470` resuelve después una entrada usando un
directorio de offsets y el matcher consume comandos de tres `u16`. El primer
word se entrega al resolvedor del resultado; el segundo contiene los campos
`0x001F`, `0x0FE0` y `0x4000`, y los siguientes masks se comparan tras
normalizar el estado. Los sidecars conservan las celdas y fórmulas. Esto cierra
la topología estática de cancelamientos, pero no inventa una lista por
`actionID`: esa última relación aún requiere observar la tabla seleccionada en
runtime.

La descompilación del matcher añade la fórmula de la ventana. Para cada lado,
el estado runtime conserva el frame actual en `+0x1A`, la duración de la fase
en `+0x1C` y la máscara normalizada en `+0x1E`, dentro de una estructura con
stride dependiente del lado. El matcher reduce el campo bajo `0x001F` con las
duraciones ya consumidas y normaliza el índice a un anillo de `0x40` frames;
acepta la transición cuando la máscara coincide y la ventana temporal restante
alcanza la fase. El bit `0x4000` abre una ruta alternativa que se prueba
recursivamente mediante `0x8C07E806`. Esto confirma cómo se evalúan las
ventanas, pero todavía no revela qué entrada corresponde a cada `actionID`.

El estado de la cola también tiene una representación precisa: el índice se
divide en un grupo (`index >> 4`) y una ranura de dos bits (`index & 0x0F`).
`0x8C07CC08` lee esos dos bits y marca la ranura visitada; `0x8C07CC50` marca
la misma ranura como consumida. Las bases son punteros runtime separados
(`PTR_DAT_8C07CC4C` y `PTR_DAT_8C07CC94`), por lo que el sidecar conserva la
fórmula sin convertir el índice en `actionID` automáticamente.

El dispatcher que llega a esta ruta separa además dos dominios. Los índices
`0..0x22` se resuelven con `0x8C07E01E` mediante máscaras de estado y los
modos de accessor `1/2`; desde `0x23`, el índice se transforma en
`script_entry_index = index - 0x23` y pasa al matcher de scripts. El consumidor
auxiliar `0x8C07F724` recorre registros de 24 bytes: conserva un resultado,
dos máscaras, dos umbrales, dos decrementos de duración, un selector byte y un
word de condiciones. Tras una coincidencia actualiza estado de transición y
devuelve un resultado empaquetado. Estos campos están confirmados por acceso y
control de flujo; sus nombres de gameplay siguen abiertos.

La lista de callers permite separar familias de tablas sin asignarles todavía
un nombre de gameplay. `0x8C07FFD8` consume una tabla fija de tres registros;
`0x8C080120` selecciona una tabla por cinco clases de estado y por un selector
dinámico; `0x8C0803D8`, `0x8C080488`, `0x8C080534`, `0x8C0805E0` y
`0x8C080764` alternan tablas de cinco o diez registros según bits del selector;
`0x8C080842` usa tablas de siete u ocho registros y puede devolver los
resultados especiales `0x3D`, `0x3E` y `0x46`. Finalmente,
`0x8C080CD0`, `0x8C080D10`, `0x8C080D84`, `0x8C080DD0` y `0x8C080E08`
consumen tablas pequeñas de uno, dos, cuatro o cinco registros. La forma de
selección y los conteos están confirmados por Ghidra; el vínculo de cada
familia con `actionID` sigue dependiendo de la tabla elegida en runtime.

El dispatcher `0x8C080034` fija además la prioridad de esas familias usando
campos del objeto. Primero prueba `+0x490 & 0x2000` y deriva a `0x8C080120`;
después prueba, en orden, `+0x48C & 0x20`, `0x1000`, `0x10`, `0x08`, `0x04` y
`0x38`, que llevan respectivamente a `0x8C08026C`, `0x8C0803D8`,
`0x8C080488`, `0x8C080534`, `0x8C0805E0` y `0x8C080688`; si ninguna coincide,
usa `0x8C080764`. Esto demuestra que el matcher recibe primero una clase de
estado runtime y que las máscaras superpuestas se resuelven por prioridad.
Todavía no es un `actionID`: el campo `+0xEC` debe enlazarse con la tabla de
estado activa antes de promover una fila de cancelación.

También se localizó el registro de handlers en `0x8C12B3C0`. La función
envolvente `0x8C077D12` aparece en los offsets `+0x4C`, `+0xD4` y `+0xEC` de
esa tabla; la envolvente rechaza estados bloqueados, llama al dispatcher con
el objeto y descarta un resultado sentinel. Los tres slots comparten por eso
la misma ruta de familias, pero la tabla no es todavía una tabla indexada por
`actionID`: los offsets de registro y los campos de estado que los habilitan
deben cruzarse con el objeto activo en runtime. En el wrapper observado, los
gates concretos son `object+0x49C & 0x0800` y `object+0x494 & 0x0001`.
La misma tabla repite además dos helpers de estado: `0x8C07794C` trabaja con
el selector `u16` en `object+0xF2`, y `0x8C07799C` con `object+0xF4`. Ambos
comprueban `object+0x494 & 0x08000000`, rechazan el sentinel `0xFFFF` y
actualizan el selector correspondiente. Por tanto, el registro combina
handlers de transición con helpers de estado; sus posiciones no deben
interpretarse como índices de acción.

La ruta de colisión quedó trazada desde Sec10. `0x8C082D78`
(`uni_sec10_decode_runtime_hitboxes`) consume el stream runtime de Sec10 y
materializa registros de hitbox de 10 bytes. `0x8C0B28DC`
(`combat_hitbox_pair_dispatch`) toma dos registros, pasa por dispatchers de
tipo y relación (`0x8C0B299C` y `0x8C0B2AF8`) y llega al callback
`0x8C0B4768` (`combat_collision_result_callback`).

El registro materializado por el decoder tiene 10 bytes y hasta seis slots.
Para cada slot, `+0/+2` son coordenadas signed escaladas por dos, `+4/+5/+6`
empaquetan el selector y flags del `u16` de Sec10, `+7/+8` conservan el
siguiente `u16` de parámetros y `+9` es `0xFF`. El sidecar conserva este mapa
con confianza de layout y deja los nombres de gameplay abiertos. Así la ruta
`Sec10 → hitbox runtime → par de colisión` queda enlazada a offsets concretos
antes de intentar nombrar daño o stun.

El callback llama a `0x8C0B4C86`, `0x8C0B4DC0`, `0x8C0B5096` y `0x8C0B51B8`.
La evidencia estática muestra que esas funciones prueban geometría, encolan
metadatos de colisión y actualizan estado de colisión; en las funciones
inspeccionadas no aparece una escritura directa a los campos runtime de vida o
stun (`+0x04` y `+0x08` del bloque de equipo). Por eso esta ruta confirma el
puente Sec10→colisión, pero no convierte por sí sola ningún parámetro en daño
o stun por acción. Los valores por acción siguen promovidos únicamente cuando
la captura runtime los enlaza, actualmente `actionID 91 = 6` y `184 = 9`.

Las referencias a `0x8C35B200`, `0x8C35B208` y `0x8C35B210` son referencias de
datos desde varias rutinas, no llamadas a código. Esto corrige la lectura
anterior que describía `0x8C35B210` como un dispatcher ejecutable.

## Sidecar reproducible

`scripts/export_uni_mapped.py` genera un JSON por UNI sin alterar los bytes
originales. El sidecar contiene offsets y hashes de cada sección, Sec1–3,
Sec4/Sec5, rutas Sec7→Sec6 y Sec9→Sec8, Sec10 completo con registros y cajas,
Sec11–16 y Sec22 con el mapa gráfico, Sec17/18/19/20, la matriz de frame data
por `actionID` y una política explícita de confianza. Cada acción conserva además las columnas `hit_damage`,
`block_damage`, `hitstun`, `blockstun` y `cancel_flags`. La captura histórica
confirma dos valores (`actionID 91 = 6`, `actionID 184 = 9`) y una arista de
cancel (`91 → 184`); las demás celdas permanecen `unknown` hasta que exista
consumidor o captura runtime que las confirme.

```text
python3 scripts/export_uni_mapped.py fs_extracted --out docs/research/uni-mapped --focus 0004_0000.UNI
```

La misma orden sin `--focus` genera los 43 sidecars del corpus en
`docs/research/uni-mapped/`. Solo `0004_0000.UNI.mapped.json` incluye la matriz
de combate específica de Ash; los otros 42 sidecars conservan el mapeo
estructural y las evidencias de Ghidra sin heredar etiquetas de combate de Ash.

Los campos que aún no tienen consumidor permanecen como `unresolved` o
`opcode_candidates`; no se etiquetan como daño, hitstun o cancelamiento por
parecido estadístico.

## Ruta de aplicación del daño

La ruta que finalmente modifica la vida está separada de la detección de
colisión. `0x8C0A55A4` recibe el evento y, en la rama de golpe, llama a
`0x8C0A5378`. Esta función obtiene un parámetro runtime mediante
`0x8C0BCF8C`, aplica escalas controladas por flags en `0x8C0A500C`, calcula
un resultado negativo y lo limita a un mínimo de `1` antes de escribirlo en
el estado del actor receptor. También consulta `0x8C0A522C`, que devuelve en
FR0 un multiplicador de clase del receptor a partir del byte runtime leído
para el selector y registro activos. Esa función quedó recuperada en C y
comparada contra el SH-4 en 64 estados derivados de una captura real; su
resultado integrado se mantuvo en el golpe de Ash 88. La fórmula superior de
`0x8C0A5378` continúa pendiente.

El caller `0x8C0AD8AE` selecciona el modo del evento y pasa el actor opuesto a
esta ruta. En el golpe normal, los argumentos relevantes salen de offsets del
objeto runtime: `+0xDC` es el parámetro del receptor que entra al mapeo final,
`+0xEA` selecciona su registro, `+0xF8` aporta el puntero de parámetros y
`+0x36F` aporta un byte de selección. El resultado mapeado se resta en
`object+0x4EC`; los acumuladores separados de daño, efecto secundario y stun
se actualizan en `+0x4A8`, `+0x4BC` y `+0x4C4`.

El valor de `+0xDC` es un bitfield de selección, no un daño directo. La rutina
`0x8C0A377A` lo usa para indexar el registro runtime `0x8C27CC0C`, con stride
`0x1F8`: los bits `0x30` seleccionan la fila y `0x0C` la columna. El payload
seleccionado está en `descriptor+0x10`. La ruta de parámetros continúa por
`0x8C0BCEE8 → 0x8C0BCF20 → 0x8C0BCF8C`, donde un directorio de offsets y
registros de 18 bytes entregan los campos usados por daño y stun. Esto conecta
el escalado por receptor con una estructura runtime concreta y explica por qué
el UNI aporta la acción/animación, mientras los valores finales viven en el
estado de personaje cargado por el ejecutable.

El lector de parámetros usa además la clasificación en `0x8C35B058` para
seleccionar una tabla con base `0x8C35B21C` y stride `0x98`. Dentro de ella,
`0x8C0BCF20` resuelve un registro mediante un directorio de offsets; la ruta
de campos usa registros de `0x12` bytes y `0x8C0BCFEE`/`0x8C0BCF8C` leen sus
lanes. Estos datos son la fuente runtime que debe cruzarse con el valor de
`+0xDC` para identificar a cada receptor.

La lectura de campos ya queda completamente expresada en el sidecar: los
selectores `0..9` leen bytes sin signo en los offsets reordenados
`[1,0,3,2,5,4,7,6,9,8]`; los selectores `10..13` leen bytes con signo en
`[0x0B,0x0A,0x0D,0x0C]`; y `14/15` leen los `u16` en `+0x0E/+0x10`.
`0x8C0BCF8C` obtiene además un `u16` del registro seleccionado por la ruta
secundaria y devuelve el byte bajo o alto según un flag. Esto cierra el mapa
de lanes del registro externo, aunque sus valores concretos siguen siendo
runtime y no se atribuyen al contenido del UNI.

La función `0x8C0A500C` añade otra capa verificable antes del resultado final:
según la categoría recibida, selecciona el campo 2, 3 u 8 del registro de
parámetros y aplica factores controlados por bits `0x00000001`, `0x00000004`,
`0x00000800` y `0x04000000`. El sidecar conserva esta selección y las fuentes
estáticas de los factores: `1.25`, `1.125` y `1.5` en representación float
little-endian. El nombre de gameplay de cada categoría y los valores runtime
que llegan como parámetros permanecen abiertos, así que no se convierten en
daño base universal.

La procedencia del valor receptor quedó enlazada con la inicialización de
objetos. El registro de descriptores parte de `0x8C27CC0C`, con stride
`0x1F8`; la selección estática es `base + 0x1F8*((value & 0x0C)>>2) +
4*((value & 0x30)>>4)`. En `0x8C0CCAA0`, la llamada indirecta de
`0x8C0CAD06` lleva el descriptor seleccionado al inicializador
`0x8C07961E`. Ese inicializador guarda sus dos argumentos en los campos
runtime `+0xDC` y `+0xEA`, y reinicia los demás campos de estado usados por la
ruta de combate. Esto prueba el enlace descriptor→objeto→parámetros; todavía
no prueba qué nombre de personaje ocupa cada slot, porque esa asociación se
resuelve con el roster cargado en runtime.

El valor que se entrega a ese inicializador se construye en
`0x8C0CABD6–0x8C0CAD06` como
`base_mode | ((index & 3)<<2) | ((group & 3)<<4) | (index & 3)`, con
`base_mode=0x0100` para la ruta normal y `0x0200` para la alternativa. Con
índices de `0..3` el dominio estático es finito y queda enumerado en
`descriptor_construction.domain` de cada sidecar. Los dos índices siguen
siendo valores runtime; por eso la enumeración de bits no se presenta como
una tabla de personajes.

El builder `0x8C0D0714` usa el campo `+0xEA` para consultar
`0x8C12F320`, con entradas de 4 bytes y dos candidatos por selector; el
sentinel estático es `0xFF`. Esto confirma que `+0xEA` participa en la
selección de pareja/asset del objeto, pero la tabla se rellena o se interpreta
con datos runtime y no contiene por sí sola los nombres del roster.

Después, `0x8C0A77F8` convierte el resultado en cuatro buckets de magnitud:
`0`, `1` para `-1..-10`, `2` para `-11..-30` y `3` para `<=-31`.
`0x8C0A784E` usa ese bucket junto con bits `0x0C` y `0x30` de un parámetro
runtime para elegir entre tablas de bytes. Por eso el daño visible no se
puede leer como un único word de Sec4 o Sec10: hay una transformación que
depende del status/parámetro del receptor.

La rutina `0x8C0A784E` copia diez bytes desde `0x8C11151C` y seis desde
`0x8C111526` antes de aplicar los buckets. La primera tabla contiene los
umbrales/offsets y la segunda los límites de clamp; ambas quedaron separadas
por longitud y offset en `ghidra_evidence.combat_damage_route.static_tables`.
La inicialización de objetos también conserva una fuente estática en
`0x8C27CCA0`, con grupos de `0x1F8` y entradas de `0x20`; el inicializador
lee el byte `+0x01` de cada entrada. La tabla se consume durante la creación
de objetos, pero su asociación final con nombres de personaje se completa en
runtime y sigue marcada como no resuelta.

Otra rama confirma que los parámetros de efecto viven fuera del archivo. La
función `0x8C06EAE4`, llamada desde cuatro sitios de gameplay, invoca mediante
tabla a `0x8C0BD116` con modos `1` y `0`, y consume los campos `0x0A`, `0x0C` y
`0x0E` del registro externo resuelto por la ruta de Sec17. Los dos primeros se
suman a acumuladores distintos; el último se multiplica por `100` antes de
pasar a otro acumulador junto con bits del descriptor. Esto confirma consumo
de parámetros de status/efecto, pero no permite nombrar esos campos como daño,
stun o cancelamiento de una acción UNI.

La misma función de aplicación separa otros efectos: `0x8C0A54E8` calcula un
efecto secundario desde otro campo de parámetro y puede suprimirlo con el bit
`0x10`; `0x8C0A5464` calcula el efecto de stun desde otro selector. Ambos
clampan los resultados no nulos y los acumulan por la ruta runtime. Por eso
los campos de daño, guardia y stun deben permanecer separados en la matriz.

El consumidor `0x8C0A55A4` deja tres modos observables: modo `0` es el golpe
normal y llama al mapeo dependiente del receptor; modo `1` es la rama guardada,
usa el selector `2` para daño y stun y no llama a ese mapeo final; modo `2` es
la rama alternativa, usa el selector `3` para daño y no calcula stun. Estos
modos son evidencia de control de flujo y no bastan por sí solos para nombrar
block damage o blockstun sin la captura de vida/estado correspondiente.

La captura secuencial de Ash contra Oswald aporta ahora un candidato de
contacto bloqueado: el atacante permanece en `actionID 91`, el receptor entra en
`actionID 39` y no cambia vida, stun ni guardia en 80 muestras, aplicando la
defensa 180 ms después del inicio del ataque. El cruce del
UNI de Oswald enlaza ese `actionID 39` con Sec4 entrada 26, comando `A001 24` y
`anim24`; los tres registros de esa animación solo contienen cajas de
guardia/vulnerabilidad y no contienen una caja de ataque. Esta cadena refuerza
la clasificación de block, pero el valor numérico de block damage y blockstun
permanece abierto hasta capturar el resultado de la rama modo 1.

La captura histórica de Ash contra Oswald da `6` para actionID `91` y `9`
para actionID `184`; la wiki aporta `7` y `10`, respectivamente. El patrón
observado es, por tanto, `wiki - 1` en dos golpes consecutivos del mismo
receptor. Eso es evidencia de una transformación común, pero todavía no
permite llamarla un modificador universal: ambos valores caben en el bucket
`1` (`-1..-10`) y la salida final pasa por la tabla seleccionada por el
receptor.

El dato de Ghidra permite precisar la hipótesis. Para Oswald activo en P2,
`object+0xDC=0x0105`, de modo que `(DC & 0x0C)>>2 = 1` y `(DC & 0x30)>>4 = 0`.
La rutina `0x8C0A784E` lee entonces el estado en
`0x8C27CBAB + 0x1F8*1`; en la instancia analizada ese byte es `0x1C`, que
selecciona la categoría alta (`>=9`) de la tabla de offsets/clamps. El mismo
camino de selección se usa para `91` y `184`; la diferencia entre ambos queda
conservada en la salida `6` frente a `9`. Esto favorece una tabla de daño por
receptor/categoría, con una corrección de al menos `-1` en esta pareja, y no
un valor de daño almacenado directamente en el UNI.

La conclusión operativa queda separada en tres niveles: `6` y `9` son daño
runtime confirmado contra Oswald; `7` y `10` son referencias externas de la
wiki; `wiki - 1` es una hipótesis de escalado para ese receptor y ese estado.
La repetición contra Gato aporta un contraejemplo que impide generalizarla:
`actionID 184` dejó una sola transición de vida `112→97` (delta bruto `15`),
con `charID=0x0D`, `+0xDC=0x0105`, `+0xEA=0x000D` y reacción `actionID 305`.
Ese `15` queda registrado como `observed-delta-only`, porque todavía no se ha
separado el componente de golpe de los acumuladores de efecto/stun. La captura
sí confirma que el resultado depende del receptor, pero no autoriza a sustituir
el `hit_damage=9` confirmado contra Oswald por un daño universal de 15.

El sidecar también incluye `combat_frame_data.runtime_probe`, derivado de
`rom_samples/kof_xi_hitboxes_20260330_204609.ndjson`. Ese registro tiene 6.007
frames, cajas de ataque/vulnerabilidad, vida, stun y guardia: muestra cambios
de vida y stun observables y permite enlazar eventos por frame. No contiene
`actionID` ni selector UNI, así que sus valores se conservan como evidencia
runtime de frame y todavía no se copian a las columnas por acción.
La captura sí observa los pares activos `0x00/0x02`, `0x01/0x02` y
`0x02/0x02`, y los IDs de equipo `0x00`, `0x01` y `0x02`; esto amplía el
control de receptores disponible, pero no permite comparar el mismo
`actionID` entre ellos porque el registro no conserva el selector UNI.

El resolvedor `0x8C0AD8AE` selecciona explícitamente los modos `0`, `1` y `2`
antes de llamar a `0x8C0A55A4`: el modo `0` es el golpe normal y aplica el
mapa del receptor; el modo `1` es la rama guardada/secundaria y usa los campos
`0x0B` y `0x02`; el modo `2` es la rama alternativa y no llama a `0x8C0A5464`.
El calculador `0x8C0A5464` clampa el resultado no nulo a uno, lo niega y lo
acumula en el campo de stun del actor. Esto cierra la topología estática de
daño/stun; no asigna números por acción porque la corrida de block disponible
fue un control negativo: el defensor entró en `actionID 2` y se alejó sin
contacto.

El lector auxiliar `0x8C0A500C` selecciona el campo `0x02`, `0x03` o `0x08`
según la categoría. La matriz diferencial con el SH-4 confirmó que los bits
`0x04` y `0x0800` comparten la rama `1.125`, suprimida cuando está activo
`0x01` o `0x04000000`; las ramas `1.25` y `1.5` se componen. El nombre de
gameplay de cada categoría permanece contextual. La recuperación en C y sus
límites están en `../runtime/ash-88-scaled-parameter-manual-c-2026-10-09.md`.
El lector de stun `0x8C0A5148` devuelve el campo `0x09` del registro, que en
un registro de 18 bytes corresponde al byte `+0x08`; el lector de bytes
`0x8C0BCF8C` selecciona la tabla runtime `1` y usa la máscara `0x0100` para
elegir el byte bajo o alto de cada palabra. Estos offsets y fórmulas quedan
en el sidecar como consumidores externos al `.UNI`.
