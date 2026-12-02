# Shen: supercancel controlado tras preparación con inputs

## Estado actual: control C equivalente

`f4-damage-cycles-warmup-manual-c-2026-10-10.json` pasa 2500 frames:
17331 muestras de objetos, 2331 temporales, jugadores y los tres contactos
iguales. El cierre conserva todos los bytes de 0x600 por objeto vivo.
No acredita contexto CPU, RAM global ni todos los supercancels.
Las secciones de divergencias siguientes conservan el historial del diagnóstico.

## Resultado

El escenario `recomp/scenarios/shen-warmup-grab-supercancel-adelheid.toml`
reproduce la cadena 206→207→216 contra Adelheid. La preparación usa movimientos
y especiales mediante inputs normales; no modifica RAM ni medidores.

| Frame de pelea | Evento nativo |
|---|---|
| 2270 | Shen inicia 206. |
| 2279 | Selecciona 207; primer contacto aceptado. |
| 2281 | Vida del receptor 112→102. |
| 2307 | Segundo contacto del agarre. |
| 2309 | Vida 102→91. |
| 2326 | Shen selecciona 216. |
| 2360 | Contacto del super. |
| 2362 | Vida 91→66. |

Estos daños describen este control, no valores universales del movimiento.
El primer escenario de 360 frames seleccionaba 206/207 pero no 216.
La preparación cambia recursos y contexto; todavía no se ha atribuido el gate
exacto de aceptación ni el coste del supercancel a sus consumidores.

## Comparación con C

Evidencia: `f4-shen-live-context-supercancel-manual-c-2026-10-10.json`.
En 2500 frames coinciden los campos de jugadores, acciones, vida y las tres
parejas de contacto. Se comparan 17331 muestras de objetos, incluidas 2331 de
objetos temporales, con registros completos de 0x600 bytes.

Queda una muestra diferente: Shen en +2327, offsets +0x277/+0x278/+0x279.
El original contiene [0,0,0] y C [32,17,192]. No se excluyen estos bytes del
criterio de equivalencia. La cadena completa sigue pendiente.

Se probó compartir el contexto CPU principal con los callbacks guest porque
el hook de acceso a dispositivos consulta `System::ctx.cycles`; anteriormente
los callbacks trabajaban sobre una copia. La comparación conserva la misma
diferencia: esta hipótesis no explica por sí sola los tres bytes.
La regresión de los controles previos y el rastreo de escrituras del buffer
se realizan por separado. No se declara equivalencia CPU ni RAM global.

## Rastreo del byte +0x277

`f4-shen-buffer277-writes-2026-10-10.json` conserva el rastreo de ambas
versiones en la ventana +2320..+2330. Las 23 escrituras del byte de Shen
coinciden en frame absoluto, PC, valor anterior y valor nuevo: se escribe 32
con PC 0x8C082DDA en frame 8287 y se limpia con PC 0x8C082D92 en 8288.
La igualdad de esta secuencia no prueba igualdad de ciclos dentro del frame;
el desajuste de la muestra puede estar relacionado con el orden respecto del
VBlank. Los otros dos bytes y esa relación temporal siguen pendientes.

El segundo rastreo, `f4-shen-buffer278-writes-2026-10-10.json`, también
coincide: +0x278 pasa de 0 a 17 con PC 0x8C08304E en frame 8287 y vuelve
a 0 con PC 0x8C082D9A en 8288. Este último es un store de 16 bits que limpia
+0x278 y +0x279; aún falta rastrear el valor alto antes de esa limpieza.

La regresión `f4-live-context-final-regressions-2026-10-10.json` pasa los ocho
controles previos (F3 hit/block/whiff, cuatro controles de proyectiles y agarre
Shen); sólo la cadena warmup mantiene la diferencia de +2327. El resultado
agregado sigue siendo divergence, no pass.

## Orden temporal confirmado

El rastreo con ciclos `f4-shen-buffer279-cycle-writes-2026-10-10.json`
confirma el valor alto 192 y su limpieza a 0 mediante 0x8C082D9A.
En frame absoluto 8288 (muestra de pelea +2327):

| Medida | Original | C |
|---|---:|---:|
| Ciclos CPU al limpiar +278/+279 | 27653684885 | 27653685013 |
| Ciclos CPU de la muestra | 27653685067 | 27653684988 |
| Muestra menos limpieza | +182 | -25 |

Así, el original se muestrea después de limpiar y C antes. Esto explica por
qué la muestra conserva [32,17,192] pese a ejecutar los mismos stores.
No cierra la equivalencia temporal: falta localizar el origen del desfase.
Las muestras de ciclos ya divergen durante algunos especiales del warmup
(+217/+396/+397/+577), aunque allí los objetos coinciden; no se atribuye todo
el desfase únicamente a la aceptación de 216.
La ventana estrecha de este rastreo no contiene todos los contactos; no se
usa como reemplazo del cotejo completo de 2500 frames y tres contactos.

## Aislamiento por funciones y primera corrección de costes

`f4-supercancel-override-isolation-2026-10-10.json` muestra que selector solo
y predicados solos conservan todos los objetos en 2500 frames. El grupo de
contacto/daño y el conjunto sin selector reproducen la muestra distinta.
Una segunda separación (`f4-supercancel-effect-override-isolation-2026-10-10.json`)
identifica tanto contacto solo como daño solo con diferencia en +2327;
distancia sola y los tres escaladores solos conservan los objetos.
No prueba que los escaladores tengan ciclos correctos.

El wrapper de `uni_record_contact_pair` omitía todos los ciclos. Se midieron
ocho variantes de disponibilidad de cola y orientación con el verificador
existente: 94..128 ciclos, fórmula `(cola_ocupada ? 94 : 126) + bit2_atacante
+ bit2_defensor`. Se capturan estos gates antes de modificar las colas.
Evidencia: `f4-contact-cycle-measurements-2026-10-10.json` y `.ndjson`.
La corrección ya está integrada; su regresión y cotejo de la cadena completa
siguen pendientes de resultado. Daño también omite ciclos y requiere trabajo.

El selector C omite además el poll de eventos de la rama de regreso de la tabla,
visible en el original 0x8C0A448E. Es una limitación independiente aún sin
corregir; el aislamiento no la identifica como causa de los tres bytes.

## Resultado después de corregir contacto

El control de contacto solo ya conserva los objetos en 2500 frames:
`artifacts/versus/f4-shen-contact-cycles-only-20261010`, comparado con baseline
del mismo build en `f4-contact-cycles-final-warmup-base-20261010`.
Con todos los overrides desaparecen los tres bytes del buffer, pero quedan dos
bytes distintos en +2327: +0x2A4 original 43/C 44 y +0x2B4 original 1/C 0.
Jugadores y los tres contactos siguen coincidiendo; el informe completo
`f4-contact-cycles-warmup-manual-c-2026-10-10.json` conserva divergence.

