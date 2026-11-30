# Historial de investigación previo al cierre de F3 (2026-10-10)

Este documento conserva el registro detallado del plan antes de acotar y cerrar
el hito piloto. Sus casillas y estados son una instantánea histórica, no el
estado actual del plan. El estado de aceptación vigente está en
[`plan-maestro-decomp-port.md`](../../plans/plan-maestro-decomp-port.md), sección
F3; el cierre y las limitaciones están en
[`f3-closure-2026-10-10.md`](f3-closure-2026-10-10.md).

### F3. Una acción de combate completa, ejecutada con C recuperado

- [x] Establecer una triada reproducible de Ash 88 contra Kim con el mismo
  binario, UNI, acción y estado inicial: fallo (sin pareja aceptada), impacto
  y bloqueo; validar vida/stun/guardia y conservar PCs de contacto y stores.
  Evidencia: `docs/research/animation/ash-88-contact-controlled-trials-2026-10-01.json`.
- [x] Repetir el impacto de Ash 88 contra un segundo defensor. Oswald recibe
  la misma caja y los mismos campos Sec3 observados; vida acumulada −4 frente
  a −3 contra Kim, con stun previo a aplicación −6 en ambos casos. Evidencia:
  `ash-88-receiver-map-2026-10-01.json`.
- [x] Repetir la triada de Ash 88 contra Oswald, con el mismo binario y UNI:
  whiff sin pareja aceptada ni stores de contadores; hit con vida −4 y stun
  −6; block con guardia −4. Evidencia: `docs/research/runtime/ash-88-contact-oswald-{hit,block,whiff}-2026-10-09.json`.
- [ ] Cubrir variantes adicionales que alteren las condiciones de contacto.
  Avance: Ash B (acción 94) conecta contra Oswald saltando y también bloquea
  contra su guardia agachada. En ambos casos SH-4 y la cadena C aceptan la misma
  pareja y conservan efectos, campos visibles y RAM de actor durante 180 frames.
  Se añade throw C de Ash (acción 176) contra Oswald: tras el input programado,
  ambas corridas SH-4/C conservan reacción y daño −16; los eventos y la RAM de
  los dos actores coinciden en 180/180 frames. Esto suma cobertura de throws,
  pero no cierra el item: siguen pendientes proyectiles, command grab, otras
  alturas/guardias y excepciones de contacto. Ver
  `docs/research/runtime/ash-throw-c-contact-manual-c-validation-2026-10-09.md`.
  Los casos aéreo y guardia agachada están documentados en
  `docs/research/runtime/ash-b-air-contact-manual-c-validation-2026-10-09.md`
  y `docs/research/runtime/ash-b-crouch-block-manual-c-validation-2026-10-09.md`.
  La run Arcade contiene acciones 189/192 de Ash y una ruta exitosa de Shen
  reportada por el jugador: command grab de dos hits seguido de supercancel a
  236236A. El replay enriquecido confirma daño de Terry 9+7 durante Ash 189 y
  un follow-up sin daño mientras Terry seguía en acción 322. En Shen registra
  acción 177 con caja de agarre activa (frame 22012), seguida de 290/122/363 y
  pérdida de vida de Adel en 22075 y pérdida de vida de Shen en 22166; la
  captura no separa por sí sola los dos impactos del agarre del daño del super.
  Los intentos Ash 192 y Shen 206/207 siguen siendo casos sin contacto. Falta reproducir proyectil y ruta
  de Shen contra SH-4/C con escena inicial común e instrumentación de contacto;
  no hace falta otra grabación natural. Evidencia y ventanas: `docs/research/runtime/f3-arcade-specials-grabs-2026-10-10.md`.
- [x] Recuperar y comparar en C la selección cercana/lejana y sus
  dependencias: máscara, umbral, distancia, lado/contexto del rival y fallback
  observado. El comparador de resolvers pasa 17.802.599 comparaciones en ROM;
  evidencia y límites en `docs/decomp/kofxi/uni.md`, sección «Selección
  cercana/lejana».
