# R01 — Dispatcher `0C6338` transcrito y verificado en aislado

Base: `7e3849a`. El [contrato de registros de `0C3B34`](a029-resource-handler-regs-2026-10-24.md)
quedó `verified` pero fuera del dispatcher. Este lote transcribe el dispatcher
`0C6338` completo, conserva su frame privado y enruta el sitio de selector bajo
al cuerpo verificado. No se relaja ningún comparador.

Resultado: **PASS** del contrato aislado. `uni_a029_0c6338_regs` queda `verified`
en ese dominio. El dispatcher de producción **sigue usando el original**, A029
conserva sus **seis puentes** y `integrated_runtime`/`accepted_scenario`
permanecen nulos. Un PASS dirigido no cierra R01.

## Qué se transcribió

`decomp/kofxi/src/uni_a029_0c6338_regs.c` reproduce el cuerpo emitido completo
(`artifacts/a029-6338-emitted.txt`, 594 líneas): prólogo `sts.l pr` + 36 bytes de
frame, selector en `frame+34`, cursor y flags en `frame+14/+12/+10`, la
alineación `tst #3` de `0x8c0c635e`, los cuatro sitios de llamada
(`0x8c0c63fc`→`0C6200`, `0x8c0c6428` tabla `8C12CA70`, `0x8c0c647e` tabla
`8C12CAE8`, `0x8c0c64b8` tabla `8C12EC94`) y el epílogo de `0x8c0c64f0`.

Los callees siguen originales mediante `calls->invoke`, que ejecuta
instrucciones con el `Ctx` completo. El frame es memoria guest real, de modo que
los spills quedan visibles para quien los lea después. Se conservan las cargas de
ciclo emitidas y el `poll` de entrada. El retorno fija `pc=pr` tras restaurar el
frame; no se replica la tabla interna de reanudación del emisor.

## Ruteo del sitio `0x8c0c647e`

El cuerpo C no tiene caso especial: igual que el emitido, el sitio pasa por
`calls->invoke` y el verificador registra el override
`0x8C0C3B34 → fn_8c0c3b34`, que ejecuta `uni_a029_0c3b34_regs`. Así la lista de
llamadas observada coincide con la del original en destino y contexto, en vez de
saltarse la entrada del callee. `CAE8[58/59/74]=0x8C0C3B34`; el resto de destinos
de `CA70`, `CAE8` y `EC94` sigue interpretado.

## Evidencia ejecutada

Target `kofxi_verify_uni_a029_0c6338_regs`, referencia
`uni_a029_0c6338_original.inc` extraída del emisor (`--address 8c0c6338
--namespace dispatch_original`) y comparada contra el cuerpo C sobre el snapshot
completo del frame 3650:

- **5540 casos**: 14 selectores de matriz (`00/07/1A/3F/60/9F/DF/E0/E1/EF/FF/100/107/1000`),
  cuatro actores, cuatro perfiles (éxito, actor nulo, fallo de primera
  asignación, fallo de segunda), dos alias de pila (`8C00E000`/`AC00E000`), RAM
  rápida y ordinaria, dos alineaciones de cursor, words extremas y gate de
  `actor+0x59C & 4`; más barrido `0..255` y `0x100..0x107` por actor.
- Comparación de **Ctx completo**, RAM completa de **16 MiB sin excluir pila**,
  **todos** los accesos RAM en orden, y **contexto exacto por llamada**.
- Los cuatro sitios RTS se ejercitan en los 5540 casos (`RTS=5540`) y hay
  **35836 controles negativos** (ciclos, registro, FPU, dos regiones RAM,
  longitud de llamadas y SP de callee) que deben fallar al corromperse.
- `skipped` de esta prueba: **0**; bytes RAM excluidos: **0**.
- El run de instrucciones completo debe terminar en `0x8c0c64f0`; el `pc` se
  normaliza solo para la comparación final, porque `publish()` no lo copia.

Barrido rápido previo, mismo binario: 5 casos y 33 controles.

## Correcciones del arnés

1. `run(..., return_to)` paraba en el primer `rts` cuyo destino igualaba
   `return_to`. La recursión `0C0AE6 → 0C6338 → 0C1A60` retorna a
   `0x8c0c642c`, que es también el destino del sitio llamante del dispatcher.
   Solución: registrar los mismos wrappers en `register_functions` y usar
   `call_translated=true`, de modo que cada llamada tenga frame host propio
   mientras los cuerpos siguen interpretados.
2. El caso `0x100/profile=1` divergía porque `context+0x10=0` hace leer la
   ventana BIOS en `0x59C`, y restaurar solo `memory.ram()` filtraba esa
   escritura al replay. Solución: restaurar con `memory.undo_journal()` (cubre
   RAM y BIOS) y añadir el guard `journal undo did not restore RAM`; se retiró el
   memcpy de RAM.

## Límites declarados

- **Entry-only**: sin tabla de reanudación interna ni aceptación de IRQ durante
  el cuerpo; `poll` solo en la entrada.
- **FPSCR = 0** (PR=SZ=0); el cuerpo no toca FPU, pero no se ejercita otro valor.
- Actor, contexto y argumentos deben caer en RAM ordinaria; sin fixtures
  históricos (`skipped=1` de la suite general).
- El cuerpo **no** está registrado en el dispatcher de producción: el adaptador
  con contexto completo y el cambio del call site son el siguiente sublote.
- Los callees son originales; ninguno se cuenta como retirado, y `0C3B34` solo
  se sustituye dentro de este verificador.
- Tamaño del cuerpo sigue siendo el automático del manifiesto (`410`), sin
  medición propia.

## Receta

```powershell
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_0c6338_regs --parallel 3
build/recomp-win-window/kofxi_verify_uni_a029_0c6338_regs.exe decrypted/ax3201p01.fmem1.dec artifacts/arcade-runs/a029-leaf-control-20261024-02/keyframe-0000003650.ram --quick
build/recomp-win-window/kofxi_verify_uni_a029_0c6338_regs.exe decrypted/ax3201p01.fmem1.dec artifacts/arcade-runs/a029-leaf-control-20261024-02/keyframe-0000003650.ram
tools/window-sdk/python312/python.exe -m unittest discover -s tests -p 'test_a029*.py'
```

`CASE_ONLY=<sel>/<actor>/<profile>/<alias>/<fast>/<align>/<words>/<gate>` corre un
solo caso.

Salida final registrada:

```text
PASS DISPATCHER_REGS cases=5540 guards=35836 full_ram_bytes=16777216 excluded_ram_bytes=0 complete_ctx=1 exact_callee_contexts=1 ordered_accesses=all_RAM fpscr=0
PROFILES success=2852 null_actor=896 first_allocation_fail=896 second_allocation_fail=896 RTS=5540
```

Suite Python: 13 pruebas, `OK`. Hashes SHA-256 del lote:
`uni_a029_0c6338_regs.c` = `7CC2E8403766C531A7F551805BD18188133285BB9F2BFF216301492482DE3D7E`,
verificador = `249757CB42E871A12FE8A55BBE71976C3EC1B45B1F22518E12B6D94C229D72C6`.

Continuación: adaptar el call site del dispatcher de producción para pasar el
`Ctx` completo y este frame, verificar la composición, y solo entonces retirar el
bridge directo. Después, los callees restantes y `0824B8`.
