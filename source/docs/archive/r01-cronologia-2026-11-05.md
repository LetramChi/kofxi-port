# Cronología de R01 (trasladada del plan maestro, corte 2026-11-05)

> **Documento histórico de evidencia.** Recoge las actualizaciones cronológicas
> de R01/A029 que estuvieron en el plan maestro hasta el 2026-11-05. No fija
> prioridades ni aceptación: la fuente vigente es el
> [plan maestro](../plans/plan-maestro-decomp-port.md), sección R01. Se conserva
> íntegro para no perder resultados, hashes ni límites. Los enlaces relativos
> siguen resolviendo porque `docs/archive/` y `docs/plans/` están al mismo nivel.

### R01: dependencias concretas de A029

Las ocho dependencias históricas documentadas son:
`0x8C082616`, `0x8C0844FC`, `0x8C0824B8`, `0x8C08258C`,
`0x8C076808`, `0x8C0B1804`, `0x8C078F80` y `0x8C079230`.
Un lote puede ser una sola función compleja. No sustituir callees por stubs ni
dar por cerrada toda A029 porque pase una rama.

Revalidación del 24-oct sobre `395c271`:
[inventario reproducible de los ocho puentes](../research/runtime/a029-dependency-inventory-2026-10-24.md).
Se elige `0x8C079230` como primer sublote por ser el extremo final sin callees;
no cambia el orden R01–R05. El cuerpo C y adaptador aislado pasan 3072 casos de
gates contra emitido/instrucciones, 384 de memoria viva y 288 IRQ, con límites
en el [informe de recuperación](../research/runtime/a029-079230-recovery-2026-10-24.md).
Se añadieron 448 casos de alias/solapamiento y un override explícito, nunca
por defecto ni por `all`: [integración aceptada en el corpus](../research/runtime/a029-079230-integration-2026-10-24.md).
El A029 recompilado llama a esa hoja C 12825 veces, con frames, snapshots finales,
audio, flashes y huellas iguales. Un primer pase sin snapshot final fue rechazado
y repetido sin rebajar el criterio.

La [composición semántica posterior](../research/runtime/a029-semantic-composition-2026-10-24.md)
retira ya ese puente en A029 C: 2816 casos RAM de la hoja y cuatro actores del
snapshot completo pasan retorno/RAM/accesos ordenados, `leaf_original=0`.
El [inventario actualizado](../research/runtime/a029-dependencies-after-leaf-2026-10-24.json)
distingue ocho dependencias históricas de **siete puentes restantes**.
Son llamadas dirigidas al frame final, no entradas naturales ni equivalencia
de CPU/ciclos/IRQ del A029 semántico.

El sublote siguiente recuperó `0x8C0824B8` sin alterar su ABI: conserva en RAM
los tres argumentos guest de `SP+0/+4/+8` antes de llamar al dispatcher. El
[informe del 25-oct](../research/runtime/a029-0824b8-recovery-2026-10-25.md)
documenta 1024 comparaciones diferenciales y una composición dirigida sobre el
snapshot completo del frame 3650. Retorna igual, con cero diferencias de RAM
observada y 488 accesos ordenados idénticos; las llamadas originales al drenaje,
hoja y pareja son cero. El [inventario posterior](../research/runtime/a029-dependencies-after-0824b8-2026-10-25.json)
cuenta cinco puentes semánticos restantes. Esto retira únicamente el puente
`0824B8` dentro del dominio probado: no es entrada natural, equivalencia de
CPU/ciclos/IRQ ni cierre de R01; siguen pendientes `082616`, `0844FC`, `08258C`,
`076808` y `078F80`.

