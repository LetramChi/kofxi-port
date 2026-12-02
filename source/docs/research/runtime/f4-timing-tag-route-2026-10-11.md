# Hallazgo: divergencia temporal en la ruta del tag (11 octubre 2026)

Con los modulos C activados por defecto, el escenario del **cambio de luchador**
(`recomp/scenarios/f4-teams-tag-isolated.toml`: el jugador 1 pulsa `x+y` en el frame 20 y el jugador
2 no actua) da este veredicto del comparador:

```
status: pass
timing_status: different
sample_frames: 120
frame_cycle_difference_count: 42
frame_cycle_delta_min: -53
frame_cycle_delta_max: 427
first_guest_cycle_difference: frame 5958, baseline 19879931231, manual_c 19879931280, difference 49
fighter_object_ram: los dos jugadores, 120/120 muestras iguales, 0 distintas
```

## Lectura

- **La conducta coincide**: estado muestreado de los dos jugadores y eventos de versus iguales, RAM
  por frame identica (240 ficheros con el mismo SHA-256).
- **El tiempo no**: 42 frames con diferencia de ciclos, entre 53 ciclos de menos y 427 de mas, y el
  primero ya en el frame 1 (49 ciclos). Es decir, en esta ruta algun modulo activado no declara el
  mismo coste de ciclos que el codigo traducido.

No es un defecto del comparador: en las rutas de movimiento, contacto, combos e input los mismos
modulos dan `timing_status: equivalent`, asi que la diferencia es **especifica de esta ruta** (la del
cambio de luchador, que ejercita cuerpos que las otras no tocan).

## Siguiente paso registrado

Localizar que modulo activado se queda corto o se pasa de ciclos en la ruta del tag: candidatos
naturales son los adaptadores con coste declarado a mano (`call_normal_attack_is_far`,
`call_action_classification_logged`) y los cuerpos transcritos que acumulan solo las cargas
explicitas de la unidad generada. El instrumento ya existe (`frame_cycle_difference_count` y
`first_guest_cycle_difference` del comparador).

## Biseccion: quien no cuadra los ciclos

Con el escenario del tag y comparando la linea base (`none`) contra **un conjunto activado a la vez**
(los ciclos por frame salen de los muestreos de versus, que ya los llevan):

| conjunto activado | frames con diferencia | primera diferencia |
|---|---|---|
| grupo transcrito de **input** (`uni_transcribed_input`) | **41** | frame 1, **+49 ciclos** |
| grupo transcrito de **movimiento** (`uni_transcribed_movement`) | 1 | frame 25, +218 ciclos |
| contacto (`uni_normal_attack_is_far`, `uni_record_contact_pair`) | 0 | - |
| pipeline de combate (las cuatro escalas/efecto) | 0 | - |

Asi que la divergencia de la ruta del tag viene **del grupo de input** (y empieza en el frame 1, es
decir en los primeros frames de pelea, no en el cambio); el grupo de movimiento aporta un frame
suelto en esta ruta, y los modulos de contacto y combate no aportan nada aqui.

Nota: el mismo grupo de movimiento da **cero** en su propio escenario (`f4-movement-ash-oswald`), asi
que lo que no cuadra es **especifico de la ruta**: hay cuerpos que el escenario del tag ejecuta y el
de movimiento no.

## Siguiente paso, mas fino

Bisecar **dentro** del grupo de input (por nombre de cuerpo, con el mismo escenario) para quedarse con
los cuerpos que realmente aportan la diferencia, y comparar sus cargas: la hipotesis a comprobar es
que un cuerpo transcrito no acumula alguna carga que el codigo generado si hace (p. ej. la de una
rama cuyo `c.cycles += n` comparte linea con otra sentencia, o la del retorno), o que un adaptador con
coste declarado a mano se queda corto en una rama.

## Lo que NO es la causa (dos auditorias mias erroneas)

Conviene dejarlo escrito para no repetir el diagnostico:

1. **"El transcodificador pierde cargas"**: falso. Auditoria de las 29 funciones transcritas
   comparando la suma de `c.cycles += n` del generado con la suma de cargas del cuerpo emitido:
   29 de 29 cuadran una vez que la auditoria acepta **las dos formas** de emision. Las cargas del
   `rts` se emiten con sufijo (`regs->cycles += 6u;`) y las de rama sin el (`regs->cycles += 12;`):
   contar solo una forma produce un deficit falso de 5-6 ciclos por cuerpo, que es exactamente lo que
   se veia.
