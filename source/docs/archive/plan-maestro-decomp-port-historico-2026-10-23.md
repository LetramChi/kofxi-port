# Histórico del plan maestro — corte previo a la consolidación del 24-oct-2026

> **Documento histórico, no orden de trabajo vigente.** Conserva el plan
> anterior, sus checklists y actualizaciones hasta el 23 de octubre, incluidos
> estados que quedaron superados. La fuente rectora es el
> [plan maestro consolidado](../plans/plan-maestro-decomp-port.md).
> No interpretar sus siguientes pasos ni cifras como estado actual. Se mantiene
> archivado desde el 2026-11-02; los enlaces se han adaptado a su nueva ubicación.

Fecha: 2026-10-08. Base revisada: `2c51294`.
Estado: plan de ejecución; las tareas pendientes no se consideran realizadas.

Actualización posterior 23-oct: extras UNI 1–7 y C/D aceptados opt-in y compuestos;
Ghidra 12.1.4 mide los 29 destinos de las dos tablas. Corte actual: 3753 direcciones, 3750
tamaños conocidos, 311 cuerpos C, 212 comparados y nueve aceptaciones explícitas
por corpus. Quedan tres tamaños y la reconciliación de unión/alcanzabilidad
globales, además de EQ-01 y fullspeed. Ver [estado operativo consolidado](../plans/plan-cpu-fidelidad-fullspeed-windows.md).

El 6 y su auxiliar tienen contrato vivo ABI/IRQ y retornos no locales probados.
El 6 tiene aceptación explícita en replay; su auxiliar no tiene un contador ni
aceptación independiente indexada. Estos dos cuerpos están incluidos en las
cifras C/comparadas. Sigue abierta la diferencia de calendario de polls entre
intérprete y recompilador para comparación independiente.

Extras 8/9/A/B/F tienen contratos dirigidos de registros/memoria/IRQ sin
aceptación runtime. C/D pasan replay individual y compuesto; D conserva FPU
y stores de pareja según SZ, con 3072 casos de status/memoria y 4608 IRQ.
E/helper siguen pendientes de FPU y lecturas rápidas.
[C/D y límites](../research/runtime/uni-aux-c-d-integration-2026-10-23.md).

### Cortes anteriores

Corte operativo 23-oct: extras UNI 1/4/5 con aceptación opt-in y prueba conjunta
en el corpus Duck/Gato; no se generaliza a todas las ramas ni a CPU independiente.
Se reconciliaron cinco entradas de tabla que faltaban: inventario actual de
3746 direcciones, 3737 tamaños conocidos, 299 con C y 200 comparadas. Tres tienen
aceptación por corpus explícita; faltan 9 tamaños y la auditoría del resto de
integraciones. Siguiente cuerpo de extras: nibble 3. Fullspeed, EQ-01 y las fases
de plataforma siguen pendientes. Ver [nibble 4 y evidencia](../research/runtime/uni-nibble4-integration-2026-10-23.md).

Este documento organiza el camino completo pedido por el usuario. Rige el orden
de trabajo futuro; los planes anteriores conservan sus decisiones técnicas y su
evidencia histórica. Si una decisión técnica debe cambiar, registrar el motivo,
la evidencia y su impacto antes de modificar los módulos afectados.

Estado consolidado de todas las fases y próximos pasos: [corte del 10 de octubre](estado-plan-2026-10-10.md).

Prioridad confirmada el 22 de octubre: validar fidelidad de CPU/estado y medir
velocidad original antes de mejoras visuales del renderer. La sesión manual de
Windows ya tiene [replay determinista de 3651 frames](../research/runtime/manual-replay-cpu-baseline-2026-10-22.md)
y sirve como corpus de regresión; no cierra equivalencia global de SH-4 ni EQ-01.
No se necesitan más pruebas manuales de Duck/Gato para reproducir ese recorrido.
Orden operativo: [fidelidad CPU y fullspeed en Windows](../plans/plan-cpu-fidelidad-fullspeed-windows.md).

Avance de ese bloque: caché del planificador y ruta común de memoria contrastadas
con controles; el corpus headless queda en 0,95–1,01×, con variación pendiente
de explicar. [Evidencia actual](../research/runtime/write32-performance-windows-2026-10-22.md).
Esto no cierra EQ-01, plazos por frame, ventana ni recuperación completa de UNI.

Estudio operativo del 18 de octubre: [validación contra el original y recuperación
integrada](../plans/plan-validacion-original-y-recuperacion.md), con [decisiones revisables](../plans/decisiones-validacion-original.md).
Prepara el siguiente recorrido de aceptación; no declara cerradas las fases anteriores.

## 1. Meta y alcance

Obtener un KOF XI Atomiswave fiel al original, con lógica recuperada en código
legible, verificable y mantenible, y ejecutables para las plataformas objetivo.
El alcance funcional inicial es la edición Atomiswave y sus recursos existentes.
La versión PS2 sigue siendo una segunda fuente de análisis; sus diferencias
deben identificarse antes de trasladar conclusiones al original SH-4.

Plataformas asumidas a partir del plan del repo: Linux, Windows, macOS, Switch
y PS4. Orden propuesto de entregas: escritorio primero; consolas después de
comprobar toolchain, dispositivos de prueba y backend disponible. La viabilidad
de cada destino se mide: los supuestos antiguos sobre SDK, gráficos y despliegue
se revisan al empezar su prueba de plataforma.

Dos hitos de producto distinguen el avance:

| Hito | Qué debe existir |
|---|---|
| Port funcional intermedio | Juego completo en el alcance acordado, compilación estática, fidelidad comprobada, sin fallback SH-4 en el corpus de aceptación. Puede conservar traducción automática pendiente de recuperación manual. |
| Meta de código mantenible | Lógica del juego necesaria para ese alcance recuperada y documentada, integrada en el ejecutable, sin depender de traducción automática de esa lógica. Servicios de plataforma y bibliotecas reutilizadas tienen contratos, versiones y pruebas. |

Para declarar la meta completa, ambos hitos deben estar cerrados y cada
plataforma comprometida debe haber pasado la aceptación en hardware real.
Una plataforma sin equipo o backend probado queda explícitamente pendiente.
El código excluido del alcance necesita una justificación de alcanzabilidad
o de función; no basta con que una sesión de juego no lo haya ejecutado.

## 2. Base comprobada y deuda inicial

La [revisión del merge](../reports/merge-uni-2026-10-08.md) contiene las
correcciones y límites. En esa revisión se compiló también `kofxi_boot`.

| Elemento | Base disponible |
|---|---|
| Recompilado | Ejecución documentada hasta combate/KO; launcher versus y capturas aisladas. |
| C manual | Arranque, utilidades, cartucho, interrupciones, parte de gráficos, animación y combate. |
| Sec10 | 13 handlers de registros recuperados; cadena completa comprobada en casos de Ash. |
| Sec4 | A001/A028 y auxiliares; intérprete principal analizado, pendiente de C. |
| Pruebas del merge | 9/9 decompilación; 46/46 dispositivos; 38.400 comparaciones con fixture; 508 casos de animación. |
| Portabilidad | Direcciones guest de 32 bits, HAL y despacho estático existentes. |