La medición del calculador de daño pasa sus 458 controles de retorno/RAM
externa y encuentra costes entre 661 y 1396 ciclos en esta captura de Ash.
`f4-damage-cycle-measurements-2026-10-10.json` y `.ndjson` conservan la matriz.
Esto demuestra que asignar un coste constante no cubre todas esas rutas;
falta recuperar los costes según ramas y sus helpers, y medir entradas Shen.

## Modelo de ciclos de daño integrado

Los companions de `uni.c` recuperan los costes desde los bloques SH-4:
resolución de tablas (41/54/57), selección de campo y recorrido de 32 flags,
helper de escala del receptor y recorrido de buckets. El calculador timed
suma sus propios bloques y helpers, incluido RNG, rechazo por base cero,
clamp y override a -1. No consume RNG adicional para medir el tiempo.
La matriz `f4-damage-cycle-model-2026-10-10.json` comprueba igualdad exacta
con los totales del intérprete en los 458 casos anteriores.
Una ruta de flags irrelevantes incluye dos branches seguidos: su coste extra
es 12 ciclos por bit, corregido tras la primera divergencia del modelo.

Los wrappers de parámetro, escala, bucket y calculador completo ya suman esos
costes. Las llamadas C internas se incluyen en el total superior y no se
vuelven a cargar mediante overrides. La regresión integrada sigue pendiente.
Estos totales no recuperan los puntos internos de poll ni registros CPU;
no se declara equivalencia temporal de interrupciones por este resultado.

## Entrada real de Shen y ejecución interrumpida por espacio

La captura de la primera llamada al bucket durante el agarre contra Adelheid,
`artifacts/versus/f4-shen-damage-bucket-entry-20261010/damage-bucket-entry.*`,
pasa también 458 variantes: totales de ciclos originales/modelados idénticos,
retorno y RAM externa iguales. Evidencia:
`f4-shen-damage-cycle-model-2026-10-10.json` y `.ndjson`.

La primera regresión con costes de daño (`f4-damage-cycles-final-*`) se
interrumpió por ENOSPC: registros truncados y lanzamientos incompletos.
No se usa para declarar el supercancel equivalente. Las capturas RAM antiguas
de diagnóstico se archivaron sin pérdida en `.ram.gz`, con hashes originales
verificados después de descomprimir; manifiestos
`f4-isolation-capture-archives-2026-10-10.json` y
`f4-diagnostic-capture-archives-2026-10-10.json`. Se restauran con
`gzip -dk ruta/capture.ram.gz`. Eventos y grabaciones Arcade se conservan.

La repetición limpia usa el prefijo `f4-damage-cycles-retry-*` y el mismo
binario del primer intento. Sus resultados se evaluarán separadamente de los
artefactos truncados. La regresión anterior a daño, con costes de contacto,
pasa ocho controles y mantiene una diferencia de objetos en +2327 del warmup:
`f4-contact-cycles-final-regressions-2026-10-10.json`.

## Cierre después de incorporar contacto y daño

La repetición limpia `f4-damage-cycles-retry-warmup-{base,c}-20261010`
completa 2500 frames y pasa el cotejo estricto con acción 216 requerida y
entrada al calculador C de daño. Las diferencias previas de buffer y campos
+2A4/+2B4 desaparecen sin excluir bytes. Las condiciones de build, escenario,
seed, equipos y flash coinciden según el comparador.
La regresión limpia pasa los nueve escenarios, incluidos los tres casos F3, cuatro controles de proyectiles, agarre y supercancel de Shen: `f4-damage-cycles-retry-regressions-2026-10-10.json`.

Los helpers de bucket también pasan costes originales/modelados en los 16
selectores y 416 límites de tablas existentes (432 casos; costes
115/136/157/161). El helper de receptor pasa 64 casos, pero todos toman la
rama de clase baja (35 ciclos): esto no valida las ramas de clase alta.
Evidencia: `f4-{bucket,receiver}-scale-cycle-model-2026-10-10.json`.

## Rastreo de recursos: base de contexto

La sonda inicial de recursos (`f4-shen-supercancel-resources-native-20261010`)
apuntaba por error a la estructura de selección de equipos 0x8C27CB54.
No contiene escrituras de recursos y no se interpreta como ausencia de costes.
Las capturas RAM ubican [600,12,112] en 0x8C27CBD8/DC/E0, es decir,
contexto 0x8C27CBA4 +34/+38/+3C. Se corrige el rastreo a ese contexto y
su segundo lado a +0x1F8. Estos nombres y offsets siguen siendo crudos.

La evidencia previa localiza la asignación pending de 216 en 0x8C075B3A,
dentro de 0x8C075A2C, y la confirmación vía 0x8C06E3A8 en el mismo frame.
Después llama 0x8C075952→0x8C0DC6B4. Esto identifica puntos para inspeccionar;
no atribuye todavía el coste o gate de recursos a esas funciones.

## Consumos observados y rutina que aplica los cambios

El rastreo nativo corregido completa 2500 frames (evento `complete`) y termina
con Shen en acción 0 y Adelheid con vida 66. La evidencia reproducible, hashes
y todas las escrituras que cambian recursos están en
`f4-shen-supercancel-resource-writes-2026-10-10.json`.

En +2326, al seleccionar el supercancel, el contexto P1 cambia:

| Campo crudo | Antes | Después | Delta | PC de escritura |
|---|---:|---:|---:|---|
| +0x38 | 124 | 12 | -112 | 0x8C0A5C5C |
| +0x3C | 224 | 112 | -112 | 0x8C0A5D14 |

Antes, +0x38 aumenta 8 en +2270, +2280 y +2308. Después, +0x3C
recupera 1 en +2339, +2352, +2365 y +2378, con escritura en 0x8C077936.
Esto distingue la deducción inmediata de la evolución posterior del medidor.

La lectura estática de 0x8C0A5BF0 confirma que recibe el actor en r4,
resuelve lado mediante `(actor[+0xDC] & 12) >> 2`, y usa como base de
cambios pendientes `actor +0x4A6`. Para el índice de recurso i y subíndice j,
lee un word con signo en `actor +0x4A6 +52 +6*i +2*j` y lo suma al
campo `0x8C27CBDC +0x1F8*lado +4*i`. Las instrucciones que producen
las dos deducciones observadas pertenecen a esta rutina. La rama del primer
recurso también consulta el flag actor+0x49C, máscara 0x04000000.

Esto atribuye la aplicación de los cambios, pero todavía no el productor
del delta -112 ni el gate de aceptación. No demuestra por sí solo que ambos
mínimos sean 112. Los nombres de los campos siguen siendo crudos.
La llamada 0x8C07D586 dentro de 0x8C07D548 apunta a 0x8C07EE94,
no directamente a 0x8C0A5BF0: falta seguir esa ruta de validación.

## Ruta estática de costes antes de la aplicación

0x8C07D548 no es sólo una comprobación: modifica los words de cambios
pendientes del actor. La parte de +0x4DA resta el coste calculado en
0x8C07D63A; la de +0x4E0 lo resta en 0x8C07D72E. Ambos offsets coinciden
con `+0x4A6 +52 +6*i`, i=0/1, que después consume 0x8C0A5BF0.

