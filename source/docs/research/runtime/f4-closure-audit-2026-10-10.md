# Auditoría de cierre de F4

Alcance: F4 del plan maestro, núcleo de gameplay para todo el roster AW.
Estado: **incompleto**. Los pilotos no sustituyen los requisitos generales.

| Requisito | Evidencia actual | Pendiente para cierre |
|---|---|---|
| Movimiento y estados | Seis controles Ash/Iori de salto/contacto | Ramas de movimiento, aterrizaje, agachado y orientación con C y cobertura general |
| Input de combate | Piloto Ash B y comandos Ash/Iori/Shen reproducidos | Buffers, prioridades, ventanas, restricciones y contexto temporal no recorridos |
| Contacto | Hit/block/whiff piloto; proyectiles, agarre y aire | Esquinas, receptores adicionales, vulnerabilidad y excepciones, incluyendo Sans Culottes |
| Combos y recursos | Shen P1/P2 × dos rivales; límites 111/112/113; daño desglosado | Otros cancels, hitstop/hitstun, barras, redondeos y excepciones de roster |
| Equipos | Driver de selección y orden permite preparar experimentos | Reglas recuperadas de líder, cambios y Quick Shift con equivalencia de estados/recursos |
| Personajes | Censos de 43 UNI y pilotos puntuales | Clases justificadas y excepciones de todo el roster; datos y callbacks necesarios |
| IA y partida | Arcade capturado, escenarios reproducibles | Decisiones CPU, temporizador, derrota, victoria y progresión con C recuperado |
| Sec4 y callbacks | 14 hojas con contrato C verificado; A002/A003/A029 parciales | 140 destinos sin C; cerrar bridges necesarios por clase, no declarar muertos los ausentes del corpus |
| Integración temporal | Comparaciones por frame y algunos controles ABI/ciclos | IRQ/cambios de tarea dirigidos, scratch/private-stack donde se requiera y medición de dependencia traducida |

Fuentes: plan maestro §F4; `f4-shen-receptor-player-matrix-2026-10-10.json`,
`f4-ash-iori-air-matrix-2026-10-10.json`,
`f4-shen-receptor-damage-components-2026-10-10.json`,
`docs/research/animation/sec4-handler-inventory-2026-10-10.tsv`.

Siguiente lote: integrar temporalmente A000 y priorizar A002/A003 (495/348
apariciones en 30/29 censos) sin abandonar las excepciones de combate.
Cada fila permanece abierta hasta disponer de evidencia del alcance indicado.

Avance adicional: el helper compartido de creación 0x8C08D170 tiene C y
4194304 comparaciones semánticas de retorno FR0/contador/accesos en precisión
simple (`f4-creation-offset-2026-10-10.json`). No reduce los 140 handlers Sec4
pendientes: es una dependencia de A002/A003, que siguen parciales.

Los cuerpos de creación 0x8C0967F0/0x8C096AB0 ya tienen C parcial y 8192
comparaciones con resolvers/allocators/updates sintéticos
(`f4-creation-bodies-2026-10-10.json`). Próxima dependencia: recuperar
0x8C0B16D4/0x8C0B13FC y sus reglas de vida de objetos; permanecen abiertos
el ABI temporal y la integración real de estos cuerpos.

Las consultas del padre ya están conectadas a los cuerpos C: 65792 casos
para las consultas y 8192 de integración de creación pasan contra SH-4
(`f4-creation-parent-integration-2026-10-10.json`). Quedan cuatro bridges
allocator/update, además de integración de los handlers y temporalidad.

Wrapper de efectos 0x8C0B16D4 recuperado parcialmente: 256 controles
con tres dependencias sintéticas (`f4-effect-allocation-wrapper-2026-10-10.json`).
Quedan allocator principal 0x8C079918, inicializador 0x8C0B0CCC y placement
0x8C0B1370; no se reemplaza todavía el bridge A002 ni se acredita vida de objetos.

Placement 0x8C0B1370 recuperado y conectado al wrapper de efectos:
525568 controles semánticos y 256 del wrapper con placement real pasan
(`f4-effect-placement-2026-10-10.json`). En ese wrapper quedan dos bridges:
allocator 0x8C079918 e inicializador 0x8C0B0CCC. Faltan integración y ABI temporal.

Cuerpo de creación de tareas 0x8C079918 recuperado parcialmente: 60
controles con operaciones de memoria sintéticas pasan
(`f4-task-creation-body-2026-10-10.json`). Faltan pool/heap/copia reales,
integración con wrappers y ABI temporal. No acredita scheduler completo.

Pool 0x8C079C7C/0x8C079CB4 recuperado y conectado a creación C:
393216 casos y 60 controles de creación con pool real pasan
(`f4-task-pool-2026-10-10.json`). Quedan heap/memset/copia de nombre;
no se acredita scheduler temporal ni vida completa de objetos.

Heap 0x8C079CD8 tiene C y 24582 controles de tamaños0..4096/listas de uno
o dos bloques (`f4-heap-allocation-2026-10-10.json`). Faltan bordes aritméticos,
integración, free/coalescing y ABI temporal. No se acredita heap completo.

Creación de tareas 0x8C079918 ahora tiene sus cinco helpers internos en C;
60 controles ejecutan la ruta SH-4 completa sin stubs y coinciden
(`f4-task-creation-no-stubs-2026-10-10.json`). Faltan matriz de operaciones
memoria, integración de wrappers, liberación de heap y ABI/ciclos/IRQ.

Fill/copy tienen 282340 controles y el wrapper de efectos ya llama creación
de tareas C: 256 casos con sólo inicializador 0x8C0B0CCC sintético pasan
(`f4-task-memory-effect-integration-2026-10-10.json`). Faltan inicialización
real, conexión A002 y temporalidad; no se acredita cierre de creación de actores.

Inicializador 0x8C0B0CCC tiene cuerpo C para ambas ramas y pools documentados
(`f4-actor-initialization-body-2026-10-10.json`), sólo compilación confirmada.
La siguiente acción es su diferencial: no se acredita equivalencia aún,
ni se conectó al wrapper; quedan siete dependencias explícitas.

Inicializador 0x8C0B0CCC pasa 300 controles y ya se conecta al wrapper de
efectos (256 controles), con siete callees internos sintéticos
(`f4-actor-initialization-differential-2026-10-10.json`). Queda recuperar
configuración/contextos/transformaciones, integración A002 y ABI temporal.

Contextos 0x8C0CF0D8/0x8C0CF110 recuperados y conectados: 327680 controles
más 300 del inicializador/256 del wrapper con esos helpers reales pasan
(`f4-actor-context-2026-10-10.json`). Quedan cinco callees internos y
la integración temporal/runtime; no se acredita vida completa de objetos.

Hojas de transformación 0x8C08DA18/0x8C08DAAE recuperadas: 12288 controles
(`f4-actor-transform-2026-10-10.json`). Pendiente conectarlas al inicializador
y comprobar el incremento, además de ABI/IRQ/runtime.

Transformaciones conectadas: 300 controles del inicializador y 256 del
wrapper pasan con ambas hojas reales (`f4-actor-transform-integration-2026-10-10.json`).
Quedan tres stubs. Se identificó callback tipo1 de0x8C084E28 para el siguiente
incremento; faltan otras ramas, ABI y runtime.

Callback tipo1 0x8C084E96 tiene C y 786432 controles. El dispatcher
0x8C084E28 tiene cuerpo con scratch guest explícito, sólo compilado
(`f4-transform-type1-callback-2026-10-10.json`). Faltan su diferencial,
otros callbacks, integración y ABI temporal.

Dispatcher 0x8C084E28: 262144 controles de handoff/frame con tipo1 real;
inicializador300 y wrapper256 pasan con dispatcher/tipo1 reales y scratch
caller-owned (`f4-transform-dispatch-integration-2026-10-10.json`). Quedan
dos stubs internos, otros callbacks generales y ABI/runtime del scratch.

Resolver padre0x8C0A3806 conectado:1536 controles más300 del inicializador
y256 del wrapper pasan (`f4-parent-actor-integration-2026-10-10.json`).
Queda configuración0x8C07961E como único stub de esa ruta, con cadena de
callees aún por recuperar; ABI/runtime y el resto de F4 continúan abiertos.

Configuración 0x8C07961E: cuerpo C agregado desde ASM, con dos helpers de
contexto C y 13 inicializadores originales. Sintaxis C11 comprobada;
diferencial e integración pendientes. Se conserva el puente original en
la ruta activa. Detalles en `f4-actor-configuration-body-2026-10-10.md`.

Configuración 0x8C07961E: 3072 controles diferenciales pasaron con 13
inicializadores sintéticos y los dos helpers de contexto reales. Se verificó
la relectura del descriptor modificado por el primer callee. Evidencia en
`f4-actor-configuration-differential-2026-10-10.json`; cuerpos de callees y
ABI/runtime continúan pendientes.

Cuatro hojas de configuración recuperadas/conectadas: 079108,0849A0,
0DC5DC,0C5FE0. 4096 controles de hojas y 3072 del configurador pasan;
quedan nueve inicializadores sintéticos en este último experimento.
Evidencia: `f4-actor-configuration-leaves-2026-10-10.json`.

Borrado 08408C y array08D9C8 conectados al configurador C, incluyendo hoja
0854E0 real. 7168 controles de hojas y 3072 del configurador pasan. Quedan
siete inicializadores sintéticos; evidencia `f4-actor-transform-array-2026-10-10.json`.

Configuración: registro0823C0/082330 y estado0B18F4 recuperados.
10240 controles de hojas y 3072 del configurador pasan con cinco
inicializadores sintéticos restantes. Evidencia:
`f4-actor-configuration-extra-leaves-2026-10-10.json`.

Configuración: 07F328,0AAE3E,0AAEAC recuperados. 13312 controles de hojas
más3072 del configurador pasan con tres inicializadores sintéticos
(095B80,0E23BC,079474). Evidencia `f4-actor-effect-arrays-2026-10-10.json`.

Configuración completa:095B80,0E23BC,079474 recuperados y conectados;
inicializadorC0B0CCC llama ahora al configuradorC. Pasan16384 controles
de cuerpos,3072 del configurador,300 del inicializador y256 del wrapper,
sin callees sintéticos. Evidencia `f4-actor-configuration-no-stubs-2026-10-10.json`.
Siguen abiertos ABI/ciclos/IRQ, scratch guest en runtime, integración de
A002/A003 y los restantes requisitos de F4.

Proyectiles: consultas0B114C/0B11A6 recuperadas con32768 controles de
ocupación. Cuerpo0B13FC recuperado, diferencial pendiente; destrucción
de tareas079A54 aún puente. Evidencia `f4-projectile-slots-2026-10-10.json`
y contrato `f4-projectile-allocation-body-2026-10-10.md`.

Destrucción079A54 recuperada y conectada al creador0B13FC;48 controles
pasan con heap-release079E08 y diagnóstico0950EE sintéticos. Evidencia
`f4-task-destruction-2026-10-10.json`. Creador completo aún por verificar.

Heap-release079E08 recuperado/conectado:102 controles más48 de destrucción
de tarea pasan; sólo diagnóstico0950EE sintético. Evidencia
`f4-heap-release-integration-2026-10-10.json`. Pendiente comparar0B13FC.

Creador de proyectiles0B13FC:1536 controles pasan sin callees sintéticos,
incluyendo registro lleno y reservas parciales. Evidencia
`f4-projectile-allocation-no-stubs-2026-10-10.json`. Pendientes conexión
A002/A003, callbacks de actualización y ABI/ciclos/IRQ/runtime.

Helpers de creación0967F0/096AB0 conectados a reservas C0B16D4/0B13FC:
2048 controles pasan con sólo actualización final06EDDC/06EAE4 sintética.
Evidencia:`f4-creation-real-allocators-2026-10-10.json`. Callers A002/A003,
actualizaciones y ABI/ciclos/IRQ/runtime pendientes.

Update de efecto06EDDC: cuerpo recuperado,192 controles pasan con tres
callees sintéticos (0A3836,0BC976,095D36), padre0A3806 real. Evidencia
`f4-effect-action-update-2026-10-10.json`; integración y temporización pendientes.

Update06EDDC: reset095D36 y rival0A3836 recuperados/conectados. Pasan17408
controles de cuerpos,1536 del resolver y192 del update con sólo0BC976
sintético. Evidencia:`f4-effect-update-callees-2026-10-10.json`.

Lookup0BC976 recuperado con32768 controles de tabla/frame y conectado a
06EDDC mediante action_scratchguest opcional.192 controles del update
pasan sin callees sintéticos, con incomingframe controlado; no prueba de
pila natural/ABI/ciclos/IRQ. Evidencia:`f4-action-table-effect-update-2026-10-10.json`.

HelperA0020967F0 completo con action_scratch:1024 controles sin callees
sintéticos. Otros1024 de A003 pasan con06EAE4 aún sintético. Evidencia
`f4-a002-creation-no-stubs-2026-10-10.json`. Faltan callers/ABI/ciclos/IRQ
más el resto de requisitos originales deF4.

UpdateA00306EAE4: pools/dependencias registrados; cuerpo aún pendiente.
Contador por lado0A5E94 recuperado con15360 controles. Evidencias
`f4-projectile-action-update-contract-2026-10-10.json` y
`f4-side-increment-2026-10-10.json`.

Parámetros0BCFEE recuperados con32768 controles; consulta base0BCF20
sintética. Evidencia:`f4-parameter-lookup-2026-10-10.json`. RestanteupdateA003
no cerrado, ni ABI/ciclos/IRQ/runtime.

Base de parámetros0BCEE8/0BCF20 recuperada y conectada:524288 controles de
CF20 y32768 del lookup completo pasan sin callees sintéticos. Evidencia
`f4-parameter-base-integration-2026-10-10.json`. BCEE8 word completo fuera
de CF20 y resto deupdateA003/ABI/ciclos/IRQ/runtime pendientes.

### Consulta de banco de metadatos: BC748 / BD2BA

Se recuperó la consulta real del banco en C. BD2BA reduce selector y entrada a bytes, consulta el mapa `8C35B058` y el puntero `8C35B230 + fila * 0x98`, y suma el offset unsigned de 16 bits. **FFFF no es un sentinel en esta ruta**: produce `base + 65535`. La base nula retorna cero sin leer offsets.

El verificador `kofxi_verify_uni_metadata_base` pasó **524.288 casos** contra el intérprete SH-4, comparando r0 y lecturas externas en orden, sin callees sintéticos ni escrituras externas. Evidencia: `f4-metadata-base-2026-10-10.json`. BC748 se cubrió mediante el selector reducido del caller; faltan su dominio word independiente, ABI, stack privado, ciclos e IRQ. BD116, preparación 079176 y actualización completa 06EAE4 siguen pendientes; este resultado no cierra F4.

### BD116: metadatos de acción recuperados

La implementación C de `0x8C0BD116` llama a BD2BA/BC748 reales. Reduce modo a byte: 0 selecciona entradas 0/1 y 1 selecciona 2/3; los otros modos retornan cero. La máscara `8300` gana sobre `600C00`. La primera ruta usa offsets por variante, con fallback al word cero cuando encuentra FFFF; la segunda indexa la acción directamente. Acción se reduce a word y el resultado byte se extiende con signo.

`kofxi_verify_uni_action_metadata` pasó **262.144 casos** sin callees sintéticos, comprobando r0, lecturas externas ordenadas y ausencia de escrituras externas. Evidencia: `f4-action-metadata-2026-10-10.json`. Algunos seeds de acciones 0/1 se solapan con words de variantes; la comparación conserva esos alias, sin reclamar un producto cartesiano de valores independientes. No prueba ABI, stack privado, ciclos ni IRQ. Quedan preparación 079176, integración completa de 06EAE4 y los demás requisitos generales de F4.

### Preparación de script 079176 y consulta BCC3A