Pendientes inmediatos: estadísticas desfasadas, fixtures incompletos, callbacks
nuevos sin integrar en la cadena, dependencias de Sec4 sin cerrar, sustitución
del C manual en la ejecución jugable y validación de partidas completas.
Los números de pruebas anteriores son una referencia de regresión, no una
medida de cobertura total.

## 3. Arquitectura de destino y transición

```text
Recursos originales ──> carga y formatos ──> lógica C del juego
                                              │
                            memoria y despacho tipados
                                              │
                              servicios de plataforma
                                              │
                   gráficos / audio / entrada / archivos / reloj
                                              │
                              backend de cada destino

Durante la recuperación:
C manual <── adaptador ABI y estado ──> código traducido / SH-4 de referencia
```

- Mantener C99 para el núcleo recuperado y C++ donde ya lo requiere el runtime.
- Conservar la representación guest mientras permita verificar el código.
  Introducir campos, estructuras y accesores con evidencia de layout.
- Mantener una implementación de referencia fiel; cada refactor semántico
  debe volver a pasar la comparación. Documentar los bugs originales.
- Usar despacho estático y adaptadores de ABI explícitos. El replay del arnés
  es una herramienta de investigación, no una dependencia del producto final.
- Aprovechar gráficos, audio y dispositivos existentes mediante adaptadores.
  Decidir por subsistema cómo convergen `decomp/hal/` y `recomp/devices/`;
  evitar implementar dos veces el mismo servicio sin una razón documentada.
- Mantener el submódulo fijado. Cambios de integración en `recomp/patches/` y
  actualizaciones del pin acompañadas de regresiones. No editar el vendor a mano.

## 4. Fases y dependencias

| Fase | Resultado | Requisito para cerrarla |
|---|---|---|
| F0 | Inventario y línea base reproducibles | Estado, denominadores y recetas reconciliados. |
| F1 | Comparador y fixtures fiables | Distingue PASS, fallo, omitido y dominio no cubierto; detecta divergencias sembradas. |
| F2 | Sec10/Sec4 suficientes para el primer recorrido | Animación e intérprete del caso elegido comparados, con dependencias explícitas. |
| F3 | Primera cadena de combate integrada en C | Entrada → acción → contacto → efectos equivalente dentro del juego. |
| F4 | Núcleo completo de gameplay recuperado | Mecánicas y personajes cubiertos por clases de comportamiento y excepciones. |
| F5 | Juego completo y servicios consolidados | Flujo de inicio a final, persistencia, presentación y entrada aceptados. |
| F6 | Cierre del código necesario y eliminación de fallback | Inventario sin dependencias guest pendientes dentro del alcance. |
| F7 | Desktop portable y mantenible | Mismo corpus aprobado en las arquitecturas y sistemas de escritorio elegidos. |
| F8 | Ports de consola | Backend, rendimiento y aceptación en cada dispositivo real. |
| F9 | Versiones distribuibles y mantenimiento | Instalación reproducible, regresiones y documentación de soporte. |

Camino principal: F0 → F1 → F2 → F3 → F4/F5 → F6 → aceptación F7/F8 → F9.
F4 y F5 pueden alternarse según las dependencias del caso activo. Las pruebas
de viabilidad de F7/F8 empiezan después de F0; su aceptación completa depende
de F6. Una biblioteca que ya compila en otra plataforma no cierra su port.

### F0. Inventario y línea base

- [x] Crear un manifiesto por dirección original, con nombre canónico y aliases,
  tamaño de cuerpo, módulo, firma/ABI, llamadas pendientes y procedencia.
- [x] Separar estados: analizado, C escrito, revisado contra ASM, comparado
  en dominio determinado, integrado en ejecución y aceptado por escenario.
- [x] Incorporar las 15 direcciones adicionales del merge y eliminar dobles
  conteos por wrappers, aliases o funciones agrupadas en una fila.
- [x] Generar el tracker y resumen desde ese manifiesto; conservar las
  anotaciones Ghidra por su mecanismo actual de exportación.
- [x] Recalcular cuerpos de código, alcanzabilidad y candidatos sin convertir
  nombres de funciones ni spans con pools en porcentaje de código recuperado.
- [x] Registrar hashes del binario y recursos, SHA del repo y submódulo,
  compilador, opciones, seeds, flash inicial, inputs y resultados esperados.
- [x] Preparar corpus base: arranque, attract, selección, versus, hit/block/whiff,
  KO y transiciones conocidas. Registrar lo que falta capturar.
- [x] Hacer reproducible la preparación de ROM y build desde un checkout nuevo,
  con datos locales explícitos y sin depender de rutas de sesiones antiguas.

Áreas: `docs/decomp/`, `scripts/kofxi/`, `scripts/setup_romset.py`, CMake y Makefile.
Salida: inventario único y receta que otra instalación pueda repetir.

### F1. Fiabilidad del laboratorio

- [x] Validar direcciones, longitudes, overflow y límites antes de copiar un
  fixture. Rechazar truncados, duplicados contradictorios y formatos inválidos.
- [x] Asociar cada mapping a su intervalo de validez; seleccionar actor,
  secciones y referencias del mismo instante. Guardar hashes y procedencia.
- [x] Registrar qué referencias externas no contiene el fixture. Un actor con
  sus secciones no equivale a un snapshot completo del sistema.
- [x] Aislar cada caso: RAM externa, pila, FPU, registros observables y estado
  del runtime que la función realmente necesite. No asumir que todos los
  registros no argumentales están a cero ni que r0 es el único resultado.
- [x] Comparar lecturas y escrituras intercaladas, retorno, anchos, valores,
  efectos externos y estado final. Los comparadores actuales tienen coberturas
  distintas; explicitar esos contratos.
- [x] Clasificar casos con MMIO, lecturas con efectos, IRQ o scheduler. Reproducir
  mediante un entorno adecuado o reportar bloqueo; una omisión nunca es PASS.
- [x] Añadir detección de progreso a callees que no retornan: PC repetido,
  registro esperado, evento pendiente y punto donde se debe reanudar.
- [x] Registrar comparadores en un flujo común de pruebas, con dependencia
  explícita de ROM/fixtures. Separar pruebas sintéticas de pruebas con datos.
- [x] Introducir divergencias controladas en retorno, acceso y estado para
  demostrar que el arnés falla. Mantener los casos de regresión relevantes.

Áreas: `recomp/tools/verify_uni_*.cpp`, `scripts/export_uni_fixture.py`,
`recomp/devices/uni_probe.cpp`, recetas de captura y configuración de pruebas.
Salida: ejecutar dos veces un escenario produce el mismo estado lógico;
un estado incompleto o un dispositivo no reproducible queda visible.

### F2. Cerrar la primera cadena de scripts y animación