El corte previo de la [cola `0x8C0B1804`](../research/runtime/a029-0b1804-recovery-2026-10-24.md)
la recuperó en RAM ordinaria usando el resolver ya C, con 426005 casos dirigidos
y cuatro composiciones A029 completas; `leaf_original=pair_original=0`.
La suite de ese corte pasó 22427403 comparaciones, `skipped=1` por fixture
ausente. El [inventario de entonces](../research/runtime/a029-dependencies-after-pair-2026-10-24.json)
dejaba seis puentes. No hay override de CPU de `0B1804` ni nueva aceptación
natural del coordinador.
El [estudio de los drenajes](../research/runtime/a029-resource-chain-2026-10-24.md)
confirma `0824B8 → 0C6338 → 0C6200` y `08258C → 0A2060` (este último tiene
38 destinos emitidos). `0824B8` usa tres argumentos en pila, no el bridge r4–r6.
Se recuperó `0C6200` en dominio RAM: 393236 casos; suite final 22820639,
`skipped=1`. No está compuesto con `0C6338`: **siguen seis puentes A029**.
Se recuperó el [dispatcher `0C6338`](../research/runtime/a029-resource-dispatch-2026-10-24.md)
con bloque guest de argumentos y alineación explícitos: 565504 casos dirigidos
de cola/noops originales; suite completa 23386143, `skipped=1`.
Sobre captura completa pasan también 36 llamadas a `0100..0107/003A`, con
27 retornos no cero y epílogo conservado. Siguen siendo llamadas dirigidas a
consumidores originales, no recuperación de sus cuerpos ni entradas naturales.
**Corrección de alcance sustentada en fuente emitida:** el inventario omitía
`call_guest_indirect`; ahora identifica **tres sitios de tabla** además de
`0C6200`, y **un sitio indirecto en `0A2060`** además de sus 38 destinos directos.
El C mantiene sus callbacks originales; no es una cadena cerrada.
El [consumidor real de `003A`](../research/runtime/a029-resource-003a-adjust-2026-10-24.md)
es `0C3B34`, con diez destinos directos. Su primer helper obligatorio `0BF2B8`
está ya recuperado en RAM, con 1064961 casos y suite final 24451104,
`skipped=1`. A029 sigue con **seis puentes**, y el handler sigue original.
En ese corte el cuerpo emitido de `0C3B34` faltaba en el manifiesto y se
inventarió como desconocido, sin inventar tamaño ni interpretar el censo como exhaustivo.
Se escribió un [prototipo C de `0C3B34`](../research/runtime/a029-handler-stack-contract-2026-10-24.md)
reutilizando esos servicios C, pero **se rechaza la composición**: el callback
`0BF808 → 010978 → 02A4C0` expone estado previo de pila a RAM de comandos
(`8C13DBE0` y words de color). La sustitución de marcos por locales host cambia
esos bytes. No se modifican filtros; el dispatcher **sigue usando el handler
original** y A029 conserva **seis puentes**. El prototipo solo se prueba en modo
handler-only y permanece `lifted`, no comparado/aceptado. El manifiesto incorpora
ya la dirección C, manteniendo tamaño desconocido; el histórico de ausencia sigue.
Se resolvió con un [cuerpo de registros que conserva el frame físico](../research/runtime/a029-resource-handler-regs-2026-10-24.md):
`uni_a029_0c3b34_regs` pasa **960 casos** con Ctx completo, RAM de 16 MiB sin
excluir pila, accesos ordenados y contexto exacto de los diez callees, que siguen
originales; cuatro sitios RTS y 6720 controles negativos. Queda `verified` en
dominio aislado, **no integrado**: el dispatcher aún no lo selecciona y no hay
aceptación runtime, IRQ, `FPSCR!=0` ni de reanudación. El manifiesto lo registra
como C comparado, con tamaño aún desconocido.
Se transcribió después el [dispatcher `0C6338`](../research/runtime/a029-resource-dispatch-regs-2026-10-24.md)
con su frame privado, ciclos emitidos y los cuatro sitios de llamada explícitos:
**5540 casos** con Ctx completo, RAM de 16 MiB sin excluir pila, accesos
ordenados y contexto exacto por llamada, cuatro sitios RTS y 35836 controles
negativos. El sitio de selector bajo enruta `0C3B34` por el override del
llamante al cuerpo verificado, igual que el emitido, de modo que la lista de
llamadas coincide; el resto de destinos sigue original. Queda `verified` en
dominio aislado, **no integrado**: el dispatcher de producción aún no lo
selecciona y no hay aceptación runtime, IRQ, `FPSCR!=0` ni de reanudación.
Dos correcciones del arnés quedan documentadas: registro de wrappers para que
cada llamada tenga frame host propio (la recursión retorna al mismo `0x8c0c642c`
del sitio llamante) y restauración por `undo_journal` en vez de memcpy de RAM
(`context+0x10=0` hace leer la BIOS en `0x59C`).
La composición runtime de ambos cuerpos quedó aceptada opt-in el 25-oct en el
[informe de integración](../research/runtime/a029-0c3b34-0c6338-integration-2026-10-25.md):
dos parejas de replay contra un control nuevo del mismo ejecutable (3651 frames,
snapshot final del frame 3650) cubren el handler sobre el dispatcher emitido
(4/4, todas con origen `PR=0x8C0C6482`) y la composición completa con el
dispatcher (211/211, con 61 orígenes `0824B8` a `PR=0x8C0824F0`, handler 4/4),
con la hoja 12825/12825 en ambas y 20 binarios y 3360 huellas iguales. No es
`FPSCR!=0`, reanudación ni aceptación natural de R01.
**Siguiente dependencia ABI demostrada:** `0x8C082616`, primer pendiente de la
lista de las ocho dependencias en § R01. Antes de implementarla, confirmar sus
argumentos y callees contra el cuerpo emitido y la captura disponible. No mover
el bridge y contarlo retirado ni atribuir cierre de R01 a un PASS dirigido o a la
compilación de un cuerpo C.
**Corrección del 25-oct:** `actor+0x268` en `082616` es estado inline; el cuerpo
lee el gate `(u32)(actor+0x270)&8`. La captura de frame 3650 y la entrada A029
retrocedida tienen el gate cerrado (`0x4`), no un puntero inválido. La búsqueda
en el corpus local abarcó 690 snapshots RAM completos y 444 observaciones de
slots de luchador; no encontró el bit activo. Seguir con diferencial dirigido
para ambas ramas usando estados/tablas explícitos, sin presentarlo como captura
natural. La rama activa capturada y la aceptación natural siguen pendientes; el
bridge no se mueve. Contrato, receta y límites:
[corrección y búsqueda de fixtures](../research/runtime/a029-082616-fixture-correction-2026-10-25.md).
**Estudio dirigido posterior, 25-oct:** cuerpos entry-only `082616/082664`
comparados en 48 casos (24 exteriores compuestos con helper C y 24 del helper),
276 controles negativos, Ctx/ciclos completos, RAM de 16 MiB sin exclusiones,
accesos RAM ordenados y contexto por callee. Las instrucciones completas también
coinciden en CPU/RAM salvo la diferencia explícita de PC de reporte de RTS.
Son status/tablas sintéticos y el camino acotado por bit `0x200000` de `0829AC`;
`0BC7B8`, `0829AC` y `082330` siguen como callbacks originales. No hay aceptación
natural activa, IRQ ni reanudación; **el bridge de A029 permanece** y quedan cinco.
Informe y receta:
[estudio dirigido 082616/082664](../research/runtime/a029-082616-directed-study-2026-10-25.md).
Continuar por contratos/rutas restantes de `0829AC` y la composición semántica
de A029 antes de proponer retirar `082616`; no contar estos cuerpos como retirada.
**Ampliación de rutas, 25-oct:** otros 48 casos dirigidos (42 sintéticos y seis
variantes sobre una misma RAM capturada sin editar) pasan CPU/ciclos, RAM
completa y accesos/contextos ordenados; 288 controles negativos. Se alcanzan los
nueve sitios directos de `0829AC` sin sembrar `0x200000`. `082D78` consume
`row+u32(state+0)`: es un offset relativo, no un puntero absoluto. Se verifica su
ABI de cuatro registros más tres words en pila. La captura de gate cerrado
también procesa su corriente válida, pero sigue sin demostrar transición activa
natural. `0829AC/082D78` permanecen originales, no cuerpos C recuperados; el
bridge de A029 no cambia. Receta, identidades y límites:
[rutas y contrato del parser](../research/runtime/a029-0829ac-routes-2026-10-25.md).
Siguiente dentro de este sublote: transcribir y comparar el cuerpo `0829AC` con
su frame y los siete argumentos, manteniendo el parser como callback original
explícito antes de evaluar una integración semántica de A029.
**Recuperación aislada de `0829AC`, 25-oct:** cuerpo C entry-only comparado en
348 casos y 2088 controles negativos, con Ctx/ciclos, RAM completa, accesos RAM
ordenados y contexto de los nueve sitios de llamada. Incluye composición con
`082616/082664` C, entrada directa, gates, signo/wrap de contadores, flags y
metadata ausente/válida; 193 sitios estáticos de memoria coinciden en PC/ancho/
orden. Las instrucciones completas coinciden en CPU/RAM salvo el PC de reporte
RTS explícitamente comprobado. Los callees, incluido `082D78`, siguen originales.
Doce variantes sobre una RAM capturada de gate cerrado no son doce capturas ni
aceptación natural activa. No se registra override runtime ni se toca el bridge:
**siguen cinco**. Receta, pruebas y límites:
[recuperación C de 0829AC](../research/runtime/a029-0829ac-recovery-2026-10-25.md).
Siguiente: fijar el contrato de composición del A029 semántico con estos cuerpos
de registros (SP/frame y callbacks vivos explícitos) antes de integrar `082616`.
No inventar un scratch host ni presentar esa integración futura como cierre de R01.
**Contrato de composición investigado, 25-oct:** la API semántica actual no
entrega SP/contexto completo, mientras el A029 emitido llama a `082616` con
`SP=S-32`, PR `09922A`; el parser entra con `SP=S-96`. Con ese frame, los C
recuperados coinciden con la referencia en Ctx/RAM completos sobre la captura.
Omitir deliberadamente los 32 bytes mantiene retorno pero cambia 166 bytes de
pila (cero fuera de `D000..F000` en ese caso; no se excluye nada ni se atribuye
fuga externa). El siguiente requisito de implementación es caller/adaptador
de registros/frame, no un scratch host inventado. Informe y receta:
[contrato de composición de 082616](../research/runtime/a029-082616-composition-contract-2026-10-25.md).
Para terminar la investigación de los cinco puentes, continuar ahora por
`0844FC`; la integración de `082616` queda pendiente de ese contrato explícito.
No se cambian estados de recuperación, no se retira el bridge ni se cierra R01.