- [ ] Cerrar input → selección de acción, incluida elección cercana/lejana,
  orientación, estado previo y restricciones que se observen. Avance parcial:
  el dispatcher `0x8C0A4410` ya compara retorno y RAM con SH-4 en sus tres
  ramas de tabla y 20 combinaciones snapshot/luchador, con retorno y registros
  r0-r14/PR/SP comparados; los candidatos 19 y 20
  (`0x8C07794C`/`0x8C07799C`, campos +F2/+F4 y gate +494) están recuperados
  en C y pasan 400 casos de borde combinados. Los wrappers `0x8C077A44` y
  `0x8C077A9C` (rechazan cuando `actor+0x49C & 0x08000100` es distinto de cero;
  si no, llaman a los callbacks guest `0x8C080D84`/`0x8C080D10`) pasan 48
  comparaciones aisladas y, juntos, 120 muestras de integración con 576/563
  entradas. El candidato `0x8C0779EC` (gate +49C, callback guest `0x8C080A6C`)
  pasa 66 comparaciones aisladas y otras 120 muestras integrado con 567 entradas.
  El candidato `0x8C077BFC` (índice 8 de la tabla 21, callback guest
  `0x8C080CD0`) pasa 88 comparaciones aisladas y otras 120 muestras integrado
  con 556 entradas.
  El candidato `0x8C077C4E` (índice 9, callback guest `0x8C080842`) pasa 110
  comparaciones aisladas y otras 120 muestras integrado con 562 entradas;
  también replica las escrituras condicionales a +F6 y +57D, cuyos significados
  aún no se han establecido.
  El candidato `0x8C077D82` (índice 13, callback guest `0x8C080DD0`) pasa 22
  comparaciones aisladas y otras 120 muestras integrado con 556 entradas.
  El candidato `0x8C077D12` (índice 12, callback guest `0x8C080034`) requiere
  bit 0 de +494 limpio; pasa 44 casos aislados con ambos gates forzados y 120
  muestras integradas con 556 entradas tras corregir la polaridad inicial.
  El candidato `0x8C077CB6` (índice 10, callback guest `0x8C07FFD8`) pasa 22
  comparaciones aisladas y 120 muestras integradas con 562 entradas.
  Se recuperó además el helper `0x8C077B92`, que resuelve el estado por
  `actor+0xDC`, compara `actor+0xEC` con `0x4E` y examina los flags bajos de
  `resolved_state+0x16`. Once snapshots pasan retorno, registros, RAM, SP/PR y
  sus cuatro costes de rama (21/29/34/35 ciclos). Corrección de auditoría:
  B92 no es una entrada de la tabla de 21; en la captura de Ash/Gato el índice
  7 apunta a `0x8C077AF4`, y se retiró la prueba que lo sustituía artificialmente
  allí. En una pelea de 180 frames con selector y B92 C activos, se registran
  680/668 entradas respectivamente. La repetición con RAM/ciclos por frame
  encuentra estado visible/eventos de escenario iguales y los 0x600 bytes de
  ambos actores iguales en 180/180 frames. Difieren 169/180 muestras de ciclos
  (−78.866…−11.197); el comparador marca estado de juego `pass`, pero
  `timing_status=different` y `strict_equivalent=false`. La sonda de PR
  atribuye las 668 entradas a `0x8C077B0A` (retorno `0x8C077B0E`), dentro de
  `0x8C077AF4`, candidato 5 de la tabla de ocho entradas. Queda cerrar la
  equivalencia temporal. Evidencia de estado:
  `docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md` y
  `artifacts/versus/f3-b92-action91-comparison-v3-2026-10-09.json`; evidencia
  del caller: `artifacts/versus/f3-b92-caller-ash-gato-2026-10-09/calls.ndjson`.
  Una repetición base/C con la sonda de caller incorporada al mismo build
  (`8c5fb863…`) y flash idéntica vuelve a mostrar el mismo resultado: RAM por
  actor y frame igual en 180/180, ciclos distintos en 169/180 (−78.866…−11.197),
  con igualdad en frames 58, 87–95 y 126. Comparación:
  `artifacts/versus/f3-b92-timing-comparison-samebuild-2026-10-09.json`.
  Se añadió captura optativa de PC, PR, SR, R0–R15, ciclos y `next_event` a
  cada muestra. La corrida base de la matriz de 200 frames guardó 200 contextos
  CPU; se interrumpió la repetición candidata antes del primer frame muestreado,
  por lo que aún no existe comparación con esta instrumentación. Estado y
  siguiente paso: `docs/research/runtime/f3-cpu-context-capture-progress-2026-10-09.md`.
  El candidato `0x8C078768` (índice 14) pasa en cuatro capturas completas con
  sus tres puertas probadas abiertas/cerradas y ambos caminos 37/38; retorno,
  registros, RAM y costes por ruta (14 y 37–39 ciclos según la ruta de callbacks)
  coinciden con SH-4. Su integración
  acumulativa se alcanza 738 veces y pasa 200 muestras visibles/eventos y RAM
  de ambos luchadores en cada frame; el delta de ciclo muestreado varía de
  −297 a +308. Reporte: `artifacts/versus/f3-candidate-078768-comparison-2026-10-09.json`.
  El puente anidado de callbacks ahora conserva los argumentos reales de
  registros r0-r3 para los wrappers C4E/D12 y la familia con gate +49C; la
  corrida conjunta actualizada de selector, diez predicados de acción y cuatro
  helpers de daño pasa 120 frames, sin divergencia de eventos ni RAM de ambos
  luchadores. Evidencia:
  `artifacts/versus/f3-action-register-bridge-comparison-2026-10-09.json`.
  El alcance de ese pase es limitado: una nueva secuencia de 200 frames con
  movimiento, salto y ataques encuentra diferencias transitorias de posición
  en los frames 76, 77 y 148. El mismo resultado aparece con sólo el dispatcher
  C y con dispatcher más diez hojas C, mientras los eventos y una captura de
  RAM de actores en frame 80 coinciden; por tanto no se puede afirmar aún
  equivalencia integrada bajo input variado. Comparación y corridas:
  `artifacts/versus/f3-input-matrix-comparison-2026-10-09.json`,
  `artifacts/versus/f3-input-matrix-action-only-comparison-2026-10-09.json`,
  `artifacts/versus/f3-input-matrix-selector-only-comparison-2026-10-09.json`.
  Una nueva reproducción con RAM de actor por frame identificó una pérdida de
  ciclos en el bridge: callbacks guest ejecutados con `Ctx` copiado no
  devolvían su contador al scheduler. Propagarlo elimina las diferencias
  visibles de frames 77–81 y 96–97; el contacto/daño coincide en la muestra del
  frame 81. Aún quedan diferencias de posición en frames 88–93 y RAM interna en
  26 muestras, con ciclos divergentes tras el contacto. Evidencia:
  `artifacts/versus/f3-selector-cycle-propagation-comparison-2026-10-09.json`.
  Esa reproducción intermedia quedó superada al medir y aplicar el coste SH-4
  omitido por rama en las diez hojas input-command y +F2/+F4. El verificador
  confirma los costes en 20 snapshots (400 casos +F2/+F4 y 360 gates). En una
  nueva corrida completa de 200 frames con los cuatro helpers de combate C, no
  hay diferencias visibles en acción, posición, vida, stun o guardia; siguen
  pendientes bytes internos distintos en seis muestras y ciclos no idénticos.
  Reporte: `artifacts/versus/f3-action-leaf-cycle-cost-integration-2026-10-09.json`.
  Una repetición con la matriz exacta de inputs, el mismo binario base/candidato
  (`76472ad1…`) y RAM por frame reduce las diferencias a cuatro muestras de
  Kim: `+0x4B2/+0x4CE` en frames 60 y 73, `+0x57D` en frame 88 y `+0x4B2` en
  frame 93. Ash coincide en 200/200 muestras, los eventos observables y todos
  los campos visibles coinciden en 200 frames; SH-4 registra los stores de
  `+0x4B2/+0x4CE` en `0x8C077390`/`0x8C077916`. `+0x57D` se decrementa en
  SH-4 por `0x8C0AC1A8`; base ve 2 y candidata 1 en frame 88, y ambas 0 en
  frame 89, evidencia de fase de muestreo transitoria. Los ciclos siguen sin
  equivalencia (delta −78.896…+91).
  Evidencia: `artifacts/versus/f3-action-trace-matrix-comparison-2026-10-09.json`
  y los directorios `f3-action-trace-matrix-{base,candidate}-2026-10-09/`.
  Se midió además el coste del bucle del dispatcher en las tres tablas: el
  diferencial es `42/49/48 + 23 × último índice`, más 8 ciclos al agotar la
  tabla. El verificador fuerza cada índice y valida retorno, registros, RAM y
  este coste en cuatro capturas completas. El override C ahora suma ese
  diferencial junto con los ciclos de sus callbacks guest. En la matriz de 200
  frames, los eventos y campos visibles siguen coincidiendo, Ash coincide en
  sus 200 capturas de RAM y Kim conserva una diferencia interna de un byte en
  `+0x4B2` en frame 60; el delta muestreado de ciclos aún abarca
  −78.896…+76. Esto valida el coste local del dispatcher, pero no cierra la
  equivalencia temporal integrada. Evidencia:
  `artifacts/versus/f3-selector-cycle-cost-comparison-2026-10-09.json`.
  El diferencial aislado ampliado sí pasa con 20 snapshots reales de ambos
  luchadores (23 comparaciones del dispatcher, 400 casos +F2/+F4 y 360 casos
  de ocho hojas input-command). El verificador ahora incluye r0-r14, PR y SP:
  encontró y corrigió el estado de r1-r3 en la salida sin selección. Restaurar
  PR/SP en los handlers C tampoco elimina los tres desvíos de la integración de
  200 frames; el origen sigue abierto y requiere inspeccionar el estado de
  salida del callback que gana en los frames divergentes.
  Repetición completa con contexto CPU y un baseline rehecho con el mismo
  ejecutable (`49cd19ff…`): los eventos y los 0x600 bytes de ambos luchadores
  coinciden en 200/200 frames; las diferencias internas previas de Kim no
  reaparecen en este build. Los ciclos muestreados difieren entre −309 y
  +91.497 y el contexto PC/PR/registros difiere al cierre de los 200 frames,
  sin divergencia de RAM de actor. Esto cierra esa matriz de gameplay para el
  build medido, pero no la equivalencia temporal ni las rutas no ejercitadas.
  Reporte: `docs/research/runtime/f3-cpu-context-current-build-comparison-2026-10-09.md`.
  Esta pareja corregida reemplaza las integraciones previas, que tenían
  invertida la polaridad del gate. El dispatcher
  pasa 31 comparaciones de selector entre 20 snapshots, junto con 400 casos
  +F2/+F4 y 360 casos de ocho hojas input-command. Una traza por llamada real
  sobre la matriz de inputs de 200 frames registra 360 entradas al dispatcher
  en 183 frames: 322 selecciones de tabla de 21, 38 de tabla de 6 y ninguna de
  tabla de 8. Las 40 escrituras observadas sobre `actor+0x48C` no activan el
  gate `0x20000`; el escritor frecuente `0x8C06F114` conserva `0x80800001`.
  Esto descarta flags transitorios dentro de esa matriz, pero no prueba que la
  tabla de ocho sea inalcanzable en otros estados. El candidato `0x8C077AF4`
  (índice 5 de esa tabla) ya está recuperado: conserva sus dos llamadas al
  helper de estado y devuelve `0x94` en el caso aceptado. Una prueba forzada
  pone cinco entradas previas en el candidato F2, alcanza el índice 5 y compara
  retorno, registros y RAM con SH-4 en cuatro capturas completas. Su coste
  medido es 78 ciclos en los casos aislados. Aún falta activar naturalmente el
  gate y cubrir las otras entradas/rutas del selector de ocho. Los predicados C pasan juntos en una escena
  integrada de 120 frames. Los demás predicados y la matriz amplia de input real
  siguen pendientes. En esa escena, el override también
  pasa junto a los cuatro helpers de daño: muestras, eventos disponibles y
  RAM de ambos luchadores coinciden. Evidencia:
  `docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md` y
  `artifacts/versus/f3-action-input-wrappers-fixed-comparison-2026-10-09.json` y
  `artifacts/versus/f3-action-candidate-9ec-comparison-2026-10-09.json` y
  `artifacts/versus/f3-action-candidate-bfc-comparison-2026-10-09.json` y
  `artifacts/versus/f3-action-candidate-c4e-comparison-2026-10-09.json` y
  `artifacts/versus/f3-action-candidate-d82-comparison-2026-10-09.json` y
  `artifacts/versus/f3-action-candidate-d12-fixed-comparison-2026-10-09.json` y
  `artifacts/versus/f3-action-candidate-cb6-comparison-2026-10-09.json`.
