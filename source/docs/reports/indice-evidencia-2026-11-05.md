# Índice de evidencia por frente — 5 noviembre 2026

Mapa de **afirmación → fuente → tipo de prueba → qué no acredita**. No sustituye
a los informes: sirve para saber qué evidencia existe y qué puerta sigue abierta.
Actualizado el 10-nov con el contraste natural, IRQ de `0C6338`, `0A377A`
instrucción a instrucción, cierre transitivo y la decisión R02.
Las cifras por función viven en el
[resumen del inventario](../decomp/kofxi/function_manifest_summary.md).

## Regla de lectura

| Tipo | Qué mide | Qué **no** acredita |
|---|---|---|
| **Estático** | Direcciones, tamaños, llamadas y desensamblado | Que el cuerpo se ejecute o sea correcto |
| **Dirigido** | Contrato/diferencial aislado con fixtures | Entrada natural, IRQ, dispositivo real ni globalidad |
| **Composición** | Varios cuerpos C compuestos bajo un caller opt-in | Aceptación independiente ni retirada de puentes |
| **Replay** | Control/candidato del mismo binario | Referencia independiente; es regresión |
| **Referencia** | Original/Flycast comparado con el runtime | Que todas las rutas estén alineadas |
| **Rendimiento** | Tiempo host, plazos y dispositivos | Fidelidad lógica ni fullspeed sostenido |

Un PASS dirigido no asciende a composición, replay o referencia por acumulación.

## R01–R05