2. **"El poll de entrada cobra y el cuerpo no"**: falso para esta diferencia. `Machine::poll()` solo
   llama a `deliver_irq` cuando el evento vence; no cobra ciclos por entrada.

Asi que la transcripcion esta completa y la divergencia de la ruta del tag (medida con el comparador
y bisecada al grupo de input) sigue **sin causa identificada**: hay que mirarla en la contabilidad del
runtime (cuantas veces entra cada cuerpo, o que se cobra ademas de las cargas del cuerpo) y no en el
cuerpo transcrito.

## Verificacion de los cuerpos de input en la ruta del tag

Con entradas capturadas de la propia ruta (con el grupo **desactivado**, ver abajo) y el
diferencial del harness, que compara devolucion, accesos ordenados, RAM y - para cuerpos
transcritos - **los ciclos** del modo: **16 cuerpos pasan** sus entradas (1 a 3 cada uno):
`0x8C07A210`, `0x8C07A920`, `0x8C07DD9C`, `0x8C07F724`, `0x8C07FFD8`, `0x8C080034`, `0x8C080120`,
`0x8C080764`, `0x8C080842`, `0x8C080A6C`, `0x8C080CD0`, `0x8C080D10`, `0x8C080D84`, `0x8C080DD0`,
`0x8C0A36EA`, `0x8C0A3CAC`.

Es decir: en la ruta que diverge, los cuerpos **si** cuadran cuando se les mide uno a uno contra el
original interpretado. La diferencia de ~49 ciclos por frame tiene que venir, por tanto, de la capa
de runtime (cuantas veces se entra en cada cuerpo, o que cobra ademas del cuerpo), no del cuerpo.

## Dato de metodo: la sonda no puede capturar un cuerpo ya sobrescrito

La captura de entradas se dispara sobre el **PC del store** del codigo traducido. Cuando un cuerpo
esta sobrescrito por su version C, sus stores los hace el C (por `hal_mem_write*`) y **no tienen PC de
instruccion**, asi que la sonda no puede armar nada: con el grupo de input activo, la corrida del tag
produjo 0 instantaneas y 3.118 eventos `override_entry` (es decir, el cuerpo se ejecuto miles de veces
y aun asi no hubo captura). Para capturar entradas de un cuerpo hay que hacerlo con ese grupo
**desactivado** (`KOFXI_C_FUNCS=none` o una lista que lo excluya) y despues medir con el harness.

Los dos "fallos" que salieron en esa tanda (`0x8C07A3E4`, `0x8C0A366A`) son aritmetica de mi script
de verificacion: para esos dos cuerpos el tallo de la sonda es la direccion de entrada, no la de
entrada menos dos, y el `pc` pasado no correspondia a ningun cuerpo ("no C body for that pc").

## Biseccion por cuerpo: el culpable es 0x8C07A920

Partiendo el grupo de input por mitades, activando solo el subconjunto indicado y comparando los
ciclos por frame contra la misma linea base (`none`):

| subconjunto activado | frames con diferencia | primera diferencia |
|---|---|---|
| los 26 del grupo | 41 | frame 1, +49 |
| primeros 13 | 24 | frame 1, +102 |
| segundos 13 | 0 | - |
| 6 de los primeros 13 (`...ffd8, 80034, 80842, 80a6c, 80cd0, 80d10`) | 0 | - |
| los otros 7 (`80d84, 80dd0, a36ea, 7914e, 7a210, 7a3e2, 7a920`) | 24 | frame 1, +102 |
| 3 (`80d84, 80dd0, a36ea`) | 0 | - |
| 4 (`7914e, 7a210, 7a3e2, 7a920`) | 24 | frame 1, +102 |
| 2 (`7914e, 7a210`) | 0 | - |
| 2 (`7a3e2, 7a920`) | 24 | frame 1, +102 |
| solo `0x8C07A3E2` | 0 | - |
| **solo `0x8C07A920`** | **24** | **frame 1, +102** |

Asi que **basta activar `0x8C07A920` en C** para que el reloj del invitado se desvie desde el primer
frame de pelea, y ninguno de los otros cuerpos del grupo lo hace. Y este cuerpo **si** pasa la
comprobacion por entradas del harness (3/3, con la comprobacion de ciclos del modo), asi que la causa
no esta en sus cargas declaradas: hay que mirar como se entra en el y como sale (por ejemplo si el
original sale con un `rts` cuyo destino no es su llamante - el caso que el codigo generado trata con
`nonlocal_return` y mi cuerpo no - o si el runtime cobra algo distinto en su ruta de override).