- [x] Seguir la caja de Ash 88 desde Sec10 hasta el callback, la pareja
  aceptada y los stores de acumuladores de vida/stun/guardia para hit y block;
  el whiff no encola ni escribe contadores. Evidencia:
  `docs/research/runtime/ash-88-contact-oswald-{hit,block,whiff}-2026-10-09.json`.
- [ ] Recuperar fórmulas, tablas, multiplicadores, redondeos y condiciones;
  no nombrar un campo como daño universal por una correlación en Ash. Avance:
  en Ash B/Oswald, hit conectado de pie y en el aire comparte los resultados
  observados de Sec3 (campos 2/6/15); bloqueo de pie y agachado comparte los
  campos 8/9 y stores de guardia. Son observaciones de esas cuatro condiciones,
  no nombres ni reglas universales.
- [x] Recuperar en C el helper de parámetros `0x8C0A500C`: selector de campo
  por categoría y escalas por flags; el bucle de bits ascendente con
  truncamiento firmado de 16 bits en cada escala se confirmó desde el cuerpo
  guest. 126 casos aislados sobre un snapshot vivo no nulo comparan retorno y
  RAM con SH-4. La integración Ash B/Kim corregida pasa 180 frames, eventos y
  ambas RAM de luchador. Evidencia y límites:
  `docs/research/runtime/ash-88-scaled-parameter-manual-c-2026-10-09.md` y
  `artifacts/versus/f3-ash-b-kim-recheck-comparison-2026-10-09.json`.