**Investigación de `0844FC`, 25-oct:** ABI, copias de coordenadas/latches y
cierre `084142 -> 0840FA` caracterizados. Instrucciones originales verifican
1280 casos de gates/orientación/flags, 16 de límites FPU PR=0, 64 parejas de
aritmética leaf y una RAM histórica con CPU dirigida. Son aserciones de contrato,
no diferencial C completo ni aceptación natural. El retorno no es siempre cero;
la leaf usa tres productos low32 y no un multiply signed 64 genérico. La
composición completa requiere frame guest/contexto FPU; PR=1 del emitido conserva
una comparación DR consigo mismo sin corregir ni aceptar. Receta y límites:
[contrato de 0844FC](../research/runtime/a029-0844fc-contract-2026-10-25.md).
Investigación siguiente: `08258C` y su cadena `0A2060`. Siguen cinco bridges;
no cambian estados de recuperación ni se cierra R01.
**Investigación de `08258C`, 25-oct:** cola global byte `217958`/stride8
`21795C`, argumentos derivados de cada registro y contador releído/limpiado
confirmados. 48 casos ejecutan 2092 llamadas originales, con 20 intervenciones
explícitas del contador; cubren 0..255 en bordes, SP P1/P2 y rechazos reales del
despachador. `0A2060` conserva 38 targets directos y una transformación indirecta
tipo5 con puntero a su frame; rutas exitosas siguen fuera de estas aserciones.
Recuperar el bucle con callback no retira esa dependencia. Contrato/receta:
[cola 08258C y despachador](../research/runtime/a029-08258c-contract-2026-10-25.md).
Continuar investigación por `076808`; sin nuevos estados C ni retirada de puente.
**Investigación de `076808`, 25-oct:** seis llamadas ordenadas (una condicional),
cadena de recursos/clamp, cámara, timers y ocho destinos originales de dos tablas
indirectas caracterizados. 1536 casos dirigidos ejecutan 1536 llamadas indirectas
reales y 768 transferencias de recursos; pasan contratos de actor/frame, máscaras,
signo de timers y efectos preparados. No prueban todos los clamps/lados/slots ni
equivalencia C completa. Informe:
[contrato 076808](../research/runtime/a029-076808-contract-2026-10-25.md).
Continuar por el quinto puente `078F80`; no hay retirada ni aceptación runtime.
**Investigación de `078F80`, 25-oct:** selector unsigned de13 entradas, tabla
relativa, celda vía `0CF610` y timer no-cero/reset `079130` caracterizados.
219 casos de instrucciones originales incluyen límites signed/unsigned,
selectores fuera de rango, SP P1/P2 y tres llamadas consecutivas que demuestran
el reset diferido (celda no se limpia hasta la llamada siguiente al reset).
Receta/límites: [contrato 078F80](../research/runtime/a029-078f80-contract-2026-10-25.md).
Los cinco contratos tienen informe; siguiente es auditoría consolidada de la
investigación, sin contar recuperación/integración ni retirar los cinco bridges.
**Auditoría de investigación concluida, 25-oct:** los cinco contratos tienen
ABI/efectos/dependencias/composición sustentados, recetas repetidas y límites
explícitos. Build conjunto y matrices dirigidas pasan; diferencial previo348/
2088 y frame negativo166 bytes se mantienen; Python13/13, CTest2/2. Inventario
reproducible sigue enumerando cinco bridges y regenerar resumen no cambia estados.
Checklist y salidas: [auditoría consolidada](../research/runtime/a029-bridges-investigation-audit-2026-10-25.md).
Se cierra **la investigación de contratos**, no R01, su cierre transitivo ni
aceptación natural/runtime. Siguiente trabajo de implementación en R01: definir
y verificar caller/adaptador de contexto vivo y frame guest para componer
`082616` con A029; no inventar scratch host ni retirar un bridge por trasladarlo.
**Primera implementación de contexto, 25-oct:** caller alternativo de registros
`uni_a029_context_regs` conserva frame guest32 y compone082616/082664/0829AC C.
Seis variantes CPU/SP sobre una RAM de gate cerrado pasan Ctx/ciclos/RAM16MiB,
accesos ordenados y contextos callee;36 controles negativos e instrucciones
completas CPU/RAM con RTS reportado comprobado.72 sitios estáticos coinciden.
No se cambia el caller semántico ni se retira bridge/acepta runtime. Receta y
ampliaciones pendientes:
[primera comparación del caller](../research/runtime/a029-caller-context-first-comparison-2026-10-25.md).
Continuar el diferencial del caller con transición activa, gates/retornos y
contextos no triviales antes de integrar. La nueva petición autoriza publicar
commits/hallazgos en GitHub; los23 commits previos ya publicados hasta4346677.
**Ampliación del caller, 25-oct:**60 casos/360 controles alcanzan gate activo y
parser real,sentinels/rechazos,ambos resultados de flags del forwarder,retornos
tempranos0/32 y bordes de coordenadas,con bancos/FPU/control PR0 sembrados.
108 casos IRQ entregan seis TMU0/RTE reales; detectaron y corrigieron en el
adaptador del verificador la falta de importar registros modificados por el
handler tras un poll. Sin rebajar Ctx/RAM ni contar integración runtime.
Receta,fallo rechazado y límites:
[caller rutas/IRQ](../research/runtime/a029-caller-routes-irq-2026-10-25.md).
Continuar con IRQ de la cadena activa y contratos de retorno/reanudación antes
de registrar el caller opt-in. El siguiente requisito sigue dentro de R01;
cinco bridges semánticos pendientes,no cierre global.
**Contexto A029 integrado opt-in, 25-oct:** adaptador de producción conserva
frame/registros/polls y propaga retorno no local;216 casos IRQ activos/15 entregas,
180 no locales/12 salidas y4 continuaciones conservando resume original pasan.
Replay control/candidato del mismo ejecutable:3651 frames,20 binarios incluido
snapshot final y3360 renders iguales. Caller/082616/0829AC C entran y retornan
12825 veces cada uno;082664 lo hace256 veces. Esto confirma ejecución natural
del helper activo en ese corpus,no captura completa de entrada ni todas sus ramas.
Registro solo `uni_a029_context_regs`/dirección, nunca default/all. Cuatro estados
por dirección e índice de aceptación actualizados. Receta y límites:
[integración contexto A029](../research/runtime/a029-context-integration-2026-10-25.md).
Se cumple el requisito de caller/contexto de082616 en ese dominio; siguiente R01
es composición de otras dependencias recuperadas y0844FC/084142 con FPU viva.
Siguen cinco bridges en A029 semántico y el resume emitido original se conserva;
no se cuentan como retirados ni se cierra R01.

**Composición de colas de registros, 25-oct:** contrapartes entry-only de0824B8
y0B1804 conservan frame/temporales/ciclos/accesos; se reutiliza079230 existente.
1120 casos (1024 drenajes y96 parejas),6716 controles negativos e instrucciones
completas pasan Ctx/ciclos/RAM16MiB/accesos/contextos callee;21 sitios estáticos
por cuerpo coinciden.432 casos IRQ del drenaje/21 entregas reales verifican polls
en entrada,backedge y callee. Regresiones previas de caller/IRQ/no locales/resume
y0829AC pasan. Nuevo control/candidato del mismo ejecutable:3651 frames,20 binarios
incluidos finales y3360 renders iguales. Siete cuerpos C entran/retornan12825 veces
salvo082664=256;entradas de cola no equivalen a drenajes no vacíos/appends exitosos.
Dos nuevas aceptaciones por dirección existente; índice runtime y resumen generado
actualizados. Receta,resultados y límites:
[composición de colas](../research/runtime/a029-queue-register-composition-2026-10-25.md).
Siguiente R01:0844FC/084142 con FPU viva y composición restante;0C6338,0A3806 y
otros callees siguen originales explícitos en esta selección. No se seleccionan
automáticamente overrides propios del dispatcher/handler. Siguen cinco bridges
semánticos y resume original; no hay cierre transitivo ni aceptación global R01.

**Movimiento de registros/FPU compuesto, 25-oct:** nuevos0844FC/084142 preservan
frames20/28 y estado FPU vivo;0840FA reutiliza el cuerpo de registros existente.
2673 diferenciales/18487 controles pasan Ctx/ciclos/RAM16MiB/accesos/contextos
de los cuatro sitios e instrucciones completas;50/215 sitios estáticos coinciden.
Incluye todos los bytes de descriptor,32 aliases state/actor,bordes de fijo y1304
casos PR1 iguales al runtime actual (DR2 consigo mismo conservado,no validez SH-4
independiente).576 casos IRQ/36 entregas/18 salidas no locales verifican FR2/FPUL/r8.
Regresiones previas caller/colas/IRQ/resume pasan. Nuevo replay3651 frames del mismo
ejecutable:20 binarios incl finales y3360 renders iguales;0844FC12825/12825,
08414212199/12199,leaf206/206 y siete contadores previos positivos. Tres nuevas
aceptaciones por direcciones existentes (solo dos cuerpos nuevos). Evidencia:
[movimiento compuesto](../research/runtime/a029-motion-register-composition-2026-10-25.md).
Siguiente R01:08258C y su cadena0A2060,después076808/078F80 y cierre transitivo
restante. No se reabre el contexto aceptado ni se duplica0840FA. Cinco bridges
semánticos,callees restantes originales y resume emitido siguen explícitos;
no cierre R01 ni aceptación independiente/todos los FPSCR.

**Coordinadores `076808/078F80` compuestos, 25-oct:** nuevos cuerpos entry-only
mantienen frames/ciclos, seis callees ordenados (uno condicional), switch relativo
de 13 selectores, timer/reset diferido y salidas originales explícitas. Diferencial
con emitido e instrucciones: `076808` 1536 casos/8448 llamadas originales;
`078F80` 219/197, incluidos tres pasos temporales. En ambos se exige Ctx/ciclos
completos, RAM16MiB, accesos ordenados, contextos de callee y CPU/RAM instrucción
por instrucción; sin filtros de MMIO/fault y con guardas negativas. Caller C contra
caller emitido simétrico: 60 casos/360 controles en 10 perfiles; IRQ 108/6 entregas,
activa 216/15 y no-local 180/12; cuatro resumes conservan ruta original. Replay
opt-in existente del caller, mismo binario: 3651 frames, 20 binarios incluidos
finales/audio/flashes y 3360 renders iguales; ambos coordinadores C entran/retornan
12825 veces. Son entradas naturales del corpus, no aceptación independiente ni
replay de override directo. No se retira bridge semántico: siguen cinco; ambos
resumes originales se conservan. Informe:
[coordinadores A029](../research/runtime/a029-coordinator-composition-2026-10-25.md).
El inventario marca C escrito/comparado y mantiene sin determinar los estados de
integración/aceptación por función: el replay solo observa ejecución C anidada bajo
el caller opt-in en este corpus. R01 y sus dependencias transitivas siguen abiertos.

