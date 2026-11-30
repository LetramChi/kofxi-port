# CPU fiel y velocidad original en Windows

> Plan especializado: recetas, mediciones y contratos CPU/rendimiento. El
> [plan maestro consolidado](plan-maestro-decomp-port.md) fija el orden vigente
> R01–R05; este documento no mantiene una prioridad global independiente.

## Avance dirigido — 24-oct-2026

E y su helper ya tienen cadena C y adaptador FPU completo, sin registro de
override en el juego. Pasan 65536 operandos simples del helper, 18432 casos
dirigidos de memoria/FPU con 3072 mutaciones y 6912 casos IRQ con 384 entregas
reales por ruta y seis retornos no locales. No hay aceptación runtime.
Inventario regenerado: 313 cuerpos C y 214 comparados
en sus dominios documentados; se conservan las nueve aceptaciones por corpus.
La búsqueda con el parser Sec10 no encuentra nibble E en los registros
decodificados de 43 UNI: no prueba código muerto. Ver
[recuperación, recetas y límites](../research/runtime/uni-extra-e-recovery-2026-10-24.md).

El corte del 23-oct que sigue conserva la base de evidencia. La recuperación
dirigida de E/helper ya está realizada; su integración/aceptación sigue abierta.

## Corte histórico — 23-oct-2026

- UNI: handlers 1–7 y C/D aceptados **opt-in en el corpus Duck/Gato**, solos y
  compuestos. Contadores 5228/24/71/89/13/45/28/8728/464; 3651 frames, 20 binarios
  y 3360 huellas conservados. D incluye estado FPU y stores de pareja según SZ.
  [Contrato y aceptación C/D](../research/runtime/uni-aux-c-d-integration-2026-10-23.md).
- Ghidra 12.1.4 funciona en Windows por headless directo sobre SH-4. Las dos
  tablas tienen 32 slots y 29 destinos únicos medidos; inventario de 3753 direcciones,
  3750 tamaños conocidos, 311 con C y 212 comparadas. Nueve tienen aceptación explícita por corpus;
  el resto conserva su estado sin determinar. [Medición y límites](../research/runtime/uni-extra-ghidra-bodies-2026-10-23.md).
- La unión global y la alcanzabilidad históricas siguen por reconciliar con
  estas mediciones. No se suman bytes independientes como si ya fueran una
  unión global validada. Faltan los tamaños de `8c0556f0/8c075a2c/8c0cd9c4`.
- Ventana: presentación inmediata dio aproximadamente 0,70–0,75× en el bloque
  medido; falta fullspeed. El replay del mismo runtime sigue siendo regresión,
  no prueba de CPU independiente ni de todo el juego.

## Trabajo operativo restante por frente

Este listado detalla tareas, no sustituye el orden R01–R05 del plan maestro.

1. Cerrar integración/cobertura UNI. E/helper ya pasan los contratos dirigidos
   de FPU, lecturas rápidas, llamadas y polls anidados; no volver a recuperarlos
   como tarea pendiente. [Resultado](../research/runtime/uni-extra-e-recovery-2026-10-24.md).
   Los extras 8/9/A/B/F ya pasan contratos dirigidos de registros/memoria/IRQ,
   sin aceptación runtime. [Evidencia](../research/runtime/uni-late-extras-contract-2026-10-23.md).
   Obtener cobertura de juego para 8/9/A/B/E/F y aceptar noop/tabla primaria.
   La traza completa observa 15/29 destinos únicos;
   los aliases de slots primarios no pueden distinguirse por destino.
   [Cobertura completa](../research/runtime/uni-full-dispatch-coverage-2026-10-23.json).
2. Resolver los tres límites pendientes y reconciliar unión/alcanzabilidad global.
3. Ampliar EQ-01: estado inicial RTC/flash alineado y CPU/IRQ del original/Flycast
   en instantes comparables. Resolver la diferencia de calendario de polls entre
   intérprete y recompilador detectada en el 6; su contrato vivo conserva el
   recompilado original, sin probar cuál coincide con hardware.
   No hacen falta nuevas partidas manuales Duck/Gato.
4. Volver al perfil de memoria, despacho y AICA/DSP para fullspeed conservando
   instrucciones, audio, ciclos, accesos y las pruebas de regresión.

El detalle histórico de los experimentos queda al final y en sus informes.

