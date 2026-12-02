# R01 — Composición transitiva `08258C` → `0A2060` (cola C + dispatcher C)

Fecha:2026-10-25. Base:`41d16b0`. Continúa el
[cuerpo aislado del dispatcher](a029-event-dispatch-holly-fpu-2026-10-25.md) y la
[cola con dispatcher original](a029-event-queue-composition-2026-10-25.md).
**Se enlaza el cuerpo C del dispatcher detrás del cuerpo C de la cola; no se
registra un override en runtime ni se retira ningún bridge ni la ruta original.**

## Implementación

- `recomp/devices/uni_a029_context_abi.h`: nuevo parámetro de plantilla
  `bool ComposeEvent=false`. Con `ComposeEvent=true`, el `invoke_regs` del
  adaptador de registros enruta el destino `0x8c0a2060` a
  `call_a029_event_dispatch<Original>` (el cuerpo C del dispatcher) y propaga ese
  flag a los callees compuestos. Con el valor por defecto el destino sigue siendo
  el original explícito. El flag es opt-in del verificador; ningún llamante de
  producción lo activa.
- Los 38 callees directos del dispatcher y la transformación indirecta de tipo5
  siguen siendo llamadas guest originales por `Original`; la composición no
  sustituye callees por stubs.
- `recomp/scripts/export_uni_event_reference.py`: además del cuerpo emitido del
  dispatcher, extrae el cuerpo emitido del bucle `0x8c08258c` al mismo namespace
  `event_original`. Valida que ese cuerpo llame exactamente al dispatcher
  (`0x8c0a2060`/`fn_8c0a2060`) y tenga un único `rts`; si cambia, aborta. El
  emitido de la cola llama al emitido del dispatcher, así que una sola
  comparación emitido-vs-C cubre ambos cuerpos.

## Receta