**Cola de eventos de registros compuesta, 25-oct:**08258C preserva frame16,
contador global byte/stride8,argumentos/PR y backedge.15 sitios estáticos coinciden;
2096 diferenciales/12560 controles,261200 llamadas originales0A2060 por ejecución
y40 intervenciones explícitas de count pasan Ctx/ciclos/RAM16MiB/accesos/contextos
e instrucciones completas.432 IRQ/21 entregas y regresiones previas pasan.
Nuevo replay3651 frames:20 binarios incl finales y3360 renders iguales,12825
entradas/retornos C de08258C y diez contadores previos positivos. Nueva aceptación
por dirección existente;**0A2060 permanece original,no retirado**. Evidencia:
[cola de eventos y sondas](../research/runtime/a029-event-queue-composition-2026-10-25.md).
El sondeo original de256 descriptores por perfil localiza dependencia TMU
FFD8000C:con System real reset68 retornan sin rechazo/fault;con G2Dma real71.
Este último perfil conserva84 rechazos,51 límites y50 faults en HollyA05F688C.
Son candidatos dirigidos,no C comparado,publicación de objetos ni capturas
naturales. Siguiente dentro de R01 sigue siendo recuperación de0A2060 con frame/FPU
y dependencias/dispositivos reales,antes de076808/078F80 y cierre transitivo.
Cinco bridges semánticos,resume original y puertas globales siguen abiertos.

**Dispatcher0A2060 C aislado, 25-oct:** cuerpo literal de registros/frame156/FPU
completo,compilado directamente desde C mantenido,sin regeneración en el build;
no recuperación semántica independiente.695 formas estáticas de memoria,66
sitios/targets de llamada y26 retornos coinciden.465 comparaciones/3916 controles
pasan Ctx/ciclos/RAM16MiB/VRAM8MiB/ARAM2MiB/accesos/contextos callee-poll/G2/
ciclos de dispositivo/scheduler crudo contra emitido;31 de66 sitios alcanzados,
30 destinos reales incltipo5,72 punteros al frame comprobados.576 IRQ/42 entregas/
18 salidas y10976 pruebas de primitivas pasan.38 callees directos/tipo5 originales
siguen explícitos;101 descriptores limitados/faulting y35 sitios no cubiertos.
La tercera ejecución coincide en arquitectura pero conserva cuatro diferencias
de reloj:0706..0709,último poll079918@25432 frente a07993A@25461 del intérprete;
no se normaliza ni se declara aceptación temporal (puerta de calendario R04).
Sin registro runtime ni nuevo replay:08258C aún llama0A2060 original. Evidencia:
[cuerpo aislado y límites](../research/runtime/a029-event-dispatch-register-body-2026-10-25.md).
Inventario C/comparado actualizado,sin integración/aceptación por escenario.
Siguiente identificado en ese corte:ampliar cobertura/dispositivos Holly,FPSCR.PR/SZ y IRQ del backedge
0A2578 antes de integrar con08258C/A029;no adelantar076808/078F80 ni contar
retirada de bridges,resume o cierre global por esta transcripción.

**Ampliación Holly/FPU/backedge0A2060,25-oct:** con DMAC/SysBlock/PVR reales
en reset terminan256 descriptores originales (171 sin rechazo/85 rechazos),sin
faults/límites con cap5000000;no hardware capturado ni aceptación natural.
768 comparaciones emitido/C coinciden en estado completo,memoria/accesos-PC,
polls/callees,dispositivos y scheduler crudo;41 sitios/42 destinos/96 llamadas
tipo5. El tercer motor conserva seis diferencias de reloj y dos de next_event:
**PARTIAL**,sin normalización ni aceptación temporal.60 fixtures PR/SZ activos
dan180 comparaciones sin esas diferencias,cuatro ramas FMAC.30 casos de IRQ
TMU real armada en store0A2572 entregan30 IRQ en primer poll0A2578 y15 salidas
SPC no locales. No cambia el C ni su registro:08258C sigue usando el original.
Los límites históricos anteriores permanecen como evidencia de su dominio.
Informe/receta/resultados/límites:
[Holly,FPU e IRQ](../research/runtime/a029-event-dispatch-holly-fpu-2026-10-25.md).
La integración opt-in de `0A2060` detrás de `08258C` y su replay natural ya se
documentan abajo; permanecen cobertura restante/cierre transitivo y sus puertas
temporales. No inferir aceptación independiente del dispatcher ni cerrar R01.
R04 mantiene abiertas las diferencias de calendario y referencia independiente.

**Composición transitiva08258C→0A2060,25-oct:** el adaptador de registros gana un
flag de plantilla `ComposeEvent` (opt-in,false por defecto) que enruta el destino
`0x8c0a2060` al cuerpo C del dispatcher y lo propaga a los callees compuestos;los
38 callees directos y la transformación tipo5 siguen originales explícitos. La
referencia C++ extrae además el cuerpo emitido del bucle al mismo namespace,con
validación de callee único y un solo RTS.2432 casos/14328 controles comparan cola
C+dispatcher C contra cola emitida+dispatcher emitido:2048 con counts byte0..255
× dos gates × P1/P2 × alineación0/2 y estado completo/accesos-PC/polls/callees,
2048 cruces con instrucciones originales completas,96 intervenciones del contador
y288 casos de IRQ real con18 entregas/3 salidas no locales;261280 entradas al
dispatcher. Sin registro runtime,sin override de producción y sin retirada de
bridges:08258C sigue llamando0A2060 original. Sin aceptación temporal ni CPU
independiente (R04). Informe/receta/límites:
[composición cola→dispatcher](../research/runtime/a029-event-queue-dispatch-composition-2026-10-25.md).
Siguiente R01:integrar la composición como override opt-in y replay natural3651
frames exigiendo entradas C efectivas al dispatcher;después076808/078F80 y cierre
transitivo.