Prioridad acordada el 22-oct-2026: fidelidad y rendimiento antes de mejoras
visuales. Complementa el [plan maestro](plan-maestro-decomp-port.md), sin
reemplazar F4/F5/F6 ni declarar el SH-4 validado globalmente.

## Corpus y controles disponibles

- [Replay manual de 3651 frames](../research/runtime/manual-replay-cpu-baseline-2026-10-22.md):
  sin divergencias en registros/estado por frame y 7 snapshots RAM/CPU.
- [Duck Dance 203](../research/runtime/duck-dance-natural-203-2026-10-22.md):
  comando corto, consumo de super y retorno a neutral sin intervención humana.
- [A03F/A061](../research/runtime/a03f-a061-windows-followup-2026-10-22.md):
  diferenciales sintéticos de hojas; conservan sus límites.

Los originales se conservan. Cada candidato necesita identidad de ejecutable,
ROM, seed, flash/save, configuración C y punto de muestreo. Las nuevas sesiones
libres guardan hashes de ROM e inputs; la grabación antigua no los tenía para
ROM y el replay marca esa limitación.

## Orden de trabajo y aceptación

| Paso | Trabajo | Evidencia para aceptar |
|---|---|---|
| 1 | Conservar el replay determinista sin instrumentación | Primera divergencia de ciclos, registros, FPU, equipos/actores; snapshots completos en los frames disponibles |
| 2 | Ampliar la referencia independiente (EQ-01) | Mismos inputs y anclas en original/Flycast; CPU, IRQ y RAM en instantes comparables. Un replay del mismo runtime no sustituye este paso |
| 3 | Medir tiempo host por subsistema | SH-4 traducido/despacho, ARM7, mixer/DSP AICA, memoria/MMIO y captura. Medición por intervalo, con costo de la instrumentación identificado |
| 4 | Optimizar un cuello de botella medido | Mismo resultado en el corpus, ciclos guest conservados y sin suprimir dispositivos ni efectos que el programa lee |
| 5 | Medir velocidad sin ventana | En el mismo intervalo guest, tiempo host de ejecución menor o igual al guest; registrar calentamiento, variación y plazos de frame, no solo FPS medios con carga inicial |
| 6 | Medir la ruta completa con ventana/audio | Mismo estado guest, frecuencia lógica original, presupuesto CPU/GPU y audio sin cortes en el equipo Windows declarado |
| 7 | Revisar calidad visual | Escala, filtrado, píxeles de los sprites y comparación de capturas; no forma parte de la prueba de CPU |

La fidelidad requiere revisar contratos de instrucciones/FPU y redondeos,
delay slots, alias/MMU, excepciones e interrupciones, además de las funciones
recuperadas. No se puede deducir «100 %» del número de funciones traducidas,
de cero destinos desconocidos en una partida ni de que la imagen se vea bien.
Fullspeed es una propiedad medida por plataforma/corpus: no significa usar
100 % del CPU host. La comparación rápida del usuario era Asahi Linux, por lo
que una regresión entre commits de Windows no está establecida por ese recuerdo.

## Estado al terminar este bloque

Paso 1 ejecutado para el corpus y dominio documentados. Duck Dance aislado.
Pasos 2–6 siguen abiertos; los tiempos disponibles demuestran que Windows aún
no alcanza la velocidad original. La medición inicial no identifica por sí
sola un culpable: la CPU ya cuesta más que el tiempo guest sin renderer y la
ventana añade costo. Paso 7 se pospone por prioridad del usuario.

No se necesitan nuevas sesiones manuales con ventana para continuar este bloque.

## Actualización de medición

Paso 3 iniciado: [auditoría de AICA, UNI y pendientes](../research/runtime/uni-cpu-audit-2026-10-22.md). El control conserva frames, snapshots y audio; aún falta separar SH-4, memoria y despacho. No se ha alcanzado fullspeed.

Captura separada: menos del 1 % en este replay headless. Paso 4 iniciado con
una caché del próximo vencimiento del planificador: millón de operaciones
contra upstream y dos replays completos sin divergencias. Tiempo host
68,38–69,59 s frente a 72,34 s de referencia para 60,914 s guest (0,88–0,89×).
Ver [medición, parche y límites](../research/runtime/scheduler-performance-windows-2026-10-22.md).
Pasos 2, 3, 5 y 6 siguen abiertos; esto no acepta globalmente todo SH-4.