- [x] Incorporar los 13 handlers Sec10 en el despacho de callees conocidos,
  conservando una implementación por dirección y probando la cadena completa.
- [x] Ampliar casos de `uni_decode_animation`: callbacks, operandos, signos,
  modos, límites de cursores, descriptores, extras y cajas alcanzables. La
  matriz capturada pasó el 2026-10-09 (118,45 s); los límites ensayados y las
  exclusiones están descritos en `f2-sec10-dispatch-2026-10-08.md`.
- [x] Recuperar el intérprete Sec4 `0x8C096074`, empezando por flujo, cursor,
  contexto, retorno empaquetado y finalizadores. ABI inicial ya identificada:
  recibe el contexto elegido por `0x8C0A377A` en r4 y el actor está en `+0x10`;
  las capturas RAM completas de las acciones 88 y 89 terminan en 2.777 y 4.554
  instrucciones respectivamente, sin accesos no mapeados, y coinciden en
  retorno, RAM completa y traza ordenada. Para la acción 89, el ASM hace dos
  lecturas de `actor+0x438` a ambos lados de `0x8C09E974`; el C conserva ambas.
  A029 está levantado parcialmente y sus ocho callees pendientes quedan como
  bridges explícitos en `UniSec4Calls`, no como stubs.
- [x] Resolver los contratos de `0x8C0D0C60`, `0x8C0A3806` y `0x8C079A54`.
  `0x8C079A54` recorre el free-list del allocator y encola el nodo; no espera
  scheduler/IRQ. El forwarding pasó con heap/lista sintéticos válidos. La
  comparación de la cadena piloto usa el snapshot RAM íntegro de 16 MiB, que
  incluye BSS y estado del allocator de la captura.
- [x] Medir la rama aún no cubierta de `uni_interp_resolve_slot`; si no se
  alcanza en el alcance del producto, justificarlo estáticamente y documentar
  el dominio. La ausencia en una captura no demuestra código muerto.
- [x] Inventariar los 157 destinos Sec4 y su cobertura.
- [x] Recuperar primero la cadena del caso piloto; programar los restantes por
  mecánica en F4. La captura de
  `artifacts/uni-decomp/ash-versus/action-writer-close-block` tiene al actor en
  acción 89; el intérprete y los ocho registros observados de anim81 pasan
  comparación contra SH-4. Las ocho entradas Sec10 pasan además los cinco modos
  de registro (48 comparaciones). Los casos restantes del roster se conservan
  para F4.
- [x] Mantener excepciones y dependencias restantes por dirección, sin stubs
  silenciosos en la ejecución del juego. Los ocho callees SH-4 de A029 están
  enumerados en el inventario F2; la comparación los ejecuta mediante el bridge
  explícito al SH-4 original, sin sustituirlos por valores sintéticos.

Salida: el caso de Ash pasa scripts y animación completos con equivalencia
demostrada; se conoce exactamente qué rutas quedan fuera de ese caso.

### F3. Una acción de combate completa, ejecutada con C recuperado

- [x] Seleccionar una acción real desde input con el dispatcher y predicados
  recuperados en C. La entrada B elige acción cercana 94 o lejana 95 según la
  distancia; los overrides que entran durante hit, block y whiff están
  registrados.
- [x] Completar la cadena piloto de Ash B contra Oswald con selector,
  registrador de pareja de contacto y calculador de efecto C. En el hit se
  conserva acción 94 y daño; en block se conserva la guardia; en whiff lejano
  se elige acción 95 y no se generan contacto ni daño. Base y C comparten build,
  seed, flash y 180 frames; los campos de jugador coinciden en 180/180 muestras
  en los tres casos.
- [x] Mantener escenarios repetibles de hit, block y whiff, además de la
  evidencia previa de RAM por luchador. Los artefactos y límites del cierre se
  describen en `docs/research/runtime/f3-closure-2026-10-10.md`.

Salida: una ruta de combate real usa implementaciones C recuperadas desde el
input hasta sus efectos, con resultados observables iguales frente al guest en
whiff, impacto y bloqueo. El cotejo no declara igualdad de ciclos, contexto CPU
ni RAM global. F3 queda cerrado para este piloto; la generalización a más
personajes, acciones y excepciones corresponde a F4.

### F4. Generalizar a todo el gameplay necesario

Orden de lotes orientativo, corregido por las dependencias observadas:

| Lote | Contenido | Evidencia de cierre |
|---|---|---|
| Movimiento y estados | Reposo, caminar, saltar, agacharse, orientación, aterrizaje y transiciones | Secuencias y posiciones equivalentes por frame. |
| Input de combate | Buffers, prioridades, comandos, ventanas y restricciones | Mismos comandos aceptados/rechazados y en el mismo momento lógico. |
| Contacto | Normales, guardia, agarres, impactos aéreos, proyectiles y excepciones | Mismas parejas, condiciones y efectos. |
| Combos y recursos | Cancelaciones, medidores, hitstop/hitstun, escalados, límites y redondeos | Misma evolución de estados y contadores. |
| Equipos | Líder, orden, cambios y mecanismos propios de XI | Reglas equivalentes en situaciones normales y límite. |
| Personajes | Código compartido, scripts y comportamientos especiales de todo el roster AW | Inventario completo y pruebas de cada clase y excepción. |
| IA y partida | Decisiones de CPU, temporizador, derrota, victoria y progresión | Secuencias reproducibles con seed y condiciones fijadas. |

- [ ] Generalizar el selector a las ramas y estados no recorridos por F3,
  incluidos los otros tamaños de tabla y la equivalencia temporal/contexto CPU.
  F3 cubre la ruta B cercana/lejana de Ash; los casos no ejercitados siguen en
  `docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md`.
- [x] Establecer el comportamiento SH-4 de una colisión de proyectiles con
  controles individuales y repetición: Ash 188 contra Iori 191 acepta dos
  contactos recíprocos tipo `0x10` en +88 y neutraliza ambos objetos en +89.
  Los escenarios están en `recomp/scenarios/projectile-*.toml`; evidencia:
  `docs/research/runtime/projectile-clash-ash-iori-2026-10-10.md` y `.json`.
- [x] Comparar los tres escenarios de proyectiles en C-vs-SH-4 con el mismo
  build: parejas y bytes de contacto, status/vida de objetos temporales y
  contadores de jugadores. Los tres casos pasan 180 frames y los 0x600 bytes
  por objeto vivo; los controles entran en el calculador de daño C.
  Se corrigieron las lecturas de orientación del registrador y el coste SH-4
  omitido por `uni_normal_attack_is_far`, que desplazaba una muestra de Shen
  en banca. Los tres casos piloto de F3 también pasan tras la corrección.
  Evidencia: `docs/research/runtime/f4-contact-facing-correction-2026-10-10.md`
  y `f4-projectile-{clash,ash,iori}-far-cycles-2026-10-10.json`.
  El alcance no declara equivalencia CPU, RAM global ni dispositivos.