**Integración runtime opt-in y replay de la composición,25-oct:** el override
explícito `uni_a029_event_dispatch`/`0x8c08258c` (nunca default ni `all`) compone
el dispatcher C detrás de la cola C;los38 callees directos,la transformación tipo5
y el resume interno original se conservan. La cabecera del dispatcher suma
contadores de entradas/retornos/origen. Replay3651 frames del mismo binario
`da0a4e90…`:16003 entradas/retornos reales a la cola (los tres sitios emitidos) y
**245 entradas C reales al dispatcher**,todas desde el sitio de llamada de la cola
(`origin_08258c=245`,PR`8c0825ba`), con20 binarios incluidos finales y3360 renders
iguales al control. La composición dirigida `--queue` se repite byte-idéntica
(`7b4a3254…`). No es default/`all`,no registra`0A2060`por sí mismo,no retira
bridges y no hay aceptación temporal (R04). Informe/receta/límites:
[replay de la composición](../research/runtime/a029-event-dispatch-replay-2026-10-25.md).
**Reevaluación de cobertura, 25-oct, tras `07b1ab3`:** `076808/078F80` ya tienen
cuerpos C compuestos solo bajo el caller opt-in; su replay no les otorga aceptación
independiente ni retira los cinco bridges semánticos. El inventario del dispatcher
continúa siendo 38 destinos directos más un sitio indirecto. El barrido histórico
System+G2 observó 30/38 directos; faltan observaciones para `079A54`, `0A0648`,
`0A0E28`, `0A0E9C`, `0A377A`, `0A3806`, `0BC734` y `0C6338`. Los barridos Holly
largos aumentan a 31/38, con siete destinos directos no observados. Son evidencia
de cobertura de instrucciones originales con CPU/descriptor sintéticos y gate
inicial abierto, no prueba de inalcanzabilidad: en System+G2 quedan 51 rutas
limitadas y 50 faults en `A05F688C`. La ruta tipo5 observó 12 destinos indirectos,
pero no cierra su ABI/efectos en todas las rutas. Fuentes: [inventario estático
corregido](../research/runtime/a029-dispatch-inventory-2026-10-24.json),
[barridos de rutas](../research/runtime/a029-event-dispatch-probes-2026-10-25.json),
[Holly/FPU/IRQ](../research/runtime/a029-event-dispatch-holly-fpu-2026-10-25.md) y
[composición de coordinadores](../research/runtime/a029-coordinator-composition-2026-10-25.md) y
[auditoría de cobertura transitiva](../research/runtime/a029-event-dispatch-coverage-audit-2026-10-25.md).
Hashes verificados: inventario `b5266997…`, barrido System+G2
`148ac403…`, barrido Holly `6c7aa338…`, FPU `e7a6674c…`; cuerpo C transcrito
`b74532ca…`.
Siguiente R01: diseñar fixtures reproducibles para los ocho destinos no observados
en System+G2, registrar por separado los sitios/condiciones alcanzados y conservar
fallos/límites. Sitios según el C transcrito, revalidados contra el emitido
`acf31e67…`: `079A54` desde `0A2EFA/0A31FA`, `0A0648` desde `0A2EE6/0A3174`,
`0A0E28` desde `0A32D2`, `0A0E9C` desde `0A32E2`, `0A377A` desde
`0A2424/0A24EE`, `0A3806` desde `0A2198/0A2264`, `0BC734` desde `0A2E66` y
`0C6338` desde `0A23FE/0A242E/0A24C8/0A24F8`. Priorizar los sitios vecinos de
las rutas resource-table (`0A23FE..0A24F8`) y resolver sus argumentos guest/tablas
sin reemplazar callees; un fixture sintético solo acredita esa ruta dirigida.
Contrato revisado: las cuatro llamadas a `0C6338` llevan selectores `0x1104`
(`0A23FE/0A242E`) o `0x1107` (`0A24C8/0A24F8`); las rutas alternativas llaman
`0A377A` con `r4` cargado desde la entrada `table+220`. Las guardas completas
incluyen los campos guest en `SP+24`, `SP+124`, `SP+132` y sus offsets `+1436`,
`+1444`, `+1500`; ver auditoría para la bifurcación exacta y datos que faltan.
Los JSON históricos System+G2/Holly registran 71 éxitos/84 rechazos/51 límites/50
faults y 171 éxitos/85 rechazos/0 límites/0 faults respectivamente; esos barridos
no cubren los destinos. No son una reejecución nueva. La búsqueda adicional del
26-oct recorre 786 RAMs de 16 MiB, 755 CPUs de 296 bytes y 137 logs: 438722 filas
con PC y 377456 con PR (343241 con ambos), incluidas 73178 filas con PC/PR en 20
logs A029 no muestran PC próxima a esos sitios ni PR igual al dispatcher/callees;
los keyframes son muestras de borde de frame, no trazas de instrucciones. Los
ocho hashes de RAM por frame son comunes a los 16 runs A029 revisados, por lo que
no agregan estados independientes. El cotejo ABI del 26-oct confirma que el
prólogo de `0A2060` guarda `r5` en `SP+140` y la ruta abierta lo copia a
`SP+132`; no crea el objeto. `08258C` obtiene `r5=u32(u32(entry)+16)` de la cola
global, pero sus 48 casos dirigidos tienen owners/entradas sintéticos y son rutas
de rechazo/tipo no soportado o intervención del contador. En las 786 RAMs
capturadas, el contador de esa cola `0x8C217958` es cero. Existe además una entrada
directa desde `0A11CA` con `r5` cargado desde `SP+24` del caller, sin una muestra
asociada. Un replay diagnóstico instrumentado del 26-oct capturó ahora, en frame
1659, la entrada viva `0A0825B6→0A2060` con RAM+Ctx completos y las fronteras
asociadas `0A2424→0A377A` (+190 ciclos) y `0A242E→0C6338` (+219 ciclos). El
diferencial dirigido con ese RAM+Ctx pasa estado completo entre emitido/C e
instrucciones, accesos RAM ordenados emitido/C y contextos exactos de ambos
callees originales. No hay atribución PC fiable para la traza ordenada de accesos
de instrucciones; se documenta como no disponible. Esto prueba un caso por cada
uno de esos dos sitios, no los cuatro sitios restantes, todos sus dominios ni
aceptación: el replay usa `--allow-binary-mismatch` y no es comparación
control/candidato. La repetición instrumentada del 27-oct completó dos replays
diagnósticos más del mismo input (3651 frames cada uno): ambos registran 24
llamadas `0A2424→0A377A` y 24 `0A242E→0C6338`, pero ninguna desde
`0A23FE/0A24C8/0A24EE/0A24F8`. RAM+Ctx de entrada y contextos de callee del frame
1659 tienen los mismos hashes que el caso previo, y el diferencial dirigido
repite PASS; por tanto no añade un fixture independiente ni amplía cobertura.
Esta ausencia es solo del corpus/replay inspeccionado, no una prueba de
inalcanzabilidad. El censo local de 123 `events.ndjson` encuentra solo cinco
logs con llamadas de esa familia; los cinco proceden de la misma sesión fuente y
solo contienen `0A2424/0A242E`. Esto describe los artefactos presentes, no un
límite sobre entradas/corpus futuros. La traza conjunta calls-only del 27-oct
registra los tres targets en la misma ejecución: las 24 llamadas
`0A2424→0A377A` y las 24 `0A242E→0C6338` se emparejan por frame/ciclo con
entradas raíz `0A0825B6→0A2060` exactamente 190/219 ciclos antes. Aparecen cinco
descriptores raíz (`08000103`×14, `08000109`×4, `0800012A`×4, `88000109`×1,
`08000128`×1), pero todos llevan a los mismos dos sitios observados; no se
registran los otros cuatro callers. Al ser calls-only no aporta RAM/Ctx para las
guardas ni amplía fixtures/diferencial. Hash del log
`28e4e22aa4b9b1f4f339b77265ac6b134392cb01daf559612de42a0f4f2d7361`; receta,
conteos y límites en [búsqueda instrumentada](../research/runtime/a029-resource-path-search-2026-10-27.md).
Una variación diagnóstica del input conserva los frames 0–1599 y neutraliza
ambos mandos desde 1600. Su replay completo captura en frame 1920 una segunda
entrada guest válida (`r4=08000109`, `r5=8c199fe4`, ciclo `6408039830`) y
contextos de los callees originales en +190/+219 ciclos; el verificador
actualizado pasa estado completo emitido/C/instrucciones y RAM, accesos emitido/C
y ABI de ambos callees para este fixture, sin normalizar la captura. Este segundo
estado se recapturó también en frame 2223 (RAM/Ctx distintos; mismo descriptor y
contrato de caller/callees) y ambos snapshots pasan el mismo verificador. Ambos
siguen ejercitando solo `0A2424/0A242E`; no cubren los otros cuatro sitios,
no son comparación control/candidato ni aceptación runtime. La variante P1
neutral desde el inicio no produjo llamadas UNI y P2 neutral fue idéntica al
input original. Informe y hashes en [búsqueda instrumentada](../research/runtime/a029-resource-path-search-2026-10-27.md).
No construir estados guest inventados ni intervenir callees.
Una captura adicional del descriptor `0800012A` (28-oct) aporta RAM+Ctx en
frame 3149 y contextos correlacionados de `0A2424→0A377A` (+190 ciclos) y
`0A242E→0C6338` (+219). El diferencial inicialmente rechazó el estado porque
su descriptor/ciclo/palabra `SP+24` no estaban entre las firmas estrictas del
verificador. Se añadió una tercera firma exacta, sin normalizar Ctx ni RAM; el
build MSVC y la invocación sobre las capturas originales pasan con estado
completo emitido/C/instrucciones, accesos ordenados emitido/C y callees originales.
También se repitieron PASS sobre frames 1659, 1920 y 2223 con el verificador
actualizado. La RAM/CPU de entrada del frame 3149 tiene los mismos hashes que la
captura previa de ese descriptor, por lo que el run correlaciona los callees,
pero no aporta un estado de entrada independiente. El intérprete mantiene la
limitación de atribución PC para accesos ordenados. Ninguno de los cuatro
callsites `0A23FE/0A24C8/0A24EE/0A24F8` apareció; el caso solo valida las dos
rutas conocidas y no es aceptación runtime (`--allow-binary-mismatch`). Detalles,
hashes y comando reproducible en [búsqueda instrumentada](../research/runtime/a029-resource-path-search-2026-10-27.md).
Una búsqueda dirigida adicional del 28-oct filtró snapshots para la entrada
alternativa `0A11CA` y los cuatro callsites pendientes, además de los dos sitios
conocidos. El replay completó 3651 frames (returncode 0), con 340/171856/211
llamadas a `0A2060/0A377A/0C6338`, pero no observó `0A11CA→0A2060` ni ninguno
de `0A23FE/0A24C8/0A24EE/0A24F8`; solo guardó snapshots de las dos rutas
conocidas. No hay RAM+Ctx nuevo para diferencial. Es una ausencia limitada al
input revisado, no prueba de inalcanzabilidad ni aceptación runtime. Receta,
hash y límites en [búsqueda instrumentada](../research/runtime/a029-resource-path-search-2026-10-27.md).
Un replay dirigido posterior (28-oct) sí capturó ocho estados RAM+Ctx en la
frontera `0A11A4→0A0D00` (frames 2327–2334); en todos modo=3, `r4=0x8C197594`,
palabra `0x05A3..0x05A9`, retorno del caso modo 3 en emitido `r0=1` y byte
`object+23=1`.
La igualdad toma la rama `0A11B4→0A11E0`, evitando `0A11C0/0A11CA` en estos
estados. Esto explica el desvío del input observado, no la inalcanzabilidad
general; no aporta fixture de `0A2060` desde `0A11CA` ni de las cuatro ramas
restantes. Informe, hashes y límites en [búsqueda instrumentada](../research/runtime/a029-resource-path-search-2026-10-27.md).
La extensión del 29-oct capturó las 52 llamadas de `0A11A4` (frames 2327–3476)
y verificó modo=3, retorno emitido `1` y byte comparado `1` en todas; se
observaron cero llamadas posteriores desde `0A11CA` y cero desde los cuatro
callsites pendientes. Es evidencia completa solo para las instancias de ese
caller en el input inspeccionado. En la misma sesión se capturaron además 22, 15
y 5 entradas a `0A0D00` desde `0A1558`, `0A1612` y `0A16BA`; las 42 tenían modo=3
y el cuerpo emitido retorna `1`. Sus punteros/words y contextos reales se
resumen en el informe enlazado, pero estas llamadas no son entradas a `0A2060` y
no aportan RAM+Ctx para los cuatro sitios restantes. No inferir inalcanzabilidad
ni desbloquear fixtures; la dependencia guest permanece abierta.
Una captura diagnóstica de las entradas completas a `0A1548/0A1602/0A16AA`
registró 22/15/5 estados RAM+Ctx distintos: en los 42, el caller dinámico fue
`0A20EE`, `PR=0A20F2`, y los callbacks coinciden con índices 6/8/9 de su tabla
`0x8C12B328`. Los argumentos reales están en el informe enlazado. Esto da
selectores y targets de callback concretos, pero no prueba que conducen a
`0A2060` ni cubre las cuatro ramas. Por ser un replay con
`--allow-binary-mismatch`, queda como diagnóstico; mantener el bloqueo de
fixtures y no extrapolar inalcanzabilidad.
Dos variaciones digitales adicionales del 27-oct tampoco cubren las cuatro rutas:
copiar solo los botones P1 a P2 desde frame 1640 conserva 24 llamadas por cada
sitio ya conocido y no aporta snapshots; neutralizar solo los botones P1 reduce
las entradas raíz desde `0A0825B6` a 40 y deja dos llamadas por cada sitio
conocido, sin snapshots de los cuatro callers pendientes. La primera prueba
exploratoria también copió por error los ejes `joy2_x/joy2_y` del CSV (que son
ejes P1, no P2); se conserva solo como diagnóstico y no como efecto exclusivo de
P2. Las ejecuciones son diagnósticas con `--allow-binary-mismatch`, y las
ausencias no prueban inalcanzabilidad. Receta, hashes y límites se añaden al
informe de búsqueda enlazado arriba. La dependencia guest de los cuatro sitios
sigue abierta.
Receta y hashes en [auditoría de cobertura
transitiva](../research/runtime/a029-event-dispatch-coverage-audit-2026-10-25.md),
[captura/diferencial de rutas](../research/runtime/a029-event-dispatch-captured-routes-2026-10-26.md)
y [búsqueda instrumentada](../research/runtime/a029-resource-path-search-2026-10-27.md).
La revisión corregida del 26-oct de las 49 entradas RAM+Ctx pre-prólogo (21
parejas distintas) confirma que `0A0A84` consulta `u16(0x8C27CB64)=0x0303` en
estas capturas y retorna cero; no clasifica `r4`. En 48 entradas,
`r5+1500=0`, lo que descarta la subrama de campo no nulo de `0A23FE` si se
conserva el puntero, pero no decide las alternativas de campo cero. La entrada
`10000605` tiene `r5+1500=0x44A10880`, aunque su `SP+24` post-callback no se
reconstruye de los bits de `r4` capturados pre-prólogo. Por tanto, estas 49
entradas no aportan evidencia de las guardas completas de los cuatro callsites;
no leer futuros locales desde RAM pre-prólogo ni inferir inalcanzabilidad. Ver
[auditoría pre-prólogo](../research/runtime/a029-event-dispatch-preprologue-audit-2026-10-26.md)
para receta, hashes, valores observados y límites. Los fixtures siguen bloqueados.
El barrido ampliado de fronteras locales confirma 349 snapshots completos de
call (49 `0A2060`, 78 `0A377A`, 78 `0C6338`, 102 `0A0D00` y 42 de los wrappers
`0A1548/0A1602/0A16AA`); en 157 `events.ndjson`, 22 logs contienen llamadas a
los tres primeros targets, bajo 21 raíces de run. Las únicas fronteras
capturadas de las rutas resource-table siguen siendo `0A2424→0A377A` y
`0A242E→0C6338`; no hay eventos de llamada desde `0A23FE/0A24C8/0A24EE/0A24F8`
ni snapshots RAM+Ctx de esas fronteras pendientes. Los eventos no contienen
estado post-retorno ni traza de instrucciones. Esto acota el corpus actual, no
demuestra inalcanzabilidad; no cambia el bloqueo de fixtures. Receta y detalle
en la [auditoría pre-prólogo](../research/runtime/a029-event-dispatch-preprologue-audit-2026-10-26.md).
Una sonda opt-in posterior al retorno guest se ejecutó sobre el mismo input A029
para capturar RAM+Ctx después de los callbacks internos; terminó 3651/3651 frames
con return code 0. El layout de Ctx se verificó contra `ctx.h` (PC offset 96,
PR 100, ciclos 280, 296 bytes), y las diez capturas completas (RAM 16 MiB + Ctx
296 B) se correlacionaron por frame/caller/target con sus eventos de entrada:
PR y SP coinciden con la continuación/frame original. La frontera
`0A2342→0A0B28`, frame 1040, conserva `SP+24=0x10000605`, `SP+124=0`,
`SP+132=0x8C196ED4`, byte `SP+132+1436=0x02` y word `SP+132+1500=0x44A10880`.
Sus bits toman la rama de `0A2398` y luego la salida por falta del bit 8 en el
byte de +1436; no activa `0x08000000` ni `0x02000000`, así que no alcanza las
rutas pendientes. La misma ejecución registra 24 llamadas por cada sitio ya
conocido `0A2424→0A377A` y `0A242E→0C6338`, y ninguna desde
`0A23FE/0A24C8/0A24EE/0A24F8`. El input deriva de A029 y usa
`--allow-binary-mismatch`: es evidencia diagnóstica de este status/replay, no
prueba de inalcanzabilidad, aceptación runtime ni fixture nuevo. Los cuatro
fixtures permanecen bloqueados. Receta, hashes completos, guardas y límites en
la [auditoría post-retorno](../research/runtime/a029-event-dispatch-postcall-audit-2026-10-26.md).
**Captura natural Versus Oswald, 29-oct:** se corrigió el passthrough de los
filtros `KOFXI_UNI_TRACE_CALL_SNAPSHOT_*` en `scripts/run_recomp_versus.py` y un
Versus diagnóstico de 200 frames produjo nueve pares RAM+Ctx completos (RAM de
16 MiB y Ctx de 296 B) para `0A0825B6→0A2060`, frames 5531–6202. La traza registra 48748
`guest_call`; no hay llamadas desde los cuatro sitios pendientes a `0A377A` ni
`0C6338`. Los nuevos estados no coinciden con las firmas estrictas del
verificador; su gate los rechaza sin normalizar ni combinar los estados con los
callees capturados de otra sesión. Son entradas raíz nuevas, no fixtures de
ninguna guarda pendiente. La captura verifica el passthrough y queda documentada
con receta, identidad y límites en la [auditoría Versus Oswald](../research/runtime/a029-resource-oswald-snapshot-audit-2026-10-29.md).
La dependencia de los cuatro sitios sigue bloqueada por falta de un estado
guest capturado dentro de una ruta requerida; esta ausencia de replay no prueba
inalcanzabilidad. No cambia inventario/aceptación por función ni el estado de
R01.
**Variación natural con inputs activos, 29-oct:** el escenario Versus guardado
con P1 Oswald en orden BAC y 202 acciones ordinarias completó 600 frames; el
control de selección confirma Oswald activo y el combate presenta acciones y
cambios de estado. Se registraron 90 entradas raíz `0A0825B6→0A2060` y 32 pares
RAM+Ctx completos, todos en esa frontera raíz y con hashes únicos. No hubo
llamadas desde `0A11CA` ni desde ninguno de los cuatro sitios resource-table
pendientes; tampoco desde los dos vecinos ya observados. La repetición con la
receta versionada produjo una traza idéntica. El gate estricto rechazó el primer
snapshot por firma ABI no reconocida; no se combinaron callees de otra sesión ni
se normalizaron estados. Es búsqueda diagnóstica, no fixture, atribución de
guardas o aceptación. Detalle, hashes y receta reproducible en la
[auditoría de inputs activos](../research/runtime/a029-resource-oswald-active-input-audit-2026-10-29.md).
La dependencia de los cuatro callsites sigue bloqueada; la ausencia en este
replay no demuestra inalcanzabilidad ni modifica el inventario o estado de R01.
**Variación natural con Shen Woo activo, 29-oct:** se conservó el mismo
escenario BAC/líder slot 2 y los mismos 202 inputs, sustituyendo Oswald por Shen
Woo en el slot activo. El replay completó 600 frames, con 600 samples que
confirman `char_selector=2`, 88,708 eventos `guest_call` y 122 entradas raíz
`0A0825B6→0A2060`. Se auditaron 32 pares RAM+Ctx de 16 MiB/296 B con hashes
únicos; todos siguen en la frontera raíz. No hubo llamadas desde `0A11CA` ni
desde los cuatro sitios pendientes o los dos vecinos. La repetición usando el
TOML versionado produjo traza byte-idéntica. El gate estricto rechazó el primer
snapshot por ABI no reconocida antes de diferencial. Búsqueda diagnóstica, no
fixture ni prueba de inalcanzabilidad; sin cambio de inventario o aceptación.
Detalles, hashes, receta y límites en la
[auditoría Shen Woo](../research/runtime/a029-resource-shen-active-input-audit-2026-10-29.md).
**Secuencia larga natural Shen Woo, 29-oct:** el escenario existente
`shen-double-motions.toml` completó 2316 frames (343582 `guest_call`) y capturó
en una misma ejecución la ruta ya conocida de frame 7998: `0A2424→0A377A` y
`0A242E→0C6338`, a 190/219 ciclos de `0A0825B6→0A2060`. Los dos pares RAM+Ctx
confirman en su frame-base `SP+24=0x08000128`, `SP+124=0`, `SP+132/SP+140=
0x8C19711C`, objeto+1436=`0x1A`, objeto+1444=`0x128` y objeto+1500=`0`; el
campo cero lleva a la alternativa conocida `0A2424`, que lee `table+220=0x100`.
La repetición con la misma receta fue byte-idéntica. Los cuatro sitios
pendientes siguen sin llamadas; la captura añade detalle a la ruta conocida,
no un fixture pendiente ni aceptación nueva. Ver [auditoría de secuencia larga
Shen](../research/runtime/a029-resource-shen-double-motions-audit-2026-10-29.md)
para identidades, hashes completos, receta, guardas y límites. Mantener R01 abierta.
**Barrido natural de especiales Shen, 30-oct:** el escenario existente
`shen-special-sweep.toml` completó y repitió 3078 frames, con 428558 llamadas
guest y 98 entradas raíz; capturó tres parejas RAM+Ctx nuevas para cada frontera
ya conocida `0A2424→0A377A` y `0A242E→0C6338`. En frames 8094/8790/8916
(acciones Shen 160/216/217), los retornos son +190/+219 ciclos desde la raíz;
los tres estados tienen `SP+24=0x08000109/0x08000128`, `SP+124=0`, objeto en
`SP+132/SP+140=0x8C19711C`, `object+1500=0` y `table+220=0x100`. Solo reitera
la ruta conocida de campo cero: no aparecieron `0A23FE/0A24C8/0A24EE/0A24F8`.
El gate estricto rechazó la entrada raíz de firma no reconocida; no se ejecutó
diferencial ni se modificó el gate. No añade fixture ni aceptación. Ver
[auditoría del barrido natural Shen](../research/runtime/a029-resource-shen-special-sweep-audit-2026-10-30.md)
para receta, hashes y límites. Los cuatro fixtures siguen bloqueados; mantener
R01 abierta.
**Replay de input manual Gato, 30-oct:** se reprodujo el CSV original completo
(3651 frames) dos veces con traza instrumentada byte-idéntica; ambas trazas tienen
172407 eventos `guest_call`, SHA-256
`bde867e083c8e31a71f67d1e2431cc185e60837739ae4c37daccfc9190bfbdec`. La build
actual difiere de la original, así que se usó `--allow-binary-mismatch`; la
comparación publicada de los 3651 frames dio cero diferencias en los 23 campos,
pero esto sigue siendo replay diagnóstico, no aceptación. Se observaron 245
entradas raíz y 24 llamadas por cada frontera conocida `0A2424→0A377A` y
`0A242E→0C6338`; los snapshots RAM+Ctx de frames 3149/3179/3236 ligan esas
fronteras a Gato acciones 210/211/212, con `SP+24=0x0800012A/0x08000128`,
`SP+124=0`, actor `0x8C197594`, objeto+1500=`0` y tabla+220=`0x100`. No se
observaron `0A23FE/0A24C8/0A24EE/0A24F8`; el replay no crea fixture, no prueba
inalcanzabilidad y no permite diferencial nuevo. Para identidad de fuente,
receta, hashes RAM+Ctx y límites, ver [auditoría de input manual Gato](../research/runtime/a029-resource-manual-gato-input-audit-2026-10-30.md).
Los cuatro fixtures siguen bloqueados; no modificar gate/callees y mantener R01
abierta.