Para el segundo campo, si actor+0x3C2 <=1, llama 0x8C07EE94 y fija coste
112 cuando el resultado contiene bit 1 o bit 2 (PC 0x8C07D67E o
0x8C07D6AC). Después ajusta ese coste según actor+0x3C1: bit 0x80 suma
448; bit 0x40 activa una transformación en coma flotante. La primera parte
usa actor+0x3C0 y bit 0x80 suma 560. Esto impide generalizar el consumo
112 observado a todos los estados.

0x8C07EE94 clasifica los nibbles altos devueltos por un helper para acción
actual y destino, con una tabla de casos 0x40/0x50/0x60 y un flag adicional.
No lee directamente los dos medidores. Por tanto todavía no se atribuye aquí
el requisito de recursos de aceptación. La sonda de entrada nativa a
0x8C0A5BF0 se ha lanzado en la ventana +2326/+2327 para inspeccionar el actor
antes de consumir sus cambios; su resultado debe evaluarse antes de usarlo
como confirmación dinámica de esta ruta.

La primera repetición termina correctamente, pero no genera snapshot: se
solicitó 0x8C0A5BF2, que es un `add`, no una escritura. Se repite con el
`sts.l` real 0x8C0A5BF0. La sonda existente asume entrada `store_pc-2` y
SP `r15+24`, contratos que no aplican a este prólogo; la lectura posterior
usará el PC real y reconstruirá SP según `sts.l` (+4), sin aceptar esos
campos derivados del JSON como contexto de entrada validado.

## Confirmación dinámica de cambios pendientes

La repetición `f4-shen-resource-apply-entry-store-20261010` completa 2500
frames. En el primer store del prólogo real 0x8C0A5BF0, frame absoluto
8287 (+2326), r4 identifica a Shen 0x8C19711C y PR es 0x8C076822.
El actor ya está en acción 216, tiene words +0x4DA y +0x4E0 iguales a
-112 y los otros cuatro words de esas filas en cero. Sus bytes +0x3C0,
+0x3C1 y +0x3C2 son cero. Esto confirma los deltas antes de aplicarlos y
la ausencia de flags modificadores en el control; no prueba qué gate aceptó
el comando ni que 112 sea un mínimo universal.

Evidencia: `f4-shen-resource-pending-entry-2026-10-10.json`. El nombre de
snapshot `entry-8c0a5bee` refleja una suposición del diagnóstico, no la
entrada real. Los campos derivados de entrada/SP de ese JSON no se usan
como prueba de contexto CPU.

## Flags durante el cálculo: corrección del alcance temporal

La captura `f4-shen-resource-cost-selector-entries-20261010` termina los
2500 frames y localiza dos entradas en frame 8287. En 0x8C07CC98, Shen
sigue en acción 207, destino +0x3BA=207 y cambios pendientes cero; PR
0x8C0A4470 confirma la llamada desde el selector. En 0x8C07D548, PR
0x8C07CFC2 confirma la llamada desde el matcher 0x8C07CD44, acción actual
207 y destino +0x3BA=216. Los cambios pendientes aún son cero.

En esta segunda entrada, +0x3C0=0x44, +0x3C1=0 y +0x3C2=0. Por tanto,
los flags cero observados al aplicar recursos no describen el cálculo anterior.
La rama bit 0x40 de +0x3C0 añade
`112 * (((flag >> 2) & 7) + (flag & 3)/4)` al coste base antes de truncar;
0x44 añade exactamente 112. Las constantes de ROM son 4.0 y 112.0.
Esto identifica un aporte al primer coste; la captura de entrada no demuestra
por sí sola todos los resultados intermedios de la función ni el gate mínimo.
El segundo campo usa +0x3C1 y clasificación de acciones, que debe terminar
por atribuirse con una prueba aislada. Evidencia:
`f4-shen-resource-cost-selector-entries-2026-10-10.json`.

## Comprobación estática de disponibilidad de dos recursos

El callback 0x8C07E94C pertenece a la tabla de validadores de comando
0x8C12A440 (índice 5, de 12), invocada por 0x8C07DD38. Recibe actor r4
 y descriptor candidato r5. Consulta ambos recursos mediante 0x8C0A5A50,
selector r5=0/1 y lado extraído de actor+0xDC; conserva los resultados como
words. Para el primer recurso añade al coste base
`112*((descriptor[34]>>2)&7) + 28*(descriptor[34]&3)`; el segundo usa
análogamente descriptor[35]. La clasificación 0x8C07EE94 determina el
coste base de cancelación; para el segundo recurso sus bits 1/2 fijan 112,
y bit 4 fija cero, salvo ramas omitidas por descriptor[42]>1.

Los puntos 0x8C07EA30 y 0x8C07EADE comparan con signo disponibilidad >=
coste. La función devuelve 1 sólo cuando ambas comparaciones pasan, y 0
si cualquiera falla. Esto localiza el gate; los mínimos del caso Shen
requieren sus argumentos reales y comprobación de límites. Se lanzó la
captura nativa `f4-shen-resource-gate-entry-20261010` para esa atribución.

## Gate confirmado para el descriptor de Shen 216

La captura termina 2500 frames y registra 0x8C07E94C en frame 8287,
actor Shen 0x8C19711C, descriptor 0x8C00EEBC y PR 0x8C07DD60.
El descriptor propone acción 216, bytes [34,35]=[0x44,0], byte [42]=0.
La prueba aislada ejecuta el SH-4 original con 25 combinaciones de recursos:
primer campo 0/111/112/113/124, segundo 0/111/112/113/224. Todos los
resultados corresponden a `primero >=112 && segundo >=112`: 111 en
cualquiera rechaza; 112 en ambos acepta. Se modifican únicamente los dos
medidores sobre RAM capturada y se usa stack sintético, sin interrupciones.
No es una repetición de la cadena completa de input ni una comparación C.

El primer mínimo viene del byte 0x44 (una unidad de 112); el segundo
combina descriptor[35]=0 con la clasificación de cancelación que fija 112.
La comprobación es sólo uno de los 12 validadores de 0x8C07DD38.
Otros validadores pueden rechazar aun con recursos suficientes. No se
extrapola a otros personajes, orientaciones o estados.

Evidencia: `f4-shen-resource-gate-boundaries-2026-10-10.{json,ndjson}`.
Receta: `KOFXI_DIAG_RESOURCE_GATE_DESCRIPTOR=0x8c00eebc
build/recomp/kofxi_verify_uni_action_selector <snapshot.ram> 0x8c19711c`.

## Límites en el selector completo, con comparación C-vs-SH-4

El diagnóstico `KOFXI_DIAG_RESOURCE_SELECTOR_BOUNDARIES=1` reinicia
0x8C0A4410 con la RAM capturada antes del callback 0x8C07CC98. Conserva
los buffers y estado de Shen 207 y varía sólo los dos recursos, con stack
sintético e interrupciones desactivadas. En 25 combinaciones, 9 aceptan
216 y 16 devuelven 0xFFFFFFFF; el criterio sigue siendo ambos >=112.
En aceptación los dos cambios pendientes son -112, en rechazo son cero.
La versión C del dispatcher coincide en resultado y todos los 0x600 bytes
del actor en cada caso. Sus callbacks de candidato siguen ejecutando SH-4:
esto no acredita un gate recuperado en C ni todo el combate o RAM global.
Tampoco reproduce un frame completo con entrada nueva, eventos o dispositivos.