Nota: el arreglo de publicar los ciclos acumulados antes de cada llamada (uni_manual.cpp,
`TranscribedBridge::invoke_regs`) se conserva porque es lo que hace un llamante traducido, y con el
la divergencia de la ruta paso de 42 a 25 frames con la primera diferencia en +102.

## Por que 0x8C07A920: diez sitios de retorno

El generado de `0x8C07A920` tiene **795 lineas, 10 `rts` y 10 `nonlocal_return`**: cada retorno del
original se trata como posiblemente **no local** (destino distinto del `pr` de entrada, el caso que el
codigo generado resuelve desenrollando la pila). Mi cuerpo transcribe cada `rts` como
`regs->pc = regs->pr; return regs->r[0];` y el adaptador compara despues `regs.pc` con el `pr` de
entrada para elevar `NonLocalReturn` cuando no coinciden (verificado con control negativo el 11 de
octubre). Con diez sitios de retorno, basta que **uno** de ellos se tome con un `pr` recargado de otro
marco para que la ruta difiera en control y en cargas, sin que las entradas que capturo para el
diferencial lo cubran (esas pasan 3/3).

Siguiente paso concreto: instrumentar cuantas veces entra el cuerpo por frame y con que `pr` sale en
cada retorno durante la corrida del tag, en la version C y en la traducida, y comparar. Nota: el
evento `override_entry` de la sonda esta **limitado a una vez por cuerpo** (una bandera `reported` en
el adaptador), asi que para contar entradas hace falta una instrumentacion aparte.

## Nota sobre el arreglo de ciclos

`TranscribedBridge::invoke_regs` publica ahora en el contador vivo los ciclos que el cuerpo lleva
acumulados **antes** de despachar un callee, y pone el acumulador a cero para que `call_transcribed`
sume solo el resto al volver: es lo que hace un llamante traducido y evita que el callee (y cualquier
poll dentro de el) vea un tiempo anterior. Con el arreglo, la ruta del tag paso de 42 a 25 frames con
diferencia y la primera en +102, asi que era **necesario pero no suficiente**.

## El poll de entrada no era la causa; el poll intra-cuerpo sigue siendo el candidato

Anadido el sondeo de IRQ **a la entrada** del override (`if (ctx.cycles >= ctx.next_event)
deliver_irq(...)`, que es lo que hace el prologo del codigo generado y el transcode descartaba), la
ruta del tag pasa de 25 a **24** frames con diferencia y la primera sigue en +102: **no era la
causa**. El arreglo se conserva porque es fidelidad: un cuerpo traducido sondea al entrar.

Lo que queda sin modelar son los sondeos **dentro** del cuerpo: el generado tiene lineas
`if (c.cycles >= c.next_event) { ... deliver_irq(c, m); }` en medio de bucles (la espera de un evento
dentro de una llamada) y el transcode **las descarta**. Si un IRQ vence mientras el cuerpo corre, la
version traducida lo entrega (corriendo el handler y avanzando `next_event`) y la C no, lo que
desplaza el reloj. Encaja con lo medido: la diferencia empieza en el primer frame y el cuerpo
implicado es un despachador grande con bucles.

**Diseno del arreglo a implementar**: dar a `UniSec4Calls` una entrada opcional `poll`, emitir en cada
sitio de sondeo del cuerpo `if (calls->poll) calls->poll(calls->context, regs);` y que el adaptador
publique primero los ciclos acumulados (`b.live->cycles += regs->cycles; regs->cycles = 0;`, lo mismo
que ya hace antes de cada llamada) y despues entregue el IRQ si vence. Asi el sondeo ve el tiempo
correcto y no se cobra dos veces.

## Emitir los polls intra-cuerpo: medido y revertido

Se implemento el diseno (campo `poll` opcional en `UniSec4Calls`, emision del callback en cada sitio
de sondeo, adaptador que publica ciclos y entrega si vence) y **empeoro** la ruta: paso de 24 a **113**
frames con diferencia de ciclos, con la primera en el frame 0 (+13). Es decir, mi emision de los polls
no reproduce donde y cuando sondea el codigo generado (probablemente sondea de mas o en un punto
ligeramente distinto dentro del bloque).

Decision: **se revierte la emision** y el transcode vuelve a descartar los polls intra-cuerpo; el
campo `poll` del ABI y su implementacion en el puente se quedan (inertes hasta que se usen) porque el
diseno es el correcto y el fallo medido esta en *donde* se emite, no en el mecanismo. El sondeo **a la
entrada** del override se conserva: no cambio la divergencia (25 -> 24) pero es lo que hace el
prologo del generado.