| Frente | Evidencia primaria | Tipo | Qué no acredita |
|---|---|---|---|
| **R01** · contexto, colas y movimiento de A029 | [contexto](../research/runtime/a029-context-integration-2026-10-25.md), [colas](../research/runtime/a029-queue-register-composition-2026-10-25.md), [movimiento/FPU](../research/runtime/a029-motion-register-composition-2026-10-25.md) | Composición + replay | CPU/PVR independiente, todas las ramas, retirada de puentes |
| **R01** · cola de eventos y dispatcher `0A2060` | [composición cola→dispatcher](../research/runtime/a029-event-queue-dispatch-composition-2026-10-25.md), [replay](../research/runtime/a029-event-dispatch-replay-2026-10-25.md) | Composición + replay | Aceptación temporal (R04), cuatro callsites, cierre transitivo |
| **R01** · coordinadores `076808/078F80` | [composición de coordinadores](../research/runtime/a029-coordinator-composition-2026-10-25.md) | Composición + replay | Override directo, tablas indirectas completas |
| **R01** · handler/dispatcher `0C3B34/0C6338` | [integración opt-in](../research/runtime/a029-0c3b34-0c6338-integration-2026-10-25.md), [IRQ natural](../research/runtime/r01-0c6338-irq-2026-11-10.md) | Composición + IRQ | IRQ en los callees, reanudación, aceptación natural |
| **R01** · cuatro callsites resource-table | [captura manual Arcade](../research/runtime/r01-arcade-manual-2026-11-09.md), [búsqueda instrumentada](../research/runtime/a029-resource-path-search-2026-10-27.md), [auditoría post-retorno](../research/runtime/a029-event-dispatch-postcall-audit-2026-10-26.md) | Captura natural + replay | Otras sesiones/personajes, replay completo con overrides C y aceptación runtime; R01 sigue abierto |
| **R01** · fixtures y contraste natural | [fixtures 4/4 y contraste](../research/runtime/r01-natural-fixtures-2026-11-10.md), [0C6338 natural 3/3](../research/runtime/r01-0c6338-natural-2026-11-10.json) | Dirigido natural | Referencia independiente, todas las ramas y aceptación en partida |
| **R01** · `0A377A` instrucción a instrucción | [diferencial natural](../research/runtime/r01-0a377a-instruction-2026-11-10.md) | Dirigido natural | IRQ, activación runtime y resto del roster |
| **R01** · IRQ real y `FPSCR!=0` en `0C6338` | [irq natural 6/6](../research/runtime/r01-0c6338-irq-2026-11-10.md) | Dirigido natural + IRQ | Callees de `0C3B34`, variantes FPSCR y reanudación |
| **R01** · cierre transitivo `0C6338` | [auditoría estática](../research/runtime/r01-transitive-closure-2026-11-10.md), [volcado EC94](../research/runtime/r01-dispatch-tables-2026-11-10.md), [handlers EC94](../research/runtime/r01-ec94-handlers-2026-11-10.md) | Estático | Que un cuerpo desconocido sea inalcanzable; filas EC94 añadidas, call/reachability sin regenerar |
| **R01** · entrada natural de `0C6200` | [captura 3/3](../research/runtime/r01-0c6200-entry-2026-11-10.md), [integración](../research/runtime/r01-0c6200-integration-2026-11-10.md) | Captura + diferencial + smoke | No hay aceptación en partida/replay; IRQ desactivada en la captura |
| **R01** · override directo de `0A2060` | [integración y diferencial](../research/runtime/r01-0a2060-integration-2026-11-10.md) | Dirigido natural + replay del mismo runtime | 189/189 entradas y 670 muestras EQUAL; faltan IRQ, replay completo y referencia independiente |
| **Plan** · corte de desarrollo 10-nov | [estado, límites y reanudación](../reports/corte-desarrollo-plan-2026-11-10.md) | Síntesis de evidencia | Ninguna fase cerrada; Mac/R04/R05 externos |
| **F0** · triage unit vs manifiesto | [cortes validados y aplicados](../reports/f0-triage-2026-11-10.md) | Bytes + manifiesto/reachability | 5 cortes; regeneración global sigue bloqueada |
| **F4** · bisección de ciclos | [3 overrides, reatribución +24/+9](../research/runtime/f4-cycle-bisect-2026-11-10.md) | Escenario headless, 840 frames, estado idéntico | Una celda; no demuestra equivalencia global de ciclos |
| **R03** · selector de extras | [xflags, censo corregido](../research/runtime/r03-extras-selector-2026-11-10.md) | Traza estática + censo de 174.015 registros | **Ningún nibble >7**: 8–F no naturales; `0x8064` despacha 6/4 |
| **R03** · overrides C pendientes | [trabajo mínimo por slot](../research/runtime/r03-overrides-audit-2026-11-10.md) | Estático | 5 adaptadores + wrapper E + registro; E/F sin lector |
| **R03** · despacho forzado 9/B/F | [9→3E0E, B→3F64, F→4D02](../research/runtime/r03-forced-9bf-2026-11-10.md) | Headless forzado + estático | Handlers guest, sin override C; E/F sin lector; no natural |
| **R03** · despacho runtime de slots | [natural 6/4; forzados 8/A/E](../research/runtime/r03-slot8-runtime-2026-11-10.md) | Headless + `KOFXI_RAM_POKE` | 8/A/E forzados; no semántica ni alcance natural |
| **R03** · consumidores de extras | [mapa slot/campo/lector](../research/runtime/r03-extras-consumers-2026-11-10.md) | Estático + artefacto | E/F sin lector; 090758 sin alcance probado |
| **R01** · IRQ en callees de `0C3B34` | [37/37 casos, 18 sitios](../research/runtime/r01-0c3b34-irq-callees-2026-11-10.md) | Dirigido sintético con TMU0 real | 0/10 callees alcanzables con los fixtures R01; falta fixture natural |
| **R01** · IRQ dual de `0A2060` | [dos polls, 2 IRQ/RTE](../research/runtime/r01-0a2060-irq-2026-11-10.md) | Dirigido sintético con TMU0 real | Handler sintético; no es aceptación runtime |
| **R01** · E2 `0CF610` | [96 celda + 219 coordinador](../research/runtime/r01-078f80-e2-2026-11-10.md) | Dirigido + HAL trace | `079130` original; sin aceptación runtime |
| **R01** · composición de callees | [77 casos, 10 compuestos/2 excluidos](../research/runtime/r01-callees-compose-2026-11-10.md) | Dirigido sintético + IRQ | `092C28/086F54` excluidos; sin natural/replay |
| **R01** · `0A2060` natural | [12/12 sin IRQ y 12/12 con IRQ](../research/runtime/r01-0a2060-natural-2026-11-10.md) | Fixtures naturales versus + diferencial | Mismo runtime; IRQ sintética; no cierra 38 callees ni tipo5 |
| **R01** · caller A029 headless | [670 EQUAL, 6967; variante 189/90](../research/runtime/r01-a029-context-headless-2026-11-10.md) | Runtime headless, mismo binario | 0840FA no ejercitada; no es aceptación |
| **R01** · auditoría de cinco puentes | [estado y E2/E3](../research/runtime/r01-bridges-audit-2026-11-10.md) | Estático + E1 | Ningún puente retirado; replay Mac y callees pendientes |
| **R01** · EC94 B/C/D/E | [250 casos, 2250 guards](../research/runtime/r01-ec94-bcde-2026-11-10.md) | Dirigido sintético, IRQ en 4D9C | Los 12 EC94 tienen C; sin ejecución natural; callees siguen originales |
| **R01** · grupo A EC94 restante | [219 casos, 1525 guards](../research/runtime/r01-ec94-remaining-2026-11-10.md) | Dirigido sintético | 5588/56F4/5854/5B42/5C38; sin ejecución natural; grupo B/C/D/E pendiente |
| **R01** · par EC94 `4ACE/4C32` | [58 casos, 290 guards](../research/runtime/r01-ec94-pair-2026-11-10.md) | Dirigido sintético | Sin ejecución natural; callees siguen originales |
| **R01** · callees `0C62D6/0939B0/BF808` de `0C3B34` | [recuperación, runtime y diferencial](../research/runtime/r01-c3b34-callees-2026-11-10.md) | Dirigido sintético + runtime | 0939B0 6/6 y los tres 670 EQUAL; 0C62D6/BF808 sin ejecución natural; no cierra R01 |
| **R01** · candidato combinado headless | [siete overrides, 670 EQUAL](../research/runtime/r01-combined-headless-2026-11-10.md) | Runtime headless | 0C6338/0A2060/0939B0 ejecutados; 0C3B34/0C6200/0C62D6/BF808 sólo seleccionados; no sustituye Mac ni cierra R01 |
| **F4** · esquina/pared Ash vs Oswald | [celda dirigida](../research/runtime/f4-corner-2026-11-10.md) | Runtime headless | Una celda/escenario; clamp 1504 no atribuido a un cuerpo; 2 frames con ciclos distintos bajo `all` |
| **R01** · inventario `0C6338`/`0C0D67xx` | [reconciliación](reconciliacion-inventario-0c6338-2026-11-05.md), [unit vs manifiesto](inventario-unit-vs-manifest-2026-11-10.md) | Estático | Runtime, C escrito, aceptación; call/reachability no regenerados |
| **R01** · captura Arcade manual | [captura y guardas](../research/runtime/r01-arcade-manual-2026-11-09.md), [JSON de guardas](../research/runtime/r01-arcade-guards-2026-11-09.json) | Replay + snapshots | Fixture, contraste C e independencia; el replay Linux no reproduce el flujo |
| **R01** · replay Linux de la captura | [límite de reproducción](../research/runtime/r01-arcade-replay-linux-2026-11-09.md) | Replay | Que la captura macOS sea inválida; solo muestra una diferencia de flujo/plataforma |
| **R01** · callees `0A377A`/`0A3806` | [verificación y adaptador ABI](../research/runtime/r01-lateral-0a377a-0a3806-2026-11-09.md) | Dirigido | Aceptación natural, IRQ, partida y retirada de los cuatro callsites |
| **R01** · getters de estado `0BC6D4/0BC714/0BC734` | [recuperación y contrato](../research/runtime/r01-state-globals-0bc6d4-2026-11-09.md) | Dirigido | Callers del dispatcher, activación runtime y aceptación |
| **R01** · limpieza `0A082E`/`0A0906` | [contrato sintético](../research/runtime/r01-object-cleanup-0a082e-2026-11-09.md) | Dirigido | Cola con éxito, IRQ, ciclos, activación natural y aceptación |
| **R01** · reconciliación de comparadas | [traza de funciones del resolver](../research/runtime/r01-resolvers-reconcile-2026-11-09.md) | Comparación existente + traza opt-in | Verificación independiente, 16 MiB completos, ciclos, IRQ y aceptación |
| **R02** · forwarder `0x8C096792` / A031 / A03A | [forwarder en C, ciclos y runtime](../research/runtime/r02-forwarder-2026-11-08.md) | Comparación sintética + diferencial de escenarios forzados | Aceptación de gameplay natural, IRQ, registros volátiles, corpus completo y retirada de los demás puentes |
| **R02** · selección por defecto de A031/A03A | [decisión opt-in estricta](../research/runtime/r02-forwarder-2026-11-08.md) | Código + smoke de `kofxi_boot` | No es diferencial de partida ni aceptación natural; sólo fija que no se activan sin nombrarlos |
| **R02** · hueco IRQ del adaptador | [diseño y bloqueos](../research/runtime/r02-adapter-irq-gap-2026-11-10.md) | Análisis estático + auditoría | No implementado; falta poll de entrada, calls->poll y PR |
| **R02** · airthrow normal | [178, 10 daño, sin medidor](../research/runtime/r02-airthrow-normal-2026-11-10.md) | Headless natural + control P2 suelo | Una sesión; no es aceptación ni cubre whiff/escape |
| **R02** · ruta natural 233/234/235 | [PASS air grab, A031=28](../research/runtime/r02-gate-233-2026-11-10.md) | Headless natural + control | Air grab `j.63214,63214+E`, ambos en aire y medidor ≥224; falta control C/D, IRQ y partida |
| **R03** · UNI recuperado | [cobertura de tablas](../research/runtime/uni-full-dispatch-coverage-2026-10-23.md), [E/helper](../research/runtime/uni-extra-e-recovery-2026-10-24.md), [verificadores Linux](../research/runtime/r03-extra-verifiers-linux-2026-11-08.md) | Dirigido | Rutas 8/9/A/B/F, E y modos no observados; activación runtime, IRQ fuera del camino E y partida |
| **R04** · EQ-01 / referencia original | [identidad EQ-01](../research/runtime/eq01-original-code-identity-2026-10-22.json), [probes](../research/runtime/eq01-original-input-probes-2026-10-22.json), [referencia Flycast](../research/runtime/flycast-original-ref-2026-10-18.md), [hash RAM/VRAM/Ctx/ARAM](../research/runtime/state-hash-r04-2026-11-08.md) | Referencia | Alineación completa de status/inputs/polls; el hash no incluye dispositivos/registros de audio |
| **R05** · rendimiento Windows | [perfil con presentación](../research/runtime/cached-readback-windows-2026-10-23.md), [freeplay](../research/runtime/windows-freeplay-performance-2026-10-22.md) | Rendimiento | Fullspeed sostenido con audio/ventana |
| **R05** · rendimiento macOS (medición lateral) | [medición macOS arm64](../research/runtime/f7-macos-performance-2026-11-05.md), [Flycast vs recomp](../research/runtime/bench-flycast-vs-recomp-2026-11-05.md) | Rendimiento | R05 es Windows; aquí no hay p99 por frame, partida completa ni combate en Flycast |
| **Origen del ROM** | [incidente del ROM modificado](../research/runtime/rom-mod-incident-2026-11-05.md), [checksums públicos](../rom-checksums.md) | Estático + verificación | Que una copia descargada sea la correcta: el manifiesto fija el hash `6374d8cf…` y `make verify-rom` lo comprueba |