- [x] Comparar el proyectil de Ash acción 189 en C-vs-SH-4. El escenario
  controlado contra Iori pasa 180 frames con objetos completos y dos contactos;
  vida 112→103→96 y calculador de daño C ejecutado dos veces. Evidencia:
  `docs/research/runtime/f4-ash-strong-projectile-2026-10-10.md` y
  `f4-projectile-ash-strong-manual-c-2026-10-10.json`.
- [x] Aislar el agarre por comando de Shen 206→207 mediante inputs del
  replay reflejados según orientación. Contra Adelheid produce dos contactos
  y dos pérdidas de vida 112→102→92. En Arcade se localizó la secuencia real
  206→207→216 contra Benimaru; la atribución anterior 177/290/122 era otra
  ruta y se corrigió. Evidencia:
  `docs/research/runtime/f4-shen-command-grab-2026-10-10.md` y
  `f4-shen-arcade-command-grab-supercancel-2026-10-10.md`.
- [x] Cerrar el control C-vs-SH-4 del agarre de Shen 206→207 contra Adelheid:
  300 frames, jugadores y todos los 0x600 bytes por objeto vivo, parejas y
  bytes de contacto iguales; calculador de daño C ejecutado dos veces.
  Se corrigieron gates, stack/registros guest y costes de state_94/078768;
  no se ignoraron los bytes inicialmente distintos. Evidencia:
  `f4-input-final-shen-manual-c-2026-10-10.json` y
  `f4-shen-command-grab-2026-10-10.md`. No cubre CPU/RAM global,
  otros receptores, orientaciones ni la cadena con supercancel.
- [x] Reproducir de forma controlada el supercancel 207→216 con inputs normales
  y preparación de recursos, sin editar RAM. El escenario
  `shen-warmup-grab-supercancel-adelheid.toml` ejecuta 206 en +2270,
  207 en +2279 y 216 en +2326; acepta tres contactos y la vida del receptor
  cambia 112→102→91→66. El control inicial de 360 frames no seleccionaba 216.
  La condición exacta de recursos y su coste todavía requieren atribución.
- [x] Cerrar el control C-vs-SH-4 de Shen 206→207→216 contra Adelheid:
  2500 frames, campos de jugadores, registros completos de objetos vivos y
  los tres contactos iguales. Se recuperaron los ciclos omitidos de contacto
  y daño; los bytes distintos no se excluyeron del cotejo.
  Evidencia: `f4-damage-cycles-warmup-manual-c-2026-10-10.json`.
  Los costes de daño pasan 458 variantes aisladas de Ash y otras 458 de Shen;
  no se declara equivalencia de contexto CPU/RAM global ni interrupciones.
- [ ] Atribuir gates y coste exacto de recursos del supercancel, con controles
  de aceptación/rechazo y otras orientaciones/receptores. El cierre anterior
  cubre sólo el escenario con preparación natural documentado en
  `f4-shen-warmup-supercancel-2026-10-10.md`.
  El coste observado es 112 en contexto +0x38/+0x3C. El predicado
  0x8C07E94C exige >=112 en ambos para el descriptor capturado de Shen 216:
  pasan 25 combinaciones aisladas, incluidas 111/112/113. Esto no cierra
  la aceptación de toda la cadena en frames reales, otras orientaciones
  ni equivalencia C del gate. El selector congelado C-vs-SH-4 también pasa
  las 25 combinaciones: resultado, costes pendientes y 0x600 bytes de Shen;
  sus callbacks siguen siendo nativos. Evidencia:
  `f4-shen-resource-gate-boundaries-2026-10-10.json` y
  `f4-shen-resource-selector-boundaries-2026-10-10.json`.
  El lector de recursos 0x8C0A5A50 está recuperado en C y pasa 28 retornos
  diferenciales, incluidos valores que distinguen uint32 y word. Su adaptador
  opcional pasa 28 casos de registros enteros, 17 ciclos y RAM completa
  incluido stack. La primera repetición conserva 2500 frames y todos los
  objetos/contactos. La repetición con entrada instrumentada y todos los
  módulos C también pasa 2500 frames y exige acción 216 y daño C.
  Los otros ocho controles pasan con mismo binario y entrada del lector
  confirmada: `f4-resource-reader-nine-regressions-2026-10-10.json`.
  No acredita el gate integrado.
  Evidencia: `f4-team-resource-reader-c-2026-10-10.json`,
  `f4-team-resource-reader-abi-2026-10-10.json` y
  `f4-resource-reader-runtime-state-2026-10-10.json` y
  `f4-resource-reader-runtime-all-c-2026-10-10.json`.
  El clasificador 0x8C0B6388 también está recuperado: 512 retornos de
  action en el selector/variante de Shen coinciden (207→0x40, 216→0x50).
  Falta cubrir otras variantes. La clasificación de transición C pasa 245
  retornos y el gate con todas sus dependencias C pasa los 25 límites del
  descriptor capturado. Aún no está integrado como override runtime.
  Evidencia: `f4-shen-action-classification-c-2026-10-10.json`,
  `f4-shen-cancel-classification-c-2026-10-10.json` y
  `f4-shen-resource-gate-c-2026-10-10.json`.
  Una ampliación pasa 24.576 retornos del gate: bytes de coste 0..255 por
  separado, modos 0/1/2/255, ambos lados de recursos y límites de signo.
  No cubre orientación física ni contexto/ciclos/runtime. Evidencia:
  `f4-shen-resource-gate-variants-c-2026-10-10.json`.
  El clasificador también pasa 2048 variantes de retorno y ciclos
  (null/normal/fallback/truncado y signo); modelo 145/178/181 ciclos.
  El adaptador pasa los 2048 casos de registros enteros/ciclos y RAM
  completa, y un observador fuerza 12.288 polls con PC/PR/SP/ciclo correctos.
  El override experimental `KOFXI_C_ACTION_CLASSIFICATION=1` conserva los
  frames de llamadas internas y pasa 2500 frames del supercancel natural,
  con 17.331 muestras de objetos y tres contactos. Aún falta ampliar
  comprobar IRQ/cambios de tarea en sus puntos particulares. Los otros
  ocho controles también pasan con entrada C confirmada, con el mismo
  binario: `f4-action-classification-nine-regressions-2026-10-10.json`.
  Evidencia: `f4-action-classification-variants-c-2026-10-10.json`,
  `f4-action-classification-polls-2026-10-10.json` y
  `f4-action-classification-runtime-2026-10-10.json`.
  El adaptador de transición 0x8C07EE94 pasa 245 casos de registros,
  ciclos y RAM completa, además de 3185 polls observados. Su override
  experimental pasa el supercancel de 2500 frames, con entrada C y objetos/
  contactos iguales. Los ocho controles cortos también pasan; seis de
  los nueve escenarios ejercitan la transición y tres sólo conservan
  comportamiento. Faltan gate integrado e IRQ dirigida:
  `f4-cancel-classification-nine-regressions-2026-10-10.json`,
  `f4-cancel-classification-abi-polls-2026-10-10.json` y
  `f4-cancel-classification-runtime-2026-10-10.json`.
  El adaptador del gate conserva ambas transiciones y pasa registros,
  ciclos y RAM completa en 25 límites y 24.576 variantes. Sigue sin
  IRQ real: `f4-resource-gate-abi-2026-10-10.json`.
  La matriz de clases/flags/modos/recursos pasa 1960 casos adicionales,
  y 25 límites pasan 725 polls observados de PC/PR/SP/ciclo:
  `f4-resource-gate-classes-polls-2026-10-10.json`.
  El override experimental del gate pasa el supercancel natural de 2500
  frames con entrada confirmada, jugadores/objetos/contactos iguales:
  `f4-resource-gate-runtime-2026-10-10.json`. Faltan regresiones cortas,
  límites en frames reales, otras orientaciones/receptores e IRQ dirigida.
  Los nueve controles del gate pasan con el binario corregido, seis con
  entrada confirmada y tres como regresión F3 sin entrada al gate:
  `f4-resource-gate-nine-regressions-2026-10-10.json`. El driver ya admite
  intervenciones explícitas de recursos por frame; el primer control
  111/112 pasó 2500 frames y rechazó la acción 216 en ambos lados:
  `f4-resource-frame-111-112-2026-10-10.json`. La matriz 111/112/113
  pasó nueve parejas de 2500 frames con intervención en +2324: sólo
  ambos >=112 permiten la acción 216 en +2326; no es acumulación natural.
  Evidencia: `f4-resource-frame-grid-20261010.json`. El control espejo
  con Shen en P2 pasa también 2500 frames sin forzar recursos: acciones
  206/207/216 en +2271/+2279/+2326, con jugadores, objetos y contactos
  iguales (`f4-shen-p2-warmup-2026-10-10.json`). Su matriz de límites
  pasa las nueve parejas de 2500 frames: ambos >=112 permiten 216 en
  +2326 también en P2 (`f4-resource-frame-p2-grid-20261010.json`).
  Otros receptores y condiciones siguen pendientes.
  La salida de clases no reconocidas del adaptador de transición fue
  corregida (+2 ciclos) y pasa 980 casos normales/sintéticos, además de
  1960 regresiones del gate: `f4-cancel-unknown-classes-2026-10-10.json`.

