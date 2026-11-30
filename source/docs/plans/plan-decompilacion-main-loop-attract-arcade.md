# Plan de decompilación del main loop: attract/demo y arcade

Fecha: 2026-09-23  
Savestate base: `/home/tortita/.local/share/flycast/kofxi_6.state`  
Proyecto Ghidra: `~/kofxi_atomis`

## Objetivo

Identificar y decompilar el flujo completo separando dos rutas que no deben
mezclarse:

```text
ATRACT / DEMO
warning → INSERT COIN → opening demo → pelea demo → regreso al attract

ARCADE
warning → INSERT COIN → entrada arcade → selección → pelea → victoria
       → next stage → siguiente pelea
```

La ruta arcade puede omitir `Leader Select`, combinarla con otra pantalla o
pasar directamente a `Order Select`. No se asignará un nombre a una pantalla
sólo por el valor de un estado.

## Evidencia establecida

- `kofxi_6.state` es el savestate correcto del warning/arranque.
- Sin inputs, el attract tarda aproximadamente 90 segundos en mostrar el
  opening demo.
- El opening demo contiene una pelea demostrativa; se observó Benimaru–Terry.
- Esa pelea pausada mostró `PC=0x8C0CB678`, estado `0x0201` y contador `0x152`.
- Por tanto, `0x0201` no identifica exclusivamente Player Select.
- `ForceFreePlay = yes` está presente, pero aún falta identificar la entrada
  exacta a arcade.
- `0x8C0CB596` contiene el store observado en `0x8C0CB678`; ese PC no es una
  función independiente.

## Reglas de evidencia

Cada conclusión conservará tres capas:

1. Captura visual sólo de la ventana de Flycast.
2. Evidencia runtime: PC, registros, estado, contador, flags, roster y tareas.
3. Evidencia estática: función, callers, globals, tablas y decompilación Ghidra.

Un estado aislado no basta para nombrar una pantalla. Los savestates de peleas
conocidas (`kofxi_2.state`, `kofxi_3.state`, `kofxi_4.state`) sirven para
calibración, no como sustitutos del slot 6.

## Fase 0 — Preparación

- Usar una sola instancia de `flycast-gdb`, puerto `3400`.
- Cargar `kofxi_6.state` para attract y arranque.
- No dejar daemons de pad duplicados.
- Registrar en cada JSON: slot, configuración, duración, inputs y breakpoints.
- No enviar `BTN_SELECT` salvo en una prueba etiquetada explícitamente como
  “con crédito”.
- Esperar el warning y el opening demo antes de armar watchpoints sensibles.
- Mantener `.hist/`, savestates, PNG y JSON temporales fuera del commit.

Artefactos esperados:

```text
/tmp/flycast-slot6-*.png
/tmp/attract-slot6-*.json
/tmp/arcade-slot6-*.json
/tmp/*.log
```

## Fase 1 — Scheduler y máquina de escenas

Exportar desde Ghidra y revisar callers de:

| Dirección | Papel de trabajo | Pregunta |
|---|---|---|
| `0x8C0950CC` | setter de estado | ¿qué estados escribe cada ruta? |
| `0x8C079B32` | registro de tarea | ¿qué callback queda activo? |
| `0x8C0CD84C` | selector UNI | ¿qué entradas producen `0..7`? |
| `0x8C0CD9C4` | dispatcher UNI | ¿qué callback instala cada selector? |
| `0x8C0CB596` | transición/contador | ¿qué eventos cierran una escena? |
| `0x8C0CB978` | update de tarea | ¿cuándo entra el preloader? |
| `0x8C0CBA64` | preloader | ¿qué recursos prepara? |
| `0x8C0CA038` | bootstrap de juego/roster | ¿es exclusivo de pelea real? |
| `0x8C0EC3DC` | decord | ¿qué recursos solicita attract? |
| `0x8C024208` | dispatcher comprimido | ¿qué carga corresponde a cada transición? |

Para cada función:

- exportar ASM y C con `scripts/ghidra/export_decomp.py`;
- anotar globals, literales de pool, callers y callbacks indirectos;
- crear funciones temporales para bloques sin límites sólo hasta validar sus
  boundaries;
- renombrar definitivamente sólo con evidencia estática y runtime.

Entregable: `docs/research/runtime/scene-scheduler-2026-09-23.md`.

## Fase 2 — Reconstruir el attract/demo

### 2.1 Opening demo

- Cargar slot 6 sin inputs.
- Capturar la ventana a 0, 30, 60, 90 y 120 segundos.
- Vigilar setters de estado, registro de tareas, `decord` y dispatcher de
  recursos.
- Correlacionar cargas `UNI`, `PAL`, `ADX`, `MAZ`, `PVR` y `DMX` con cada escena.
- Identificar la tarea que mantiene el opening y su condición de retorno.

### 2.2 Pelea demostrativa

- Capturar dos demos si el juego alterna entre peleas.
- Determinar si usan roster real, roster sintético o descriptores precargados.
- Leer de forma no mutante PC, estado, contador, flags, task pointer,
  descriptores y recursos.
- Registrar cómo termina la demo y qué función retorna a `INSERT COIN`.

Modelo esperado:

```text
attract task
  ├─ timeout / demo selector
  ├─ opening resource loader
  ├─ demo roster/descriptor bootstrap
  ├─ demo fight transition
  └─ return-to-attract
```