- [x] Recuperar en C la escala por receptor `0x8C0A522C`, incluido el lookup
  de clase y su retorno float FR0; 64 variantes del snapshot real comparan
  FR0 bit a bit y RAM con SH-4. Activada en la misma partida junto a los tres
  overrides C previos, conserva estado y resultado visible. Evidencia y
  límites: `docs/research/runtime/ash-88-receiver-scale-manual-c-2026-10-09.md`.
- [x] Recuperar en C el factor por bucket de daño `0x8C0A52CA`: lee tres
  pares umbral/escala y el selector de clase/grupo del receptor. Dieciséis
  selectores capturados y 416 casos sintéticos de umbral (dos tablas × 16
  filas/grupos × 13 valores de entrada) comparan FR0 bit a bit y RAM frente al
  SH-4; en el hit Ash 88, cinco overrides C conservan eventos, RAM de
  luchadores y contadores en 119 muestras. Ciclos, PCs e instrumentación
  asociada a instrucciones omitidas se registran por separado. Evidencia:
  `docs/research/runtime/ash-88-damage-bucket-manual-c-2026-10-09.md`.
- [x] Implementar en C el calculador superior `0x8C0A5378` y activarlo junto
  con la cadena previa durante el hit reproducible. El comparador integrado
  pasa 120 muestras; vida, stun y dos regiones RAM de luchadores coinciden.
  El diferencial SH-4/C ampliado pasa 458 casos reconstruidos desde una entrada
  real: 19 patrones de flags × seis categorías × cuatro estados RNG, lane
  alterno y bit de retorno forzado. La corrida no captura eventos UNI de
  contacto ni otras tablas/personajes. Evidencia:
  `docs/research/runtime/ash-88-damage-compute-static-2026-10-09.md` y
  `docs/research/runtime/ash-88-damage-compute-manual-c-2026-10-09.json`.