- [ ] Ampliar daño/contacto a más acciones y receptores; determinar qué campos
  Sec3 y excepciones son comunes sin asumir que los valores de Ash B son
  universales.
  El supercancel natural de Shen contra Benimaru pasa 2500 frames con
  jugadores/objetos/contactos iguales entre base y gate C; conserva
  206/207/216 en +2270/+2279/+2326. Benimaru termina en 68 de vida,
  Adelheid en 66: falta aislar la causa de la diferencia de daño. Evidencia:
  `f4-shen-benimaru-warmup-2026-10-10.json`. Las trazas de tres llamadas
  por rival muestran RNG y selector de tabla del receptor distintos;
  argumentos restantes y ciclos iguales. Las componentes capturadas
  reproducen las seis salidas: byte de tabla 103/111, mismas bases y
  escalas; el análisis de RNG común -4..4 conserva mayor daño del super
  en Adelheid. Evidencia: `f4-shen-receptor-damage-components-2026-10-10.json`.
- [ ] Mantener el corpus de F3 como regresión al integrar cada función; añadir
  los tres escenarios versionados `recomp/scenarios/f3-ash-b-*-oswald.toml`.
  La última integración conserva los tres casos, 180 frames por caso,
  jugadores y objetos completos. La regresión de nueve escenarios mantiene
  los nueve controles equivalentes, incluido el supercancel:
  `f4-damage-cycles-retry-regressions-2026-10-10.json`.
- [ ] Cada lote incluye los opcodes Sec4 y callbacks que necesita.
  A000 fue recuperado: copia incondicional u16 a object+0xF2 y retorno 1;
  65536 operands pasan accesos ordenados y RAM externa. Falta contrato
  temporal/runtime. El ABI aislado pasa 65536 casos (13 ciclos, registros
  y bytes de pila), y el primer control runtime pasa 180 frames con dos
  entradas reales; el incremento aislado también pasa 180 frames
  (`f4-sec4-a000-runtime-increment-2026-10-10.json`). Evidencia:
  `f4-sec4-a000-abi-2026-10-10.json` y `f4-sec4-a000-runtime-2026-10-10.json`.
  A002/A003 requieren helpers de seis/siete argumentos; contrato estudiado
  en `f4-sec4-a002-a003-contracts-2026-10-10.json`. Los cuerpos C y su
  handoff pasan 721498 casos (argumentos, gates, retorno y lecturas);
  `f4-sec4-a002-a003-handoff-2026-10-10.json`. Los helpers de creación
  tienen cuerpos C parciales: 8192 casos con resolvers/allocators/updates
  sintéticos (`f4-creation-bodies-2026-10-10.json`); su helper float con
  contador pasa 4194304 casos (`f4-creation-offset-2026-10-10.json`).
  Las consultas del padre están conectadas a C y verificadas en 65792
  casos, además de 8192 controles de creación con dichas consultas reales
  (`f4-creation-parent-integration-2026-10-10.json`). Quedan cuatro bridges
  allocator/update, ABI e integración temporal/runtime.
  Inventario actualizado: 14 handlers con contrato C verificado, A002/A003/A029
  parciales y 140 sin C (`sec4-handler-inventory-2026-10-10.tsv`).
- [ ] Construir una matriz personaje × mecánica × condición. Evitar prometer
  todas las combinaciones posibles; justificar las clases equivalentes y
  probar por separado las excepciones. La matriz parcial Shen agarre→SC
  registra P1/P2 × Adelheid/Benimaru, con cuatro controles confirmados de 2500 frames:
  `f4-shen-receptor-player-matrix-2026-10-10.json`. No cubre aire,
  esquinas ni otros comandos/roster.
- [ ] Probar ambos jugadores, orientaciones, esquinas, suelo/aire y condiciones
  límite relevantes; añadir un caso por cada divergencia descubierta.
  Primer impacto aéreo confirmado: proyectil 188 de Ash golpea a Iori
  en salto 14 en +104, reacción 322 y vida 112→103 en +106; 180 frames
  con jugadores/objetos/contactos iguales y daño C ejecutado. Evidencia:
  `f4-ash-iori-air-hit-2026-10-10.json`. El salto temprano +55 aterriza
  antes del contacto +102, produce reacción de suelo 305 y también pasa
  180 frames (`f4-ash-iori-landed-hit-2026-10-10.json`).
  El salto alto neutral 11 retrasa el contacto hasta +118 pero conserva
  reacción aérea 322 y también pasa 180 frames:
  `f4-ash-iori-high-air-hit-2026-10-10.json`.
  Evasión confirmada con arriba+izquierda diez frames en +80: salto 12,
  vida 112 intacta, acción 188 de Ash exigida y cero contactos en ambas
  rutas durante 180 frames (`f4-ash-iori-air-evasion-2026-10-10.json`).
  La matriz parcial `f4-ash-iori-air-matrix-2026-10-10.json` reúne
  cuatro condiciones P1 confirmadas, evasión P2 confirmada (180 frames,
  acción 188 en P2 y cero contactos exigidos) y el espejo de impacto
  aéreo confirmado (180 frames, contacto +104, reacción 322 en +105):
  `f4-ash-p2-iori-air-hit-2026-10-10.json`. Son seis controles parciales;
  faltan esquinas, otros receptores y reglas de vulnerabilidad.
  Falta ampliar orientaciones y condiciones; no prueba invulnerabilidad.