Se recuperaron ambos cuerpos en C. BCC3A usa bancos `8C35B238/23C`: la segunda coincidencia reemplaza la primera; la máscara especial fuerza cero. Sin coincidencias conserva el base del frame privado. 079176 borra puntero `+200` y opcode `+204`; si la consulta retorna nulo repite esas escrituras. Acción fuera del count conserva ceros. Una acción válida lee el offset word, guarda y relee el puntero, y copia su primer byte al opcode. Siempre OR 80 en `+498`.

Verificación: **32.768 casos** de lookup con frame exacto y **40.960 casos** de preparación con todos los bytes del actor y accesos externos ordenados, sin callees sintéticos. Evidencia `f4-script-preparation-2026-10-10.json`. El frame se proporciona explícitamente, y algunos seeds de count/entrada se solapan para acción FFFF. No prueba ABI/ciclos/IRQ ni integración en runtime. Próximo trabajo: cuerpo completo 06EAE4, integración A003 y requisitos generales de F4 todavía abiertos.

### Actualización completa 06EAE4 e integración en creación

Se recuperó 06EAE4 en C con los helpers reales: resolver padre/rival, tabla de acción, reset, metadatos, parámetros, recursos y preparación de script. Se preservaron lecturas repetidas, sumas word con wrap, máscara 49C `FFFFF3FF`, bits derivados del metadata byte, copia condicional de 3EC y consumo de 4A0 bit20. A003 usa este cuerpo cuando recibe un frame de lookup; el modo sin frame conserva el puente original.

**1.024 casos** del update y **2.048 casos** de creación (1.024 A002 + 1.024 A003) pasaron sin callees sintéticos, comparando accesos externos ordenados y RAM externa. Evidencia `f4-projectile-update-creation-chain-2026-10-10.json`. En creación se usaron bancos opcionales ausentes, y el update independiente usó bancos presentes. Acciones/variantes/tag del update varían juntos; no es un producto independiente completo. No prueba ABI, ciclos ni IRQ; no activa estos cuerpos en el boot normal. Los callers Sec4 siguen entregando los helpers por puente. F4 continúa abierto.

### Callers completos A002/A003 conectados a creación C

Con `action_scratch` explícito, ambos callers ejecutan sus helpers C y toda la cadena recuperada. Sin frame conservan el handoff original. **4.096 casos** del caller completo (gate cerrado/abierto incluido) pasaron sin callees sintéticos, comparando retorno, accesos externos ordenados y RAM externa. La regresión del handoff pasó **721.498 casos**. Evidencia: `f4-sec4-creation-chain-2026-10-10.json`.

La cadena usa escalas 1 y bancos opcionales ausentes; el handoff separado conserva cobertura amplia de conversiones. No prueba ABI, ciclos o IRQ, ni activa estos cuerpos en boot normal. El inventario mantiene A002/A003 como parciales para reflejar esas brechas, pero corrige la descripción obsoleta de allocators/updates bridged. Los siete lotes de F4 (movimiento, input, contacto, combos/recursos, equipos, roster e IA/partida) siguen siendo el alcance de cierre.

### Matriz independiente de flags y acciones del update

El verificador de 06EAE4 ahora prueba **4.096 casos**: dos bancos descriptor, todos los 256 flag bytes, copia del estado del padre off/on y acciones independientes 0/1/2/FFFF. Las acciones 2 y FFFF ejercitan el límite y valores fuera de rango del count seed 2. Pasó con helpers reales, accesos externos ordenados y toda la RAM externa comparada. Evidencia: `f4-projectile-update-action-grid-2026-10-10.json`. Variantes/tag todavía dependen de flags; los seeds de metadata/stream pueden solaparse con índices altos y se compara la memoria real resultante. No extiende la prueba a ABI, ciclos o IRQ.

### Medición del contrato CPU de los callers

El verificador de handoff puede exportar snapshots con `... <fmem1.dec> <contract.ndjson>`. Se volvió a ejecutar: **721.498 comparaciones pasan** y se exportaron **637 casos representativos** de gate, palabras límite y escalas FP. Los registros enteros, FR en bits, FPUL, FPSCR, T, PC, PR y ciclos se capturan antes del helper y después de su retorno controlado.

| Caller | Gate cerrado | Llegada al helper | Epílogo | Stack al helper |
|---|---:|---:|---:|---:|
| A002 | 17 ciclos | 77 ciclos | 6 ciclos | entry SP - 36 |
| A003 | 17 ciclos | 86 ciclos | 6 ciclos | entry SP - 40 |

Los costes coinciden con los bloques generados: prólogo 11, bloque de conversión 49, handoff 17/26 y epílogo 1+5; gate cerrado añade branch tomado 1 y salida 5. Estas son mediciones del **caller**, con helper NO ejecutado y retorno DEADBEEF sin alterar otros registros. No son equivalencia ABI de la cadena ni cubren IRQ. Los snapshots omiten SR/MAC/bancos/XF y stack privado, y el contexto inicial usa registros cero salvo argumentos/SP. Evidencia `f4-sec4-creation-cpu-contract-2026-10-10.json` y `.ndjson`.

### Adaptadores CPU de los callers A002/A003

`recomp/devices/uni_creation_abi.h` conserva el contrato de instrucciones del caller (registros, stores privados, conversiones FP, costes por bloque y poll IRQ de entrada). Un callback explícito posee la ABI del helper. No se ha conectado la implementación semántica de creación a ese callback ni activado el adaptador en boot normal.

La ejecución con `KOFXI_VERIFY_CREATION_CALLER_ABI=1` pasó **721.498 casos** contra el intérprete: todos los registros enteros y FR en boundary/exit; FPUL/PR/T/ciclos; FPSCR/SR/MAC en exit; lecturas/escrituras observadas en orden y los 320 bytes del fixture de stack privado. El contexto inicial usa registros no cero y ciclos variables. Se corrigió el uso de reads fast, que omitían callbacks de lectura, pasando a reads observables. Las lecturas que el harness realiza para inspeccionar argumentos se excluyen del trace de instrucciones.

El helper retorna DEADBEEF sin ejecutar su cuerpo, por lo que esta evidencia **no prueba la ABI de creación completa**. FPSCR=0; IRQ pendiente, nonlocal returns, bancos/XF y coste/estado interno de helpers siguen pendientes. Evidencia: `f4-sec4-creation-caller-abi-2026-10-10.json`.

### Composición CPU del caller con helpers interpretados reales

Se añadió `kofxi_verify_uni_creation_caller_composition`: el caller usa el adaptador CPU y el callback ejecuta el helper SH-4 real con todos sus callees. **4.096 casos** pasan contra la llamada totalmente interpretada. Coinciden todos los registros enteros/FR, PR, ciclos, T, SR/FPSCR/FPUL/MAC, accesos observados incluyendo el stack privado, y **toda la RAM de 16 MiB**. Gate abierto/cerrado, allocator disponible/agotado, descriptores y operandos límite están incluidos. Evidencia: `f4-sec4-creation-caller-composition-2026-10-10.json`.

Esta prueba mejora la anterior con retorno controlado, pero el helper sigue siendo SH-4 interpretado: **no prueba ABI del helper C semántico**. Usa FPSCR=0, escalas uno y bancos opcionales ausentes. No cubre IRQ pendiente/nonlocal return/bancos CPU y no activa el adaptador en boot. Para estudiar interrupciones, `abi_bare.cpp::deliver_irq` requiere RuntimeHooks: sin hooks sólo pone next_event a infinito y no levanta IRQ. Un ensayo sin hooks no puede cerrar ese requisito.

### IRQ pendiente a la entrada de A002/A003

`kofxi_verify_uni_creation_entry_irq` usa `dream::System` y su entrada de excepción/RTE real, con vector de fixture en VBR+600 que ejecuta RTE/NOP. **216 combinaciones** (dos callers, gates 0/2/FF, prioridad TMU0 0/7/15, IMASK 0/7/15, BL y pending on/off) pasan: **18 entregas IRQ/RTE por ruta**. Se comprueba también que la entregabilidad sea `pending && !BL && priority > IMASK`, no sólo igualdad entre rutas.

Se comparan counts, pending e INTEVT; PC/SP/SR/ciclos de los polls; todo Ctx, incluidos bancos R/XF, excepto PC del retorno ordinario; y todos los 16 MiB de RAM. El hook de fixture reconoce TMU0 antes de delegar al RTE del System. La entrega de excepción y el bank swap son reales del runtime; el acknowledgment/handler son controlados.

Evidencia `f4-sec4-creation-entry-irq-2026-10-10.json`. El helper sigue devolviendo DEADBEEF controlado, FPSCR=0; no hay eventos programados durante el caller/helper ni RTE con task switch. Esto cierra sólo el caso dirigido de **IRQ ya pendiente en entry**, no el requisito temporal/contexto global de F4 ni la ABI del helper C.

### Primer piloto runtime del caller CPU A003

`KOFXI_C_SEC4_CREATION_CALLERS=1` registra adaptadores A002/A003; el callback usa `call_guest_indirect`, conservando el GuestCallFrame y los **helpers originales traducidos**. El flag está desactivado por defecto. El runner guarda la selección en metadata; el comparador ofrece `--creation-increment` y exige entries de ambos callers por defecto. `--require-creation-caller a003` limita explícitamente una prueba que sólo ejercita ese caller.

Ash acción 188 contra Iori pasó **180 frames**, **1.252 muestras de objetos** (0x600 bytes completos) y **172 muestras de temporales**; contactos y recursos iguales, HP final 112/103. A003 tiene entry confirmada; A002 no apareció, por lo que este escenario NO lo verifica. Los reportes agregados también coinciden: 21.124.399.093 ciclos, 6.331 frames guest, PC 8C07DD38, 49.485 IRQ (nesting 2), cero traps y 6.260 task-switch RTEs. Los agregados no demuestran contexto/timing de cada IRQ.

Evidencia: `f4-sec4-creation-callers-ash-runtime-2026-10-10.json` y `f4-sec4-creation-callers-runtime-integration-2026-10-10.json`; artefactos `artifacts/versus/f4-creation-callers-ash-{baseline,candidate}-20261010`. No se activa la cadena C semántica de allocators/updates ni se afirma equivalencia CPU/global RAM/dispositivos del piloto. Quedan A002 ejercitado en runtime, ABI de helpers C y los lotes generales de F4.

### Piloto A002: Nivôse LK de Ash con input grabado

Se localizaron acciones 190/191 de Ash en la primera captura Arcade y 190 en la segunda. El cruce Sec5→Sec4 de Ash vincula acción 190 con entry 115, que contiene A002; el cruce estático no bastaba para afirmar ejecución. El primer intento usó pad `b`, produjo acción aérea 106 y se rechazó porque no apareció 190. El input grabado usa **pad `x` (0x400)** para este botón de juego.

El escenario `ash-nivose-lk-iori.toml` reproduce inputs de frames 6505..6565 de `20261010T140935.195789Z`: down+right 49 frames, right 2, neutral 2, up 3, up+x 3, x 1. Se observa Nivôse LK 190 en fight frames **58..100** (43 samples); esto no mide startup/active/recovery. Se confirma entry del caller A002 adaptado.

El control de inicio lejano pasa **180 frames**, **1.316 muestras de objetos**, **236 temporales**, vida 112/112 y **cero contactos en ambas rutas**. El comparador exige acción 190, A002 entry y ausencia de contactos. Reportes iguales: 21.124.399.205 ciclos, 6.331 frames, PC 8C07DD38, 49.484 IRQ (nesting 2), 0 traps, 6.260 task-switch RTEs.

Evidencia: `f4-sec4-creation-callers-nivose-runtime-2026-10-10.json`, `f4-sec4-creation-callers-nivose-integration-2026-10-10.json` y `f4-sec4-nivose-input-source-2026-10-10.json`. A002 y A003 tienen ahora pilotos runtime, pero los helpers continúan originales; la ABI de la cadena C, eventos internos y lotes generales de F4 siguen pendientes.

### Contratos CPU y costes de los helpers de creación

El verificador `kofxi_verify_uni_creation_bodies` ahora acepta un tercer argumento para exportar contratos de llamadas internas. La medición ejecuta callees SH-4 reales y vuelve a comprobar el cuerpo C contra la ruta interpretada. Pasan **2.048 casos semánticos**; se exportaron **256 casos representativos y 736 límites de llamadas**. Cada límite conserva call site/target, todos los R/FR, PC/PR, ciclos, T/SR, FPSCR/FPUL/MAC antes/después.

`audit_creation_helper_cycle_contract.py` resta los ciclos reales de los callees y verifica el coste propio del helper en los 256 fixtures: base A002=63/A003=65; modo no cero +1; source mask 01E08000 +4; reserva exitosa +42/+68; tipo 0 +14, tipo 1 +16 si source&300 o +17 en otro caso, tipos 2/3/4/5 +10/+12/+14/+17 y otros tipos +0. **No es una constante total:** A002 mide 158..14.582 ciclos y A003 439..15.829 en este dominio, incluido trabajo de callees.

Evidencia: `f4-sec4-creation-helper-call-contract-2026-10-10.{json,ndjson}` y `f4-sec4-creation-helper-cycle-contract-2026-10-10.json`. Word=0 y orientación source=2 en el contrato, FPSCR=0; no exporta stack privado/bancos/XF ni prueba IRQ. El coste propio sólo está validado en estos fixtures y no se ha activado como modelo runtime. Sigue pendiente el adaptador CPU de los helpers C y el alcance completo de F4.

### Composición CPU de los helpers y sus callers

Los adaptadores `uni_creation_helper_abi.h` recuperan el contrato de instrucciones de 8C0967F0/8C096AB0: registros, stack privado, conversiones y ciclos por bloque. Sus llamadas internas siguen siendo callbacks que ejecutan el SH-4 original; **no son una integración de los allocators/updates C semánticos**. No están activados en runtime normal.

Pasaron **2.048 casos de helpers** y **4.096 casos de caller + helper adaptados** contra la ejecución completamente interpretada. Se comparan R/FR, PR/T/SR/FPSCR/FPUL/MAC, ciclos, accesos observados en orden incluyendo stack privado y toda la RAM de 16 MiB. La matriz incluye ambos helpers, cuatro descriptores, dos modos, ocho tipos, pool disponible/agotado, dos orientaciones y cuatro palabras límite; la composición añade gate abierto/cerrado.

Se corrigió un error del fixture: el snapshot inicial se tomaba antes de escribir los argumentos del stack y la segunda ruta los perdía al restaurar RAM. Ahora ambas rutas parten de argumentos idénticos y esas escrituras de preparación no se cuentan como instrucciones.

Evidencia: `f4-sec4-creation-helper-cpu-composition-2026-10-10.json`. Se conservan los límites FPSCR=0, IRQ excluidas, bancos opcionales ausentes y ausencia de prueba de nonlocal returns/bancos CPU/XF. El siguiente trabajo de esta cadena es conectar contratos de los callees C y verificar eventos durante la ejecución. **F4 sigue incompleto** según sus siete lotes originales.

### IRQ pendiente a la entrada de los helpers de creación

El mismo verificador de IRQ admite `KOFXI_VERIFY_CREATION_HELPER_ENTRY_IRQ=1` para entrar directamente en 8C0967F0/8C096AB0 y comparar sus adaptadores CPU. Pasan **2.592 combinaciones y 216 entregas reales TMU0/RTE por ruta**: modo 0/2/FF, prioridad e IMASK 0/7/15, BL y pending on/off, reserva exitosa/fallida, descriptor 12/01000000 y tipos 0/1/6. Se conservan los **216 casos y 18 entregas por ruta** del verificador de callers como regresión.

Se exige la regla independiente `pending && !BL && priority > IMASK`; coinciden Ctx completo (incluidos bancos R/XF, excepto PC de retorno ordinario), toda RAM, polls PC/SP/SR/ciclos, counts, pending e INTEVT. Queries/allocators/counter/updates internos son callbacks controlados; entrega de excepción y RTE pertenecen al System real, con handler/acknowledgment de fixture. No prueba la cadena C semántica ni eventos durante el helper ni RTE con cambio de tarea.

Evidencia: `f4-sec4-creation-helper-entry-irq-2026-10-10.json`. Este resultado amplía el contrato de entrada sin cerrar los requisitos temporales generales de F4.