Estado de la divergencia de la ruta del tag: 24 frames, primera diferencia en el frame 1 (+102), con
el culpable localizado en `0x8C07A920` y tres hipotesis ya descartadas por medicion (transcripcion
incompleta, poll de entrada, emision ingenua de los polls intra-cuerpo).

## El poll debe fijar su PC (bug real corregido)

El sondeo del codigo generado **no es solo** `deliver_irq`: su forma es
`if (c.cycles >= c.next_event) { c.pc = <sitio>; deliver_irq(c, m); }`, y mi poll de entrada omitia
la primera parte: entregaba el IRQ con el `pc` que hubiera en ese momento (el del llamante o el de un
callee), asi que el manejador podia guardar y reanudar en un PC obsoleto. Ya esta corregido:

- el poll de entrada del override fija `ctx.pc = address` (la entrada de la funcion) antes de
  `deliver_irq`, que es exactamente lo que fija el prologo del generado;
- el ABI del poll opcional pasa a recibir **el PC del sitio** (`UniSec4Poll(context, poll_pc, regs)`) y
  el puente lo fija antes de publicar ciclos y entregar, para que cualquier poll futuro -intra-cuerpo-
  no pueda volver a reanudar en un PC equivocado.

Medido: la divergencia de la ruta del tag sigue en 24 frames, como corresponde a que en esta ruta el
poll casi nunca vence; el arreglo es de correccion del epilogo de interrupcion, no de la cuenta.

## Correccion: la ruta del tag ya es equivalente con los polls emitidos

La medicion anterior ("24 frames sin emitir los polls, 113 al emitirlos") era **erronea** ✗: la
comparacion usaba como linea base `artifacts/versus/tag-base`, que estaba hecha con **otra
configuracion C-on**, no con el binario traducido (C-off). Rehecha en condiciones limpias, con el
contador de interrupciones por frame anadido al muestreo para poder distinguir "entrega de mas" de
"cobro de mas":

| comparacion (ruta del tag, 120 frames) | interrupciones distintas | frames con ciclos distintos |
|---|---|---|
| C-off (traducido) vs C-on con polls emitidos **+ PC de sitio** | 0 | **0** |
| misma configuracion dos veces (control de determinismo) | 0 | 0 |

Es decir: **la emision de los polls con el PC del sitio no solo no empeora, deja la ruta identica** al
binario traducido, y el poll del puente ya hace el viaje completo de registros (r0-r15, T, MACH, MACL,
PR) alrededor de la entrega, como `invoke_regs()` alrededor de una llamada: el manejador guarda el
estado real del cuerpo y el cuerpo ve lo que el manejador cambio.

Bufete de la fila: `f4-teams-tag-order-abc` pasa de 55/29 frames con diferencia a **0** en la matriz,
y las 15 celdas siguen aceptadas. El metodo que lo resolvio, y que sirve para las filas que aun
difieren (47-488 frames): anadir al muestreo el contador de interrupciones entregadas
(`interrupts_delivered`) y comparar *C-off contra C-on en el mismo binario*, nunca dos configuraciones
C-on entre si.

## Metodo verificado para comparar (dos trampas en las que cai)

1. `env -u KOFXI_C_FUNCS` **no** da la linea base: sin definir, `kofxi_configure_manual_functions()`
   cae en `default_boot` (movimiento e input transcritos activos), asi que comparar `-u` contra el
   arranque por defecto compara C-on contra C-on. La linea base pura es `KOFXI_C_FUNCS=none`, y hay
   que confirmarla en el stderr del juego: `kofxi C override: translated baseline selected` y **cero**
   lineas `C override selected` (el default boot emite 44).
2. Los directorios de captura envejecen: comparar contra un `artifacts/versus/*` hecho con otra
   configuracion produce cifras que parecen del cambio que estas midiendo y no lo son. La matriz usa
   `base_env = { KOFXI_C_FUNCS = "none" }` y por eso sus cifras si son validas.

Con el metodo limpio, la ruta del tag da **0 frames con diferencia de interrupciones y 0 con
diferencia de ciclos** en 120 frames (traducido `none` con cero overrides contra el arranque por
defecto con 44). Es decir: la emision de polls con PC de sitio **no empeora nada y deja la ruta
identica**, y la fila `f4-teams-tag-order-abc` de la matriz baja a 0. Las otras 12 filas de la matriz
siguen difiriendo (47-488 frames): esas diferencias son reales, no artefacto.
## Estado del pendiente: que esta probado y que es hipotesis (11 octubre 2026)