- [ ] Cerrar el lote de IA y partida: victoria, derrota y progresión con
  secuencias reproducibles.
  Medido el 15 de octubre en el combate 3 de la grabación
  `20261010T020041.480546Z` (no en otros combates): allí el combate continúa
  **sólo** tras el KO del equipo rival entero (la cadena vuelve a la escena de
  combate `0x0303`), y el final por tiempo y el KO del equipo propio entran
  **la misma** cadena de pantallas
  (`0x0308 → 0x030C → 0x0304 → 0x0306 → 0x0005 → 0x0103 → … → 0x0102`). El flag
  `timeover` (bit `0x00040000` de `0x8C35BF24`) distingue el final por tiempo del
  final por KO, y el muestreo de arcade ya lo lleva (con el reloj real
  `0x27CB78`, que tic-tea cada 92-94 frames y arranca en 99 al entrar al
  combate). El pin de salud del punto activo a 0 **no** alcanza el KO: bloquea
  el relevo, y el contraste con su modo `cap` (`"lado:frame:valor:cap"`, que
  sólo escribe mientras la salud esté por encima del objetivo) lo acota al
  instrumento: con el cap el combate sí llega a la derrota (17965, `timeover` 0).
  El router de la pantalla está atribuido: el fin de combate lo
  escribe el mismo camino en los dos desenlaces, y la palabra siguiente la
  escriben dos arneses registrados en `fn_8c0cdb98` (`0x8C06625C` → `0x030A` en
  la victoria; `0x8C0EAD2C` → `0x030C` tras la guarda `0x8C27CA8A & 3`, tanto en
  el KO propio como en los finales por tiempo), con las banderas muestreadas en
  el evento `frame`. Faltan el nombre de cada pantalla, la semántica de esas
  banderas, la repetición en otros combates y la progresión de arcade con
  semilla. Estas corridas **no** acreditan equivalencia C-vs-SH-4 de contexto
  CPU, RAM global ni IRQ. Evidencia:
  `docs/research/runtime/f4-arcade-defeat-branch-2026-10-15.md`.
  Actualización 2026-10-18: el clasificador `fn_8c0cef3c` y el router quedan
  atribuidos (`docs/research/f4-ai-match-remaining-2026-10-11.md` §2.3.1).
  `0x8C27CA9C` es el rank (3 en la victoria de arcade, 0 en versus),
  `0x8C27CA8A` los side_bits (1 en las derrotas de arcade) y `0x8C369E19` el
  gate. Versus recorre victoria y derrota hasta `0x0302` (§2.5-2.6), sin
  `0x030A`/`0x030C`. Los contadores `+0x24`/`+0x26` se reparten por el slot
  designado `base+1`, y `+0x20`/`+0x22` son elementos del array
  `base+28+2*b2b`. Siguen faltando nombres de pantalla, repetición en otros
  combates y la progresión con semilla.
- [ ] Usar PS2 para entender intención y tipos, y SH-4 para confirmar el contrato
  de la edición objetivo. Registrar discrepancias de versión.
- [ ] Mantener el C activado por módulos ya aceptados y medir qué ejecución
  sigue dependiendo de código traducido.

Salida: el núcleo de combate necesario para todos los personajes y mecánicas
del alcance está recuperado, integrado y cubierto por la matriz acordada.

### F5. Juego completo, presentación y servicios

- [ ] Recuperar coordinadores y scheduler que falten, creación/destrucción de
  tareas, orden de eventos y dependencias reales de IRQ/timers.
- [ ] Cerrar arranque, attract, créditos, selección, orden/líder, carga de
  escenario, cambios de ronda, KO, victoria, continue, final y retorno a menús.
  En la ruta de victoria quedan located dos lectores sin transcribir: la copia
  de la página de datos del personaje a la VRAM (10 880 B, en el frame en que
  los luchadores se retiran) y el consumidor `0x8C0BD456/46C` del registro 9 de
  la tabla de parámetros. La sonda aporta ya la dirección, los argumentos y el
  estado de RAM del punto de la llamada
  ([Sec2/Sec3 en runtime](../research/runtime/sec2-sec3-runtime-2026-10-19.md)).
- [ ] Completar HUD, textos, efectos, cargas y descargas de recursos.
- [ ] Documentar contratos de gráficos: orden, paletas, transparencia, prioridad,
  reutilización de VRAM y caché. Crear escenas de regresión para cada caso.
- [ ] Documentar contratos de audio: disparo, mezcla, streaming, bucles,
  sincronización y pausas. Comparar eventos y señal antes de la salida del host.
- [ ] Cerrar controles de ambos jugadores: teclado, mandos, reasignación,
  conexión/desconexión y comportamiento al perder foco.
- [ ] Consolidar persistencia y configuración: ubicación por plataforma,
  escrituras seguras, formato versionado cuando corresponda y recuperación
  ante interrupción. Los tests usan datos temporales propios.
- [ ] Definir interfaces comunes para servicios y adaptar los backends
  existentes. No exigir decompilar bibliotecas de hardware reemplazables si
  se demuestra el contrato y se registra su sustitución.

Salida: partida completa, menús y persistencia aceptados, incluyendo recorridos
largos y repetidos; modelo de tiempo independiente de la velocidad de render.

### F6. Completar el código necesario y retirar el fallback

- [ ] Actualizar el grafo de llamadas con tablas indirectas, destinos observados,
  bloques interiores, aliases, relocaciones y posibles escrituras de código.
- [ ] Clasificar cada función necesaria: C recuperado, biblioteca o servicio
  equivalente, traducción pendiente, o exclusión justificada. Cerrar pendientes.
- [ ] Ampliar el corpus a escenarios que la cobertura actual no visita y revisar
  estáticamente las rutas sin datos. Medir también instrucciones y tiempo
  interpretados; el número de entradas a fallback no basta.
- [ ] Resolver exclusiones del emisor y fallbacks existentes, incluidos los
  candidatos documentados `0x8C0A9D9C` y `0x8C0645xx..0x8C0647xx`, tras
  confirmar que siguen pendientes en una medición actual.
- [ ] Construir con `DREAM_DEV_INTERPRETER=OFF`; cualquier destino pendiente
  debe producir un diagnóstico explícito. Aprobar todo el corpus.
