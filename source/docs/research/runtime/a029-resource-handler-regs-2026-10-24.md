# R01 — Contrato de registros/frame de `0C3B34` aceptado en aislado

Base: `b3bd4cf`. El [prototipo semántico](a029-handler-stack-contract-2026-10-24.md)
falló porque sustituyó el marco guest por locales host y `0BF808 → 010978 →
02A4C0` publica bytes previos de ese marco en RAM de comandos. Aquí no se
relajan comparadores: se conserva el frame **físico** del handler y se llama a
los diez callees con el `Ctx` completo vivo.

Resultado: **PASS** del contrato aislado de registros/FPU/frame. El cuerpo
`uni_a029_0c3b34_regs` queda `verified` en ese dominio. El dispatcher `0C6338`
**sigue seleccionando el handler original**, A029 conserva sus **seis puentes**
y `integrated_runtime`/`accepted_scenario` permanecen nulos. Un PASS dirigido no
cierra R01 ni sustituye la aceptación runtime.

## Qué se transcribió

`decomp/kofxi/src/uni_resource_regs.c` reproduce el cuerpo emitido completo:
prólogo de 52 bytes (r8, PR y 44 de locales), ambas asignaciones con sus dos
caminos de fallo y cleanup, la rama especial del selector 74, la rama general
con `0939B0`, los stores de descriptor/flags/posición/offset, el store FPU SZ y
los dos finalizadores `0C62D6`, además del `0BF808` y del `0A2060` condicionado
por `actor+0x59C & 4`.

Los diez destinos directos siguen originales mediante `calls->invoke`, que
ejecuta las instrucciones con el mismo `Ctx` (sin stubs ni C semántico
intermedio). El frame es memoria guest real: los spills quedan visibles para
quien los lea después. Las únicas palabras host son los argumentos de la API.

Se conservan las cargas de ciclo emitidas y el `poll` de entrada. El retorno
fija `pc=pr` tras restaurar frame; no se replica la tabla interna de reanudación
del emisor.

## Evidencia ejecutada

Target `kofxi_verify_uni_resource_regs`, referencia `uni_resource_original.inc`
extraída del emisor y comparada contra el cuerpo C sobre el snapshot completo
del frame 3650:

- **960 casos**: cuatro actores, selectores `3A/3B/4A`, perfiles éxito,
  actor nulo, fallo de primera asignación y fallo de segunda, dos alias de pila
  (`8C00E000`/`AC00E000`), RAM rápida y ordinaria, dos alineaciones de cursor y
  words extremas.
- Comparación de **Ctx completo**, RAM completa de **16 MiB sin excluir pila**,
  **todos** los accesos RAM en orden, y **contexto exacto por llamada**.
- Los cuatro sitios RTS previstos se ejercitan (`192/192/192/384`) y hay
  **6720 controles negativos** (ciclos, registro, FPU, dos regiones RAM,
  longitud de llamadas y SP de callee) que deben fallar al corromperse.
- `skipped` de esta prueba: **0**; bytes RAM excluidos: **0**.

Barrido rápido previo, mismo binario: 12 casos y 84 controles.

Los accesos ahora sí coinciden en `8C13DBE0`, el contraejemplo que rechazó al
prototipo semántico: el valor original es el byte previo del frame, no una
constante C.

## Límites declarados

- **Entry-only**: sin tabla de reanudación interna ni aceptación de IRQ durante
  el cuerpo; `poll` solo en la entrada.
- **FPSCR = 0** (PR=SZ=0). El store de FR0 tiene rama SZ pero no se ejerció.
- Actor, contexto y argumentos deben caer en RAM ordinaria; sin fixtures
  históricos (`skipped=1` de la suite general).
- El cuerpo **no** está registrado en el dispatcher: el adaptador con contexto
  completo y el cambio del call site son el siguiente sublote.
- Los diez callees son originales; ninguno se cuenta como retirado.
- Tamaño del cuerpo sigue desconocido en el manifiesto; no se deduce del
  comentario emitido.

## Receta

```powershell
cmake --build build/recomp-win-window --target kofxi_verify_uni_resource_regs --parallel 3
build/recomp-win-window/kofxi_verify_uni_resource_regs.exe decrypted/ax3201p01.fmem1.dec artifacts/arcade-runs/a029-leaf-control-20261024-02/keyframe-0000003650.ram --quick
build/recomp-win-window/kofxi_verify_uni_resource_regs.exe decrypted/ax3201p01.fmem1.dec artifacts/arcade-runs/a029-leaf-control-20261024-02/keyframe-0000003650.ram
tools/window-sdk/python312/python.exe -m unittest discover -s tests -p 'test_a029*.py'
```

Salida final registrada:

```text
PASS RESOURCE_REGS cases=960 guards=6720 full_ram_bytes=16777216 excluded_ram_bytes=0 complete_ctx=1 exact_callee_contexts=1 ordered_accesses=all_RAM fpscr=0
PROFILES success=384 null_actor=192 first_allocation_fail=192 second_allocation_fail=192 RTS=192,192,192,384
```

Continuación: adaptar el call site del dispatcher para pasar el `Ctx` completo y
este frame, verificar la composición, y solo entonces retirar el bridge directo.