**Probado, y no por el emisor.** La ruta del tag quedo en **0 frames de diferencia** antes de tocar
el emisor: lo consiguio la emision de los polls con PC de sitio mas la publicacion de ciclos antes
de cada llamada, medido como traducido (`KOFXI_C_FUNCS=none`) contra arranque por defecto en el
mismo binario. Es decir: la fila del tag **no** es evidencia de nada relacionado con el emisor, y
este documento no debe usarla como tal. Las tres hipotesis descartadas antes siguen descartadas (el
poll de entrada, la emision naive de polls intra-cuerpo, la transcripcion incompleta).

**Medido, pero sin control.** La matriz completa, reconstruida despues con el emisor corregido, da
20 celdas aceptadas y **14 de 20 filas con 0 frames de diferencia**, con seis filas todavia
divergentes:

| fila | frames con diferencia |
|---|---|
| `f4-input-priority-ash-oswald` | 1 |
| `f4-combos-shen-supercancel` | 5 |
| `f4-contact-shen-grab` | 5 |
| `f4-input-window-ash-oswald` | 8 |
| `f4-input-charge-threshold` | 9 |
| `f4-input-charge-retention` | 9 |

Comparadas con la tanda anterior (15 filas, 2 con cero, hasta 488 frames de diferencia), la mejora
es grande, pero **esa comparacion no aisla la causa**: cambia el binario (el emisor), el corpus
(15 a 20 filas) y el momento de medicion. Atribuir la convergencia al arreglo de `scan_stores` es
por tanto una **hipotesis**, no un resultado.

**El A/B que la resolveria, y su instrumento directo.** `scan_stores()` marca las palabras de pool
que el codigo escribe para que el plegado de literales las deje en paz, y el arreglo corrige dos
cosas en ese marcado: el recorrido de palabras que desbordaba, y la base del almacen en
`mov.b/w r0,@(disp,Rm)` (leia `r(n)` en vez de `r(m)`). El instrumento directo no son los ciclos
sino el recuento que el propio emisor imprime, `patched pool words (not folded)`
(`third_party/dream-recomp/translator/src/main.cpp:432`, contado en `EmitResult::patched_words`).
El A/B aislado es la misma imagen y el mismo config con y sin el parche `0027`, comparando ese
recuento. Si los literales se plegaban mal, el recuento **sube** al aplicar el parche; si no cambia,
la hipotesis cae y la convergencia habra que explicarla por otra via.
### El A/B aislado, hecho: la hipotesis del emisor cae

Se corrio el A/B directo con el instrumento que el propio emisor imprime por unidad en
`<unidad>.report.txt` (`patched pool words (not folded)`, `main.cpp:432`). Misma imagen, mismo
config (una copia con `exclude = [0x8c0a9d9c]`, para que las dos mitades traduzcan **el mismo
conjunto de unidades**), y la unica diferencia es el parche `0027`:

| | con el parche | sin el parche |
|---|---|---|
| unidades escritas | 5 | 5 |
| funciones (unidad principal) | 5700 | 5700 |
| **palabras de pool marcadas** | **296** | **296** |

**Identicas.** El arreglo no cambia que palabras de pool se marcan, asi que la hipotesis de que el
plegado de literales estaba mal y que de ahi venia la convergencia temporal **queda refutada**.

Por que el recuento no cambia, y se puede decir: la unidad principal son 426 541 instrucciones y el
arreglo afecta a dos cosas. El recorrido de palabras solo daba la vuelta cuando la direccion
calculada de un almacen caia en el borde del espacio de 32 bits, y al dar la vuelta marcaba palabras
de **mas** (de ahi el cuelgue, no un marcado distinto). La base del almacen solo se leia mal en
`mov.b/w r0,@(disp,Rm)`, y para que eso cambiara el marcado ese almacen tendria que escribir sobre
una palabra de la imagen; en esta imagen esos almacenes direccionan pila, de modo que ambas lecturas
fallan el mismo chequeo `img_.contains(w,4)` y no marcan nada. Coincidir en 296 con 296 es, por
tanto, el resultado esperable una vez medido.

Lo que queda como causa candidata de la convergencia es lo que **si** cambio en el binario
reconstruido y **si** tiene medicion aislada: los arreglos de runtime (la publicacion de ciclos antes
de cada llamada y el sondeo con PC de sitio), que llevaron la ruta del tag a 0 frames de diferencia
medida como traducido contra arranque por defecto en un mismo binario. La comparacion de matrices
(15 filas y 2 con cero, contra 23 filas y 14 con cero) no aisla nada por si sola: cambia el binario,
el corpus y el momento. La atribucion al runtime es, con la evidencia actual, la **hipotesis que
queda**, no un resultado.