Evidencia: `f4-shen-resource-selector-boundaries-2026-10-10.{json,ndjson}`.
La prueba amplía el predicado aislado a la selección completa en el contexto
congelado y confirma que no se consumen recursos pendientes al rechazar.
Quedan otras orientaciones/receptores y pruebas de la cadena en frames reales.

## Lectura de recursos recuperada en C

`uni_team_resource_raw(side,index)` recupera 0x8C0A5A50: lee un uint32
 en `0x8C27CBDC +0x1F8*side +4*index`, sin límites ni truncado adicional.
El store de word del helper original es privado de stack y no cambia r0;
el predicado 0x8C07E94C sí conserva después sólo el word con signo.
Los 28 casos de ambos lados, índices 0/1 y valores
0/112/32767/32768/65535/65536/0xFFFFFFFF pasan C-vs-SH-4 en retorno.
No se habilita todavía como override runtime: faltan efectos de contexto,
stack y coste si se sustituye la llamada guest.

Evidencia: `f4-team-resource-reader-c-2026-10-10.{json,ndjson}`.
Diagnóstico: `KOFXI_DIAG_TEAM_RESOURCE_READ=1` en el verificador de selector.
El clasificador de acciones usado por 0x8C07EE94 llama 0x8C0B6388,
confirmado desde el literal 0x8C07EF10; es la siguiente dependencia por
recuperar para trasladar el gate de recursos a C sin callbacks nativos.

## Clasificación de acciones recuperada en C

`uni_action_classification(selector,variant,action)` recupera 0x8C0B6388 y
su resolver 0x8C0BCA26: remap selector word en 0x8C35B058, puntero de
registro 0x8C35B1FC +0x98*row, offset de variante byte con fallback FFFF
al primer offset, segundo offset word y byte en +80+action word. El nibble
alto indexa la tabla de 16 bytes 0x8C111630; el retorno es byte con signo.
La rama de puntero nulo utiliza índice cero de esa tabla.

En el contexto capturado de Shen pasan 512 valores de action C-vs-SH-4.
Los valores fuera del inventario de movimientos válido prueban lecturas,
no 512 acciones jugables. Todavía no se cubren otras variantes, personajes,
ramas sintéticas de null/fallback, tabla modificada, efectos CPU ni costes.
No está activado como override runtime.

La acción 207 devuelve 0x40 y 216 devuelve 0x50; 0x8C07EE94 clasifica
esta transición con resultado bit 1, que fija el segundo coste base de 112
según el código ya inspeccionado. Esta atribución estática requiere cotejar
la clasificación de transición completa al recuperarla en C.
Evidencia: `f4-shen-action-classification-c-2026-10-10.{json,ndjson}`.

## Clasificación de cancelación y gate recuperados en C

`uni_action_cancel_classification` recupera 0x8C07EE94 y pasa 245 casos
con representantes de las siete clases presentes en Shen y cinco flags.
Clase actual 0x40 y destino 0x50/0x60 devuelve 1; 0x50/0x60 hacia 0x50
 devuelve 1 y hacia 0x60 devuelve 2. 0x40→0x40 devuelve 4 si la máscara
0x00800010 del flag está activa, y cero si no. Las demás ramas devuelven cero.
Ambas clases se resuelven mediante el clasificador C ya cotejado.

`uni_command_resources_available` recupera 0x8C07E94C con dependencias
enteramente C: lector de recursos, clases y clasificación de transición.
Conserva la reducción de disponibilidad a word con signo y el coste del
descriptor; descriptor[42]>1 omite el coste base de cancelación. Los 25
casos de límites del descriptor capturado pasan retorno C-vs-SH-4.
No se activa como override runtime todavía: falta preservar efectos CPU,
stack, ciclos y llamadas frente a eventos, además de ampliar descriptores,
orientaciones y otras ramas. El lote del selector anterior mantiene callbacks
nativos; no se presenta como integración de este nuevo gate C.

Evidencia: `f4-shen-cancel-classification-c-2026-10-10.{json,ndjson}` y
`f4-shen-resource-gate-c-2026-10-10.{json,ndjson}`.

## Ampliación de ramas del gate: 24.576 variantes

La comprobación C-vs-SH-4 del gate pasa 24.576 retornos sobre el contexto
capturado de Shen 207→216. Se recorre cada byte de coste descriptor+34 y
+35 de 0 a 255 independientemente, modo +42 en 0/1/2/255 y ambos lados
lógicos de recursos. Para cada combinación se prueban coste-1, coste,
coste+1, 65536+coste, 32768 y 0xFFFFFFFF. Esto verifica la rama que omite
clasificación según modo y los efectos de reducir disponibilidad a word con
signo. El coste modelado sólo genera entradas; el resultado SH-4 es el oráculo.
No se cambia orientación física ni rival ni se recorren todas las parejas de
bytes simultáneamente. La comparación sigue siendo de retorno sin contexto,
stack, ciclos o integración en replay.

Evidencia: `f4-shen-resource-gate-variants-c-2026-10-10.{json,ndjson}`.
Receta: `KOFXI_DIAG_RESOURCE_GATE_VARIANTS=0x8c00eebc` en el verificador,
con la misma captura de gate y actor documentados antes.

## Adaptador del lector: registros, stack y ciclos

El adaptador compartido `recomp/devices/uni_resource_abi.h` ejecuta el
lector C y reproduce los tres stores de frame privado: side en SP-4, índice
en SP-8 y word de retorno en SP-10. Conserva SP final, PR y SR/T,
restaura r1=index*4, r2=0x8C27CBDC, r3=504 y MACL=side*504; suma 17
ciclos, coincidentes con el intérprete y el bloque traducido. También conserva
el poll de entrada cuando un evento está pendiente, pero esa rama todavía
no está ejercitada en la prueba aislada.

Los 28 casos pasan registros enteros declarados, ciclos y RAM completa de
16 MiB, sin excluir el stack. Evidencia:
`f4-team-resource-reader-abi-2026-10-10.{json,ndjson}`.
Se registra la opción `KOFXI_C_FUNCS=uni_team_resource_raw` en runtime.
Las repeticiones nativa y con ese único override están en curso con mismo
build y 2500 frames previstos: `f4-resource-reader-runtime-{base,c}-20261010`.
Su resultado debe evaluarse antes de declarar el adaptador integrado.

## Primera integración del lector: estado equivalente

Las dos repeticiones `f4-resource-reader-runtime-{base,c}-20261010`
terminan 2500 frames con mismo build, inputs y flash. Coinciden jugadores,
17.331 registros completos de objetos y los tres contactos; ambos seleccionan
216. El candidato solicitó sólo `uni_team_resource_raw`. Esta primera
repetición no instrumentó entrada explícita al adaptador, por lo que su
reporte acredita estado equivalente, no una prueba independiente de que
se ejecutó ese override. Evidencia: `f4-resource-reader-runtime-state-2026-10-10.json`.