Entregable: diagrama de callbacks y tabla de estados del attract, cada uno con
captura visual.

## Fase 3 — Encontrar la entrada arcade

Ejecutar variantes aisladas desde un reload limpio del slot 6:

| Prueba | Inputs | Propósito |
|---|---|---|
| A | ninguno | confirmar que attract no entra a arcade solo |
| B | `BTN_START` | probar `ForceFreePlay` |
| C | `BTN_SELECT` + `BTN_START` | control con crédito |
| D | `BTN_START` durante `INSERT COIN` | separar start de servicio arcade |
| E | `BTN_START` durante opening demo | comprobar skip/entrada a modo |

Breakpoints prioritarios:

```text
0x8C0EA218  candidato Player Select
0x8C0699BC  candidato Leader Select
0x8C06E0F2  gate de evento/roster
0x8C0CA038  bootstrap de juego/roster
0x8C0CB596  transición común
0x8C0CB790  gate de combate
0x8C0CB978  tarea de transición
```

Watchpoints:

```text
0x8C27CB64  estado
0x8C27CB90  contador
0x8C27CB94  flags
0x8C369956  progreso de selección, si aparece
```

Entregable: `docs/research/runtime/arcade-entry-2026-09-23.md`.

## Fase 4 — Selección de equipo y orden

Cuando exista evidencia visual de una selección:

- detener la navegación y capturar la pantalla;
- localizar el input buffer y el consumidor del cursor;
- registrar creación de roster, IDs de personajes y flags CPU;
- separar Player Select, Leader Select y Order Select por pantalla, callback y
  estructura;
- capturar roster antes y después de cada confirmación;
- verificar dónde se escriben `team.leader`, `team.point` y los otros miembros.

Zonas candidatas:

```text
0x8C0EA218 / 0x8C0EA364  selección de personajes
0x8C0699BC / 0x8C06E0F2  roster y leader select
0x8C0CAD92               caller de inicialización de roster
0x8C0C9FF8 → 0x8C079B32 → 0x8C0CA038
```

Entregable: tabla por pantalla con PC, estado, callback, task, roster y
recursos.

## Fase 5 — Entrada a pelea y CPU-vs-CPU

- Confirmar cuándo termina selección y se crea la pelea.
- Activar `Cpu Select` (`0x8C35AB38 |= 0x80000`) después de identificar la
  entrada a combate. `CP` (`0x400`) es sólo el marcador Center Point y no
  convierte al jugador en CPU.
- Registrar roster, descriptor, vida, líder/point y control CPU de ambos lados.
- Vigilar `0x8C0CA038`, `0x8C0CB790`, `0x8C0CB978`, `0x8C0CB596` y el loader.
- Capturar el inicio y un momento del combate.

Entregable: `docs/research/runtime/arcade-fight-entry-2026-09-23.md` y JSON
reproducible de CPU-vs-CPU.

## Fase 6 — Victoria y next stage

No sustituir una victoria arcade con una pelea guardada de otro modo. Localizar:

- resultado de ronda y contador de rounds;
- callback posterior a KO/Time Over;
- selección del siguiente oponente;
- solicitud de `0614_next_stage.lz`;
- transición hacia la siguiente pelea.

Experimento:

1. usar la pelea arcade real con ambos lados CPU;
2. dejarla terminar naturalmente si es viable;
3. si se acelera, parchear sólo vida/tiempo en RAM y registrar el parche;
4. capturar la ventana DMA de `next_stage.lz`;
5. comparar estado, roster y stage antes/después.

Entregable: `docs/research/runtime/next-stage-transition-2026-09-23.md`.

## Fase 7 — Levantamiento C y pruebas

Después de confirmar callers, globals y comportamiento:

- renombrar en Ghidra;
- exportar C y ASM actualizados;
- escribir C en `decomp/kofxi/src/` sólo con interfaz estable;
- añadir stubs y pruebas de estructura/llamadas;
- ejecutar `make test` y `git diff --check`;
- documentar mutaciones e incertidumbres;
- exportar anotaciones y guardar el proyecto Ghidra.

Orden recomendado:

```text
scheduler → estados → callbacks → attract → entrada arcade
→ selección/roster → pelea → resultado → next stage
```

## Criterios de finalización

- attract y arcade tienen diagramas separados;
- cada transición tiene evidencia visual, runtime y estática;
- `0x0201`, `0x0302` y demás estados están clasificados por contexto;
- existe una ruta reproducible hasta la primera pelea arcade;
- existe una ruta reproducible desde victoria hasta next stage;
- `next_stage.lz` está correlacionado con una transición real;
- las funciones principales tienen nombre, callers, globals y C levantado;
- no se incluyen `.hist/` ni artefactos locales en el repositorio.

## Estado inicial

- [x] Validar `kofxi_6.state`.
- [x] Confirmar visualmente el opening demo tardío.
- [x] Confirmar pelea demo Benimaru–Terry.
- [x] Demostrar que `0x0201` puede ocurrir durante attract/demo.
- [x] Exportar la primera rebanada de funciones de escena en Ghidra.
- [x] Identificar el timeout de la tarea de selección y su callback posterior.
- [x] Encontrar la entrada arcade sin confundirla con attract.
- [x] Confirmar selección de equipo/orden visualmente.
- [ ] Confirmar pelea CPU-vs-CPU arcade.
- [ ] Confirmar victoria y `next_stage.lz`.
- [ ] Levantar y probar el C de las funciones principales.
