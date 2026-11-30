# Validación contra el original y recuperación integrada

> Detalle especializado de validación. Desde la consolidación del 24-oct-2026,
> el [plan maestro](plan-maestro-decomp-port.md) fija prioridades y estado vigente;
> los «siguientes hitos» citados aquí pertenecen al corte del 18-oct. Conservar
> sus contratos y recetas sin reabrir automáticamente trabajos ya realizados.

Actualizado: 2026-10-18. Base inspeccionada: `e643502`.
Estado: activo; primera inspección estática e instrumentación preparadas.
Responsables de ejecución: por asignar explícitamente entre las dos máquinas.

Este documento concreta el siguiente hito del [plan maestro](plan-maestro-decomp-port.md).
No reemplaza sus requisitos ni declara cerradas sus fases. Las decisiones revisables
están en [el registro de decisiones](decisiones-validacion-original.md) y el primer
experimento en [el estudio de orden](../research/runtime/estudio-orden-readiness-2026-10-18.md).

## Meta y alcance inmediato

Conservar como destino un KOF XI fiel, modificable y con lógica mantenible.
Separar port funcional de recuperación completa del código. Proponer como siguiente
entrega una selección de equipo, orden y entrada al combate contrastadas con el
original y con las dependencias de código documentadas. Después ampliar a KO,
relevo y resultado. Las plataformas del plan maestro siguen pendientes; este hito
no exige resolverlas todas ni cancela su alcance.

La unidad de progreso será un recorrido reproducible y sus módulos integrados,
no el número de notas, funciones nombradas o pruebas sintéticas aprobadas.

## Qué queda de los frentes F1–F4 recientes

Estos identificadores pertenecen a la nota `f4-frentes-abiertos-2026-10-18.md`,
no a las fases homónimas del plan maestro.

| ID local | Estado documental inicial | Próxima evidencia | Criterio de cierre |
|---|---|---|---|
| OBS-01 / F1 | Pantallas sin nombre confirmado | Captura visual sincronizada con escena | Cada código observado tiene imagen, contexto y nombre justificado; los no vistos siguen pendientes |
| ORD-01 / F2 | **Cerrado el 2026-10-19:** CAB/CBA fallaban por el selector de actor del conductor (`team+3` en vez de `team+0x53`); con el arreglo las cuatro órdenes llegan a `ready` | Matriz de readiness en el recomp y controles | Primera divergencia explicada (H3) y corrección verificada con la matriz y `ctest`; ver [ord01-cierre-point](../research/runtime/ord01-cierre-point-2026-10-19.md) |
| SEM-01 / F3 | **Cerrado el 2026-10-19:** clases de contexto asociadas a acciones reales en el recomp (`0x00`–`0x40`); ampliado a `0x50` (Shen 216/217) y `0x30` (Shen 184); **`0x60` con primer caso runtime** (Ash 195, pose de activación del Sans-Culottes) | Tuplas personaje/acción/f7/clase, casos dirigidos | Significado respaldado por casos y contraejemplos; ningún nombre por valor; ver [nota SEM-01](../research/runtime/sem01-clases-accion-2026-10-19.md) y [el caso 0x60](../research/runtime/sem01-clase-60-sans-culottes-2026-10-19.md) |
| EQ-01 / F4 | Falta referencia independiente para el tramo | ROM original en emulador, inputs y snapshots comparables | Equivalencia en observables, dominio y bordes declarados; no extrapolar a CPU/RAM/IRQ global |

F2 no se reabre para investigar navegación con flechas. F3 no se reabre como timer.
Completar estos cuatro frentes tampoco termina gameplay, juego completo, retirada
de fallback ni aceptación multiplataforma.

## Secuencia de experimentos

1. **ORD-01:** ABC y ACB como controles; CAB y CBA como casos reportados.
   Mismo equipo, rival, seed, líder original, duración y configuración C.
   Recoger `order_transition`, `order_state`, `order_mismatch`, `boot`,
   `readiness`, `ready` y errores. No ejecutar ataques durante esta prueba.
2. Si solo fallan órdenes que comienzan con C, probar BAC/BCA para separar
   primer personaje de permutación. Después variar líder y lado, una variable
   por ensayo. No concluir que Shen está roto solo por esta correlación.
3. Reproducir selección y orden en ROM original con ventana y captura de estado.
   Si falta automatización de inputs, la prueba manual es observación funcional,
   no replay exacto. Correlacionar códigos de escena solo con lectura sincronizada.