Se añade telemetry de primera entrada al adaptador y se prepara una segunda
comparación con todos los módulos C activos. Debe tener el mismo binario
nativo/candidato y evidencia `uni_team_resource_raw` antes de ampliar el cierre.

## Lector integrado con todos los módulos C: 2500 frames equivalentes

La repetición `f4-resource-reader-runtime-all-{base,c}-20261010` completa
2500 frames, mismo binario y condiciones iniciales. El candidato solicita
`all` y su telemetry confirma la entrada a `uni_team_resource_raw`.
El comparador estricto exige acción 216 y entrada al calculador C de daño:
pasan jugadores, 17.331 registros de objetos completos, 2331 muestras de
objetos temporales y los tres contactos. No hay bytes excluidos ni muestras
distintas. Evidencia: `f4-resource-reader-runtime-all-c-2026-10-10.json`.
Se está ampliando la regresión a los otros ocho escenarios del corpus.

La siguiente dependencia, clasificador de acciones, mide 178 ciclos en los
512 valores de acción sobre la rama real de Shen variante 0. Se registran
r1/r2/r3/T, pero no se declara todavía un adaptador ni coste universal:
faltan ramas null, fallback y otras variantes. Evidencia:
`f4-shen-action-classification-context-2026-10-10.{json,ndjson}`.

## Regresión de nueve escenarios y ramas del clasificador

Los otros ocho escenarios completan y pasan después de integrar el lector:
agarre Shen (300 frames), Ash B hit/block/whiff y cuatro controles de
proyectiles (180 frames cada uno). Todos comparten binario con el supercancel
2500f y confirman entrada al lector C. Se cotejan jugadores y registros
completos de objetos; en controles de agarre/proyectil/supercancel se cotejan
también contactos. Consolidado:
`f4-resource-reader-nine-regressions-2026-10-10.json`.

El clasificador pasa 2048 variantes sintéticas de retorno y modelo de ciclos:
puntero nulo, offset normal, fallback FFFF y truncado byte de variante; cada
raw byte y tabla de salida con valores negativos. Costes 145/178/181, según
rama. Se implementa `uni_action_classification_cycles`; aún falta un adaptador
que preserve frame/contexto y eventos para activar el clasificador en runtime.
Evidencia: `f4-action-classification-variants-c-2026-10-10.{json,ndjson}`.

### Clasificador: contrato de registros y pila (2026-10-10)

El adaptador compartido `recomp/devices/uni_action_abi.h` reconstruye el
frame de 52 bytes, los restos de pila de la copia de tabla y del resolver,
la clasificación con signo y los registros temporales. El diagnóstico
`KOFXI_DIAG_ACTION_CLASSIFICATION_VARIANTS=1` compara ahora también r0..r15,
PR, SR/T, MACL/MACH, ciclos y los 16 MiB de RAM completos.

Los 2048 casos pasan, incluyendo puntero nulo, offset normal, fallback
FFFF, truncación del variant y tabla con bytes negativos. Evidencia:
`f4-action-classification-abi-2026-10-10.json` y su NDJSON.

El adaptador sigue sin registro en runtime. El comparador no ejercita
interrupciones pendientes, PC, FPU ni registros bancados. Antes de integrarlo
hay que preservar los puntos de atención de eventos de la copia y del
resolver; la igualdad aislada no prueba ese contrato temporal.

### Puntos de eventos del clasificador

La copia de tabla es una función traducida de biblioteca, no un servicio
HLE del runtime. Su bucle atiende eventos en tres saltos hacia atrás.
Sin trabajo de IRQ intercalado, los polls del conjunto ocurren en ciclos
relativos 0 (clasificador), 18 (entrada de copia), 43/61/79 (bucle de copia)
y 109 (entrada del resolver). La copia consume 82 ciclos.

`copy_classification_table` conserva ahora esos puntos internos, registros
y stores con PC original. La reconstrucción completa sigue pasando los
2048 casos de ABI/RAM: `f4-action-classification-copy-abi-2026-10-10.json`.
Esta ejecución mantiene eventos desactivados; el calendario proviene de
inspección de los cuerpos generados. Aún faltan el PR y contexto de las
llamadas en los polls del adaptador exterior, atención de IRQ real y
retornos no locales. No se activó un override en el juego.

### Scheduler observado en los seis límites

El adaptador exterior ahora establece PR `0x8C0B63AC` para la copia y
`0x8C0B63BE` para el resolver, y comprueba eventos en la entrada del
clasificador y del resolver. El retorno restaura PR desde la pila.
El coste de rama se calcula tras resolver el puntero, sin anticipar
lecturas de clasificación antes de las comprobaciones de eventos.

`KOFXI_DIAG_CLASSIFICATION_POLLS=1`, combinado con el diagnóstico de
variantes, instala un observador que fuerza las seis llamadas `on_poll`.
Pasaron 2048 casos / 12288 llamadas, verificando PC, PR, SP y ciclo de
cada comprobación, además del contrato entero y RAM completos al retorno.
Evidencia: `f4-action-classification-polls-2026-10-10.json`.

El observador vuelve inmediatamente: esto no ejercita un handler real,
un cambio de tarea ni retorno no local. El override sigue sin activarse.

### Clasificador integrado de forma experimental

`KOFXI_C_ACTION_CLASSIFICATION=1` activa el override `0x8C0B6388`.
Las llamadas a la copia y al resolver usan `call_guest_direct` con cuerpos
C y el contrato original de pila/PR, conservando los frames de retorno
que utiliza el runtime para su fastpath RTE. La opción no forma parte de
`KOFXI_C_FUNCS=all` mientras falta ampliar el corpus.

Se ejecutaron dos sesiones del mismo binario y escenario de 2500 frames,
ambas con los overrides ya aceptados `all`, cambiando únicamente la opción
del clasificador. Se confirmó entrada C y acción 216. Pasan todos los
campos de jugadores, pertenencia de objetos vivos, 0x600 bytes completos
por objeto y tres contactos: 17331 muestras, 2331 temporales. Evidencia:
`f4-action-classification-runtime-2026-10-10.json`.

El comparador permite este control incremental mediante
`--classifier-increment`, exige la selección experimental y entrada del
clasificador y toma contactos C de ambas sesiones. No altera el contrato
del control habitual baseline SH-4 contra `all`. El runner registra la
opción experimental en sus metadatos.

Este replay no prueba que una IRQ haya caído en cada poll particular del
clasificador; tampoco prueba igualdad global de CPU, RAM o dispositivos.
Faltan las ocho regresiones cortas y controles específicos de cambios de
tarea/retornos no locales antes de aceptarlo por defecto.

### Contexto de la clasificación de transición