**Captura post-retorno Oswald, 30-oct:** el escenario natural versionado se
repitió dos veces con `KOFXI_C_FUNCS=none` y hooks post-retorno observacionales;
ambos Versus completaron 600 frames y sus trazas de 243,797,326 bytes son
idénticas (SHA-256
`2e6e3c995e770bb3299525c554efeae59b8d29b946349e2db9b000ee652150c0`). Cada
ejecución registró 60 retornos `0A2342→0A0B28` con 60 pares RAM+Ctx completos;
los 180 archivos asociados coinciden byte por byte entre repeticiones. En 23
retornos `object+1500` no es cero, pero `SP+24` solo toma `0x6080060B` o
`0x6040060C`, sin `0x08000000`, `0x01000000` ni `0x02000000`; `SP+124=0`,
`SP+132=SP+140` y `table+220=0` en los 60. No hubo llamadas desde
`0A23FE/0A24C8/0A24EE/0A24F8` ni las dos fronteras vecinas conocidas. Las trazas
marcan el límite de 200,000 eventos `read`, pero conservan el censo de calls y
returns. Esto mejora la observación post-callback, no construye fixtures, no
prueba inalcanzabilidad y no cambia aceptación ni inventario. Ver [auditoría
post-retorno Oswald](../research/runtime/a029-resource-oswald-postcall-audit-2026-10-30.md)
para identidad, receta, guardas y límites. Mantener bloqueados los cuatro
fixtures y R01 abierta.