Medición nativa posterior: `write32` concentra 21 % de las muestras y `sq_flush`
7,6 %. Una ruta común de RAM sin marco de pila conserva los controles de memoria
y dos replays completos. Para 60,914 s guest: 60,59 y 64,38 s host frente a
67,83 s de referencia (0,95–1,01×). Es mejora observada, no fullspeed sostenido:
faltan intervalos/plazos por frame y la ruta con ventana. Ver [cambio, validación
y límites](../research/runtime/write32-performance-windows-2026-10-22.md).

### Medición posterior de SQ y ventana

La caché SQ conserva el corpus y reduce el control de 63,12 s a 55,44–55,55 s.
Con timestamps por frame: 56,90 s sin ventana (1,07×), pero 438 de 3650
intervalos exceden su presupuesto. Con ventana/audio: 147,18 s (0,414×).
Preparar texturas y seguir cambios de VRAM concentra el costo adicional medido.
Estos resultados posteriores reemplazan la descripción inicial de velocidad;
los pasos 2, 5 y 6 siguen abiertos. Próximo trabajo: referencia Flycast aislada
y optimización del renderer con equivalencia visual, sin cambiar filtrado.
Ver [evidencia y límites](../research/runtime/sq-window-performance-2026-10-22.md).

La comparación por bytes de texturas reduce retiros innecesarios y conserva
las pruebas sintéticas de píxeles y el corpus guest. No demuestra mejora de
velocidad: candidata 144,61 s, control posterior 142,35 s. El siguiente costo
a investigar son reconstrucciones de recursos Vulkan. Ver [resultado del
experimento](../research/runtime/vram-source-bytes-2026-10-22.md).

EQ-01: Flycast Dojo 6.46 ya ejecuta una captura Lua aislada de 1800 vblanks con
lectura de escena y firma de la imagen original. Su contador API repite durante
el arranque; faltan alinear inputs/estado inicial y capturar CPU/IRQ. Ver
[probes y siguientes puertas](../research/runtime/flycast-dojo-reference-2026-10-22.md).

Reutilización Vulkan: la primera versión falló la comparación gráfica y se
corrigió el sampler. La versión corregida conserva huellas en 3360 renders,
23 campos en 3651 frames y 64 comparaciones binarias; pasa pruebas con validación
Vulkan. Con ventana sigue cerca de 0,41× y no se acepta como cierre de velocidad.
La variación de los controles impide extrapolar una ganancia estable. Ver
[resultado y próximos experimentos](../research/runtime/texture-resource-reuse-2026-10-22.md).

Medición posterior: reciclar imágenes dirty entre claves compatibles conserva
3360 huellas de render, 3651 frames guest y 80 comparaciones binarias. El bloque
serial da 96,64 / 139,43 (referencia) / 92,61 s host para 60,914 s guest; el
candidato alcanza 0,63–0,66× con ventana. Presentación inmediata sin limitador
no mejora este resultado (106,31 s). Preparación ya baja a unos 3 ms; falta
separar el costo de presentar y ampliar la fidelidad CPU independiente.
Ver [pool, presupuesto y límites](../research/runtime/texture-dirty-pool-2026-10-22.md).

EQ-01 posterior: el original Dojo llega automáticamente a escena `0x0301`,
fase 17, mediante crédito y Start controlados por callback. Hay controles sin
entrada y con Start solo; no hacen falta nuevas partidas manuales. Se verifica
además identidad de bytes frente a un volcado original en el subconjunto
decodificado por el traductor, conservando una diferencia en un fallback `.word`.
Esto no alinea todavía RTC, flash, CPU/IRQ ni los inputs completos de ambos
runtimes. Ver [capturas y alcance](../research/runtime/flycast-dojo-reference-2026-10-22.md).

## Historial de avances anteriores

UNI/nibble 4: C recuperado y aceptado opt-in en 89 llamadas; composición 1/4/5
conserva 3651 frames, 20 binarios (incluida flash AMD final) y 3360 huellas.
El primer s16 usa ×256 y el segundo ×16. El inventario incorpora además cinco
entradas de tabla con ejecución observada que faltaban: 3746 direcciones,
3737 tamaños conocidos, 9 pendientes, 299 con C y 200 comparadas. Tres tienen
aceptación explícita por corpus; el resto no se promueve por inferencia.
Siguiente handler: nibble 3. Ver [resultado y límites](../research/runtime/uni-nibble4-integration-2026-10-23.md).

