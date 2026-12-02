# R01 — Integración runtime opt-in de la composición `08258C` → `0A2060`

Fecha:2026-10-25. Base publicada:`3c5ab7e`. Continúa la
[composición transitiva cola→dispatcher](a029-event-queue-dispatch-composition-2026-10-25.md)
y el
[replay del caller ampliado](a029-event-queue-composition-2026-10-25.md).
**Se registra un override opt-in por nombre/dirección; no es default ni `all`, no
retira bridges, no cambia la ruta emitida de producción y conserva el resume
interno original.**

## Implementación

- `recomp/devices/uni_a029_event_abi.h`: `A029EventCounters` con `entries`,
  `returns` y `from_08258c`. El adaptador `call_a029_event_dispatch<Original>`
  incrementa `entries` al entrar, `from_08258c` cuando el PR de entrada es el
  sitio de llamada del bucle (`0x8c0825ba`) y `returns` al salir. Son observación,
  no aceptación.
- `recomp/devices/uni_manual.cpp`: nuevo opt-in explícito
  `uni_a029_event_dispatch` / `0x8c08258c`. Registra `0x8c08258c` como
  `call_a029_register_body<uni_a029_08258c_regs, a029_context_original_guest, true>`,
  es decir, el bucle C compone su propio sitio `0A2060` con el cuerpo C del
  dispatcher; los 38 callees directos y la transformación tipo5 siguen originales.
  `report_a029_event_dispatch_entries` imprime los contadores del bucle y del
  dispatcher. No se toca la semántica de `uni_a029_context_regs`.
- `recomp/CMakeLists.txt`: `decomp/kofxi/src/uni_a029_0a2060_regs.c` añadido a
  `kofxi_devices` para que el cuerpo compuesto enlace en `kofxi_boot`.

## Receta

Desde entorno VS `vcvars64.bat`:

```text
cmake --build build/recomp-win-window --target kofxi_boot --parallel 8

$env:KOFXI_C_FUNCS='none'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261022T225839.946421Z --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --render-digests --present-mode immediate --keyframe-every 3650 --out artifacts/arcade-runs/a029-event-dispatch-control-20261025-01

$env:KOFXI_C_FUNCS='uni_a029_event_dispatch'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261022T225839.946421Z --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --render-digests --present-mode immediate --keyframe-every 3650 --out artifacts/arcade-runs/a029-event-dispatch-candidate-20261025-01
```

Comparador sin modificar, con el CSV de renders del control, `--expected-renders
3360`, los dos contadores/direcciones y las dos líneas de log exigidas:

```text
--expect-counter 'kofxi C a029_context_08258c:16003'
--expect-counter 'kofxi C a029_event_dispatch:245'
--address 0x8c08258c --address 0x8c0a2060
--expect-log-line 'kofxi C override selected: 0x8c08258c uni_a029_event_dispatch (queue+dispatcher, explicit opt-in)'
--expect-log-line 'kofxi C a029_event_dispatch origin_08258c=245 expected_pr=8c0825ba'
--out docs/research/runtime/a029-event-dispatch-replay-2026-10-25.json
```

## Resultado

**PASS.** Control y candidato comparten el ejecutable SHA-256
`da0a4e907c74ac5caa56fa5eb93ed885b91d50c155dc18b7aeec1ec32c11f505`. 3651 frames
completos, 20 binarios (snapshots RAM/CPU finales 3650, audio, flashes incluidos)
y 3360 renders iguales; flujo de frames idéntico, sin diferencias iniciales.

Líneas del candidato (`stderr.txt`, SHA-256 `7943acb24ba4b630c8a61c8961b34a380faf70fa0c652189b4122be2737d7089`):

```text
kofxi C override selected: 0x8c08258c uni_a029_event_dispatch (queue+dispatcher, explicit opt-in)
kofxi C a029_context_08258c: entries=16003 returns=16003
kofxi C a029_event_dispatch: entries=245 returns=245
kofxi C a029_event_dispatch origin_08258c=245 expected_pr=8c0825ba
```