4. Encontrar el primer evento divergente; determinar si pertenece al conductor,
   selección de actor, preparación de recursos, juego o dispositivos.
5. Recuperar/corregir el módulo necesario, declarar dependencias y activar su C
   de forma controlada. Repetir controles y caso fallido.
6. Extender a KO → relevo → resultado con el mismo contrato de evidencia.

No parchear RAM para forzar la transición en la prueba de aceptación. Los
experimentos con intervención deben conservarse separados y etiquetados.

## División entre máquinas

| Máquina | Trabajo propuesto | Entregable para la otra |
|---|---|---|
| Con display | Confirmar pantallas, ejecución original, inputs reales, capturas de escenas y RAM | Paquete con procedencia y eventos de sincronización |
| Headless | Compilar instrumentación, matriz de órdenes, comparación, análisis ASM/C, pruebas dirigidas | Informe de primera divergencia, hipótesis discriminadas y parche comprobado |
| Ambas | Reproducibilidad de un mismo caso | Hashes, configuración y diferencias explícitas |

La falta de display es una limitación del entorno actual, no una propiedad de
todos los análisis del original: un emulador instrumentado podría automatizar
parte de ellos. Primero aprovechar las herramientas existentes.

No se inspeccionó ni se contactó la investigación remota. Su tarea actual y su
revisión son desconocidas. Antes de asignarle ORD-01, cotejar su checkout y tareas
activas; no duplicar investigación ni sobrescribir cambios. No dar por terminada
su lista porque haya derivado cuatro observaciones a una máquina con ventanas.

### Plantilla de coordinación

Actualizar una fila al tomar o entregar trabajo; incluir commit al compartirlo.

| ID | Responsable/máquina | Revisión | Estado | Próxima acción | Evidencia |
|---|---|---|---|---|---|
| ORD-01 | Esta sesión: original en Flycast + recomp headless | `dd1eeb2` + cambios locales (selector `team+0x53`) | **Integrado:** matriz ejecutada; CAB/CBA llegaban a timeout por el selector, no por el orden | Extender la traza más fina solo si aparece otra divergencia | [ref original](../research/runtime/flycast-original-ref-2026-10-18.md), [cierre](../research/runtime/ord01-cierre-point-2026-10-19.md) |
| OBS-01 | Esta sesión (headless) | `61cccff` + cambios locales | **Cerrado:** capturadas `0x0300` (INSERT COIN) y `0x0005` (transición negra); ruta de timeout de versus confirmada hacia el atractivo `0x0201`→`0x0300`→`0x0301` | Nada | [cierre](../research/runtime/obs01-pantallas-pendientes-2026-10-19.md) |
| SEM-01 | Esta sesión (headless, recomp) | `4c4c743` + `84f15b5` + `por confirmar` | **Cerrado y ampliado:** asociación clase↔acción con casos dirigidos (`0x00/0x10/0x20/0x30/0x40`); se añaden `0x50` (Shen 216/217) y un segundo caso de `0x30` (Shen 184); **`0x60` con primer caso runtime** (Ash 195, Sans-Culottes) 19-oct-2026; sin nombres por valor | Nada (coordinar con la investigación remota si aporta casos nuevos) | [nota SEM-01](../research/runtime/sem01-clases-accion-2026-10-19.md), [caso 0x60](../research/runtime/sem01-clase-60-sans-culottes-2026-10-19.md) |
| EQ-01 | Compartido, sin asignación confirmada | `6839025` | **Lado recomp preparado:** `teams[]` con los campos del original + comparador de dominio | Falta la corrida del original con los mismos inputs y el contraste frame a frame | [lado recomp](../research/runtime/eq01-recomp-side-2026-10-19.md), [ref original](../research/runtime/flycast-original-ref-2026-10-18.md) |

Estados permitidos: pendiente, en curso, preparado, bloqueado por entorno,
comparado en dominio, integrado, aceptado. Un documento preparado no es un PASS.

## Contrato de captura y comparación

Cada ejecución conservará: ID, máquina/arquitectura, commit y árbol modificado,
hash del ejecutable y ROM, versión del emulador/submódulo, compilador y opciones,
flash/save inicial y hashes, seed/RTC, configuración C, ventana/audio, inputs
por frame y convención de botones, punto de muestreo, salida y código de retorno.
No registrar solo un seed si el original deriva estado del RTC.