## Fases

| Fase | Evidencia primaria | Tipo | Qué no acredita |
|---|---|---|---|
| **F0** · inventario/base | [resumen](../decomp/kofxi/function_manifest_summary.md), [reconciliación](reconciliacion-inventario-0c6338-2026-11-05.md) | Estático | Unión global; alcanzabilidad runtime; cuerpos ejecutados |
| **F1** · laboratorio | [comparador](../reports/f1-comparator-lab-2026-10-08.md) | Infraestructura | Cobertura de todos los frentes |
| **F2** · scripts/animación piloto | [Sec10 dispatch](../reports/f2-sec10-dispatch-2026-10-08.md) | Piloto | Generalización a todos los handlers |
| **F3** · contacto Ash | [cierre acotado F3](../research/runtime/f3-closure-2026-10-10.md) | Piloto | Roster, CPU, RAM global |
| **F4** · gameplay | [Sec4 lift](../research/runtime/f4-sec4-opcode-lift-2026-10-22.md), [movimiento por frame](../research/runtime/f4-movement-perframe-2026-10-11.md) | Pilotos dirigidos | Matriz completa personaje × mecánica |
| **F5** · juego/servicios | [flujo arcade](../research/runtime/f5-arcade-flow-2026-10-11.md), [pantallas finales](../research/runtime/f5-final-screens-2026-10-11.md) | Recorridos parciales | Ciclo completo, audio, entrada y persistencia |
| **F6** · cierre de fallback | Sin cierre; el corpus con `DREAM_DEV_INTERPRETER=OFF` sigue pendiente | — | H1/H2 no demostrados |
| **F7** · escritorio | [matriz](../research/runtime/f7-desktop-matrix-2026-10-13.md), [Windows MSVC](../research/runtime/f7-windows-msvc-2026-10-18.md), [macOS headless](../research/runtime/f7-macos-headless-2026-11-05.md), [macOS ventana](../research/runtime/f7-macos-window-2026-11-05.md), [macOS input](../research/runtime/f7-macos-input-2026-11-05.md), [macOS input físico](../research/runtime/f7-macos-physical-input-2026-11-05.md), [macOS rendimiento](../research/runtime/f7-macos-performance-2026-11-05.md), [macOS flash](../research/runtime/f7-macos-flash-2026-11-05.md), [menú de sistema](../research/runtime/f7-macos-system-menu-2026-11-05.md), [Linux headless](../research/runtime/r01-linux-headless-2026-11-08.md), [soak Linux](../research/runtime/f7-linux-headless-soak-2026-11-08.md), [incidente del ROM](../research/runtime/rom-mod-incident-2026-11-05.md) | Build/regresión + rendimiento | Sesión completa, mando físico, audio juzgado de oído, escritura de flash, combate completo, rendimiento aceptado por plataforma; el soak Linux no mide presentación, audio ni p99 |
| **F8** · consolas | Sin toolchain/equipo | — | Viabilidad no demostrada |
| **F9** · entrega | Sin paquete autónomo | — | Instalación/actualización no demostradas |

## Estados que este índice no cambia

- R01 sigue abierto con cinco puentes semánticos.
- R04 no se cierra con un replay del mismo runtime.
- R05 no se cierra con una media headless.
- R05 no se cierra con la medición de macOS: es Windows, con audio y plazos por frame.
- El decomp y el runtime solo corresponden al ROM original (`6374d8cf…`); un zip modificado compila otro juego aunque arranque.
- F7 no se cierra con un build headless de macOS.
- Ningún conteo de funciones o casos es un porcentaje de juego terminado.