Desde entorno VS `vcvars64.bat`:

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_event_dispatch --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --queue
```

Salida final `artifacts/a029-dispatch-queue-20261025.txt`:

```text
PASS dispatcher_queue_composition=2432 guards=14328 dispatcher_entries=261280 counter_interventions=80 instruction_crosschecked=2048 irq_cases=288 irq_deliveries=18 nonlocal_exits=3 gates_P1_P2_alignment=1 byte_counts=0..255 full_ctx_cycles=1 full_ram=16777216 ordered_accesses_PC=1 callee_contexts=1 poll_contexts=1 device_cycles=1 C_queue_C_dispatcher_composed=1 original_nested_callees=1 runtime_registered=0 independent_CPU=0 temporal_acceptance=0
```

## Dominio y comparación

Referencia:`event_original::fn_8c08258c` (cola emitida + dispatcher emitido).
Candidato:`call_a029_register_body<uni_a029_08258c_regs, a029_context_original_guest, true>`
(cola C + dispatcher C compuesto). Ambos comparten la misma tabla de callbacks y
el mismo hook de observación, de modo que el sitio de llamada de la cola también
se compara.

- **2048 casos** — counts byte `0..255` × dos rutas reales del dispatcher (gate
  inicial de rechazo o tipoF no soportado) × alias SP P1/P2 × alineación `0/2`.
  Se exige: Ctx/ciclos/RAM16MiB/VRAM8MiB/ARAM2MiB/G2/scheduler completos, accesos
  RAM ordenados con PC, calendario de ciclos de dispositivo, contextos de poll y
  de callee idénticos; `dispatcher_entries == count` con argumentos
  `r4=0xabcd0f00|i`, `r5=prefix+0x197594+i*4`, `PR=0x8c0825ba`, SP de entrada
  `-16`; `counter_reads == entries+1`; `r0=0`, SP restaurado y contador a cero.
- **2048 cruces con instrucciones originales completas** — el mismo dominio se
  reejecuta por el intérprete sin llamadas traducidas y debe coincidir en
  CPU/ciclos y RAM completa; RTS `0825d8` comprobado antes de normalizar solo su
  PC de reporte. `instruction_crosschecked=2048`.
- **96 casos de intervención del contador** — counts `0/1/2/127/128/255` ×
  rewrite a `0` o `3` en la primera entrada real al dispatcher × gates × alias ×
  alineación. Son 80 intervenciones efectivas; count0 no llama ni interviene. Se
  exige `entries == 0/1/3` y `counter_reads == entries+1`. No se presentan como
  comportamiento observado de un productor.
- **IRQ real** — 288 casos: prioridades `0/7/15` × máscaras `0/7/15` × BL sí/no ×
  pending sí/no × deadlines nunca/`0`/`33`/`100` × handler no local sí/no, con
  ciclos iniciales 32 y count 3. 18 entregas/RTE reales por `System`/INTC y 3
  salidas no locales; referencia y C coinciden en Ctx/ciclos/RAM/polls/contextos
  de callee/accesos/dispositivos/RTE y en la salida no local.
- **14328 controles negativos** — ciclos, FPUL, SP, byte del frame, contador,
  valor de acceso y SP del primer contexto callee.

## Límites

- La producción sigue llamando al dispatcher original: `08258C` no activa
  `ComposeEvent`. No hay registro runtime, replay natural ni aceptación por
  escenario de esta composición.
- La comparación es de un cuerpo aislado sobre fixtures dirigidos; no es prueba
  independiente del SH-4/PVR ni de todas las rutas de construcción del
  dispatcher. FPSCR de los casos base es trivial (excepto bits de alias/alineación).
- La referencia incluye el dispatcher emitido, por lo que una diferencia de reloj
  o de `next_event` de la frontera cola→dispatcher aparecería aquí; no aparece en
  este dominio (0 diferencias). Las diferencias temporales conocidas del corpus
  Holly/FPU siguen retenidas sin normalizar y su aceptación temporal es la puerta
  de calendario R04.
- Los 38 callees directos y la transformación tipo5 permanecen originales; no se
  cuenta la composición como retirada de bridges ni como cierre de R01.

## Regresiones repetidas en el mismo binario

| Modo | Resultado | Log |
|---|---|---|
| base | `PASS dispatcher_registers=465 nonreject=196 guards=4381` | `a029-dispatch-final-base-20261025.txt` |
| irq | `PASS dispatcher_irq=576 real_deliveries=42 nonlocal_exits=18` | `a029-dispatch-final-irq-20261025.txt` |
| ops | `PASS dispatcher_primitives=10976` | `a029-dispatch-final-ops-20261025.txt` |
| backedge | `PASS dispatcher_backedge_IRQ=30 real_TMU_deliveries=30 SPC_nonlocal_exits=15` | `a029-dispatch-final-backedge-20261025.txt` |
| holly | `PARTIAL dispatcher_holly=768 nonreject=464` (6 reloj, 2 next_event) | `a029-dispatch-final-holly-20261025.txt` |
| fpu | `PASS dispatcher_FPU=180 PR_SZ_combinations=4` | `a029-dispatch-final-fpu-20261025.txt` |

SHA-256 de los logs finales:

| Log | SHA-256 |
|---|---|
| `a029-dispatch-queue-20261025.txt` | `7b4a32546072da66e4a643c61d869f825952fcbf2054dc381a220212e1ace7ae` |
| `a029-dispatch-final-base-20261025.txt` | `b7b168403a75081a7b3d7b0a1c784ac40f6e5dd6f0fb15ef7e5a1ca8fa80c4a1` |
| `a029-dispatch-final-irq-20261025.txt` | `be79b3b84dc63e8043f3cd47514400dd374934912ec50d07780a7f45b4893f38` |
| `a029-dispatch-final-ops-20261025.txt` | `d83d490a28611c48f11637fa0421262ac233835a78ab6ad020b65df7831dd9fa` |
| `a029-dispatch-final-backedge-20261025.txt` | `0ddcb4a7424f8ed9cbcc7ef2305fa6955cc7c8e4695758014a2ba068aeaa08f4` |
| `a029-dispatch-final-holly-20261025.txt` | `376d272863c1fc3dd41bfe9d93def5e87c23fa2a9543c4ead1ff17e33e8aa898` |
| `a029-dispatch-final-fpu-20261025.txt` | `006e087202011c2d9e971c22fa45ee45fc05f541b593d54f676747f53ea09bf3` |

Snapshot SHA-256 `a9ef445c7a1900cba292a5738ccc6c4395843594ac5807235b791c78c3eb5f04`;
fuente emitida `acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5`;
referencia C++ generada (`uni_a029_event_original.inc`) SHA-256
`a11b8bc9f5a267156dedc817404a8735798293b4543160f84b728b2c1e122263`.

## Puertas y continuación

- [x] Composición transitiva cola→dispatcher comparada sobre 2048+96+288 casos
  con dispatcher C compuesto y callees originales explícitos.
- [x] IRQ real del par cola+dispatcher (288 casos, 18 entregas, 3 salidas).
- [ ] Integrar la composición como override opt-in de runtime y ejecutar el
  replay natural de 3651 frames exigiendo entradas C efectivas al contador
  `a029_0a2060` (no basta con contar colas vacías).
- [ ] Cobertura/cierre transitivo de `0A2060` y `076808`/`078F80`; aceptación
  temporal independiente (R04). No se cierra R01.