- [ ] Para la meta de código mantenible, retirar además la dependencia de
  traducción automática de la lógica del juego. Poder compilar esa lógica
  recuperada sin regenerar sus funciones desde el binario original.
- [ ] Separar módulos grandes después de estabilizar equivalencia: scripts,
  animación, actores, contacto, reglas, escenas y recursos. Mantener procedencia
  y contratos; eliminar wrappers temporales solo cuando sus consumidores migren.
- [ ] Auditar overflow, conversiones, shifts, alineación, aliasing, límites y
  precisión FPU; usar sanitizadores donde existan y casos de borde dirigidos.

Salida intermedia: build estático jugable sin intérprete en los casos aceptados.
Salida final: toda lógica requerida tiene implementación mantenible o sustitución
documentada y comprobada. Conservar el oráculo original para regresiones.

### F7. Portabilidad de escritorio

Iniciar los smoke builds tras F0 y completar la aceptación tras F6.

- [ ] Definir matriz de sistemas, arquitecturas, compiladores y configuración
  debug/release: Linux x86-64/aarch64, Windows x86-64 y macOS según equipos
  disponibles. Declarar cualquier arquitectura adicional por separado.
- [ ] Construir pronto núcleo y comparadores en cada arquitectura para detectar
  supuestos de tamaño, signo, FPU y orden de evaluación.
  Hecho con el segundo compilador en x86-64: `dream_runtime` y `dream_translator`
  (13 de octubre) y, el 15, el propio juego (`kofxi_boot` con clang, 19.250.216 B
  frente a 40.736.056 B de gcc) y un comparador que además **pasa** con clang
  (`kofxi_verify_uni_action_metadata`: los mismos 262144 casos). Las banderas de
  coma flotante son las mismas en los dos árboles (`-ffp-contract=off
  -frounding-math`). Faltan las arquitecturas distintas de x86-64 (sin toolchain
  o equipo). Evidencia: `docs/research/runtime/f7-gcc-versus-clang-2026-10-15.md`.
- [ ] Fijar dependencias y presets CMake; eliminar rutas absolutas y comprobar
  que un checkout nuevo compila con instrucciones documentadas.
- [ ] Probar gráficos, audio, entrada y archivos en cada sistema. Si el backend
  actual requiere adaptación o reemplazo, hacer un spike medido antes de
  comprometer una fecha de entrega.
- [ ] Comparar el estado lógico por frame entre arquitecturas. Normalizar solo
  campos demostrados ajenos a gameplay, sin ocultar divergencias.
  Hecho en su forma más cercana, entre **compiladores** en x86-64: la misma
  corrida de arcade (6000 frames, seed e inputs de la grabación) da **campos
  idénticos** con gcc y con clang, y el comparador nuevo
  (`scripts/compare_recomp_builds.py`) trae tres controles ejecutados (campo
  ausente, candidata truncada y diferencia sembrada: 1 diferencia, en el campo y
  frame sembrados). No sustituye a la comparación entre arquitecturas, que sigue
  pendiente, y no declara equivalencia de contexto CPU, RAM global, IRQ ni
  ciclos. Evidencia:
  `docs/research/runtime/f7-gcc-versus-clang-2026-10-15.md` y `.json`.
  Además, el **corpus de aceptación completo** (las 26 celdas de la matriz) pasa
  con el binario de clang: 26/26 aceptadas, con las dos mitades en ese mismo
  build (`f7-corpus-clang-2026-10-15.json` y su manifiesto de procedencia
  `-manifest.json`, reconstruido tras limpiar las capturas: lleva hashes de hoy y
  no acredita CPU/RAM global/IRQ).
  **Primera señal cruzada de arquitectura (17-Oct):** la grabación
  `20261010T020041.480546Z` se hizo en Apple M2 Pro (aarch64) y los builds
  x86-64 de `b71e768^`, `b71e768` y HEAD producen entre sí el mismo stream de
  eventos en 6000 frames; contra la grabación, `cycles` diverge desde f4680
  (+4) y `pc` desde f4687. La misma arquitectura sí había reproducido la
  grabación completa. Esto descarta ese rango de revisiones en ese alcance,
  pero **no aísla la causa**: arquitectura, window+audio, binario exacto y
  compilador cambian a la vez. Queda como comparación abierta de F7. Evidencia:
  `docs/research/runtime/f4-f4680-cross-arch-2026-10-17.md` y `.json`.
- [ ] Medir CPU/GPU, memoria, audio y latencia; optimizar únicamente cuellos de
  botella medidos y repetir la fidelidad después de cada optimización.
- [ ] Mantener la frecuencia lógica original confirmada. Presentación y pacing
  del host no deben alterar input, animación, IA ni temporizadores.

Salida: cada sistema de escritorio pasa el mismo corpus, una sesión manual
completa y los presupuestos de rendimiento definidos para hardware concreto.

### F8. Switch y PS4

Spikes tempranos después de F0; implementación principal al estabilizar servicios.

- [ ] Confirmar vía de desarrollo, toolchain, dependencias, dispositivo de prueba
  y procedimiento de despliegue. Revisar documentación vigente en ese momento.
- [ ] Probar compilación y ejecución de un mínimo de C99/C++, despacho estático,
  carga de datos, entrada, audio y una escena gráfica representativa.
- [ ] Medir qué partes del runtime actual son reutilizables y qué backend se
  necesita. La compatibilidad de CPU por sí sola no garantiza el port.
- [ ] Documentar presupuesto de RAM, recursos gráficos, tiempos de carga,
  frame lógico y presentación sobre el dispositivo real.
- [ ] Implementar los adaptadores detrás de las interfaces comunes y mantener
  los headers específicos del SDK dentro de su plataforma.
- [ ] Validar controles, guardado, pausa/suspensión cuando aplique y recuperación
  ante cambios del entorno. Repetir las pruebas de fidelidad disponibles.
- [ ] Aprobar corpus, partidas manuales y sesiones prolongadas en cada consola.

Salida: una entrega validada por consola. Si un spike encuentra un bloqueo,
registrar requisito y solución posible; avanzar las tareas independientes.

### F9. Entrega y mantenimiento

- [ ] Empaquetar binarios, instrucciones y preparación de recursos desde la
  copia local del usuario; comprobar el contenido de los paquetes generados.
- [ ] Registrar dependencias, licencias y avisos aplicables a lo distribuido.
- [ ] Probar instalación, configuración, importación de recursos y actualización
  desde un entorno limpio, conservando saves compatibles.
- [ ] Ejecutar el corpus de aceptación de cada plataforma y publicar sus
  limitaciones conocidas con la versión, hashes y hardware probado.
- [ ] Establecer regresiones para cada bug arreglado y un procedimiento para
  actualizar runtime, compilador, datos derivados y anotaciones.
- [ ] Mantener diagnóstico de primera divergencia y recipes de reproducción.

Salida: versión reproducible por terceros y proceso de mantenimiento operativo.

## 5. Reglas de aceptación y medición