Anclar comparaciones en eventos: selección confirmada, orden completo, actores
creados, control habilitado, KO y transición. Documentar relación entre relojes;
no equiparar frames de arranques distintos. Guardar intervalos próximos al evento.

Separar cuatro niveles de afirmación:

1. Pantalla/flujo observado.
2. Estado lógico coincidente: equipo, líder, actor, acción, recursos y escena.
3. Contrato de función: retorno, accesos, estado y dependencias verificadas.
4. Contrato temporal/CPU: ciclos, registros, IRQ y dispositivos cuando aplique.

El nivel 1 no prueba el 2, ni el 2 prueba el 4. Savestates de runtimes distintos
no son intercambiables: exportar RAM y estado requerido con formatos documentados.
Una captura de PCs acredita cobertura, no equivalencia de valores o temporal.
Un emulador ejecutando ROM original es una referencia independiente del recomp;
no se presentará como medición directa de una placa Atomiswave.

Guardar grandes artefactos localmente con manifiesto y hashes; versionar recetas,
resultados compactos y capturas pertinentes. No borrar originales suponiendo que
un replay puede regenerarlos. Ausencia de fixture = no ejecutado, nunca PASS.

## Aceptación del siguiente hito

- [ ] Build e inputs reproducibles en la máquina ejecutora.
- [x] ABC/ACB y CAB/CBA tienen resultados documentados, incluidos fallos (matriz del 19-oct-2026).
- [x] Primera divergencia explicada o limitación localizada con evidencia (H3: selector `team+3`).
- [ ] Referencia original capturada para el recorrido y controles.
- [ ] Módulos C necesarios comparados y activados; dependencias restantes explícitas.
- [ ] Regresiones relevantes pasan sin cambiar el contrato para ocultar el fallo.
- [ ] Inventario distingue escrito, comparado, integrado y aceptado por escenario.

## Qué significa terminar el trabajo headless

Un paquete headless termina cuando entrega su pregunta resuelta en un dominio,
receta repetible, límites y siguiente dependencia. La investigación global termina
solo al satisfacer el alcance del plan maestro o una reducción explícita aprobada.
Siguen pendientes, según ese plan: amplitud de mecánicas/personajes, integración
del C, ciclo completo y servicios, dependencias/fallback y plataformas.

La deriva de f4680 se mantiene como experimento separado de entorno/portabilidad:
igualar primero build, arquitectura, renderer y audio; no usarla para atribuir una
regresión de gameplay sin aislar variables.

## Historial

- 2026-10-18: plan creado; inspección estática y diagnóstico opcional de readiness.
  Sin nuevas capturas originales ni ejecución del recomp en esta máquina.
- 2026-10-18 (mismo día, `83b6dab`): referencia del **original en Flycast**
  (lectura de RAM desde el proceso, sin Lua). El original entra en combate
  (`0x0303`) con CAB y CBA, además de ABC; la cadena de escena coincide con la
  del recomp. Cierra la mitad de referencia de ORD-01 y abre la comparación de
  EQ-01. Nota:
  [flycast-original-ref-2026-10-18.md](../research/runtime/flycast-original-ref-2026-10-18.md).
- 2026-10-19 (`dd1eeb2` + cambios locales): **ORD-01 cerrado.** Ejecutada la
  matriz de readiness; CAB/CBA fallaban porque el selector del conductor leía
  `team+3` (byte que el programa no referencia) en vez del miembro activo real
  `team+0x53`; con el arreglo las cuatro órdenes declaran `ready` en 5957 y
  `ctest -R kofxi` pasa 2/2. Nota:
  [ord01-cierre-point-2026-10-19.md](../research/runtime/ord01-cierre-point-2026-10-19.md).
- 2026-10-19 (mismo día, `61cccff`): **OBS-01 cerrado.** Con la receta headless
  de F1 se capturaron `0x0300` (`INSERT COIN(S)`/`CREDITS 0`), `0x0005`
  (transición negra de dos frames) y `0x0201` desde la ruta de timeout de versus
  (atractivo con logo y copyright); con input la cadena sigue
  `0x0201`→`0x0300`→`0x0301`, no Player Select. Nota:
  [obs01-pantallas-pendientes-2026-10-19.md](../research/runtime/obs01-pantallas-pendientes-2026-10-19.md).