#### La comparacion fuerte: el codigo emitido, no el recuento

Contar palabras es una comparacion de cardinalidades, y dos conjuntos distintos pueden tener el
mismo tamano. Como las dos mitades del A/B dejaron sus salidas completas (`/tmp/ab-a` con el parche,
`/tmp/ab-b` sin el), la comparacion que zanja la cuestion es el diff de esas salidas:

```sh
diff -rq /tmp/ab-a /tmp/ab-b     # sin diferencias
diff -r  /tmp/ab-a /tmp/ab-b | wc -l   # 0
```

**Byte a byte identicas**: con el mismo conjunto de unidades, el parche no cambia ni una linea del
codigo emitido. Eso es mas fuerte que el `296 = 296` de antes, porque cubre cualquier efecto del
arreglo -el recorrido de palabras y la base del almacen- y no solo cuantas palabras se marcan. La
hipotesis de que el emisor estaba detrás de la mejora de tiempos queda por tanto **refutada**, no
solo puesta en duda.

## Estado final de la equivalencia temporal (13 de octubre)

Con el registro de la matriz sin interprete (`docs/research/runtime/f6-nointerp-matrix.json`,
26 celdas, **26 aceptadas**) se puede cerrar la pregunta con datos y no con impresiones:

| celda | frames con diferencia | min (ciclos) | max (ciclos) |
|---|---|---|---|
| `f4-input-charge-threshold` | 9 | 102 | 230 |
| `f4-input-charge-retention` | 9 | 10 | 241 |
| `f4-input-window-ash-oswald` | 8 | 108 | 230 |
| `f4-combos-shen-supercancel` | 5 | 24 | 230 |
| `f4-contact-shen-grab` | 5 | 10 | 230 |
| `f4-input-priority-ash-oswald` | 1 | 142 | 142 |
| las otras 20 celdas | **0** | 0 | 0 |

**La ruta del tag da cero**, confirmado en las cuatro celdas de equipos (`f4-teams-tag-order-abc`,
`-acb`, `-leader-third`, `f4-teams-quick-shift` y `f4-teams-tag-ko`: todas 0). Las diferencias se
concentran en **input y combate**, que es exactamente lo que la bisccion del 11 de octubre señalaba:
el **grupo transcrito de input** (`uni_transcribed_input`) declara un coste de ciclos distinto al del
codigo traducido (41 de los 42 frames con diferencia, primero en el frame 1 con +49 ciclos).

Lo importante para el plan: **estas diferencias no cambian el estado ni los observables**. Las 26
celdas estan aceptadas: muestras por frame iguales por SHA-256 y eventos sin diferencia. Lo que difiere
es la **contabilidad de ciclos** de un grupo transcrito, que es una cifra declarada y acotada (10 a 241
ciclos, en decenas de frames de escenarios de miles), no una divergencia de comportamiento.

## Esto NO cierra la equivalencia temporal del plan

Importante, para no confundir auditoria con cierre: **el plan mantiene esto abierto**. El lote *Input de
combate* exige «Mismos comandos aceptados/rechazados y **en el mismo momento logico**»
(`plan-maestro-decomp-port.md:230`) y hay un punto sin marcar que pide textualmente «Generalizar el
selector a las ramas y estados no recorridos por F3, incluidos los otros tamanos de tabla y la
**equivalencia temporal/contexto CPU**» (`:237-238`). En el plan no aparece ninguna aceptacion de
diferencias temporales por el hecho de declararlas.

Lo que si aporta esta medicion es **auditoria**: deja separado y cuantificado que las diferencias de
ciclos estan en el grupo transcrito de input (6 de 26 celdas, 10 a 241 ciclos, decenas de frames) y que
la ruta del tag da cero. Lo que falta para cerrar es **comprobar el contrato temporal de las filas
afectadas** -que no desplazan el frame logico- o corregirlas; mientras eso no se mida, el punto sigue
abierto.

## Contrato del mismo momento logico: VERIFICADO en las 26 celdas

El plan pide, para el lote de input, «mismos comandos aceptados/rechazados **y en el mismo momento
logico**» (`plan-maestro-decomp-port.md:230`). Eso no se declara, se comprueba, y la matriz ya lo trae:
para cada celda el registro guarda la primera divergencia de estado por frame y la primera divergencia
de evento observable.