## Alcance de la evidencia

- **16003 entradas reales al bucle C `08258C`** (entradas=retornos). Es más que
  las 12825 del [caller de contexto](a029-event-queue-composition-2026-10-25.md)
  porque el override directo intercepta las tres llamadas emitidas al bucle
  (`0x8c09933c`, `0x8c0aace4`, `0x8c0bf476`), no solo la del adaptador de
  contexto. 3178 entradas proceden de los dos sitios que aquel corpus no cubría.
- **245 entradas reales al dispatcher C `0A2060` compuesto**, no colas vacías:
  cada una es un drenaje no vacío del bucle que alcanza el cuerpo del dispatcher.
  Las 245 provienen del propio sitio de llamada del bucle
  (`origin_08258c=245`, PR `0x8c0825ba`); entradas=retornos, sin salidas no
  locales del dispatcher en este corpus.
- Con que frames, RAM/CPU finales, audio, flashes y 3360 renders coincidan con el
  control, el par C cola+dispatcher reproduce al par emitido en el corpus natural,
  no solo en fixtures dirigidos.

## Límites

- Aceptación por escenario del mismo runtime en el corpus Duck/Gato grabado; no
  es prueba independiente del SH-4/PVR ni cubre todas las rutas de construcción
  del dispatcher. La igualdad de RAM cubre los snapshots capturados, no cada
  instrucción.
- El override es opt-in por nombre/dirección, nunca default ni `all`; la ruta de
  producción emitida sigue llamando al dispatcher original y el resume interno
  original se conserva. No se retira ningún bridge semántico (siguen cinco).
- Los 38 callees directos y la transformación tipo5 del dispatcher no se
  componen; siguen originales explícitos. No se acredita recuperación semántica
  completa de `0A2060`.
- No hay aceptación temporal/calendario: la puerta R04 (`0500` variantes 1/2 y
  `0706..0709`) sigue abierta y las diferencias Holly raw no se normalizan.
- Las 245 entradas no demuestran terminación de todas las rutas de descriptor;
  los sondeos dirigidos con límites/faults siguen retenidos como tales.
- El generador completo del manifiesto (`generate_function_manifest.py`) no se
  ejecuta: con el índice runtime actual aborta en `0x8c0991be` (informe
  multi-dirección sin campos planos) y, sorteando esa comprobación, su salida
  reduciría estados derivados y quitaría `runtime_acceptance` a entradas ausentes
  del índice. Por eso el inventario se actualiza por edición puntual y el resumen
  con `render_function_manifest_summary.py`; la alineación queda pendiente.

## Regresiones repetidas en el mismo binario

La composición dirigida `--queue` se repitió tras el cambio de cabecera y su
salida es byte-idéntica a la publicada (SHA-256
`7b4a32546072da66e4a643c61d869f825952fcbf2054dc381a220212e1ace7ae`):

```text
PASS dispatcher_queue_composition=2432 guards=14328 dispatcher_entries=261280 counter_interventions=80 instruction_crosschecked=2048 irq_cases=288 irq_deliveries=18 nonlocal_exits=3 ... runtime_registered=0 independent_CPU=0 temporal_acceptance=0
```

Snapshot dirigido SHA-256 `a9ef445c7a1900cba292a5738ccc6c4395843594ac5807235b791c78c3eb5f04`.

## Puertas y continuación

- [x] Override opt-in de runtime para la composición cola→dispatcher, sin
  cambiar `uni_a029_context_regs` ni la ruta de producción.
- [x] Replay natural de 3651 frames exigiendo entradas C efectivas al dispatcher
  (245) y su origen en el bucle (245), con finales/renders iguales al control.
- [x] Composición dirigida `--queue` reproducida sin cambio tras la integración.
- [ ] Cobertura/cierre transitivo de `0A2060` (callees directos y tipo5) y
  `076808`/`078F80`; aceptación temporal independiente (R04). No se cierra R01.