UNI/reset: el nibble 1 pasa su contrato completo dirigido y el replay opt-in con
5228 entradas/retornos, 3651 frames, 19 binarios y 3360 huellas conservados.
Dos direcciones tienen ahora evidencia explícita de integración/aceptación por
corpus; no cambia el total de funciones con C ni se generaliza a las demás.
Ver [contrato y aceptación](../research/runtime/uni-nibble1-integration-2026-10-23.md).

Cobertura UNI posterior: corregidos preparación incompleta de secciones y hook
que omitía llamadas indirectas. La captura solo de llamadas conserva el replay
y observa 5498 entradas repartidas entre los siete handlers. Siguiente cuerpo:
nibble 1 (5228 llamadas, modos 0/1/2); después 4 y 3. Nibble 6 modo 2 sigue sin
cobertura natural. Ver [matriz y alcance](../research/runtime/uni-extra-handler-coverage-2026-10-23.md).

UNI integrado: el nibble 5 pasa el replay como opt-in con 13 entradas/retornos,
3651 frames, 19 binarios y 3360 huellas conservados. El inventario ya referencia
esa aceptación por dirección; no se generaliza a las otras 3740 ni a CPU global.
Se mantienen arranque por defecto y `all` sin este reemplazo. Ver
[aceptación y pendientes](../research/runtime/uni-nibble5-integration-contract-2026-10-22.md).

UNI/memoria: el cuerpo con registros ya permite callbacks de memoria etiquetados
por PC. Pasan 160 casos RAM/MMIO con trazas de PC, estado de dispositivo y RAM
completa, manteniendo las pruebas previas. Falta adaptar al Ctx vivo y verificar
IRQ real antes de activación e integración. Ver [puente y límites](../research/runtime/uni-nibble5-integration-contract-2026-10-22.md).

UNI posterior: el cuerpo C con registros del nibble 5 conserva stack, contexto
y cuentas del runtime en 864 casos, además del corpus semántico previo. Las
representaciones de PC de retorno se verifican separadamente. No está activado
en el juego; faltan IRQ real, MMIO y tags PC de accesos antes de aceptación.
Ver [contrato actualizado](../research/runtime/uni-nibble5-integration-contract-2026-10-22.md).

Corrección posterior: el acceso rápido de lectura podía clasificar P4 como RAM.
El parche 0049 excluye P4; la prueba reproduce el fallo anterior y pasa 96 casos
con la corrección. El replay conserva 3651 frames, 19 binarios y 3360 huellas.
Ver [reproducción y alcance](../research/runtime/fast-ram-p4-fix-2026-10-23.md).

Actualización 23-oct: los parches 0045–0048 conservan 3651 frames, 3360 huellas
gráficas y RAM/CPU final de combate entre builds. Se corrigen errores de
sincronización Vulkan. La copia baja de 5,46 a 0,12–0,13 ms, pero el replay aún
tarda unos 115 s para 60,914 s guest. Falta separar ejecución GPU de espera en
cola. No se cierra fullspeed ni fidelidad CPU independiente.
Ver [medición y alcance](../research/runtime/cached-readback-windows-2026-10-23.md).

Control posterior del mismo binario: presentación inmediata sin limitador baja
a 80,80–86,56 s host (0,70–0,75×), con RAM/CPU, audio y flash conservados.
Es una mejora reproducida respecto a unos 115 s, aún insuficiente para fullspeed.
Siguiente: aislar modo de presentación del limitador y volver a perfilar CPU en
ese camino. UNI: 397992 casos del nibble 5 pasan, incluidos 4440 de solapamiento
stream/destination; siguen abiertas ABI, stack, ciclos, IRQ e integración.

Los controles de una variable apuntan a presentación: inmediato con limitador
85,25 s; vsync sin limitador 115,70 s. El perfil inmediato tarda 83,05 s y conserva
los 3651 frames y 19 binarios. Prioridad siguiente: write32 y rutinas guest
`8c03c6e4`/`8c022ee8`, con ARM7/DSP y decode_texture como costos medidos adicionales.
Ver [controles y perfil](../research/runtime/cached-readback-windows-2026-10-23.md).