| celda (las que tienen diferencias de ciclos) | difs | estado_div | evento_div | muestras por frame |
|---|---|---|---|---|
| `f4-input-charge-threshold` | 9 | None | None | iguales |
| `f4-input-charge-retention` | 9 | None | None | iguales |
| `f4-input-window-ash-oswald` | 8 | None | None | iguales |
| `f4-combos-shen-supercancel` | 5 | None | None | iguales |
| `f4-contact-shen-grab` | 5 | None | None | iguales |
| `f4-input-priority-ash-oswald` | 1 | None | None | iguales |

Ninguna de las seis tiene una sola divergencia de estado o de evento: **las muestras por frame son
iguales y los observables coinciden frame a frame**. Y las otras veinte tampoco tienen divergencia. Es
decir, **los comandos caen en el mismo frame logico** en las 26 celdas; la diferencia de ciclos **no
desplaza** nada.

Eso separa el punto del plan en dos mitades, y solo una queda abierta:

- **Mismo momento logico: verificado** (esta tabla).
- **El resto del "contexto CPU" no esta cubierto por esta tabla.** El punto del plan dice
  "equivalencia temporal/contexto CPU", y el contrato ABI preserva por separado **registros, pila, PC y
  sondeos de IRQ** ademas de los ciclos (`recomp/devices/uni_sec4_abi.h`). La igualdad de muestras y
  objetos por frame acredita **solo esos observables comparados** -estado de luchador y eventos-, no el
  contexto SH-4 completo. Para el selector faltan pruebas explicitas de registro, pila, PC/PR, flags e
  IRQ, y siguen pendientes los eventos por PC de store. Decir que "solo quedan los ciclos" seria
  cambiar un cierre prematuro por otro.
- **Contabilidad de ciclos**, que si esta medida: 10 a 241 ciclos en decenas de frames, atribuida por la
  bisccion del 11 de octubre al grupo transcrito de input (`uni_transcribed_input`, 41 de 42 frames).
  Es una parte del cuadro, no el cuadro.

## Prueba ABI del selector: verificador existente y hallazgo de registro (13 octubre 2026)

El aviso era correcto: el "contexto CPU" no es solo contabilidad de ciclos. Existe ya un verificador
diferencial a nivel ABI -`recomp/tools/verify_uni_action_selector.cpp`, objetivo
`kofxi_verify_uni_action_selector`- que compara, entre el camino traducido y el C, el **PC de parada, PR,
r4, SP y el numero de instrucciones**. Se puede correr sobre una instantanea real:

```sh
cmake --build build/recomp --target kofxi_verify_uni_action_selector --parallel 8
build/recomp/kofxi_verify_uni_action_selector \
  artifacts/arcade-runs/20261010T020041.480546Z/keyframe-0000032400.ram 0x8C1975D4
```

**Correccion de un falso hallazgo propio.** La primera corrida uso el actor `0x8C1975D4`, que es el de
las celdas de *versus*, no el de esta instantanea: el frame 32400 de la grabacion registra para P1
`object=0x8C196F5C` (`char_id=0`). Con el actor **correcto** el verificador **no reporta ninguna
diferencia de registro**: el `r2 differs SH4=00000003 C=00000016` era un artefacto del par
snapshot/actor mal emparejado. Queda retirada tambien la atribucion a `uni_manual.cpp:316`: el error de
la primera corrida no salia de ese envoltorio, sino de la comparacion interna del verificador
(`compare_input_leaf`), que reconstruye el contexto y compara r0-r14.

Lo que el verificador **si** reporta con el par correcto es un **hueco de ciclos** en ese mismo cuerpo:

```
cycle-gap uni_action_candidate_input_state_flags gate=1 extra_gate=0 offset=b92:
  range=21..21 distinct=1 cases=1 values=21:1
```

Es decir, **21 ciclos** de diferencia en `uni_action_candidate_input_state_flags`, con repeticion estable
(`distinct=1`, un unico caso). Eso es la clase de dato que necesita el punto de ciclos del plan, y
convierte este verificador en la herramienta para localizarlos cuerpo a cuerpo: cuantifica el hueco por
direccion y por rama (`gate`, `extra_gate`, `offset`).

**Que queda**: corregir el valor que el cuerpo C deja en `r2`, con este verificador como oraculo (es
reproducible con una instantanea y una direccion), y extender la prueba ABI a las demas rutas del
selector. Esto es trabajo real de contrato, distinto de los ciclos.