- [ ] Ampliar la validación de daño a otras acciones y receptores. Primer caso
  adicional: Ash con input B selecciona acción 94, contacta a Oswald y produce
  vida −12/stun −14. Con el selector, el predicado `0x8C077D12` y el calculador
  C activos, los 180 frames de campos visibles y 360 capturas de RAM de actor
  coinciden; delta de ciclos −80.703…+338, así que esto aún no prueba
  equivalencia temporal ni una fórmula universal. Terry, con el mismo input B,
  también selecciona acción 94; contra Oswald produce vida −13/stun −14. La
  misma ruta C coincide en campos visibles y 360 capturas de RAM; ciclos
  −80.427…+21. En Sec3 registro 12, el campo 2 observado varía 12→13 entre
  Ash/Terry, mientras el campo 6 vale 14 para ambos. Evidencia:
  `docs/research/runtime/ash-b-action-manual-c-validation-2026-10-09.md` y
  `docs/research/runtime/terry-b-action-manual-c-validation-2026-10-09.md`.
  Una tercera condición conecta la misma acción contra Oswald en el aire con
  los mismos cambios −12 vida/−14 stun; ello no cierra otras acciones ni
  excepciones de receptores. Evidencia:
  `docs/research/runtime/ash-b-air-contact-manual-c-validation-2026-10-09.md`.
  Contra Kim, Ash B/acción 94 da −11 vida/−14 stun con los mismos valores
  observados de Sec3 2/6/15 (12/14/24) y status/C equivalentes en 180 frames;
  esto muestra que el receptor cambia el resultado, pero la causa exacta sigue
  abierta. Evidencia:
  `docs/research/runtime/ash-b-kim-manual-c-validation-2026-10-09.md`.
  Otro escenario reproducible con Gato selecciona Ash action 91, no action 94:
  conecta con −7 vida y stun 112→103→104; los contadores visibles coinciden
  con C. La comparación estricta aún difiere en contexto de llamada, hitbox,
  RAM de actores y ciclos, por lo que solo amplía la cobertura observada y no
  prueba equivalencia interna ni temporal. Evidencia:
  `docs/research/runtime/ash-action91-gato-manual-c-validation-2026-10-09.md`.