- 2026-10-19 (mismo día, `6839025`): **EQ-01, lado recomp preparado.** La captura
  de arcade emite `teams[]` (mismos campos que `flycast_ref_log.py`) y
  `sel_phase`/`order_phase`; `scripts/compare_recomp_flycast_ref.py` empareja la
  corrida del recomp con la del original por escena y reconstruye KO/relevo
  (autocomprobación en verde). Falta la corrida del original con los mismos
  inputs. Nota:
  [eq01-recomp-side-2026-10-19.md](../research/runtime/eq01-recomp-side-2026-10-19.md).
- 2026-10-19 (mismo día, sin commit previo): **SEM-01 cerrado.** El recomp
  headless asocia por primera vez la clase de contexto con acciones reales
  (`objects[].ram_hex`, byte `0x3EC`): `0x00` reposo/caminar/agacharse, `0x10`
  acciones propias del personaje, `0x20` normales de pie y agarre, `0x30` un
  command normal de Ash, `0x40` proyectiles/especiales. Con contraejemplos
  (cerca/lejos comparten clase; el efecto comparte tupla con el jugador) y sin
  asignar nombre a cada valor. Herramienta
  `scripts/extract_context_classes.py` (+ test). Nota:
  [sem01-clases-accion-2026-10-19.md](../research/runtime/sem01-clases-accion-2026-10-19.md).
- 2026-10-19 (mismo día, `84f15b5`): **SEM-01 ampliado.** Doce escenarios
  dirigidos más (supercancels y agarres de Shen, EX, especiales de IA y tres
  barridos de movimientos con botón resuelto) sobre la partición original:
  22406 muestras / 158299 objetos / 475 tuplas, 0 inconsistentes. Aparece
  `0x50` (Shen 216/217, doble cuarto de círculo atrás + A/B) y un segundo caso
  de `0x30` (Shen 184). `0x60` sigue sin caso runtime (candidatos estáticos
  220/221 y 320). Los escenarios quedan versionados en `recomp/scenarios/`.
- 2026-10-19 (mismo día, `4ff079a`): **hallazgo de segmentación de Sec10 (no es
  una fila del plan, afecta al visor).** Re-segmentando con el algoritmo del
  runtime, las 20744 animaciones mapeadas caen exactas en el fin de tabla y
  4479 (21.6%) tenían registros perdidos: 19926 registros reales (todos con
  `fid` Sec11 válido) que el parser del webapp se traga, más 2531 fantasma. El
  sprite perdido de Ralf `623+P` es `fid 230`, confirmado en runtime. Nota:
  [sec10-segmentacion-parser-vs-runtime-2026-10-19.md](../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).
- 2026-10-19 (mismo día): **arreglo del parser de Sec10 (visor).**
  `src/pal_uni_parser.py` camina los registros como el runtime
  (`_decode_record`) en vez de con la firma de bytes: el corpus mapeado pasa de
  20744 → 23858 animaciones y de 134244 → 174015 registros, sin pérdidas ni
  fantasma, y `scripts/test_pal_uni_parser_sec10.py` (10/10) lo fija contra el
  segmentador en los 174015 registros. Consecuencias: los "IDs globales" de
  `frame_id` (979 registros fuera del pool de Sec11) eran fantasma — ahora 0; el
  auditor de cobertura reparte por `length`; los tests de conteo del ETL/API se
  actualizan (Ash 504→580 anims, 3325→4316 frames). Se reconstruyen la DB local
  y el visor desde `fs_extracted` (`data/`, `dist/`, gitignored) y en Ralf se ve
  `fid 230` en las cuatro variantes del `623+P`.
- 2026-10-19 (cierre del frente UNI): **regenerados los 43 sidecars**
  `docs/research/uni-mapped/*` (322 → 396 MB) con el parser arreglado, revirtiendo
  la decisión anterior de no tocarlos. El `runtime_evidence` de Ash (5 trazas) y
  Kim (1) se remontó re-analizando cada captura con
  `scripts/analyze_recomp_uni.py` contra el sidecar nuevo (244 y 187
  observaciones, **sin cambios de etiqueta**) y conservando tal cual las claves
  que ningún script produce. La auditoría de segmentación re-ejecutada da
  0 faltantes y 174015/174015 registros; el JSON versionado sigue siendo el
  registro del fallo histórico. `scripts/test_resegment_sec10.py` contrasta ahora
  sidecar contra runtime y `scripts/test_pal_uni_parser_sec10.py` añade una
  guarda de sincronía sidecar↔parser.

Para actualizar: conservar hechos históricos, añadir evidencia fechada, cambiar
estados solo con su criterio de cierre y enlazar decisiones reemplazadas.