Se amplió el diagnóstico de las 245 combinaciones de clases/flags de
`0x8C07EE94` para registrar ciclos, r1/r2/r3 y T. Los retornos C siguen
coincidiendo. Los costes observados abarcan 410..433 ciclos; clase 0x40
a 0x50 consume 429, incluyendo ambas llamadas de clasificación.
`f4-cancel-classification-context-2026-10-10.json` agrupa costes por clases,
y el NDJSON conserva cada combinación. No es todavía una comparación de
ABI del adaptador C; los registros y ciclos son observaciones nativas.

### Nueve regresiones del clasificador aceptadas

Los ocho controles cortos pasan con entrada del clasificador C confirmada
en cada uno: Shen 300 frames, hit/block/far-whiff de Ash 180 cada uno,
choque de proyectiles, proyectiles individuales de Ash/Iori y Ash fuerte
180 cada uno. Se comparan campos de jugadores y 0x600 bytes de todos los
objetos vivos; los cinco controles de agarre/proyectiles también comparan
contactos. Ambos lados usan `all`, cambiando sólo el clasificador.

Junto al warmup 2500, los nueve controles comparten el mismo hash de binario
y pasan: `f4-action-classification-nine-regressions-2026-10-10.json`. Las
capturas RAM de los escenarios cortos se omitieron en copias temporales
del TOML para no duplicar snapshots; las muestras completas por objeto
sí se conservaron. El clasificador sigue experimental: falta cobertura
de interrupciones dirigidas y cambios de tarea, sin afirmar equivalencia
global. La siguiente dependencia es `0x8C07EE94` antes del gate de recursos.

### ABI de la clasificación de transición en C

`call_cancel_classification` recupera el frame de 24 bytes de `0x8C07EE94`,
los argumentos truncados/signados que recibe cada clasificador, ambas
pilas internas, la lectura del quinto argumento en el SP de entrada y
los costes de cada rama. No usa callbacks traducidos para la clasificación.
El camino opcional con frames de runtime aún no tiene override registrado.

Pasan las 245 combinaciones del selector/variant de Shen: siete clases
por siete clases por cinco flags. Se compararon r0..r15, PR, SR/T,
MACL/MACH, ciclos y los 16 MiB de RAM completos. Con el observador de
eventos también pasan 3185 polls (13 por caso), verificando PC/PR/SP/ciclo.
Evidencia: `f4-cancel-classification-abi-polls-2026-10-10.json`.

Los offsets de polls son 0,26,44,69,87,105,135,217,235,260,278,296,326
para estas dos búsquedas normales de 178 ciclos. La copia y el resolver
conservan sus puntos internos. Esto no prueba handler IRQ real, cambio
de tarea, retorno no local, variante nula/fallback en ambas llamadas ni
integración del gate de recursos. Siguiente paso: override experimental
de transición y comparación del supercancel completo.

### Preparación del adaptador del gate de recursos

La inspección de `0x8C07E94C` confirma un frame de 36 bytes (PR +32):
con F=SPentrada-36, guarda actor en F+28, descriptor en F+24, lado en
F+20 y recursos como words en F+8/F+10. Inicializa costes en F/F+12
y clasificación en F+7. Las llamadas al lector entran tras 21 y 44
ciclos relativos, contando sus 17 ciclos por retorno.

Si descriptor[42]<=1, apila actor[0xF8] en F-4 como quinto argumento
de `0x8C07EE94`; selector word proviene de actor+EA, variante byte de
actor+F7, acción actual word de actor+EC y objetivo word de descriptor+0.
El clasificador de transición entra a ciclo relativo 86, sin trabajo IRQ
intercalado. Su frame es de 24 bytes adicionales; las búsquedas anidadas
pueden llegar hasta SPentrada-128 durante la copia de tabla.

Estas posiciones proceden de inspección del código generado. No hay
aún adaptador ni comparación de ABI del gate; evitan reutilizar el
SP inferido incorrectamente por los metadatos de capturas antiguas.

### Transición integrada de forma experimental

`KOFXI_C_CANCEL_CLASSIFICATION=1` activa el override de `0x8C07EE94`.
Sus dos llamadas al clasificador usan cuerpos C y frames de runtime.
Se repitieron 2500 frames con el mismo binario, escenario, seed y flash: 
baseline `all` + clasificador de acción C, candidato añade únicamente
clasificación de transición C. `--cancel-increment` exige esa configuración
y entrada del nuevo override.

Pasa el control completo: acción 216 observada en ambas sesiones, entrada
de transición C confirmada, 17331 muestras de objetos (2331 temporales),
campos de jugadores y 0x600 bytes por objeto iguales, tres contactos
iguales. Evidencia: `f4-cancel-classification-runtime-2026-10-10.json`.

Sigue opt-in y fuera de `all`. No prueba IRQ dirigida, cambio de tarea,
retorno no local ni igualdad global de CPU/RAM/dispositivos. Faltan las
regresiones cortas y el adaptador del gate; no cierra el punto F4 de
recursos ni aceptación/rechazo por frame en otras orientaciones/receptores.

### Corrección del contrato temporal del gate: dos transiciones

La lectura completa de `0x8C07E94C` muestra dos llamadas a `0x8C07EE94`
si el modo lo permite, en PC `0x8C07E9B0` y `0x8C07EA6A`, con retornos
`0x8C07E9B4` y `0x8C07EA6E`. La segunda ocurre aun si el primer recurso
falla; al final se comprueba que el contador de recursos aceptados sea 2.
La condición descriptor[42]<=1 se vuelve a leer antes de cada llamada.

El C funcional actual sólo necesita una clasificación para el valor
final, porque el primer coste base permanece cero; los controles de
retorno no acreditan el número de llamadas. El adaptador de contexto
debe ejecutar ambas: sus stores/pila y polls son observables. La segunda
reutiliza la zona de pila y deja su PR y temporales hasta el epílogo.
El resumen anterior de frame/primera llamada sigue válido, pero no era
un inventario completo de las llamadas. Este punto debe conservarse al
integrar el gate, sin usar una sola clasificación y compensar ciclos.

El perfil existente de los 25 límites confirma el coste de ambas llamadas:
cada transición capturada cuesta 429 ciclos. El gate tarda 1063 si ambos
recursos fallan, 1065 si sólo uno pasa y 1066 si ambos pasan. La segunda
transición entra a +584 si falla el primer recurso y +586 si pasa.
El modelo capturado coincide en 25/25: 
`f4-resource-gate-captured-cycle-model-2026-10-10.json`. No generaliza
a otros descriptors, modos, clases o IRQ intercaladas.

### Regresiones de la transición integradas

Los ocho controles cortos pasan con el mismo binario que el warmup 2500:
Shen 300 y siete escenarios de 180 frames. En todos coinciden campos de
jugadores y registros completos de objetos vivos; los cinco controles
de agarre/proyectiles también pasan contactos y exigen entrada C.

El conjunto de nueve pasa, pero sólo seis ejercitan el nuevo override:
Shen, choque, Ash individual, Iori individual, Ash fuerte y warmup.
Hit/block/far-whiff de F3 no entran a la transición; son regresiones de
comportamiento, no cobertura de la función. Evidencia consolidada:
`f4-cancel-classification-nine-regressions-2026-10-10.json`. Sigue opt-in
mientras faltan el gate y pruebas dirigidas de IRQ/cambios de tarea.