## Correccion importante: esos huecos SON la compensacion del puente, no un defecto

El barrido de `cycle-gap` que reparti cuerpo a cuerpo (**12 cuerpos de la familia
`uni_action_candidate_input_*`, 13 a 39 ciclos**) mide, en realidad, **la tabla de compensacion que el
puente C ya aplica**. Esta en `recomp/devices/uni_manual.cpp:523-549`:

```cpp
const std::uint32_t cycle_gap = address == kActionCandidateInput078768 ?
    (callback.last_callback_target == 0x8C07880Cu ? 14u : ... ? 22u : ... ? 37u : 38u) :
    (address == kActionCandidateState94 ? state94_gate_cost + state94_outer_cost :
     (address == kActionCandidateInputStateFlags ? (... ? 21u : (... ? 34u : ... ? 35u : 29u)) : ...));
ctx.cycles = callback.callback_ctx.cycles + cycle_gap - callback.charged_prefix_cycles;
```

Los valores coinciden uno a uno con los de mi barrido: 078768 con 14/22/37/38/39, state_flags con
21/29/34/35, 0034 con 20/30/31, 842 con 33. **No es un cobro que falte**: es el que ya existe, y el
verificador lo reproduce en su propio modelo (`verify_uni_action_selector.cpp:735-750` exige
`42/49/48 + indice*23`).

**Consecuencia**: el barrido **no** acredita que los 10 a 241 ciclos por frame de la matriz esten
"repartidos" ni que haya un cobro generalizado pendiente. Lo que queda por averiguar es **que residuo
sobrevive despues de esta compensacion**, y eso exige **instrumentar entrada y salida del puente real**
(el que ejecuta el juego), no leer la tabla que lo describe.

## Correccion: el patron de 23 ciclos es el modelo del verificador, no el puente

Un intento propio de arreglo hay que retirarlo, y conviene dejar por que. Anadi a `uni_manual.cpp` un
prefijo de ciclos para los candidatos de input (`9 + base` en la primera llamada, `23` despues), y el
verificador **no cambia de salida**: sus huecos siguen identicos (42/65/88/111/134 en la tabla 0). El
motivo lo dice el propio codigo del verificador: `verify_uni_action_selector.cpp:735-750` **exige**
explicitamente el patron `42/49/48 + indice*23`, y sus callbacks propios (`:125-160`) **omiten** los
prefijos del puente de runtime. Es decir, el mismo construye la comparacion sin pasar por
`uni_manual.cpp`, asi que ninguna edicion de ese fichero puede mover esa salida.

Dos razones mas para retirarlo:

1. `callback_sp + 4u` **solo** esta acreditado como el `count` en la llamada del selector a
   `0x8C0A4470`; **no** esta acreditado como `count` para `0x8C0A36EA`. Usarlo ahi es extrapolar.
2. El prefijo que yo anadia trasladaba el coste del **bucle del selector** a un **callback distinto**,
   que es justo lo que el patron de 23 ciclos describe del lado SH-4, no un defecto de ese puente.

**Lo que si queda del hallazgo**: el patron `base + 23*indice` es real y esta medido -lo aplica el
verificador al comparar SH-4 contra el camino C-, y dice que **al camino C le faltan esos 23 ciclos por
candidato recorrido**. Lo que **no** esta establecido es **donde** hay que cobrarlos: puede ser el
camino que el verificador usa (su propio C) o el puente, y para decidirlo hay que instrumentar el puente
real (que si es el que ejecuta el juego) y medir, no trasladar la cuenta de un callback a otro.

Estado: edicion retirada, fichero identico al original; el punto sigue abierto y ahora con la pregunta
bien planteada -donde cobrar, no cuanto-.

## Correccion: el selector de grupo SI es valido; la corrida murio a media escritura

La nota anterior concluyo que `KOFXI_C_FUNCS=uni_transcribed_input` no era un selector valido. **Es
falso.** `recomp/devices/uni_manual.cpp:1413` lo reconoce explicitamente -`named(requested,
"uni_transcribed_input")`- y lo anuncia por stderr como *transcribed input batch*.

Lo que paso es que **la corrida fallo a media escritura**: su stderr termina con `Error: Unterminated
string starting at: line 1 column 116`, es decir el registro quedo truncado. Las dos corridas dieron
rc=1, y 0 lineas solo demuestra que esa ejecucion no llego a cerrar el fichero, no que el grupo no
exista. **La comparacion por grupo sigue siendo viable** y hay que repetirla con espacio libre antes de
descartarla.