**Variación de combate con tag tras impacto, 30-oct:** el escenario
`f4-teams-tag-after-hit.toml` se ejecutó y repitió con 220 frames, sin controles
de recursos y con `KOFXI_C_FUNCS=none`. Las trazas instrumentadas coinciden
byte por byte (121,115,221 bytes; SHA-256
`d05a0280171c8d4ef6ca2931e46aa4febf70ea60e406b01d15ce6082f63d90a8`); cada run
capturó 46 retornos `0A2342→0A0B28`, y los 138 JSON/RAM/Ctx asociados son
idénticos entre repeticiones. Dieciocho tienen `object+1500!=0`, pero ninguno
de los 46 flags `SP+24` contiene `0x08000000`, `0x01000000` o `0x02000000`.
En el único estado con `table+220=0x120`, `object+1436=0` y `object+1500=0`.
No hubo llamadas en los cuatro callsites pendientes ni en los dos vecinos
conocidos. El NDJSON de combate sí refleja el cambio a Oswald activo tras el
tag, pero la captura post-retorno no produce estado de guarda útil. Evidencia
negativa limitada a esta receta; no prueba inalcanzabilidad, no crea fixture y
no cambia inventario/aceptación. Ver [auditoría de tag post-impacto](../research/runtime/a029-resource-tag-after-hit-postcall-audit-2026-10-30.md)
para receta, hashes, campos y límites. Mantener los cuatro fixtures bloqueados
y R01 abierta.