### Adaptador del gate de recursos: registros y RAM completos

`recomp/devices/uni_resource_gate_abi.h` reconstruye `0x8C07E94C` con
las dos lecturas de recursos y ambas clasificaciones de transición,
conservando sus pilas y costes de rama. No hay callbacks traducidos en
este camino C. El helper admite frames de llamadas de runtime, pero aún
no tiene override registrado.

Pasan los 25 límites del descriptor capturado y 24576 variantes de
ambos lados, modos 0/1/2/255, bytes 34/35 por separado y límites de signo.
Se compararon r0..r15, PR, SR/T, MACL/MACH, ciclos y los 16 MiB de RAM
completos. Evidencia: `f4-resource-gate-abi-2026-10-10.json` y sus NDJSON.

La transición sigue siendo Shen 207→216; no cubre las otras clases de
cancelación, ambos bytes de coste simultáneamente, orientaciones ni
receptores. Eventos están desactivados; tampoco se compararon PC/FPU/
registros bancados ni trazas de accesos. Faltan polls observados, matriz
de clases y comparación dentro del juego antes de integrarlo por defecto.

### Gate: clases y scheduler observado

`KOFXI_DIAG_RESOURCE_GATE_CLASSES=<descriptor>` amplía el control de
ABI a siete clases actuales por siete clases objetivo, cinco flags,
modos 0/2 y recursos 0/112 en ambos campos: 1960 casos PASS. Incluye
las ramas de transición 0/1/2/4, aceptación/rechazo y modo sin llamadas.
Coinciden registros enteros, ciclos y los 16 MiB de RAM completos.

El diagnóstico de 25 límites capturados también admite
`KOFXI_DIAG_CLASSIFICATION_POLLS=1`: fuerza 29 polls por caso y verifica
PC, PR, SP y ciclo. Pasan 725 polls. Confirma ambas llamadas, incluidos
los +584/+586 de la segunda según el resultado del primer recurso y
la profundidad SPentrada-128 de las copias internas. Evidencia:
`f4-resource-gate-classes-polls-2026-10-10.json`.

No es un handler real de IRQ ni una prueba de cambios de tarea. El
control de polls restringe explícitamente el descriptor a Shen 207→216;
la matriz de clases utiliza representantes del mismo selector/variant.
El gate sigue sin override runtime; siguiente paso es la integración
experimental y comparación completa del supercancel natural.

### Gate integrado de forma experimental

`KOFXI_C_RESOURCE_GATE=1` activa `0x8C07E94C`, fuera de `all`. Usa
las dos lecturas de recursos y ambas transiciones C con frames de runtime.
Se compararon 2500 frames del mismo binario y escenario natural: baseline
`all` + ambos clasificadores C; candidato añade sólo gate C.
`--gate-increment` exige esa selección y entrada C del gate.

Pasa: acción 216 observada, entrada gate confirmada, 17331 muestras de
objetos (2331 temporales), campos de jugadores y 0x600 bytes por objeto
iguales, tres contactos iguales. Evidencia:
`f4-resource-gate-runtime-2026-10-10.json`. No prueba aceptación/rechazo
de toda la cadena a 111/112/113 en frames reales, otras orientaciones/
receptores ni IRQ dirigida; no hay equivalencia global de CPU/RAM/devices.
Faltan las ocho regresiones cortas y los controles de límites durante
el procesamiento de inputs. Gate y clasificadores siguen experimentales.

### Rama de clases no reconocidas

La revisión de `0x8C07EE94` encontró dos BRA en la salida de clases
fuera de 0..0x60 (EF08→EF90→EF98); el adaptador sólo contaba uno.
Un diagnóstico sintético reemplazó tabla[3] por 0x70 y reprodujo el
defecto: retorno correcto, 423 ciclos nativos frente a 421 del adaptador.
Se añadió el coste de dos ciclos del salto omitido.

Después pasan 245 casos por cada tabla sintética 0x70/0x80/0xF0 y 245
con la tabla normal, comparando ABI entero, ciclos y RAM completa.
También pasan los 1960 casos del gate tras la corrección. Evidencia:
`f4-cancel-unknown-classes-2026-10-10.json`. Es cobertura de rama
sintética, no una afirmación de que Shen use esas clases en gameplay.
El boot fue reconstruido; las regresiones siguientes usan su nuevo hash.

### Nueve regresiones del gate y preparación de límites por frame

Con el binario corregido para clases no reconocidas, pasan los nueve
controles incrementales: warmup 2500, Shen 300 y siete controles de 180
frames. Todos conservan campos de jugadores y objetos vivos completos;
los seis controles de agarre/supercancel/proyectiles también comparan
contactos y confirman entrada del gate C. Los pilotos F3 hit/block/far-whiff
no entran al gate. Evidencia: `f4-resource-gate-nine-regressions-2026-10-10.json`.

El driver admite `[[resource_controls]]` con player/at/first/second.
Es una intervención diagnóstica única en el frame solicitado, antes de
aplicar sus inputs y tomar la muestra: escribe los dos recursos raw del
lado, con PC host 0 y evento `resource_override` que registra dirección,
valores anteriores/nuevos, frame y ciclos. Rechaza controles duplicados
y falla si termina sin aplicarlos. No representa acumulación natural.

Se preparó `shen-supercancel-resources-111-112.toml`: mismos inputs
del warmup, una intervención 111/112 en +2324. Las dos sesiones para
comparar gate nativo contra C están iniciadas; todavía no hay conclusión
sobre aceptación/rechazo por frame. No se modificaron ROMs ni saves del usuario.

### Primer límite durante inputs: 111/112

Las dos sesiones 2500 del control `shen-supercancel-resources-111-112`
terminaron. Ambas aplican exactamente una intervención host en +2324,
antes de los inputs: recursos 124/224→111/112 en direcciones
0x8C27CBDC/0x8C27CBE0. La acción 216 no aparece en ninguna sesión.
Coinciden jugadores, registros completos de objetos y contactos del
agarre previo: 17283 muestras, 2283 temporales. Evidencia:
`f4-resource-frame-111-112-2026-10-10.json`.

El comparador exige ahora que los controles declarados coincidan con
los eventos realmente aplicados, sin omisiones ni extras; también
compara sus before/after, dirección, frame y ciclos entre sesiones.
Esto confirma rechazo en la secuencia capturada al forzar esos recursos
en +2324; no representa acumulación natural ni otras orientaciones.

`study_recomp_resource_boundaries.py` está ejecutando las nueve parejas
111/112/113, con el mismo binario. Reutiliza sólo sesiones completas de
ese binario y comprueba el hash antes de comparar. Para reducir uso de
disco, comprime sus propios logs completos tras el PASS, verifica su
SHA al descomprimir y guarda `event-archives.json`; el comparador lee
los .gz y conserva los hashes del contenido original. La matriz aún
no tiene conclusión final. Se preparó además la secuencia espejo
`shen-warmup-supercancel-p2-adelheid.toml`, todavía sin ejecutar.