### Primeros callees semánticos C con contrato CPU en creación

`uni_parent_context_abi.h` envuelve las consultas C recuperadas `uni_descriptor_fighter_context` (8C0A377A) y `uni_8c0d0c60`. Reproduce stores/reads del frame privado de 12 bytes, registros temporales y MACL, conservando T/PR/FR y demás estado no modificado. El coste propio es **24 y 21 ciclos**, respectivamente. HAL y Memory deben referenciar la misma RAM guest. Incluye poll de entrada, cuya entrega no se verifica en esta matriz.

Con `KOFXI_VERIFY_PARENT_CONTEXT_ABI=1`, **65.792 casos aislados** comparan los registros/contexto, ciclos, accesos ordenados y bytes de stack. Incluyen todos los bytes de descriptor y selector con bits altos iniciales distintos, registros no cero y ciclos/T variables. **2.048 casos de composición de creación** pasan al sustituir ambas consultas por C semántico: coinciden registros, ciclos, accesos observados y toda la RAM de 16 MiB. Allocators/counter/updates permanecen SH-4 interpretado real.

Evidencia: `f4-parent-context-cpu-composition-2026-10-10.json`. Estas dos consultas ya están conectadas al verificador compuesto; no se activaron en boot normal. IRQ excluidas, FPSCR=0, bancos/XF no comparados. Quedan contratos de los restantes callees y eventos internos, además del resto de F4.

### Contrato CPU del contador/offset 8C08D170

`uni_creation_counter_abi.h` conserva las instrucciones del contador: frame privado de 16 bytes, registros temporales, T/MACL/FPUL, FR0..FR3 y costes por rama. Se derivó del código traducido y usa reads observables. **No enlaza todavía el cuerpo C semántico**; sirve para verificar el estado requerido al volver al helper de creación.

`KOFXI_VERIFY_CREATION_COUNTER_ABI=1` pasa **65.536 casos**: 16 campos de descriptor, filas 0/1/127/255, todos los 256 selectors y counters 0/1/127/255. Compara R/FR, PR/ciclos/T/FPUL/FPSCR/SR/MAC, accesos observados incluyendo stack privado y sus 16 bytes, wrap del counter y FR0. El modo semántico exhaustivo de 4.194.304 casos permanece disponible sin el flag; esta corrida no lo sustituye ni lo vuelve a ejecutar.

La composición con las dos consultas parent ya en C y el contador adaptado pasa **2.048 casos**, con registros/ciclos/accesos y toda la RAM iguales. Los allocators/updates siguen interpretados originales. Evidencia: `f4-creation-counter-cpu-composition-2026-10-10.json`. FPSCR PR=SZ=0, bases finitas, IRQ excluidas y sin validación de bancos/XF/nonlocal return. No se activa en boot normal y F4 mantiene sus pendientes generales.

### Enlace del contador CPU a etapas C semánticas compartidas

Se refactorizó `uni_8c08d170` en seis etapas C compartidas: row, counter_take, factor, base, scale y combine. Conservan lookup sin bounds, incremento byte con wrap, orden read/write y redondeo float32. El adaptador CPU usa esas mismas etapas para los accesos externos y el cálculo; conserva las instrucciones de stack privado, registros temporales y costes por rama. No ejecuta el cuerpo semántico completo otra vez ni incrementa el counter dos veces.

Tras el cambio pasan **4.194.304 casos semánticos exhaustivos en el dominio del fixture**, **65.536 casos CPU** y **2.048 casos de creación compuesta** con queries parent C y contador C compartido. La prueba CPU incluye los registros/contexto/ciclos y accesos privados; la composición compara toda la RAM. La matriz CPU conserva cuatro seeds del counter; la semántica recorre todos los 256 valores.

Evidencia: `f4-creation-counter-semantic-composition-2026-10-10.json`. Esto supera el límite de la sección anterior donde el contador todavía duplicaba los accesos/cálculos traducidos. No activa nada en boot normal: allocators/updates permanecen originales en la composición. FPSCR PR=SZ=0, bases finitas, IRQ/bancos/XF/nonlocal returns no verificados. F4 continúa abierto en su alcance completo.

### Callers completos con etapas C y escalas de coordenadas

El verificador de composición de callers admite los flags de consultas parent y contador C compartido, exigiendo también `KOFXI_VERIFY_CREATION_HELPER_ABI=1` para evitar una selección que no se ejecutaría. Desde A002/A003 pasan **4.096 casos** con escala uno y **16.384 casos** con cuatro pares (1,1), (1.5,-0.5), (0,1), (-1,2). El flag adicional es `KOFXI_VERIFY_CREATION_COORDINATE_SCALES=1`; sin él conserva la matriz anterior.

La cadena incluye conversiones de palabras de operandos a float32/FTRC y truncación a coordenadas word, los helpers CPU y sus queries/contador C. Coinciden registros R/FR y contexto/ciclos, accesos observados incluyendo stack privado y toda la RAM de 16 MiB contra la ejecución completamente interpretada. Se conservan gates, reserva fallida/exitosa, descriptores, modos, tipos, orientaciones y palabras límite.

Evidencia: `f4-creation-caller-c-stages-scaled-2026-10-10.json`. Las consultas y el contador ya se verifican desde el caller completo; allocators y updates siguen interpretados. FPSCR=0, escalas finitas, IRQ/bancos/XF/nonlocal returns excluidos, bancos metadata opcionales ausentes. No es activación runtime ni cierre de F4.

### Contratos CPU de updates finales de creación

`uni_creation_update_abi.h` recupera los contratos de instrucciones de 8C06EDDC (efectos) y 8C06EAE4 (proyectiles), con callees explícitos, reads observables, frame privado, registros y costes por bloque. Sus callees se ejecutan SH-4 interpretado real; **todavía no enlaza los cuerpos C semánticos de updates**. El flag de verificación es `KOFXI_VERIFY_CREATION_UPDATE_ABI=1`.

La composición de helpers pasa **2.048 casos**, incluyendo reservas exitosas/fallidas, queries parent C y counter C compartido, con RAM completa, contexto/ciclos y accesos privados iguales. Los casos de reserva fallida no llegan al update.

El verificador específico de proyectiles pasa **4.096 casos con bancos metadata/parameter/script presentes**: dos bancos de descriptor, todos los 256 flags, copy parent off/on y acciones 0/1/2/FFFF. Variant/tag son funciones de flags del fixture, no ejes independientes. Además de conservar la comparación semántica C previa, compara el adaptador CPU con el SH-4 en R/FR/PR/ciclos/T/SR/FPSCR/FPUL/MAC, accesos observados privados/externos y toda la RAM de 16 MiB. No usa callees controlados.

Evidencia: `f4-creation-updates-cpu-composition-2026-10-10.json`. Esto cubre metadata presente que faltaba en la composición de creación anterior. IRQ excluidas, FPSCR=0, bancos/XF/nonlocal returns no verificados; no se activa en boot normal. Quedan enlaces semánticos y contratos internos de allocators/updates y el alcance completo de F4.

### Etapas C de cambios de estado en los updates

Se compartieron entre los cuerpos C y sus adaptadores CPU cuatro operaciones ordenadas: `uni_action_refresh_byte` (39F OR 3F), `uni_action_retain_state_flags` (270 AND 600), `uni_action_mark_changed` (498 OR 20) y `uni_action_clear_state_bit` (dos pares read/write separados de 490 en efectos). Devuelven el valor actualizado para reconstruir temporales CPU; el adaptador conserva los reads privados y la extensión signed del byte. No hay doble lectura/escritura externa.

Pasaron **4.096 casos de proyectiles con bancos presentes**, tanto la comparación semántica como el contrato CPU completo; **2.048 casos de creación compuesta** con updates adaptados, queries parent y contador C; y **192 casos semánticos de efectos**. Las pruebas CPU comparan contexto/ciclos, accesos observados privados/externos y toda la RAM. El verificador ahora añade los accesos HAL de etapas C a su trace CPU, para no perderlos al sustituir los accesos de Memory.

Una primera conexión confundió la máscara 270 con el borrado de bit de 490; el diferencial la rechazó. Se corrigieron ambos sitios antes de repetir y obtener las tres matrices PASS. Evidencia: `f4-creation-update-shared-state-stages-2026-10-10.json`.

El enlace semántico de updates continúa **parcial**: se comparten estas mutaciones, mientras las demás instrucciones conservan el contrato traducido y los callees internos siguen interpretados. No se verifican IRQ/bancos/XF/nonlocal returns ni PC de instrumentación de cada store; FPSCR=0. No hay activación en boot normal ni cierre de F4.

### Primer piloto de cadena CPU de creación en runtime (A003)

El flag experimental `KOFXI_C_CREATION_CHAIN=1` registra helpers 0967F0/096AB0, updates 06EDDC/06EAE4 y queries/counter con los adaptadores comprobados. Cada entrada enlaza HAL a la RAM real; las llamadas internas usan `call_guest_indirect` para conservar GuestCallFrame y los contratos de RTE/nonlocal del runtime. El flag está apagado por defecto y no modifica `make recomp-play`. El runner lo registra en metadata; el comparador `--creation-chain-increment` exige mismas selecciones restantes y entries de helper/update para el caller solicitado.

Ash acción 188 pasa **180 fight frames**, **1.252 muestras de objetos de 0x600 bytes**, **172 temporales**, contactos iguales y HP final 112/103. Se confirman las entradas de creación/update de proyectiles, query fighter y counter. Ambos reportes agregan 21.124.399.093 ciclos, 6.331 frames, PC 8C07DD38, 49.485 IRQ (nesting 2), 0 traps y 6.260 RTE de cambio de tarea. Estos agregados no prueban el contexto/timing de cada IRQ.

Evidencia: `f4-creation-chain-ash-runtime-2026-10-10.json` y `f4-creation-chain-ash-integration-2026-10-10.json`. A002 no aparece en este piloto. Los allocators y callees internos de updates siguen traducidos originales; el flag integra contratos CPU y etapas C seleccionadas, no toda la cadena C semántica. No demuestra RAM global/dispositivos ni cierre de F4.

### Piloto runtime A002 de la cadena de creación

Nivôse LK de Ash acción 190 pasa **180 fight frames**, **1.316 muestras de objetos** y **236 temporales** con `KOFXI_C_CREATION_CHAIN=1`. Se confirman entries de helper de efectos 0967F0, update 06EDDC, query fighter y counter. El inicio lejano produce whiff: cero contactos y HP 112/112 en ambas rutas; no prueba contacto/invulnerabilidad/active frames.

Coinciden objetos/players completos, contactos y recursos; los reportes agregan 21.124.399.205 ciclos, 6.331 frames, PC 8C07DD38, 49.484 IRQ (nesting 2), cero traps y 6.260 task-switch RTEs. Evidencia: `f4-creation-chain-nivose-runtime-2026-10-10.json` y `f4-creation-chain-nivose-integration-2026-10-10.json`. Ambos pilotos usan el mismo nuevo binario para base/candidata y sólo difieren en el flag de cadena; callers CPU y all-C son iguales en ambas.

A002 y A003 tienen ahora pilotos de los helpers y updates adaptados en runtime, con etapas C compartidas. Allocators/callees internos originales, equivalencia CPU/RAM/dispositivos global y eventos dirigidos siguen pendientes. El flag permanece opcional y F4 conserva todos sus lotes originales.

### Contratos CPU de allocators de creación

`uni_creation_allocation_abi.h` recupera el contrato de instrucciones de 8C0B16D4 y 8C0B13FC, con frame privado, registros, ciclos y callbacks internos explícitos. El primero llama a task creation 079918, actor init 0B0CCC y placement 0B1370. El segundo añade free-slot query 0B114C, registro de slots 0B11A6 y task destruction 079A54. Los callees se ejecutan interpretados originales, no callbacks controlados. **No enlaza todavía el cuerpo C semántico del allocator.**

Con `KOFXI_VERIFY_CREATION_ALLOCATION_ABI=1` pasan **256 casos de efectos** y **1.536 de proyectiles**, manteniendo sus comparaciones semánticas C independientes y añadiendo contexto CPU/ciclos, accesos observados privados/externos y toda la RAM de 16 MiB. El contexto inicial contiene registros no cero y ciclos/T variables. El snapshot CPU se toma después de preparar argumentos stack; sus escrituras de fixture quedan fuera del trace de instrucciones.

La matriz de proyectiles incluye source/parent presente o ausente, cuatro sides, ocupación de slots 0/7F/FF, words límite, flags 0/1000 y cuatro configuraciones: pool index 0/255/256 y heap mínimo de 8 bytes. Esto verifica reservas fallidas y cleanup dentro del dominio del fixture, además de reservas exitosas.

La composición con helpers, updates CPU, queries parent y counter C pasa **2.048 casos**, también con contexto/ciclos/accesos privados y RAM completa. Evidencia: `f4-creation-allocators-cpu-composition-2026-10-10.json`. Los allocators no se añadieron al flag runtime de cadena; sus contracts internos/semánticos siguen pendientes. IRQ excluidas, FPSCR=0, bancos/XF/nonlocal returns no verificados. F4 mantiene sus requisitos generales.

### Consultas de slots con lecturas C compartidas y contrato CPU

8C0B114C **cuenta** slots vacíos; 8C0B11A6 **busca el primero** y devuelve FFFFFFFF si no hay ninguno. Corrección al rótulo de la sección anterior: 0B11A6 no registra slots; esas escrituras ocurren en el allocator 0B13FC. Ambas consultas son de sólo lectura sobre ocho slots por side.

Se compartió `uni_projectile_slot_read(side,slot)` entre los cuerpos C y los adaptadores de `uni_projectile_slots_abi.h`. Los adaptadores conservan el loop de instrucciones CPU, el frame privado de 12 bytes y los polls de entrada/backedge; no llaman otra vez a toda la consulta C ni duplican las lecturas. El flag de verificación es `KOFXI_VERIFY_PROJECTILE_SLOTS_ABI=1`.

Pasan **32.768 casos aislados** (256 máscaras de ocupación × 64 descriptores × dos queries), con resultados semánticos y CPU R/FR/contexto/ciclos, accesos ordenados y stack privado iguales. El contexto usa valores no cero y ciclos/T variables. Se conectaron ambos adaptadores dentro del allocator CPU: pasan **1.536 casos** de reservas/fallos y **2.048 de creación compuesta**, con contexto/ciclos/accesos privados y toda la RAM de 16 MiB. Los flags de slots exigen allocator ABI para evitar una selección que no se ejecutaría.

Evidencia: `f4-projectile-slots-cpu-composition-2026-10-10.json`. Se reduce la dependencia interpretada de dos consultas del allocator; task creation/destruction, actor init y placement siguen originales en la composición CPU. IRQ/bancos/XF/nonlocal returns no verificados y sin activación en boot. F4 conserva los pendientes generales.

### Placement con contrato CPU dentro de los allocators

`uni_creation_placement_abi.h` reproduce 8C0B1370: frame privado, argumentos nulos, relectura de orientación por eje, offsets signed, stores word y reset de 48/4C. Comparte `uni_placement_orient_word` con el cuerpo C para extensión de low word y negación modular; mantiene las instrucciones de memoria/temporales, sin una segunda ejecución del cuerpo C ni reordenar lecturas que puedan solaparse con stores.

Pasan **525.568 casos semánticos y CPU**: todos los bytes de orientación con cinco modos de puntero (separados, actor nulo, source nulo, iguales, source=actor-2), y todos los words de offset/posición source con cuatro orientaciones bajas. Coinciden R/FR/contexto/ciclos, accesos observados privados/externos, stack privado y RAM observada. El caso source=actor-2 conserva la dependencia de la segunda coordenada respecto del primer store.

El placement adaptado se conectó dentro de los allocators CPU: pasan **256 casos de efectos**, **1.536 de proyectiles** (con slots C compartidos) y **2.048 de creación compuesta** con contexto/ciclos/accesos y toda la RAM de 16 MiB. Evidencia: `f4-creation-placement-cpu-composition-2026-10-10.json`. `KOFXI_VERIFY_CREATION_PLACEMENT_ABI=1` exige allocator ABI en composiciones para evitar un flag que no se ejecutaría.