**Variación Oswald-líder con tag tras impacto, 30-oct:** el escenario
versionado `a029-resource-oswald-tag-after-hit-220.toml` conserva el guion de
impacto/tag y pone a Oswald como líder inicial de P1. Dos runs completos de
220 frames produjeron NDJSON byte-idénticos (220,631,609 bytes; SHA-256
`d0fe58a25782d8fe12c55e51f8373a01015fd1bc7e21db14cefc619eaa8060b5`) y los 138
JSON/RAM/Ctx de 46 retornos post-callback fueron idénticos entre repeticiones.
El muestreo confirma el impacto (P2 salud `112→103`) y que P1 pasa de
`char_id=1/point=1` a `char_id=2/point=2` después del tag. Aun así, los 46
`SP+24` no contienen ninguno de los tres bits de guarda; 18 objetos tienen
`+1500` no nulo, mientras el único `table+220=0x120` tiene `+1436=0` y
`+1500=0`. No hubo llamadas desde los cuatro sitios pendientes ni los dos
vecinos. El censo de calls/returns permanece disponible, pero el probe marca
truncación del stream de lecturas al límite de 200,000. Esta evidencia
diagnóstica no es fixture, no prueba inalcanzabilidad ni cambia inventario o
aceptación. Ver [auditoría post-retorno Oswald-líder](../research/runtime/a029-resource-oswald-tag-after-hit-postcall-audit-2026-10-30.md)
para receta, hashes, guardas y límites. Mantener bloqueados los cuatro
fixtures y R01 abierta.

**Variación natural Quick Shift con Oswald activo, 30-oct:** el escenario
versionado `a029-resource-oswald-quick-shift-window-2000.toml` mantiene los
equipos, duración y acciones del Quick Shift medido; solo cambia el orden/líder
de P1 a BAC/slot 2. Dos runs completaron 2000 frames y sus eventos de combate
(1,227,457 bytes) y streams UNI (320,395,185 bytes) son idénticos; los 336
JSON/RAM/Ctx de 112 retornos post-callback también coinciden byte por byte. El
sample confirma daño a P2 y transición de P1 durante Quick Shift
(`char_id=1/point=1` a `0/0`). En 40 estados `object+1500!=0`, pero ninguno de
los 112 `SP+24` activa las tres máscaras; el único `table+220=0x100` tiene
`object+1436=0`, `object+1500=0`. Cero llamadas en los cuatro sitios pendientes
y las dos fronteras conocidas. La traza de lecturas alcanza `read_limit=200000`;
no se usa para cobertura exhaustiva. Esta evidencia reproducible no crea
fixture, no prueba inalcanzabilidad ni cambia inventario/aceptación. Ver
[auditoría post-retorno Quick Shift Oswald](../research/runtime/a029-resource-oswald-quick-shift-window-postcall-audit-2026-10-30.md)
para receta, hashes, snapshots y límites. Mantener los cuatro fixtures
bloqueados y R01 abierta.

**Variación Quick Shift Oswald→Shen, 30-oct:** la receta versionada
`a029-resource-oswald-quick-shift-shen-window-2000.toml` conserva acciones y
equipos, con Oswald activo inicial, pero cambia P1 a orden BCA para que AC haga
entrar a Shen. Dos runs de 2000 frames produjeron eventos de combate idénticos
(1,227,455 B) y streams UNI idénticos (320,409,610 B); los 336 archivos de 112
retornos post-callback RAM+Ctx también coinciden byte a byte. Los samples
confirman daño a P2 y transferencia a Shen (`char_id=1/point=1→2/2`). Sin
embargo, ninguno de los 112 `SP+24` activa los tres bits de guarda; 40 objetos
tienen `+1500` no nulo y el único `table+220=0x120` tiene `+1436=0`, `+1500=0`.
Cero llamadas desde los cuatro sitios pendientes y las dos fronteras conocidas.
Se registra el límite `read_limit=200000`; no hay afirmación de cobertura
exhaustiva de lecturas. Es evidencia negativa acotada, sin fixture, aceptación,
inferencias de inalcanzabilidad o cambio del inventario. Ver [auditoría
post-retorno Quick Shift Oswald→Shen](../research/runtime/a029-resource-oswald-quick-shift-shen-window-postcall-audit-2026-10-30.md).
Mantener bloqueados los cuatro fixtures y R01 abierta.

**Variación natural Quick Shift BD Oswald→Shen, 30-oct:** la receta
`a029-resource-oswald-quick-shift-bd-window-2000.toml` mantiene P1 BAC con
Oswald activo y el ataque/medidor natural, pero usa BD (`x+y`) en frame 1708
para seleccionar el tercer miembro. Dos runs de 2000 frames produjeron NDJSON
de combate idénticos (1,227,462 B) y streams UNI idénticos (320,434,757 B); los
336 archivos de las 112 capturas RAM+Ctx post-callback también coinciden byte
a byte. Los samples confirman daño y Quick Shift a Shen (`char_id=1/point=1→2/2`).
Sin embargo, los 112 `SP+24` carecen de las tres máscaras; 40 objetos tienen
`+1500` no nulo y el único `table+220=0x120` tiene `+1436=0`, `+1500=0`. Cero
llamadas desde los cuatro sitios pendientes y las dos fronteras conocidas. Se
conserva `read_limit=200000` como límite, sin inferir cobertura exhaustiva de
lecturas. No es fixture, aceptación ni prueba de inalcanzabilidad; inventario
sin cambios. Ver [auditoría post-retorno Quick Shift BD](../research/runtime/a029-resource-oswald-quick-shift-bd-window-postcall-audit-2026-10-30.md).
Mantener los cuatro fixtures bloqueados y R01 abierta.

**Replay Saving Shift con dispatcher C opt-in, artefactos `20261102-01`:**
control `KOFXI_C_FUNCS=none` y candidato `uni_a029_event_dispatch` completan
3000 frames con el mismo ejecutable
(`2b914ad8…`). En el candidato, `08258C` entra/retorna 21097 veces y el
dispatcher C 20/20; las 20 entradas al dispatcher se atribuyen al sitio del
bucle `PR=8c0825ba`, no a callsites concretos dentro de `0A2060`. `scenario.native`,
los 3206 eventos de Versus y las flashes inicial/final coinciden byte por byte
entre control y candidato. La traza UNI anterior de la misma receta observó
nueve pares `0A2424→0A377A` y `0A242E→0C6338`, pero se hizo con dispatcher
original: no vincular esos pares con las 20 entradas C ni presentarlos como
observación del candidato. El resultado amplía evidencia de ejecución opt-in
acotada, no aceptación temporal/independiente, no cierre transitivo, no cambio
de inventario ni de estado por función. Informe, hashes, receta y límites:
[auditoría del replay Saving Shift](../research/runtime/a029-saving-shift-dispatch-replay-audit-2026-10-26.md).
Siguiente R01: obtener de una fuente natural un estado guest capturado dentro de
las guardas de `0A23FE/0A24C8/0A24EE/0A24F8`; las ausencias en este replay no
prueban inalcanzabilidad y no justifican repetir variantes equivalentes. No
fabricar fixtures ni retirar bridges.
La revisión del 26-oct de la grabación freeplay local más reciente (632 frames)
confirma que se queda en menús, sin `char_id` ni objetos de luchador; no sirve
como fuente de esos estados. La grabación natural manual de Gato ya instrumentada
solo alcanza la alternativa conocida de campo cero. El siguiente paso queda
bloqueado hasta disponer de una nueva grabación manual/natural en combate que
produzca una guarda pendiente o fuente equivalente; receta, hashes y límites en
la [auditoría Saving Shift y fuentes locales](../research/runtime/a029-saving-shift-dispatch-replay-audit-2026-10-26.md).

Después continuar cobertura restante y cierre transitivo. No cerrar R01.