- [x] Fijar triadas comparables de whiff/hit/block desde estados comunes para
  Kim y Oswald; añadir dos defensores y confirmar sus caminos. Las variantes
  adicionales que alteren el contacto siguen pendientes.
- [ ] Crear adaptadores de llamadas entre runtime traducido y C manual:
  argumentos, pila, registros vivos, FPU, retorno y puntos de interrupción.
- [x] Añadir selección de implementación C por función (`KOFXI_C_FUNCS`) para
  diagnóstico. El comparador valida ejecuciones separadas desde la misma
  partida inicial y registra la primera diferencia de ciclos/PC; el selector
  probado es una función de lectura sin efectos en dispositivos. Evidencia:
  `docs/research/runtime/ash-88-manual-c-selector-2026-10-09.json`.
- [x] Recuperar en C el registro de la pareja de contacto (`0x8C0B4C86`) y
  activarlo en una partida real. El diferencial de RAM capturada pasa dos
  variantes de cola; en hit, 119 muestras, eventos visibles, bloques RAM de
  ambos luchadores y contadores coinciden con la base. El evento de store
  asociado al PC original se omite porque C no ejecuta esa instrucción; su
  resultado sí está cubierto por la RAM. Evidencia y límites:
  `docs/research/runtime/ash-88-pair-manual-c-2026-10-09.md`.
- [x] Ejecutar juntos los overrides C del selector cercano/lejos y del
  registrador de contacto en el mismo hit. Estado, eventos visibles, RAM de
  luchadores y contadores pasan frente a la base; se registran aparte ciclos,
  PCs e instrumentación omitida. Evidencia:
  `docs/research/runtime/ash-88-two-function-manual-c-2026-10-09.json`.
- [x] Repetir ambos overrides C en la triada whiff/hit/block. En whiff el
  selector corre en C, la función de cola no se invoca y no hay contadores;
  hit y block conservan sus resultados esperados. Evidencia:
  `docs/research/runtime/ash-88-two-function-manual-c-triad-2026-10-09.md`.
- [ ] Activar el C para la cadena piloto y comparar eventos y estado por frame
  contra la ejecución de referencia. Capturar la primera divergencia. Avance
  2026-10-09: Ash B contra Oswald bloqueado conserva los cinco campos visibles
  durante 180 frames, 360 snapshots RAM de actor y stores de guardia; el
  comparador estricto aún falla por contexto de registros del observador de
  lectura y ciclos distintos. Ver
  `docs/research/runtime/ash-b-block-manual-c-validation-2026-10-09.md`.
- [ ] Mantener el corpus anterior como regresión al integrar cada función.

Salida: una acción real termina en el juego usando la cadena C recuperada,
con igual resultado observable en fallo, impacto y bloqueo. Análisis aislado
y capturas visuales por sí solos no cumplen este hito.