Task creation/destruction y actor init siguen originales interpretados dentro de estas composiciones. El placement comparte aritmética C pero conserva el contrato de instrucciones CPU para memoria/stack/registros; no es un reemplazo directo de toda la función por la llamada C void. IRQ/bancos/XF/nonlocal returns no verificados; no se añadió al flag boot. F4 sigue incompleto en su alcance original.

### Ciclo de vida de tareas con contrato CPU

`uni_task_lifecycle_abi.h` recupera los contratos CPU de task creation 079918 y destruction 079A54, con argumentos/frame privado/registros/costes y callees explícitos. Creación llama a pool-get 079C7C, pool-free 079CB4, heap-get 079CD8, fill 022BE0 y name-copy 0FC9F4. Destrucción llama a heap-release 079E08, pool-free y diagnóstico 0950EE. **Los callees permanecen interpretados originales; no enlaza todavía los cuerpos C semánticos de tareas.**

Pasan **60 casos de creación** (prioridades 0/45/255/256/FFFFFFFF, fallos pool/heap y éxito, lista vacía/ocupada, tamaños 0/60C) y **48 de destrucción** (prioridades 0/45/255, cuatro layouts de lista, data presente/ausente, already-dead on/off). Se conservan comparaciones semánticas C separadas y se añade CPU R/FR/contexto/ciclos, accesos privados/externos y toda RAM. El diagnóstico already-dead se controla igual en ambas rutas; release/pool-free son reales. Se corrigió el texto antiguo del verificador de creación que decía erróneamente que sus callees estaban stubbed.

Dentro de los allocators pasan **256 casos de efectos**, **1.536 de proyectiles** y **2.048 de creación compuesta**, con tareas CPU y slots/placement adaptados, usando los callees restantes reales. En estas composiciones se compara contexto/ciclos, accesos observados incluidos stack y toda la RAM de 16 MiB.

Evidencia: `f4-task-lifecycle-cpu-composition-2026-10-10.json`. El flag `KOFXI_VERIFY_TASK_LIFECYCLE_ABI=1` exige allocator ABI en composiciones. IRQ/bancos/XF/nonlocal returns no verificados y sin selección boot runtime. Persisten contratos/enlaces C de pool/heap/fill/name-copy, actor init y los demás lotes de F4.

### Pool de tareas: accesos C compartidos y contrato CPU compuesto

`uni_task_pool_abi.h` enlaza 079C7C (tomar entrada) y 079CB4 (devolver entrada) mediante cuatro etapas C compartidas de lectura/escritura de índice y slot. El cuerpo semántico independiente utiliza las mismas etapas. Se conservan la doble lectura del índice en la reserva, rechazo >=256, decremento low-word sin guardia en devolución y orden de accesos cuando slot e índice se superponen. El adaptador conserva el frame privado de cuatro bytes de devolución, registros y costes: reserva 16 ciclos, rechazo 10, devolución 14.

Pasan **393.216 casos aislados**: ambas operaciones × los 65.536 índices × punteros 0/8C900000/FFFFFFFF. Coinciden C semántico y adaptadores CPU con SH-4 interpretado; R/FR, PR, ciclos/T/SR/FPSCR/FPUL/MAC, accesos privados/externos ordenados y bytes de índice/slot/stack. Contextos con registros no cero y T/ciclos variables. Incluye wrap 0→FFFF y slot/index alias; stack separado del pool en este fixture.

Se enlazaron los adaptadores dentro del ciclo de vida de tareas y creación compuesta: **60 creaciones, 48 destrucciones, 256 allocators de efectos, 1.536 de proyectiles y 2.048 helpers A002/A003** pasan con contexto/ciclos/accesos y toda la RAM de 16 MiB. El diagnóstico already-dead conserva el fixture controlado; los otros callees restantes ejecutan SH-4 real. `KOFXI_VERIFY_TASK_POOL_ABI=1` exige seleccionar el adaptador de tareas; los flags anteriores de tareas/allocator conservan sus dependencias.

Evidencia: `f4-task-pool-cpu-composition-2026-10-10.json`. Esta prueba sustituye únicamente los accesos del pool por etapas C compartidas; heap/fill/name-copy, actor init y demás callees no se convierten por este cambio. Sin activación en boot, sin prueba de IRQ/resume/nonlocal return, bancos/XF ni alias stack/pool. F4 continúa incompleto en el alcance original.

### Heap de tareas: contratos CPU y accesos C compartidos

`uni_task_heap_abi.h` conserva los contratos de 079CD8 (reserva) y 079E08 (liberación/unión de bloques): frame privado de 20/16 bytes, registros, comparaciones signed/unsigned, aritmética modular, relecturas de nodos y ciclos por rama/loop. Los accesos externos word pasan por `uni_heap_word_read/write`, compartidos con los cuerpos semánticos C. **El control de flujo CPU sigue el contrato de instrucciones; no se sustituye toda la función por una llamada al cuerpo C.** Los accesos privados de stack siguen en Memory; HAL y Memory se vinculan a la misma RAM.

Pasan **24.582 reservas** (seis layouts × tamaños 0..4096) y **102 liberaciones** (17 layouts × seis tamaños de bloque, incluido negativo/sign bit y puntero nulo). A las comparaciones C semánticas se añaden R/FR, PR, ciclos/T/SR/FPSCR/FPUL/MAC, accesos ordenados externos/privados, bytes observados del heap y frame privado. Stack separado del heap; límites de tamaño/lista corresponden al fixture y no cubren todo el dominio uint32 ni listas inválidas/cíclicas.

Con `KOFXI_VERIFY_TASK_HEAP_ABI=1` y pool/tareas/allocator/slots/placement previamente seleccionados, pasan **60 creaciones, 48 destrucciones, 256 allocators de efectos, 1.536 de proyectiles y 2.048 helpers compuestos A002/A003**, comparando contexto/ciclos/accesos y toda la RAM de 16 MiB. El flag de heap exige el adaptador de tareas. Diagnóstico already-dead controlado; fill/name-copy/actor init y demás callees restantes originales.

Evidencia: `f4-task-heap-cpu-composition-2026-10-10.json`. Sin selección en boot; IRQ/resume/nonlocal returns, bancos/XF no verificados. La matriz reduce dependencias interpretadas de la cadena de creación, pero no cierra los lotes generales de F4.

### Inicialización y copia de nombres: contrato CPU con bytes C compartidos

`uni_task_memory_abi.h` enlaza fill 022BE0 y bounded name-copy 0FC9F4. Comparte `uni_task_byte_read/write` con los cuerpos C, conservando loops/registros/ciclos/entry y backedge polls. Fill es do/while con incremento en delay slot; count=0 envuelve y no tiene semántica de memset vacío. Copy conserva dos lecturas del byte no nulo, comparación unsigned de longitud, padding cero y devolución del destino. No hay frame privado en estas dos rutinas.

Pasan **282.340 casos aislados** semánticos y CPU: 262.144 fills (count 1..256 × 256 valores × cuatro alineaciones) y 20.196 copies (count 0..32 × terminador 0..33 × valores 1/80/FF × seis desplazamientos -4/-1/0/1/4/32). Los desplazamientos incluyen solapamiento source/destination. Coinciden R/FR/PR, ciclos/T/SR/FPSCR/FPUL/MAC, orden de accesos y bytes observados. Fill count=0 no se ejecuta hasta retorno; el dominio completo uint32 de count tampoco está probado.

Con `KOFXI_VERIFY_TASK_MEMORY_ABI=1` y heap/pool/tareas/allocator/slots/placement/update/query/counter previamente seleccionados pasan **60 creaciones, 48 destrucciones, 256 allocators de efectos, 1.536 de proyectiles y 2.048 helpers A002/A003**. Se compara contexto/ciclos/accesos observados y toda la RAM de 16 MiB. Destrucción es regresión de la cadena heap/pool, sin llamadas fill/name-copy propias; diagnóstico already-dead controlado. El flag memory exige seleccionar tareas ABI.

Evidencia: `f4-task-byte-memory-cpu-composition-2026-10-10.json`. Estas pruebas sustituyen los accesos byte por C compartido manteniendo control CPU por instrucciones; no convierten toda task creation ni actor init a una llamada C semántica. Actor init y otros callees permanecen originales. Sin selección boot; IRQ/resume/nonlocal returns/bancos/XF no comprobados en este lote. F4 sigue abierto en su alcance general.

### Inicialización de actor dentro de la cadena CPU de creación

`uni_actor_initialization_abi.h` reproduce el contrato CPU de 0B0CCC con frame privado, R8/PR, argumentos, ramas, loops, ciclos y callees explícitos. Las lecturas/escrituras externas byte/word/long comparten `uni_actor_init_read8/16/32` y `uni_actor_init_write8/16/32` con el cuerpo C independiente. Los temporales de stack permanecen en Memory. El control CPU conserva instrucciones y callees; **no es una llamada directa al cuerpo C completo ni convierte automáticamente la configuración 07961E o los transforms**. SZ pair paths mantienen los helpers originales y no se prueban en este lote.

Pasan **300 casos aislados**: source nulo/separado/igual al actor × cinco descriptores × cinco flags × cuatro words (0/7FFF/8000/FFFF). Se mantiene la comprobación C semántica sin stubs y se añade R/FR/PR, ciclos/T/SR/FPSCR/FPUL/MAC, accesos observados externos/privados y toda RAM de 16 MiB. Contextos no cero, T/ciclos variables; FPSCR PR=SZ=0. El source=actor conserva el orden de lecturas tras configuración.

Con `KOFXI_VERIFY_ACTOR_INITIALIZATION_ABI=1` pasan **256 allocators de efectos, 1.536 de proyectiles y 2.048 helpers de creación A002/A003** con actor init adaptado, pool/heap/fill/name-copy/tareas/slots/placement adaptados y comparación de contexto/ciclos/accesos y toda RAM. El flag exige allocator ABI. En helpers, el contador interno del actor usa también el adaptador de etapas C compartidas; en allocators aislados permanece el contador interpretado. Configuración/transform/context leaves restantes interpretados originales, sin callees sintéticos.

Evidencia: `f4-actor-initialization-cpu-composition-2026-10-10.json`. No se selecciona en boot; IRQ/resume/nonlocal return, bancos/XF y PR/SZ alternativos no demostrados. La nueva evidencia reduce dependencias interpretadas de la creación; no declara completo el alcance general de F4.

### Ventanas arcade para IA y progresión

Se indexaron 47.150 frames de las dos capturas del usuario, con 32 segmentos de escena y seis cruces de health signed16 en la segunda captura. El registro fighters omite al segundo actor durante parte del combate; se usa actors separadamente y no se certifican char_id ni callbacks causales desde PC/PR muestreados. Evidencia y reproducción: `f4-arcade-progression-boundaries-2026-10-10.md`/`.json`, `scripts/study_recomp_arcade_progression.py`. No acredita KO universal, ganador, round clock, recuperación C ni cierre de IA/partida; aporta puntos concretos de instrumentación que faltaban en las notas de septiembre.

### Escena: helper de transición word recuperado

0950CC tiene cuerpo C y 524.288 comparaciones de argumentos/current words y flag bytes contra SH-4. Copia word27CB64 a66, instala low16 nuevo y limpia byte27CAA4; no cambia scene_counter ni decide resultado. El capture scene long empaqueta dos words; el indexador publica ambos separadamente. Evidencia: `f4-scene-transition-word-2026-10-10.md`/`.json`. ABI temporal/IRQ/callers causales y la política de ganador/progresión siguen pendientes, sin activación boot ni cierre de IA/partida.

### Callers estáticos de escenas y selector candidato

Inventario actual:36 llamadas directas0950CC con argumento literal, cuatro solicitan0308.0D2EF4 selecciona dos callbacks según byte3695F4=1/2 y registra continuación0D2F68; la ruta0CD9C4 registra otros callbacks0308. Evidencia estática con hashes/reproducción: `f4-scene-transition-callers-2026-10-10.md`/`.json`. No identifica ganador ni ejecución causal en las capturas; las ocurrencias de punteros ROM pueden ser literal pools, no tablas. Próxima dependencia del lote IA/partida: escritor3695F4 y registros de tarea en las ventanas indexadas.

### Selector candidato delimitado y consulta de lados C

44 keyframes RAM muestran3695F4=0, incluidos estados0308; no excluyen transitorios entre muestras. Escritores estáticos usan campos de otro registro, sin prueba de ganador.0A39C8 recuperado en C: máscara exact-value2 de cuatro bytes con stride1F8;8192 diferenciales de retorno/accesos y524288 regresiones0950CC pasan. Evidencia: `f4-scene-selector-keyframes-2026-10-10.md`/`.json`, `f4-scene-side-mask-2026-10-10.json`. Sin ABI/ciclos/IRQ/integración boot ni cierre de IA/partida. Próxima dependencia: consultas0A3B50/0A3AF0 y decisiones0CD84C.

### Consultas de actividad y coincidencia por lado

0A3AF0/0A3B50 tienen cuerpos C: relectura de límite byte, acumulación byte signed/shift low5, y combinación low2 de ambas máscaras en orden.8192 diferenciales y las regresiones anteriores pasan. En los seis keyframes0308 se derivan límite2, máscaras2/1 y combinado0; no prueba invocación o ganador. Evidencia: `f4-scene-side-queries-2026-10-10.md`/`.json`. Próxima dependencia0CD84C/0CECEC/0CED80; sin ABI temporal/IRQ/runtime boot ni cierre general F4.

### Selector de continuación0CD84C y hojas C

Selector0CD84C recuperado con queries0A39C8/0A3AF0/0A3B50 y updates0CECEC/0CED80 usando lookups0EB008/0EB054 reales C.4096 selectores,65594 lookups,4096 updates y regresiones pasan contra SH-4 original interpretado. Se conservan lecturas descartadas, orden, signed-load/unsigned-compare word, último lado sobrescribiendo contador y efectos de flags. Evidencia: `f4-scene-continuation-selector-2026-10-10.md`/`.json`. ABI/IRQ/integración runtime y causalidad de ganador/progresión siguen pendientes; próximo dispatcher0CD9C4. F4 general incompleto.
# Continuación: mapa del dispatcher de escenas

Se extrajeron las nueve ramas de registro de `0x8C0CD9C4`, incluida la ruta
por defecto, con argumentos y orden de llamadas conservados en
`f4-scene-dispatcher-2026-10-10.json`. El análisis de
`f4-scene-dispatcher-2026-10-10.md` identifica que la rama 2 modifica registros
de lado antes del registro de continuación. Evidencia estática, sin prueba de
invocación temporal ni equivalencia C del dispatcher completo. F4 sigue abierto.


## Retiro de lado: cuatro funciones recuperadas y verificadas

`0CEC4A`, `0CEE14`, `0CEEC4` y `095732` tienen cuerpos C con dependencias reales. Pasaron 4.096 casos (256 índices byte × cuatro layouts × cuatro funciones), accesos ordenados y RAM completa salvo pila privada del fixture. Las regresiones del selector y consultas también pasaron. Evidencia: `f4-side-retirement-2026-10-10.md` y `.json`. Pendiente composición del dispatcher y ejecución temporal; no cambia el estado abierto de F4.

## Dispatcher de escenas: composición C verificada

Recuperado `0CD9C4` con dependencias C reales. Pasaron 11.264 casos de dependencias y 8.192 de selector/dispatcher, con accesos externos ordenados y RAM completa salvo pila privada. Se conservan límites reconsultados, extensión de signo y solapamiento entre array de modos y límite. Evidencia: `f4-scene-dispatcher-c-2026-10-10.md`/`.json`. Las ramas 0/3/5/default no están cubiertas mediante el selector real; CPU/IRQ, ejecución temporal y resto de F4 siguen pendientes.

## Escenas: equivalencia sobre 44 RAM originales