| Eje | Medida y criterio |
|---|---|
| Recuperación | Direcciones y bytes de cuerpos únicos por estado; aliases no suman funciones. Denominador fechado y método explícito. |
| Equivalencia | Dominios, ramas y escenarios cubiertos; diferencia sin explicar = fallo. Un número grande de casos no reemplaza cobertura. |
| Integración | Funciones/módulos C realmente activos en el ejecutable y rutas aún traducidas o interpretadas. |
| Fidelidad de combate | Mismas decisiones, frames, coordenadas y contadores relevantes. Excepciones de precisión justificadas y acotadas por subsistema. |
| Gráficos y audio | Eventos y datos previos al backend cuando sea posible; comparación de salida con tolerancias explícitas y muestras de referencia. |
| Producto | Inventario funcional con casos aprobados por modo, personaje, mecánica, periférico y plataforma. |
| Rendimiento | Percentiles de tiempo de CPU/GPU, misses de plazo lógico, memoria máxima, cortes de audio y latencia en hardware declarado. |
| Reproducibilidad | Otra instalación puede reconstruir y reproducir el resultado con los mismos inputs y datos. |

Definir presupuestos concretos al medir cada máquina y la frecuencia original.
Una media de FPS aceptable no compensa desincronización lógica ni cortes de audio.
Para funciones con contratos de memoria sensibles, preservar accesos observables;
al refactorizar RAM ordinaria, justificar qué diferencias no cambian semántica.

## 6. Cómo ejecutar cada lote

1. Elegir un resultado observable y enumerar funciones y dependencias que requiere.
2. Leer evidencia existente y resolver solo incertidumbres que bloqueen ese resultado.
3. Capturar un caso positivo y sus controles con estado inicial documentado.
4. Recuperar un lote pequeño —hasta ocho funciones como guía actual— con ABI,
   tipos, offsets y confianza explícitos. Una función compleja puede ser un lote.
5. Comparar contra SH-4 y usar una referencia independiente cuando haya riesgo
   de que el intérprete y el código recuperado compartan el mismo error.
6. Integrar el C, repetir el escenario y conservar el primer caso que revele un bug.
7. Actualizar manifiesto, documentación estable y anotaciones Ghidra mediante export.
8. Revisar el diff y guardar un commit coherente con código, evidencia y límites.

Si hay varias personas, asignar módulos y evitar ediciones simultáneas de `uni.c`;
coordinar escrituras a Ghidra y uso exclusivo de Flycast-GDB. Cada integración
debe ejecutar los casos de ambos lados. Este plan no inicia agentes ni trabajos
en paralelo automáticamente.

## 7. Primer bloque de trabajo, en orden

| ID | Tarea | Depende de | Termina cuando |
|---|---|---|---|
| P01 | Reconciliar inventario y estados del merge | Base actual | Tabla única sin funciones nuevas omitidas ni aliases contados dos veces. |
| P02 | Validar límites y formato del cargador de fixtures | P01 | Casos inválidos fallan con diagnóstico, sin accesos fuera de RAM. |
| P03 | Exportar mappings y actor coherentes en el tiempo | P02 | Fixture reproducible con referencias cubiertas o explícitamente pendientes. |
| P04 | Formalizar PASS/FAIL/SKIP, aislamiento y trazas | P02–P03 | Divergencias sembradas detectadas y resultados de replay inequívocos. |
| P05 | Conectar handlers Sec10 y probar su cadena | P04 | Trece destinos disponibles y rutas nuevas comprobadas en contexto. |
| P06 | Diagnosticar esperas y contratos de auxiliares Sec4 | P04 | Cada bloqueo tiene status/evento requerido o dominio justificado. |
| P07 | Recuperar intérprete Sec4 para el recorrido piloto | P05–P06 | Flujo y efectos del recorrido comparados; resto inventariado. |
| P08 | Integrar la primera cadena C en el ejecutable | P07 | Selección de implementación y comparación desde igual estado. |
| P09 | Cerrar contacto y efectos de Ash | P08 | Hit/block/whiff equivalentes con dos defensores y límites documentados. |
| P10 | Generalizar a otra mecánica y medir el ritmo | P09 | Segundo recorrido completo y estimación basada en trabajo real. |

Tras P01 se puede hacer un smoke build por arquitectura y el primer spike de
consola sin esperar a P10. Esas pruebas detectan restricciones; no desplazan
la recuperación del primer recorrido completo.

## 8. Calendario y decisiones de revisión

No hay base suficiente para prometer una fecha del port completo. La cantidad
de funciones pequeñas recuperadas no predice el esfuerzo de los coordinadores,
las esperas de hardware ni la cobertura de personajes.

- Planificar al detalle el siguiente lote; mantener las fases posteriores como
  backlog dependiente de evidencia.
- Medir en los primeros dos ciclos: esfuerzo de análisis, captura, C,
  equivalencia e integración; anotar bloqueos y retrabajo.
- Estimar después por clases de complejidad y subsistemas, con rango optimista,
  probable y conservador. Separar tiempo efectivo de esperas por hardware.
- Revisar alcance y estimación al cerrar F1, F3, F5 y cada spike de plataforma.
- Priorizar lo que desbloquea un recorrido completo; luego dependencias comunes,
  riesgos de fidelidad y coste medido. Evitar elegir solo funciones fáciles.

## 9. Referencias que siguen vigentes

- [Convenciones de C y evidencia](../../decomp/CONVENTIONS.md).
- [Decisiones de memoria y despacho](../plans/plan_port_multiplataforma.md).
- [Integración del recompilado](../plans/plan_dream_recomp.md) y [uso actual](../../recomp/README.md).
- [Cadena semántica UNI](../plans/plan-uni-decomp-semantic.md).
- [Handlers Sec10](../research/animation/sec10-record-handlers-2026-10-04.md).
- [Intérprete Sec4 y A028](../research/animation/sec4-a028-2026-10-04.md).
- [Escenarios versus](../recomp/offline-versus.md).
- [Segunda fuente PS2](../plans/plan-port-ps2-uni.md).

Los porcentajes y fechas de planes antiguos son históricos. El manifiesto de F0
y los informes de cada hito deben ser la fuente de progreso vigente.

Actualización Windows del 22-oct: el corpus alcanza 1,07× medio sin ventana,
con intervalos todavía fuera de presupuesto; con ventana/audio alcanza 0,414×.
La instalación de Flycast Dojo 6.46 y las ROM están localizadas para continuar
EQ-01. No se cierra fidelidad global, equivalencia independiente ni fullspeed.
Ver [medición SQ y ventana](../research/runtime/sq-window-performance-2026-10-22.md).

Medición Windows posterior con pool de imágenes: 0,63–0,66× con ventana/audio,
con huellas de los 3360 renders y estado guest conservados en el corpus. La
presentación inmediata no mejora el resultado. Sigue abierto fullspeed y la
referencia externa CPU/IRQ. Ver [controles y alcance](../research/runtime/texture-dirty-pool-2026-10-22.md).