### Matriz de límites durante inputs completada

Las nueve parejas 111/112/113 pasan 2500 frames cada una, con el mismo
binario, seed, flash e inputs. Se compararon los campos de jugadores,
0x600 bytes por objeto vivo y contactos, además de los eventos exactos
de intervención de recursos. En ambos lados la acción 216 se rechaza
si cualquiera de los dos valores es 111; se acepta en 112/112, 112/113,
113/112 y 113/113, comenzando en +2326. La intervención fue única en
+2324. Evidencia: `f4-resource-frame-grid-20261010.json` y nueve proofs.

Esto cierra los límites 111/112/113 durante la cadena de inputs del
piloto Shen P1 contra Adelheid, con recursos forzados explícitamente.
No es acumulación natural, otro receptor u orientación; tampoco es
una comparación global CPU/RAM/dispositivos ni una IRQ dirigida.
El punto F4 permanece abierto para esos contextos. El escenario espejo
con Shen P2 está preparado para continuar la generalización.

Se iniciaron las dos sesiones de 2500 frames del escenario espejo con
Shen P2 y Adelheid P1, sin forzar recursos. Se comparará primero la
secuencia real obtenida; todavía no hay resultado de esta orientación.

### Control natural con Shen P2 confirmado

El escenario espejo pasa 2500 frames: base y gate C coinciden en jugadores,
objetos completos y contactos. Shen P2 ejecuta 206 en +2271, 207 en +2279
y 216 en +2326; salud final [66, 112]. Evidencia:
`f4-shen-p2-warmup-2026-10-10.json`. La acción 206 comienza un frame más
tarde que en el piloto P1; la equivalencia comprobada es entre base y C
dentro del mismo escenario. La matriz de recursos de P2 sigue en curso.

### Matriz de recursos con Shen P2 cerrada

Las nueve parejas de 2500 frames pasan con jugadores, objetos completos,
contactos y eventos de intervención iguales. Se verificó además la aceptación:
112/112, 112/113, 113/112 y 113/113 inician 216 en +2326; los cinco casos
con algún 111 la rechazan. Evidencia: `f4-resource-frame-p2-grid-20261010.json`.
Esto confirma los límites del piloto en ambos jugadores; sigue siendo una
intervención explícita en +2324, no acumulación natural ni prueba de todo el roster.

### Ampliación a Benimaru: cadena natural confirmada

El escenario versionado `shen-warmup-supercancel-benimaru.toml` pasa 2500
frames sin modificar recursos. Base y gate C coinciden en jugadores,
17331 objetos muestreados (2331 temporales), 0x600 bytes por objeto y tres
contactos. Shen P1 inicia 206/207/216 en +2270/+2279/+2326.
Evidencia: `f4-shen-benimaru-warmup-2026-10-10.json`.

Los contactos ocurren en +2279/+2307/+2360 con ambos receptores. La vida
muestreada cambia en +2281/+2309/+2362: Benimaru 112→102→92→68;
Adelheid 112→102→91→66. La diferencia empieza en el segundo hit del
agarre y continúa en el super. Ambas rutas C/nativa reproducen su propio
receptor; aún no se aisló qué escala o callback causa la diferencia.
No debe generalizarse el daño de Adelheid a todo el roster.

### Aislamiento de daño en curso

El daño C incluye un término aleatorio independiente por llamada:
LCG `state = state * 0x41C64E6D + 0x3039`, extracción de 15 bits y
`trunc(random_value * 9 / 32768) - 4`. Tener el mismo seed de sesión no
demuestra que el RNG tenga el mismo estado al contacto entre rivales.
Se añadió `KOFXI_C_DAMAGE_TRACE=1` y el comparador
`study_recomp_damage_traces.py` para observar argumentos, estado RNG y
resultado. Las sesiones `f4-damage-trace-{benimaru,adelheid}-20261010`
están en ejecución; no hay aún conclusión causal sobre la diferencia.

Las dos sesiones diagnósticas completaron 2500 frames. El informe
`f4-shen-receptor-damage-traces-2026-10-10.json` registra tres llamadas
por receptor: efectos Benimaru -10/-10/-24 y Adelheid -10/-11/-25.
Coinciden selector=261, receiver=256, parameter=2, parameter_flags=0,
category=0 y record_index=45/45/49; también ciclos 985/985/1119.
Difieren RNG y `flags` (5 frente a 35), que en este calculador selecciona
la tabla externa del receptor para resolver el byte de parámetro.
Por tanto, no puede atribuirse todavía la diferencia exclusivamente al
RNG o al escalado. Siguiente paso: capturar el byte resuelto y escalas
o evaluar cada contribución con el mismo estado de entrada.

### Contribuciones del parámetro del receptor y RNG separadas

Las sesiones ampliadas completaron 2500 frames y el análisis float32
reproduce las seis salidas capturadas. Evidencia:
`f4-shen-receptor-damage-components-2026-10-10.json`.

| Componente | Benimaru | Adelheid |
|---|---:|---:|
| Byte de tabla del receptor | 103 | 111 |
| Base de cada hit del agarre | 10 | 10 |
| Base del super | 34 | 34 |
| Escala de receptor, agarre | 1.0 | 1.0 |
| Escala de receptor, super | float32(0.7) | float32(0.7) |
| Escala por tramo | 1.0 | 1.0 |
| Términos RNG observados | +2/+2/+2 | -4/+1/-3 |

El término combinado es `(parameter_byte + random_term) / 100`, seguido
de las escalas y truncaciones recuperadas. En estos contactos, la diferencia
entre rivales viene del byte de su tabla y del RNG; las dos escalas no difieren.
Con el mismo término RNG en -4..4, el super causa 23..25 a Benimaru y
25..27 a Adelheid; en todos los nueve valores Adelheid recibe más daño.
En el agarre algunas diferencias quedan ocultas por truncación.
Los intercambios RNG son cálculos contrafactuales del C, no ejecuciones guest
ni una demostración de todos los estados de daño del personaje.

### Segundo jugador contra Benimaru en curso

Se versionó `shen-warmup-supercancel-p2-benimaru.toml` reflejando los
inputs de P2 sin alterar recursos. Las sesiones base y gate C de 2500
frames están en ejecución. La matriz parcial
`f4-shen-receptor-player-matrix-2026-10-10.json` conserva tres controles
confirmados y este cuarto pendiente. El comparador ahora puede exigir
la acción 216 específicamente en P2 antes de aceptar la equivalencia.

El control Shen P2 contra Benimaru pasó 2500 frames con entrada del gate C
y acción 216 de P2 exigidas. Personajes observados [5,2], acciones de Shen
206/207/216 en +2271/+2279/+2326, vida final [68,112]. Coinciden jugadores,
objetos completos y contactos. Evidencia:
`f4-shen-p2-benimaru-warmup-2026-10-10.json`. La matriz parcial tiene
las cuatro combinaciones P1/P2 × Adelheid/Benimaru confirmadas.