Pasaron 88 llamadas aisladas de selector/dispatcher sobre las 44 capturas Arcade originales. SHA de cada RAM y código de las 21 funciones comparados con inventario/payload; accesos ordenados y RAM completa salvo pila del fixture coinciden. Distribución: selector 1 ×34, 2 ×8, 4 ×2; registros de callback coherentes. Evidencia reproducible: `f4-scene-dispatcher-keyframes-2026-10-10.md`/`.json`, runner `scripts/verify_recomp_scene_keyframes.py`. Tarea artificial: no prueba de invocación temporal, ejecución de callbacks ni ABI/IRQ. F4 sigue incompleto.

## Sonda temporal de dispatcher: primera ventana completada

Boot compilado con sonda opcional `--trace-scene-dispatches`. Replay original segundo capture acotado a 1.400 frames completo; 46 stores genéricos de registro y cinco restauraciones, cero entradas/selector del dispatcher en esa ventana. Evidencia `f4-scene-dispatch-trace-2026-10-10.md`/`.json`. Próximo tramo debe cubrir frame 7385; la invocación temporal sigue sin probarse.

## Dispatcher: invocación temporal en cierre de stage 1

Replay de 7.600 frames completo y sin diferencias de inputs/pad1/escena/contador/fighters/actors contra segundo capture original. Frame 7384: entrada exacta 0CD9C4, selector 1, store079B42 con PR0CDA68 registra0D1D60 en tarea real8C213C54+8. Frame7385 escena0308. Evidencia `f4-scene-dispatch-stage1-2026-10-10.md`/`.json`. La invocación y registro ya tienen prueba temporal para esta ruta; falta entrada al callback/setter para causalidad de ejecución, ABI/IRQ y el resto de F4.

## Continuación de stage 1: entrada y setter probados temporalmente

Replay 7.400 frames completo, sin diferencias en campos de inputs/actores/escena comparados. Frame7384 dispatcher registra0D1D60 en tarea8C213C54; frame7385 entra ese callback con la misma tarea y setter con PR0D1D6E guarda0303, escribe0308 y limpiaCAA4. Una cadena exacta validada por script. Evidencia `f4-scene-continuation-stage1-2026-10-10.md`/`.json`. Cerrada únicamente la atribución temporal de esta transición; resto del callback, ABI/IRQ y demás F4 pendientes.

## Dependencia de continuación: reset de sistema de tareas

Recuperados079850 y relleno022BC8 con composición real C. Ocho patrones pasan: 132.614 stores ordenados por caso y RAM completa salvo pila privada. El count20202 es palabras, limpia80808bytes. Evidencia `f4-task-system-reset-2026-10-10.md`/`.json`. Dominio arbitrario del relleno/zero-wrap, ABI/IRQ, callback completo y demás F4 pendientes.

## Limpieza de objetos: cuerpo C parcial con dependencia original

Recuperado0A0906, conserva0A082E por bridge explícito. 42 keyframes originales válidos pasan, 47 invocaciones reales del callee interpretado, accesos ordenados y RAM completa salvo pila. Dos snapshotsframe0 con punteros nulos rechazados por precondición RAM; diferencias iniciales explicadas, no contadas como éxito. Evidencia `f4-object-cleanup-keyframes-2026-10-10.md`/`.json`. Callee C, aliasing ampliado, callback completo y ABI/IRQ pendientes.

## Liberador de objetos: 0A082E recuperado en C

0A0906 llama ahora C0A082E; dependencias explícitas originales0A0648/01CFA8. Las42capturas válidas pasan con dos llamadaskind1 y45kind0, accesos ordenados y RAM completa salvo pila. Los dosframe0 sin punteros válidos permanecen rechazados. Evidencia `f4-object-cleanup-branches-2026-10-10.md`/`.json`. Callees profundos, dominio/alias ampliados, callback completo y ABI/IRQ pendientes; F4 general abierto.

## Solicitud de liberación: 01CFA8 recuperada en C

C0A0906/0A082E/01CFA8 compuestos pasan en42capturas válidas; dosframe0 rechazados, cero fallos. Callees031EB0/0336A8 y rama0A0648 originales explícitos. Observacióncleanup ampliada>=8C130000 para globals de solicitud, RAM completa salvo pila. Evidencia `f4-resource-release-composition-2026-10-10.md`/`.json`. Retorno/error domain aislado, callees pendientes, callback completo y ABI/IRQ siguen abiertos.

## Cola de solicitudes y copia20 recuperadas

031EB0 recuperado como efectos RAM; encola solicitud18, no la ejecuta. Ruta20 de0FC500 C conserva lectura adelantada/orden descendente:104casos de solapamiento pasan. Composicióncleanup pasa42capturas válidas; dosframe0 rechazados. Evidencia `f4-request-queue-composition-2026-10-10.md`/`.json`. SR mask nativa excluida explícitamente; consumidor/error/wrap dirigidos, dependencias y ABI/IRQ pendientes. F4 abierto.

## Cola y liberador: retornos y límites dirigidos

1.200 casos de031EB0 y1.200 de01CFA8 pasan conretorno, accesos>=8C130000 yRAMcompleta salvo pila. Sistema deshabilitado, recurso nulo/modos, full256/257, overflowcursor/count y aliases de solicitud cubiertos según matriz. Callees tick/error originales reales, callbackerror nulo. Evidencia `f4-request-queue-release-directed-2026-10-10.md`/`.json`. SR/IRQ, callbackerror dinámico, consumidor18 y restoF4 pendientes.

## Consumidor localizado: traslado y envío, evidencia estática

Cadena `031E54→04B3D4→055784→05567C`, callback `0556F0`, localizada en instrucciones originales. La solicitud18 se serializa como opcode byte en registro16bytes, con14bytes de payload; no se identificó un handler SH-4 de opcode18. El traslado limpia entrada y decrementa pendientes; el envío usa recurso system+48 y callback separado. Inventario reproducible de seis funciones: `f4-request-consumer-static-2026-10-10.md`/`.json`, script `study_recomp_request_consumer.py`. Sin prueba temporal ni C activada. Próximo paso: traslado055784 con memmove real/aliasing, composición del consumidor y seguimiento del receptor. F4 sigue abierto.

## Traslado055784 y copia14 recuperados en C

2.688 casos pasan con retorno, accesos RAM observados ordenados y RAM completa salvo pila privada; alineaciones, solapamientos, count con signo y wrap de pendientes cubiertos según matriz. La copia14 conserva widths/dirección y no usa bridge original. Error0336A8 real explícito, callback nulo. Regresiones cola1.200/liberador1.200/copia20 104 pasan. Evidencia `f4-request-transfer-c-2026-10-10.md`/`.json`. Sin activación boot ni ABI/IRQ/temporal; consumidor/envío/receptor y alcance general F4 pendientes.

## Consumidor04B3D4 compuesto con traslado C

44 RAM originales y96fixtures dirigidos pasan: retorno, accesos RAM ordenados y RAM completa salvo pila. Capturas vacías distinguidas de fixtures con solicitudes activas. Calleestatus04BE14/envío05567C/error0336A8 originales interpretados reales; traslado y copia14 C, sin stubs. Inventario/hash y runner `verify_recomp_request_consumer.py`, evidencia `f4-request-consumer-composition-2026-10-10.md`/`.json`. Regresiones traslado2.688/cola1.200/liberador1.200/copia20 104 pasan. Sigue pendiente envío C, ejecución temporal/callback/receptor y ABI/IRQ; lote32 y dominio ampliado no cubiertos. F4 general abierto.

## Envío05567C y confirmación0556F0 recuperados

Consumidor compuesto con envío C pasa140casos; primitivas01BB58 de5argumentos/0320DC, estado04BE14 y error0336A8 originales explícitos. Confirmación C pasa50casos (42RAM+8counts); dosframe0 sin sistema excluidos por precondición, no éxitos. Notificador058D0C original real. Evidencia `f4-request-sender-composition-2026-10-10.md`/`.json`, runner ampliado. RAM/retorno según alcance descrito, sin ABI/SR/IRQ/temporal ni activación boot. Próximo paso: observar envío y confirmación en replay y seguir transporte/receptor. F4 general abierto.

## Actualización: envío y confirmación observados temporalmente

La prueba que figuraba pendiente en el apartado anterior ya se ejecutó: replay
de 7.400 frames, cero diferencias en campos comparados; 18 eventos de solicitudes,
dos encolados emparejados con paquetes y dos cadenas de envío/confirmación.
Opcode 34: frames 7351→7352, contador 826; opcode 18: frame 7360, contador 827.
Sistema 8C154260, entrada exacta 0556F0 y limpieza del count de salida en ambos.
Evidencia: `f4-request-transfer-temporal-2026-10-10.json` y
`f4-request-transfer-replay-comparison-2026-10-10.json`.

No prueba interpretación por el receptor, acknowledgement individual,
equivalencia global RAM/CPU/IRQ ni activación C. Opcode18 precede al dispatcher
7384 y no se atribuye al callback7385. Transporte/receptor, callback completo y
los requisitos generales de F4 siguen abiertos. Estado de todas las fases:
[consolidado](../../archive/estado-plan-2026-10-10.md).

## Contrato CPU del envío05567C y bug de cola vacía

El envío `0x8C05567C` tiene adaptador CPU que espeja el original bloque a bloque
(unidad generada `fn_8c05567c`,116bytes): prólogo con tres push, sondeo de IRQ de
entrada, lectura del contador, paridad par/impar con bump `system+12`, construcción
de los cinco argumentos con cuatro relecturas intercaladas del puntero de sistema,
palabra de cola `system+8` empujada a pila, llamadas `01BB58`/`0320DC`/error`0336A8`
con sus ciclos por sitio, bump `system+40` y epílogo. El modo `--request-send-abi` compara retorno, accesos RAM ordenados, RAM completa y
`Ctx` completo (con `next_event` normalizado al invariante del harness bare: un
sondeo sólo reescribe ese campo, y se cuenta) contra el original interpretado, con
los callees **reales** y una matriz de10escenarios×2semillas que **afirma por caso**
qué debe producirse. Pasa20casos,0excluidos:16llamadas de cinco argumentos,12de
`0320DC`,8informes de error,12traslados con retorno0,8segundos con retorno0,8casos
con bump `system+40` y20ejecuciones anidadas que dejaron un sondeo pendiente. Las
cuatro formas quedan cubiertas y asertadas: cola vacía (2), éxito con bump (4
escenarios, incluida la firma alterna `6B6C626D`), fallo del segundo callee (2) y
fallo del traslado por firma inválida (2). Hallazgo asociado: `0x8C0320DC` lee
`*(*(0x8C13E044)+116)` en `0x8C03214A` y, si ese word no es0ni1, salta a la salida
`0x8C032202` con `r14=0` (éxito) tras el retorno0 de `0x8C032510`, así que el bump
es alcanzable sin la ruta de dispositivo; el modo1 sí entra en la capa G2 DMA
(`0x8C04F6E0`, descriptor en `resource+0x68`), que el harness desnudo no modela y
queda declarado como no cubierto. IRQ entregada/RTE tampoco se cubren.

Nota de instrumento: una versión previa de esta evidencia publicó contadores de
retorno a cero que **nunca se incrementaban** (el parche de instrumentación no
llegó a aplicarse), así que no probaban nada. Se corrigió el contador y, con el
fixture antiguo, la medición real fue5traslados con retorno0 y0segundos con
retorno0, coherente con los10informes. El fixture se amplió después a la matriz de
escenarios con aserciones por caso, que es la que sostiene las cifras de arriba.

Al escribir las etapas del cuerpo C se detectó y corrigió un **bug propio**: con la
cola vacía el cuerpo compuesto llamaba igualmente a `0x8C0320DC`, cuando el original
salta al epílogo. Las etapas `uni_8c05567c_begin/finish` ahora informan `queued`,
`parity_cycles` y `branch_cycles`, y el compuesto respeta el salto. Regresiones
verificadas tras el cambio: traslado`2688` y runner del consumidor `44+96+50` casos,
ambos PASS. Evidencia `f4-request-send-abi-2026-10-11.json`. El adaptador queda
**opt-in por nombre** (`KOFXI_C_FUNCS=uni_request_send`) y excluido de `all` para no
alterar el baseline de la matriz existente: activarlo en `all` exige primero la
comparación a nivel de juego.

La comparación a nivel de juego ya se ejecutó: replay de7.400frames de la segunda
captura con el override activo (seleccionado y entrado, `stderr`) contra el mismo
replay sin override. `scripts/compare_arcade_runs.py` compara17campos por frame
(inputs, pads, escena, contador, pc/pr/sr, ciclos,16registros, banco, especiales,
bits FR/XF, fighters, actors) y el hash de los10keyframes RAM y CPU: **idéntico**,
cero diferencias, cero keyframes distintos. El comparador se validó con dos
controles negativos (un campo de un frame alterado y un byte de un keyframe
alterado: ambos detectados). Evidencia
`f4-request-send-adapter-replay-2026-10-11.json`; artefactos de las sesiones en
`artifacts/arcade-runs/f4-baseline-send-20261011` y `f4-adapter-send-20261011`
(fuera del commit).

La misma comparación se repitió con sonda armada para que el tramo deje su propia
evidencia de entrada: `uni_probe` emite ahora `override_entry` (frame, ciclos,
dirección y nombre) y el run del adaptador registra**827entradas** de
`0x8C05567C` en7.400frames (0 en la línea base traducida), con la ventana de
muestreo de100frames idéntica en ambos lados. Sigue **idéntico** en17campos,
10keyframes RAM/CPU y en los demás recuentos de sonda; la única diferencia
declarada es `override_entry`, que se informa explícitamente y se excluye del
veredicto con `--ignore-probe-kind` (el log de sonda se copia a cada sesión como
`uni-probe-events.ndjson`). Artefactos:
`artifacts/arcade-runs/f4-{baseline,adapter}-send-probe-20261011`. Transporte/receptor con acknowledge, activación en `all` y
resto de F4 siguen abiertos. F4 general abierto.

## Tramo de solicitudes completo y activado

El consumidor `0x8C04B3D4` cierra el tramo con adaptador CPU que espeja el original
bloque a bloque: marco de44bytes con ocho push, sección crítica SR (máscara a15 y
restauración desde frame+8), las dos salidas tempranas (`0x0D000001` sin sistema y
`0x0B000003` por status/`queue+28`), el bucle de cola con poll de interrupción en la
vuelta, la llamada de traslado por `r8` y los cuatro sitios de llamada con sus
ciclos. Nuevo modo `--request-consumer-abi` (y `verify_recomp_request_consumer.py
--abi`) que compara r0, accesos ordenados, RAM completa y `Ctx` completo contra el
original interpretado con los callees reales. **PASS: 44 capturas + 96 fixtures
dirigidos**. Evidencia `f4-request-consumer-abi-2026-10-11.json`.

Los cuatro adaptadores quedan validados además **compuestos y en juego**: replay de
7.400 frames con `KOFXI_C_FUNCS=uni_request_consumer,uni_request_transfer,
uni_request_send,uni_request_confirm` frente al mismo replay sin overrides del mismo
binario → **idéntico** en17campos/frame,10keyframes RAM y CPU y todos los recuentos
de sonda; única diferencia declarada `override_entry`, **15.677 entradas** repartidas
en consumidor11.435, traslado2.588, envío827 y confirmación827, con la composición
real (las llamadas del consumidor entran en los adaptadores de traslado y envío).
Evidencia `f4-request-tramo-replay-2026-10-11.json`; artefactos
`artifacts/arcade-runs/f4-{baseline,adapter}-tramo-20261011`.

El tramo es ahora la **configuración por defecto**: con `KOFXI_C_FUNCS` sin definir,
`kofxi_configure_manual_functions` activa los cuatro adaptadores y todo lo demás sigue
traducido; `KOFXI_C_FUNCS=none` selecciona la línea base traducida pura en el mismo
binario, y cualquier otro valor conserva la selección por nombre. Ambas
configuraciones se ejercitaron: un replay de7.400frames con la configuración por
defecto es **idéntico** a `none` (17campos/frame,10keyframes RAM y CPU, mismos
recuentos de sonda), con las únicas diferencias declaradas `override_entry`
(0vs15.677) y `tramo_callee` (0vs30.527). Evidencia
`f4-request-default-activation-2026-10-11.json`; artefactos
`artifacts/arcade-runs/f4-{none-baseline,default-tramo}-20261011`.

Dependencia traducida medida (no asertada), en el mismo run con el tramo adaptado:
los bridges cuentan sus llamadas directas. **Composición adaptado→adaptado**:
`0x8C055784`2.588 y `0x8C05567C`827 (el consumidor entra en los adaptadores).
**Dependencias directas del código original**: `0x8C04BE14`11.435,
`0x8C0336A8`10.608, `0x8C0FC7E0`2.588, `0x8C01BB58`827, `0x8C0320DC`827 y
`0x8C058D0C`827. Son callees directos observados en la frontera del tramo, **no**
ejecución traducida transitiva. Dato asociado, ahora **medido por llamante y destino** (los eventos llevan el
nombre del bridge que llama): el consumidor llamó a `0x8C0336A8`10.608veces sobre
11.435entradas (~93% de estados no nulos), mientras el traslado y el envío no
informaron ninguna vez en este replay. Es compatible con solicitudes encoladas y
enviadas sin completitud entrante, y es una pista para el receptor de sonido no
observado, no una conclusión: nada aquí atribuye el silencio a una causa.

Cobertura de entrega real de IRQ: nuevo test `recomp/tests/test_request_irq.cpp`
(suite `kofxi_devices_tests`,53casos) instala un `System` real por configuración
(INTC, scheduler y hooks), registra un handler en `VBR+0x600`, levanta VBlank-in y
mueve el reloj más allá de la línea, de modo que **el propio poll de `0x8C05567C`
entrega la interrupción** mientras la función corre y el handler desenrolla por RTE
(`System::on_poll` lo llama como llamada anidada y su RTE vuelve a C++). Cada
configuración usa su propio `System` y el `ctx` del propio `System`, porque los
callbacks de dispositivo leen `System::ctx`. El oráculo es el original interpretado
bajo la **misma** interrupción, no un run sin interrupción: la entrega cambia
legítimamente el estado que ven los callees reales. Pasa: entrega≥1en ambos lados,
handler reconocido, y adaptador idéntico al original en r0..r15, `r_bank`, SR,
ciclos, RAM completa (salvo la pila privada) y traza de accesos ordenada.

El lado de sonido del receptor sigue abierto. F4 general abierto.

## Destino real de los registros de sonido

El punto que quedó abierto como «cerrado por error» ya tiene observador, y en el sitio
autoritativo: `recomp/patches/0026-g2dma-transfer-trace.patch` instrumenta
`G2Dma::start` (la copia misma) y, con `KOFXI_G2DMA_TRACE`, registra origen, destino y
longitud resueltos de cada transferencia, más los bytes de origen para las cortas. Se
descartó la alternativa de buscar el patrón en RAM de AICA: bytes duplicados o viejos
pueden coincidir y el enganche del opcode precede al paquete completo, así que no
probaba el destino de ninguna transferencia concreta.

En el replay de7.400frames con el tramo activo:16.268transferencias,1.167de32bytes y
**todas** a RAM de AICA. Los registros del envío se identifican **por su origen**, no
por un patrón de bytes: el descriptor en`resource+0x0C` es
`{buffer=0x8C154F00, len=0x20, callback=0x8C0556F0, contexto=0x8C154268}` yde414
transferencias de32bytes con ese origen **todas** van a`0x00812200` en RAM de AICA
(primeros bytes12:326,25:55,21:16,22:16,84:1), mientras el resto de transferencias de
32bytes es datos tipo waveform repartidos en nueve direcciones alrededor de
`0x009F7F40..0x009FFFC0`. Es decir: los registros de solicitud **sí llegan al lado de
sonido, en un destino concreto**. Evidencia
`f4-sound-destination-2026-10-11.json`, log completo en
`artifacts/arcade-runs/f4-g2dma-trace-20261011/stderr.txt`. Lo que sigue sin
observarse es que el ARM7 **lea** esos bytes, que es lo que establecería consumo;
nada de esto afirma que el receptor los interprete. F4 general abierto.

## Decisiones intermedias de esta sesión

El usuario pidió documentar las opciones y tomar la recomendada. Las cinco que
cambiaron el rumbo:

1. **Oráculo de IRQ**: (a) inyectar una interrupción y comparar el adaptador contra una
   corrida sin interrupción, (b) comparar adaptador y original interpretado **bajo la
   misma interrupción**. Se tomó (b): una entrega cambia legítimamente el estado que ven
   los callees, así que (a) habría exigido enmascarar diferencias reales.
2. **Cubrir el camino de éxito del envío**: (a) stubs para los dos callees, (b) buscar un
   fixture real que evite la rama de dispositivo. Se tomó (b) tras leer el desvío de
   `0x8C0320DC` por `*(system+116)`, y se conservó el fixture de fallo en la misma matriz
   de escenarios: ambos caminos quedan cubiertos sin sustituir callees.
3. **Línea base de la matriz**: (a) variable ausente = traducido (dejar el tramo opt-in),
   (b) traducido por defecto (dejar el tramo siempre activo), (c) tramo por defecto con
   selector explícito `KOFXI_C_FUNCS=none`. Se tomó (c): el módulo validado se integra de
   verdad y la línea base sigue disponible en el mismo binario.
4. **Observar el destino de sonido**: (a) buscar el patrón en RAM de AICA, (b) parchear
   `G2Dma::start`. Se tomó (b): (a) no distingue bytes viejos o duplicados y el enganche
   del opcode precede al paquete. La identificación final usa el **origen** del descriptor,
   no un patrón.
5. **Atribución de dependencia traducida**: (a) un recuento agregado por destino,
   (b) etiquetar cada nota con el llamante. Se tomó (b) tras detectar que el agregado
   mezclaba tres bridges: así se pudo afirmar por separado qué informa el consumidor.

Queda pendiente la medición **transitiva** (los callees traducidos tienen a su vez
callees propios que no se desplegaron) y, en general, los lotes que la matriz declara no
cubiertos: movimiento/estados, buffers de input, más contacto, combos y recursos,
equipos/líder/cambios, excepciones del resto del roster y IA/progresión.

## Lote Movimiento y estados: identificación del mecanismo

Primer entregable del lote, con evidencia de ejecución en vez de lectura estática:

- Escenario `recomp/scenarios/f4-movement-ash-oswald.toml`: caminar en ambas direcciones,
  agacharse, levantarse, saltar, aterrizar y volver a caminar, con **los dos jugadores**
  actuando durante240 frames, más cuatro capturas. Su celda
  `f4-movement-ash-oswald` en la matriz pasa el diferencial y declara `boot_activated=false`
  porque el C del lote no existe: es línea base observable y regresión.
- Identificación por sonda en la propia corrida de versus (sonda armada con directorio
  preparado, sin necesidad del `.UNI` original): los eventos `action_write` muestran **un
  único sitio de commit del estado** en `0x8C06E538`, con la tabla de transiciones real
  observada —`0→1` al empezar a caminar, `1→0` al parar, `0→4` al agacharse, `4→5→6→0`
  al levantarse, `0→8→0x0b→0x17→2→0` en el salto y el aterrizaje— para los dos objetos;
  los sitios de selección son `0x8C06E540` y `0x8C075B3A` (eventos
  `pending_action_write`/`action_selection_context`).
- Esos PCs pertenecen a **`0x8C06E3A8`** (`0x8C06E3A8..0x8C06E776`, el update de estado,
  que contiene el commit y un sitio de selección) y a **`0x8C075A2C`**
  (`0x8C075A2C..0x8C075B54`, el otro sitio). Ninguna de las dos tiene cuerpo C hoy
  (comprobado en `uni.h`/`uni.c` y en el tracker), así que son los objetivos de
  recuperación del lote.

Plan recomendado del lote, en este orden: recuperar primero `0x8C075A2C` (296 bytes, una
sola sede), verificar con diferencial dirigido contra la interpretación como el resto del
laboratorio, después `0x8C06E3A8` (975 bytes, update con dispatch de entrada), y sólo
entonces declarar el lote en la celda de la matriz. La identificación y la línea base ya
están; el C y su verificación no. F4 general abierto.

### Corrección: el UNI real está disponible y ya se usa

La nota anterior decía que la sonda de movimiento se armó «sin necesidad del `.UNI`
original». Es correcto para los eventos `action_write` (salen del rastreo interno del
probe, no de las secciones), pero **no** para el mapeo de scripts y descriptores: el
checkout sí tiene `rom_samples/personajes/0008_0002.UNI` (1,5 MB) y las cinco secciones
reales ya preparadas en
`artifacts/arcade-runs/f4-request-transfer-trace-20261010/uni-probe/`. Repetida la
corrida de movimiento con esas secciones (ventana relativa1..240), la sonda emite50
eventos `mapping` y sitúa las páginas del script en RAM del juego:

| sección | longitud | offset RAM |
|---|---|---|
| 4 | 4.192 | `0x9F3F80` |
| 5 | 2.592 | `0x9F4FE0` |
| 10 | 103.808 | `0x9F5AA0` |
| 11 | 133.568 | `0xA0F020` |
| 19 | 1.216 | `0xA75AE0` |

Los19commits de estado salen exactamente igual con secciones reales o sintéticas
(`write_pc` único `0x8C06E538`), así que la identificación del lote no cambia; lo que
cambia es que el lote ya tiene el mapeo de script con el que relacionar los estados con
sus datos. Artefactos: `artifacts/versus/f4-movement-probe-real-20261011` y
`.../f4-movement-probe-20261011`.

### Recuperación de 0x8C075A2C: cuerpo escrito y diferencial dirigido, con bloqueo declarado

El cuerpo C de `0x8C075A2C` está escrito en `decomp/kofxi/src/uni.c` (declaración en `uni.h`) y
compila: resuelve el descriptor en `arg+0x10`, saca el índice de 2 bits de `descriptor+0xDC`,
pide el registro a `0x8C0A377A`, refresca el par `+0xE4`/`+0xE8` por `0x8C0A4A38`/`0x8C0BCA62`
cuando `+0x498` conserva `0x08000000` y la palabra de acción `+0xEC` es cero, limpia ese bit,
publica `+0xE8` en `+0xF0`, ejecuta el update `0x8C06E3A8`, llama a `0x8C076870`, publica la
acción en la tabla `0x8C27CD94 + índice*504` y, según `0x8C0A4410`/`0x8C0A42C8`, escribe `+0xF4`
o `+0xF0` y repite el update antes de `0x8C075952`.

Nuevo modo `--state-driver <snapshot> [r4]` en el verificador: corre el original interpretado y el
cuerpo C desde la misma RAM y compara retorno, accesos ordenados fuera de `0x8C130000` y RAM
completa salvo la ventana de pila privada.

Estado medido, con dos trampas encontradas por el camino:

1. **El argumento hay que capturarlo, no suponerlo.** Los actores del registro `0x8C217FD0` no
   son el `r4` de esta función: con ellos la comparación fallaba ya en la segunda lectura. La
   sonda, armada con `KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8C075A2C`, deja el contexto real en
   `entry-8c075a2a.{json,ram}` (`r4 = 0x8C19066C`) y con él las **ocho primeras lecturas
   coinciden**, incluida toda la cadena del descriptor (`arg+0x10 → 0x8C196B08`,
   `+0xDC → 0x100`, `0x8C27CC0C → 0x8C1906A0`, `0x8C1906B0 → 0x8C19711C`, `0x8C1975B4`).
2. **El hal enmascara direcciones fuera de RAM hacia SDRAM.** Un puntero inválido como
   `0x02F002A0` produce lecturas con valores plausibles en vez de un fallo, así que un fixture con
   puntero no-RAM no sirve como oráculo: hay que validar el puntero antes de usarlo.

La divergencia que quedaba era **un error de flujo en el cuerpo**, no del verificador: las dos
ramas del guardián (`0x8C075A62` y `0x8C075A6C`) saltan directamente a `0x8C075AE8`, de modo que
la limpieza del flag, la copia a `+0xF0` y el primer `0x8C06E3A8` viven **dentro** del guardián y
sólo corren por ese camino; el cuerpo los ejecutaba siempre. Corregido, el diferencial dirigido
**pasa**: retorno, accesos ordenados y RAM completa salvo la ventana de pila privada coinciden con
el original interpretado en la entrada capturada (`--state-driver <entry-8c075a2a.ram> 0x8C19066C`).
La pila del puente no era el problema.

Conjunto ampliado: `KOFXI_UNI_ENTRY_SNAPSHOT_COUNT` pide varias capturas por PC, pero el runner de
versus lo purgaba de su lista blanca —`KOFXI_UNI_ENTRY_SNAPSHOT_PC` sí estaba y `COUNT` no—, así
que la sonda se quedaba en el valor por defecto de una. Añadida a la lista, la corrida de
movimiento deja **ocho entradas** (frames 5958..5961, r4 `0x8C19066C` para un jugador y
`0x8C1908DC` para el otro) y el diferencial dirigido **pasa en las ocho**: retorno, accesos
ordenados y RAM completa salvo la ventana de pila privada. Artefactos:
`artifacts/versus/f4-movement-many2-20261011/entry-8c075a2a-*.{ram,json}`.

Siguiente del lote: `0x8C06E3A8` (975 bytes, el update con el commit de estado) y, con él, llevar
el diferencial a las ramas de caminar/agacharse/aterrizar por frame y por jugador.

### 0x8C0A3836 verificado sobre entradas reales

Segundo cuerpo del lote con diferencial cerrado. El modo `--state-driver` acepta ahora el PC de
entrada (`--state-driver <ram> <r4> <pc>`), y la captura por PC de la sonda necesitó armar **todos**
los stores de la función (`0x8C0A3836`, `0x8C0A383A`, `0x8C0A3842`): con sólo el PC de entrada no
se produjo ninguna instantánea, y con los tres salieron doce (cuatro por store). Con las cuatro
capturas del propio push (`entry-8c0a3834-*`), el cuerpo `uni_8c0a3836` **pasa** en las cuatro
(r4 `0x100`, `0x110`, `0x120`, `0x105`): retorno, accesos ordenados y RAM completa salvo la ventana
de pila privada. Artefactos: `artifacts/versus/f4-movement-callee2-20261011`.

Con esto el lote tiene dos funciones verificadas (`0x8C075A2C` con ocho entradas y `0x8C0A3836` con
cuatro) y la técnica para capturar entradas de cualquier función del camino.

### 0x8C0A5E94 y el alcance de los cuerpos void

Tercer cuerpo verificado del camino de movimiento: `uni_8c0a5e94` pasa en las cuatro entradas
capturadas en su propio store de entrada (`r4` 0/1, `r5` 0). El modo `--state-driver` acepta ahora
dos argumentos (`<ram> <r4> <pc> <r5>`) y **no compara el retorno de los cuerpos `void`**: el
`r0` del original queda con lo que el generado dejara ahí (en la ruta de incremento, un puntero),
así que compararlo habría hecho fallar un cuerpo correcto. Los cuerpos con retorno siguen
comparándolo.

Alcance declarado de esa verificación: las cuatro capturas tienen `r5 = 0`, de modo que la ruta de
incremento (`r5 != 0`) no está cubierta por este conjunto; ampliarla requiere capturas de otro
momento del escenario. Con esto el lote suma tres cuerpos verificados (`0x8C075A2C` 8 entradas,
`0x8C0A3836` 4 y `0x8C0A5E94` 4) sobre el mismo escenario de movimiento.

### Cinco cuerpos verificados en el camino de movimiento

Además de `0x8C075A2C` (8 entradas) y `0x8C0A3836` (4), el mismo escenario permitió cerrar otros dos
callees del update de estado: `0x8C079B32` (4 entradas; callback `0x8C096074` y tareas
`0x8C1906A0`/`0x8C190910`) y `0x8C079176` (4 entradas; `r4` los dos luchadores
`0x8C19711C`/`0x8C199B6C` y `r5` 1/0). Los dos son `void`, así que el verificador no compara su
retorno —el `r0` del original queda con lo que el generado dejara ahí, y exigirlo haría fallar
cuerpos correctos—; el resto del contrato (accesos ordenados y RAM completa salvo pila privada) sí
se compara. Dos detalles de uso quedan documentados: los ficheros de captura se nombran
`entry-<store_pc - 2>-<n>`, y una función cuyo primer store no es el push necesita que se armen
varios PCs en `KOFXI_UNI_ENTRY_SNAPSHOT_PC`.

### 0x8C0BCFEE verificado y 0x8C0BC976 fuera de alcance por el fixture

Sexto cuerpo verificado del camino de movimiento: `uni_8c0bcfee` pasa en las cuatro entradas
capturadas (`r4` 0/1, `r5` 0, `r6` 0xa/0xc/0xe). El verificador acepta ya cuatro argumentos de
registro (`<ram> <r4> <pc> <r5> <r6> <r7>`).

`0x8C0BCFEE` ya tenía fila de tracker (`uni_read_external_combat_parameter`, verificada con 13.064
casos): esta corrida **añade** que el cuerpo también coincide en cuatro entradas reales capturadas
del escenario, y no duplica la fila.

`0x8C0BC976` queda **verificado en las cuatro entradas** una vez corregido el despacho: su cuarto
parámetro no es el registro `r7` del invitado sino el **marco local de 16 bytes** que el original
reserva restando 16 a `r15` (así lo dice el propio cuerpo en `uni.c`), de modo que el verificador
debe pasarle `sp-16` y no el valor capturado de `r7`. Con `scratch = 0x8C00DFF0` las cuatro
llamadas pasan (`r4` 0x100/0x105, `r5` 0/1, `r6` 0, `r7` 0/0/1/0x8C198D24). Las dos notas anteriores
—la «limitación del fixture por el id bajo» y la «divergencia de orden del cuerpo»— eran
diagnósticos equivocados: el `r4` bajo es legítimo y el orden lo cambiaba el argumento mal pasado.
Regla general que queda anotada: **al despachar un cuerpo hay que respetar su firma C, no la del
invitado**, y el modo acepta ya el marco como argumento explícito.

También se alineó el filtro de traza del `hal` con el de los hooks del intérprete (ambos sólo
registran direcciones ≥ `0x8C130000`), que era la causa de que la lista de accesos pareciera
distinta; el volcado de diagnóstico imprime ahora el ancho de cada acceso.

## Decisiones intermedias de esta sesión

El usuario pidió documentar las opciones y tomar la recomendada. Las cinco que
cambiaron el rumbo:

1. **Oráculo de IRQ**: (a) inyectar una interrupción y comparar el adaptador contra una
   corrida sin interrupción, (b) comparar adaptador y original interpretado **bajo la
   misma interrupción**. Se tomó (b): una entrega cambia legítimamente el estado que ven
   los callees, así que (a) habría exigido enmascarar diferencias reales.
2. **Cubrir el camino de éxito del envío**: (a) stubs para los dos callees, (b) buscar un
   fixture real que evite la rama de dispositivo. Se tomó (b) tras leer el desvío de
   `0x8C0320DC` por `*(system+116)`, y se conservó el fixture de fallo en la misma matriz
   de escenarios: ambos caminos quedan cubiertos sin sustituir callees.
3. **Línea base de la matriz**: (a) variable ausente = traducido (dejar el tramo opt-in),
   (b) traducido por defecto (dejar el tramo siempre activo), (c) tramo por defecto con
   selector explícito `KOFXI_C_FUNCS=none`. Se tomó (c): el módulo validado se integra de
   verdad y la línea base sigue disponible en el mismo binario.
4. **Observar el destino de sonido**: (a) buscar el patrón en RAM de AICA, (b) parchear
   `G2Dma::start`. Se tomó (b): (a) no distingue bytes viejos o duplicados y el enganche
   del opcode precede al paquete. La identificación final usa el **origen** del descriptor,
   no un patrón.
5. **Atribución de dependencia traducida**: (a) un recuento agregado por destino,
   (b) etiquetar cada nota con el llamante. Se tomó (b) tras detectar que el agregado
   mezclaba tres bridges: así se pudo afirmar por separado qué informa el consumidor.

Queda pendiente la medición **transitiva** (los callees traducidos tienen a su vez
callees propios que no se desplegaron) y, en general, los lotes que la matriz declara no
cubiertos: movimiento/estados, buffers de input, más contacto, combos y recursos,
equipos/líder/cambios, excepciones del resto del roster y IA/progresión.

## Lote Movimiento y estados: identificación del mecanismo

Primer entregable del lote, con evidencia de ejecución en vez de lectura estática:

- Escenario `recomp/scenarios/f4-movement-ash-oswald.toml`: caminar en ambas direcciones,
  agacharse, levantarse, saltar, aterrizar y volver a caminar, con **los dos jugadores**
  actuando durante240 frames, más cuatro capturas. Su celda
  `f4-movement-ash-oswald` en la matriz pasa el diferencial y declara `boot_activated=false`
  porque el C del lote no existe: es línea base observable y regresión.
- Identificación por sonda en la propia corrida de versus (sonda armada con directorio
  preparado, sin necesidad del `.UNI` original): los eventos `action_write` muestran **un
  único sitio de commit del estado** en `0x8C06E538`, con la tabla de transiciones real
  observada —`0→1` al empezar a caminar, `1→0` al parar, `0→4` al agacharse, `4→5→6→0`
  al levantarse, `0→8→0x0b→0x17→2→0` en el salto y el aterrizaje— para los dos objetos;
  los sitios de selección son `0x8C06E540` y `0x8C075B3A` (eventos
  `pending_action_write`/`action_selection_context`).
- Esos PCs pertenecen a **`0x8C06E3A8`** (`0x8C06E3A8..0x8C06E776`, el update de estado,
  que contiene el commit y un sitio de selección) y a **`0x8C075A2C`**
  (`0x8C075A2C..0x8C075B54`, el otro sitio). Ninguna de las dos tiene cuerpo C hoy
  (comprobado en `uni.h`/`uni.c` y en el tracker), así que son los objetivos de
  recuperación del lote.

Plan recomendado del lote, en este orden: recuperar primero `0x8C075A2C` (296 bytes, una
sola sede), verificar con diferencial dirigido contra la interpretación como el resto del
laboratorio, después `0x8C06E3A8` (975 bytes, update con dispatch de entrada), y sólo
entonces declarar el lote en la celda de la matriz. La identificación y la línea base ya
están; el C y su verificación no. F4 general abierto.

### Corrección: el UNI real está disponible y ya se usa

La nota anterior decía que la sonda de movimiento se armó «sin necesidad del `.UNI`
original». Es correcto para los eventos `action_write` (salen del rastreo interno del
probe, no de las secciones), pero **no** para el mapeo de scripts y descriptores: el
checkout sí tiene `rom_samples/personajes/0008_0002.UNI` (1,5 MB) y las cinco secciones
reales ya preparadas en
`artifacts/arcade-runs/f4-request-transfer-trace-20261010/uni-probe/`. Repetida la
corrida de movimiento con esas secciones (ventana relativa1..240), la sonda emite50
eventos `mapping` y sitúa las páginas del script en RAM del juego:

| sección | longitud | offset RAM |
|---|---|---|
| 4 | 4.192 | `0x9F3F80` |
| 5 | 2.592 | `0x9F4FE0` |
| 10 | 103.808 | `0x9F5AA0` |
| 11 | 133.568 | `0xA0F020` |
| 19 | 1.216 | `0xA75AE0` |

Los19commits de estado salen exactamente igual con secciones reales o sintéticas
(`write_pc` único `0x8C06E538`), así que la identificación del lote no cambia; lo que
cambia es que el lote ya tiene el mapeo de script con el que relacionar los estados con
sus datos. Artefactos: `artifacts/versus/f4-movement-probe-real-20261011` y
`.../f4-movement-probe-20261011`.

### Recuperación de 0x8C075A2C: cuerpo escrito y diferencial dirigido, con bloqueo declarado

El cuerpo C de `0x8C075A2C` está escrito en `decomp/kofxi/src/uni.c` (declaración en `uni.h`) y
compila: resuelve el descriptor en `arg+0x10`, saca el índice de 2 bits de `descriptor+0xDC`,
pide el registro a `0x8C0A377A`, refresca el par `+0xE4`/`+0xE8` por `0x8C0A4A38`/`0x8C0BCA62`
cuando `+0x498` conserva `0x08000000` y la palabra de acción `+0xEC` es cero, limpia ese bit,
publica `+0xE8` en `+0xF0`, ejecuta el update `0x8C06E3A8`, llama a `0x8C076870`, publica la
acción en la tabla `0x8C27CD94 + índice*504` y, según `0x8C0A4410`/`0x8C0A42C8`, escribe `+0xF4`
o `+0xF0` y repite el update antes de `0x8C075952`.

Nuevo modo `--state-driver <snapshot> [r4]` en el verificador: corre el original interpretado y el
cuerpo C desde la misma RAM y compara retorno, accesos ordenados fuera de `0x8C130000` y RAM
completa salvo la ventana de pila privada.

Estado medido, con dos trampas encontradas por el camino:

1. **El argumento hay que capturarlo, no suponerlo.** Los actores del registro `0x8C217FD0` no
   son el `r4` de esta función: con ellos la comparación fallaba ya en la segunda lectura. La
   sonda, armada con `KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8C075A2C`, deja el contexto real en
   `entry-8c075a2a.{json,ram}` (`r4 = 0x8C19066C`) y con él las **ocho primeras lecturas
   coinciden**, incluida toda la cadena del descriptor (`arg+0x10 → 0x8C196B08`,
   `+0xDC → 0x100`, `0x8C27CC0C → 0x8C1906A0`, `0x8C1906B0 → 0x8C19711C`, `0x8C1975B4`).
2. **El hal enmascara direcciones fuera de RAM hacia SDRAM.** Un puntero inválido como
   `0x02F002A0` produce lecturas con valores plausibles en vez de un fallo, así que un fixture con
   puntero no-RAM no sirve como oráculo: hay que validar el puntero antes de usarlo.

La divergencia que quedaba era **un error de flujo en el cuerpo**, no del verificador: las dos
ramas del guardián (`0x8C075A62` y `0x8C075A6C`) saltan directamente a `0x8C075AE8`, de modo que
la limpieza del flag, la copia a `+0xF0` y el primer `0x8C06E3A8` viven **dentro** del guardián y
sólo corren por ese camino; el cuerpo los ejecutaba siempre. Corregido, el diferencial dirigido
**pasa**: retorno, accesos ordenados y RAM completa salvo la ventana de pila privada coinciden con
el original interpretado en la entrada capturada (`--state-driver <entry-8c075a2a.ram> 0x8C19066C`).
La pila del puente no era el problema.

Conjunto ampliado: `KOFXI_UNI_ENTRY_SNAPSHOT_COUNT` pide varias capturas por PC, pero el runner de
versus lo purgaba de su lista blanca —`KOFXI_UNI_ENTRY_SNAPSHOT_PC` sí estaba y `COUNT` no—, así
que la sonda se quedaba en el valor por defecto de una. Añadida a la lista, la corrida de
movimiento deja **ocho entradas** (frames 5958..5961, r4 `0x8C19066C` para un jugador y
`0x8C1908DC` para el otro) y el diferencial dirigido **pasa en las ocho**: retorno, accesos
ordenados y RAM completa salvo la ventana de pila privada. Artefactos:
`artifacts/versus/f4-movement-many2-20261011/entry-8c075a2a-*.{ram,json}`.

Siguiente del lote: `0x8C06E3A8` (975 bytes, el update con el commit de estado) y, con él, llevar
el diferencial a las ramas de caminar/agacharse/aterrizar por frame y por jugador.

### 0x8C0A3836 verificado sobre entradas reales

Segundo cuerpo del lote con diferencial cerrado. El modo `--state-driver` acepta ahora el PC de
entrada (`--state-driver <ram> <r4> <pc>`), y la captura por PC de la sonda necesitó armar **todos**
los stores de la función (`0x8C0A3836`, `0x8C0A383A`, `0x8C0A3842`): con sólo el PC de entrada no
se produjo ninguna instantánea, y con los tres salieron doce (cuatro por store). Con las cuatro
capturas del propio push (`entry-8c0a3834-*`), el cuerpo `uni_8c0a3836` **pasa** en las cuatro
(r4 `0x100`, `0x110`, `0x120`, `0x105`): retorno, accesos ordenados y RAM completa salvo la ventana
de pila privada. Artefactos: `artifacts/versus/f4-movement-callee2-20261011`.

Con esto el lote tiene dos funciones verificadas (`0x8C075A2C` con ocho entradas y `0x8C0A3836` con
cuatro) y la técnica para capturar entradas de cualquier función del camino.

### 0x8C0A5E94 y el alcance de los cuerpos void

Tercer cuerpo verificado del camino de movimiento: `uni_8c0a5e94` pasa en las cuatro entradas
capturadas en su propio store de entrada (`r4` 0/1, `r5` 0). El modo `--state-driver` acepta ahora
dos argumentos (`<ram> <r4> <pc> <r5>`) y **no compara el retorno de los cuerpos `void`**: el
`r0` del original queda con lo que el generado dejara ahí (en la ruta de incremento, un puntero),
así que compararlo habría hecho fallar un cuerpo correcto. Los cuerpos con retorno siguen
comparándolo.

Alcance declarado de esa verificación: las cuatro capturas tienen `r5 = 0`, de modo que la ruta de
incremento (`r5 != 0`) no está cubierta por este conjunto; ampliarla requiere capturas de otro
momento del escenario. Con esto el lote suma tres cuerpos verificados (`0x8C075A2C` 8 entradas,
`0x8C0A3836` 4 y `0x8C0A5E94` 4) sobre el mismo escenario de movimiento.

### Cinco cuerpos verificados en el camino de movimiento

Además de `0x8C075A2C` (8 entradas) y `0x8C0A3836` (4), el mismo escenario permitió cerrar otros dos
callees del update de estado: `0x8C079B32` (4 entradas; callback `0x8C096074` y tareas
`0x8C1906A0`/`0x8C190910`) y `0x8C079176` (4 entradas; `r4` los dos luchadores
`0x8C19711C`/`0x8C199B6C` y `r5` 1/0). Los dos son `void`, así que el verificador no compara su
retorno —el `r0` del original queda con lo que el generado dejara ahí, y exigirlo haría fallar
cuerpos correctos—; el resto del contrato (accesos ordenados y RAM completa salvo pila privada) sí
se compara. Dos detalles de uso quedan documentados: los ficheros de captura se nombran
`entry-<store_pc - 2>-<n>`, y una función cuyo primer store no es el push necesita que se armen
varios PCs en `KOFXI_UNI_ENTRY_SNAPSHOT_PC`.

### 0x8C0BCFEE verificado y 0x8C0BC976 fuera de alcance por el fixture

Sexto cuerpo verificado del camino de movimiento: `uni_8c0bcfee` pasa en las cuatro entradas
capturadas (`r4` 0/1, `r5` 0, `r6` 0xa/0xc/0xe). El verificador acepta ya cuatro argumentos de
registro (`<ram> <r4> <pc> <r5> <r6> <r7>`).

`0x8C0BCFEE` ya tenía fila de tracker (`uni_read_external_combat_parameter`, verificada con 13.064
casos): esta corrida **añade** que el cuerpo también coincide en cuatro entradas reales capturadas
del escenario, y no duplica la fila.

`0x8C0BC976` queda **verificado en las cuatro entradas** una vez corregido el despacho: su cuarto
parámetro no es el registro `r7` del invitado sino el **marco local de 16 bytes** que el original
reserva restando 16 a `r15` (así lo dice el propio cuerpo en `uni.c`), de modo que el verificador
debe pasarle `sp-16` y no el valor capturado de `r7`. Con `scratch = 0x8C00DFF0` las cuatro
llamadas pasan (`r4` 0x100/0x105, `r5` 0/1, `r6` 0, `r7` 0/0/1/0x8C198D24). Las dos notas anteriores
—la «limitación del fixture por el id bajo» y la «divergencia de orden del cuerpo»— eran
diagnósticos equivocados: el `r4` bajo es legítimo y el orden lo cambiaba el argumento mal pasado.
Regla general que queda anotada: **al despachar un cuerpo hay que respetar su firma C, no la del
invitado**, y el modo acepta ya el marco como argumento explícito.

También se alineó el filtro de traza del `hal` con el de los hooks del intérprete (ambos sólo
registran direcciones ≥ `0x8C130000`), que era la causa de que la lista de accesos pareciera
distinta; el volcado de diagnóstico imprime ahora el ancho de cada acceso.

### 0x8C0BCC3A verificado; 0x8C0BD116 queda abierto

Octavo cuerpo del camino de movimiento: `uni_8c0bcc3a` pasa en sus cuatro entradas (`r4`
0x100/0x105, `r5` 0/1, `r6` 0). Comparte con `0x8C0BC976` el patrón de firma C: su cuarto parámetro
es el **marco nativo** (aquí `sp-16`, porque el prólogo del generado resta 16 a `r15`), no un
registro del invitado; el modo pasa el marco correspondiente a cada cuerpo.

`0x8C0BD116` queda también **verificado en sus cuatro entradas** (`r4` 0x100/0x105, `r5` 0/1, `r6`
0, `r7` 1, `mode` 0/1). El «original sale por una rama temprana con cero accesos» que se anotó antes
era un error de instrumento, no del original: el 5.º argumento se sembraba en la copia de la
instantánea **después** de haberla volcado a memoria, de modo que sólo el lado C lo veía y el nativo
leía basura en su lugar y salía por `mode > 1`. Sembrar y **volver a copiar** la imagen antes de la
corrida nativa arregla el fixture; con eso pasan las cuatro. Regla para el resto del lote: cualquier
argumento inyectado tiene que estar en la imagen que ven **ambas** ejecuciones.

### Once cuerpos verificados en el camino de movimiento

Se suman `0x8C0BC748` (4 entradas, `r4` 0/1) y `0x8C0BD2BA` (4 entradas, `r4` 0/1, `r5` 2/0), ambos
con fila propia y retirados de la fila por lotes que los daba por no verificados. Con los nueve
anteriores (`0x8C075A2C`, `0x8C0A3836`, `0x8C0A5E94`, `0x8C079B32`, `0x8C079176`, `0x8C0BCFEE`,
`0x8C0BC976`, `0x8C0BCC3A`, `0x8C0BD116`) el lote tiene **once cuerpos verificados** sobre el mismo
escenario, con la técnica de captura y el verificador ya descritos. Lo que falta del lote sigue
siendo lo grande: `0x8C06E3A8` (421 instrucciones, 12 llamadas) y el diferencial por frame de
caminar/agacharse/aterrizar para los dos jugadores.

### Cuatro cuerpos de la misma fila que no están en la ruta del escenario

`0x8C0CF0D8`, `0x8C0CF110`, `0x8C0DC5DC` y `0x8C0E23BC` comparten fila de inventario con
`0x8C0BC748`/`0x8C0BD2BA`, pero **no se ejecutan durante el escenario de movimiento**: armada la
captura sobre los tres primeros stores de cada uno (doce PCs en total), la corrida de 240 frames no
dejó ninguna instantánea. La fila del tracker los agrupa por orden de inventario, no por ruta
llamante, así que para verificarlos hace falta su propio escenario o una captura de la ruta que los
use. Quedan anotados como tales, sin fila de verificado.

Detalle de instrumento que costó una corrida: los cuerpos de este lote que **no** empiezan con un
push (por ejemplo `add #-12,r15` primero) tienen su primer store en otra dirección, de modo que hay
que armar los PCs de **todos** sus stores; con sólo la dirección de entrada no dispara ninguno. Y
pasarle a la sonda un `KOFXI_UNI_ENTRY_SNAPSHOT_PC` vacío la aborta: hay que omitir la variable
cuando no haya PCs.

### Primer cuerpo nuevo del lote: 0x8C0A42C8 (selector de acción)

Recuperado y verificado en C: `uni_8c0a42c8` toma el valor del descriptor, saca un índice de dos
bits (`& 12` y `>> 2`) y devuelve la word con signo de la tabla `0x8C27CBB6` con paso 504. Pasa en
las cuatro entradas capturadas del escenario de movimiento (`r4` 0/5/0x100/0x100) comparando
retorno, accesos ordenados —que son **sólo** la word de tabla— y RAM completa salvo pila privada.
Lo usa el driver de estado `0x8C075A2C`, así que es la primera pieza del lote escrita desde cero en
esta sesión.

Corrección que valió la pena antes de verificarlo: mi primera versión leía `hal_mem_read32(descriptor)`
como si el argumento fuera un puntero, cuando el original **relee el valor de `r4` desde su marco**
(`mov.l @(4,r15),r0`) y sólo lo enmascara: no hay desreferencia. Con ese error el cuerpo habría
añadido una lectura externa falsa y habría tratado bits del descriptor como dirección.

Siguiente del lote con el mismo patrón: `0x8C0A4410` (138 bytes, el selector de acción que decide
entre las ramas de estado) y después `0x8C06E3A8` (421 instrucciones).

### Segundo cuerpo nuevo del lote: 0x8C0A4410 (dispatcher de acción)

Recuperado y verificado en C: `uni_8c0a4410` elige tabla y cuenta según dos palabras de flags
(`actor+0x494` bit 0 → 6 entradas en `0x8C12B450`; si no, `actor+0x48C` bit `0x00020000` → 8 en
`0x8C12B430`; si no, 21 en `0x8C12B3DC`), y por cada índice escribe el byte del índice en
`0x8C3599C0`, lee la entrada de la tabla y la llama con el actor. Pasa en la entrada capturada del
escenario (r4 `0x8C19711C`, un luchador) comparando retorno, accesos ordenados y RAM completa salvo
pila privada.

Segunda corrección que el advisor cazó antes de dar el cuerpo por bueno: había invertido el
centinela. El original hace `bt` cuando el estado de 16 bits **es** `-1`, es decir que `-1`
**continúa** el recorrido; sólo devuelve cuando es distinto, y lo devuelve **con signo**
(`mov.w` con extensión de signo). Mi versión hacía lo contrario. Con el sentido correcto, el
cuerpo pasa.

Sumando `0x8C0A42C8` y `0x8C0A4410`, el lote tiene ya dos cuerpos escritos desde cero y verificados
sobre entradas reales, además de los once anteriores. Nota de entorno: la cuota de `/tmp` agotada
hacía fallar la escritura del volcado de 16 MB por captura; los directorios de sonda van ahora bajo
`artifacts/`.

### Tercer cuerpo nuevo: 0x8C075952 (envoltorio de cierre)

`uni_8c075952` sólo guarda pr, aparta el actor y llama a `0x8C0DC6B4(actor)`, devolviendo ese
resultado. No tiene accesos externos propios (los del callee van por el puente), y pasa en las dos
entradas capturadas (`r4` `0x8C19711C` y `0x8C197F20`). Es lo último que ejecutan tanto el driver de
estado como el dispatcher de acción, así que cierra el tramo por el lado de la salida.

El lote suma **tres cuerpos escritos desde cero y verificados** (`0x8C0A42C8`, `0x8C0A4410`,
`0x8C075952`) sobre entradas reales, más los once anteriores. Siguiente con el mismo patrón:
`0x8C0A377A` (48 B, otro ayudante de índice), `0x8C0BCA62` (38 B) y `0x8C0A4A38` (52 B).

### 0x8C0A377A verificado; dos ayudantes escritos sin escenario que los ejerza

Cuarto cuerpo nuevo verificado: `uni_8c0a377a` saca banco y ranura de dos campos del argumento
(bits 2..3 y 4..5) y devuelve la word en `0x8C27CC0C + banco*504 + ranura*4`. Pasa en las tres
entradas capturadas (`r4` 0x100) comparando retorno, accesos ordenados —sólo la word de tabla— y RAM
completa salvo pila privada.

`uni_8c0a4a38` (mismo esquema con tabla `0x8C27CCA0`, ranura de 32 bytes y byte con signo en +1) y
`uni_8c0bca62` (índice por los 16 bits bajos en la tabla de bytes con signo `0x8C35B058`, devuelve
`0x8C35B1D8 + (byte & 0xFF) * 152`) están **escritos y compilados**, con su despacho listo en el
verificador, pero **no verificados**: ninguno de los dos se ejecuta durante el escenario de
movimiento (cero capturas con sus stores armados). Necesitan un escenario o una captura de la ruta
que los use, igual que los cuatro cuerpos de la fila de inventario anotados antes.

Resumen del lote: **quince cuerpos verificados** (cuatro escritos desde cero: `0x8C0A42C8`,
`0x8C0A4410`, `0x8C075952`, `0x8C0A377A`) y dos escritos pendientes de escenario.

## Decisión de método: transcripción mecánica de los cuerpos restantes

**Opción A, escribir cada cuerpo a mano**: máximo control semántico, pero a un cuerpo verificado por
sesión no cierra ni un lote de F4, y F4 tiene siete más F5-F9.

**Opción B, transcribir el generado con una herramienta (elegida)**: el generador ya resolvió todas
las decisiones semánticas (desplazamientos de marco, cargas literales, destinos de llamadas
indirectas), así que pasar el cuerpo a C portable es mecánico: registros en un array local, memoria
del invitado por `hal_mem_*`, llamadas por el puente `UniSec4Calls`. La herramienta está en
`scripts/uni_transcode.py` y **sólo se acepta un cuerpo si el diferencial existente pasa**: el
criterio no cambia, sólo cambia quién escribe las líneas.

Contrato del cuerpo emitido, `uint32_t uni_x(uint32_t sp, uint32_t a4..a7, const UniSec4Calls *)`:
`sp` es la pila del invitado a la entrada, así que un quinto argumento empujado es una lectura de
`sp`; todo lo que el cuerpo escribe por debajo de `sp` cae en su marco propio, que el verificador
enmascara en ambos lados. Nunca se emite en silencio: la herramienta rechaza cuerpos que escriben
`sr`, usan registros bancarios, FPU o formas de acceso que no modela.

**Primer resultado**: `0x8C06E3A8` (421 instrucciones, 12 llamadas, el update de estado del lote de
movimiento) se transcribió y pasa el diferencial en las dos entradas capturadas, comparando retorno,
accesos ordenados y RAM completa salvo pila privada, con `ctest` 8/8.

Dos bugs reales que el diferencial cazó en la herramienta, ambos de flujo de control:
1. la lista de PCs de la sonda fallaba con varios valores; se captura con un PC por corrida;
2. las ramas que comparten línea con su carga de ciclos (`if (!c.t) { c.cycles += 1; goto L_x; }`) se
   descartaban enteras, así que el cuerpo caía de bloque. Ahora se elimina sólo la carga.

Y una carencia real del harness: el modo `--state-driver` no definía `invoke_many`, que es el puente
que usan los cuerpos transcritos para llevar los cuatro registros de argumento y la palabra de pila;
ya está implementado, con la palabra escrita en el marco del callee como haría la llamada nativa.

### Diferencial por frame y por jugador del lote de movimiento

Diez entradas del driver `0x8C075A2C` (frames 5958-5962, actores `0x8C19066C`/`0x8C1908DC`) y diez
del commit `0x8C06E3A8` (frames 5969-6059, actores `0x8C19711C`/`0x8C199B6C`) pasan el diferencial:
los dos jugadores, en varias ramas de movimiento cada uno. El cierre del lote sigue necesitando los
adaptadores de override y la fila de matriz con línea base traducida, y queda anotado así.

### Cierre medido del lote de movimiento (11 octubre)

Con los trece cuerpos transcritos **activos en el runtime** y el mismo binario, el escenario
`f4-movement-ash-oswald` da `status: pass`, `gameplay_state_equivalent: true`,
`timing_status: equivalent`, `strict_equivalent: true` frente a `KOFXI_C_FUNCS=none`
(`artifacts/versus/f4-activation-compare.json`). Los dos cuerpos que no entran son los que el
escenario no ejecuta. La activacion es opt-in por nombre: el driver 0x8C075A2C y varios callees
directos con cuerpo C verificado (0x8C0A377A, 0x8C0A3836, 0x8C0A5E94, 0x8C079176, 0x8C079B32,
0x8C0BC976, 0x8C0BCFEE, 0x8C0BD116, 0x8C0B6388) siguen traducidos en el candidato. La evidencia por frame y por jugador de las ventanas de agacharse (60-100) y
salto/aterrizaje (100-170) queda en `f4-movement-activation-2026-10-11.md`, con las etiquetas
viejo->nuevo del commit 0x8C06E538. Lo que falta de este lote es la fila de matriz y la decision de
arranque por defecto.

### Los seis cuerpos fuera de ruta quedan verificados

- `0x8C0CF0D8`, `0x8C0CF110`, `0x8C0DC5DC` y `0x8C0E23BC` (configuración de actor/objeto): cuatro
  entradas reales capturadas cada uno con la sonda armada en su primer store y el escenario
  `projectile-control-ash` — el de movimiento no los ejecuta. 4/4 en cada uno.
- `0x8C0A4A38` y `0x8C0BCA62` (rama de commit de acción del driver): ningún escenario actual toma la
  rama (la guarda pide el bit 0x08000000 en context+0x498 y `(int16)(context+0xEC) == 0`), así que la
  entrada se construyó **sobre un RAM real**: instantánea del commit `0x8C06E3A8`, contexto tomado de
  su `r4` capturado, guarda forzada en las dos copias de la imagen y el argumento leído como lo lee el
  driver (`read32(context+228)` para 0x8C0A4A38, `read16(context+234)` para 0x8C0BCA62). Pasan 8/8 y
  6/6 entradas, y despues **16/16 en la rejilla completa banco×ranura** (descriptores
  (banco<<2)|(ranura<<4) para los 16 pares) y 6 selectores muestreados.
  **Pendiente**: una captura de entrada viva de los dos (la rama de commit no la toma ningún
  escenario actual), que es lo que la fila del tracker del lote sigue debiendo.

Nota de método: armar la sonda exige el **primer store** de la función (entrada+2 cuando la primera
instrucción no escribe), no la dirección de entrada; con la entrada no se captura nada.

### La rama de commit de acción: busqueda de escenario, cerrada como negativa

Nueve escenarios de versus probados con la sonda armada en los stores de `0x8C0A4A38`
(`f4-movement-ash-oswald`, `f3-ash-b-hit-oswald`, `ash-close-hit`, `ash-close-block`,
`ash-close-whiff`, `ash-action91-gato-f3`, `ash-nivose-lk-iori`,
`shen-recorded-grab-supercancel-adelheid` y `projectile-control-ash`): ninguno alcanza la funcion. La
guarda del driver (`context+0x498 & 0x08000000` **y** `(int16)(context+0xEC) == 0`) no se cumple en
versus con input directo.

Metodo: cada corrida usa la **duracion propia del escenario** (`duration_frames`) y conserva su log;
las siete validadas terminan con `status: complete` y cero instantaneas, que es un negativo real (una
corrida que aborta la validacion del runner, como pasaba forzando 240 frames en un escenario de 360,
no cuenta). La via para una captura viva de esos dos cuerpos es el replay de arcade (juego real,
~7.400 frames), y queda como el pendiente registrado.

### Las seis celdas de la matriz quedan aceptadas

Con el modulo de contacto en el arranque por defecto (validado antes en cuatro rutas con muestras
por frame identicas por SHA-256), la matriz entera pasa: 6 filas, 6 aceptadas. Lo que esto dice y lo
que no esta separado en `f4-matrix-accepted-2026-10-11.md`: mide esas situaciones, no el alcance
completo de cada lote, y los lotes de combos, equipos, personaje e IA siguen sin celda.
