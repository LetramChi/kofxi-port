# Investigación de puentes — contrato de composición de `082616`

Fecha: 2026-10-25. Base: `98a65fe`. Este corte termina el estudio del contrato
pendiente tras la recuperación aislada de `0829AC`; **no integra ni retira** el
bridge. La nueva meta es investigar los cinco puentes A029, no cerrar R01.

## Punto de partida revalidado

`uni_script_a029` conserva exactamente cinco `uni_sec4_original_call`:
`082616`, `0844FC`, `08258C`, `076808`, `078F80`. Sus tres dependencias históricas
ya retiradas no se reabren. Los informes de `6ac3c1d`, `2a984a4` y `98a65fe`
conservan sus dominios; se repitieron los 348 casos/2088 controles de `0829AC`
antes de este estudio (`artifacts/a029-bridges-baseline-20261025.txt`).

Los cuerpos de registros `082616/082664/0829AC` están escritos y comparados;
`082D78` y los demás callees siguen originales. No hay override de esos tres
cuerpos en producción. La búsqueda de `uni_script_a029`/`0x8C0991BE` en los
fuentes `recomp/*.{h,cpp}` encuentra sus usos semánticos en el verificador,
no una integración runtime de ese caller.

## Dos contratos distintos

En `decomp/kofxi/src/uni.c`, el sitio semántico es:

```c
uni_sec4_original_call(calls, 0x8C082616u, 2u, object, context, 0u);
```

`UniSec4Invoke` recibe target, número de argumentos y `r4/r5/r6`; no recibe SP,
PR, registros temporales, bancos/FPU ni ciclos del caller. En
`recomp/tools/verify_uni_resolvers.cpp`, `sec4_invoke_original` llama a
`call_original`, que crea `Ctx{}`, pone PR centinela `0x8C00F000`, SP fijo
`g_tramp_sp` (por defecto `0x8C00E000`) y copia únicamente esos tres argumentos.
Ese contrato sustenta el diferencial semántico acotado ya documentado; no es
el contrato completo de los cuerpos de registros.

`UniSec4InvokeRegs`, en cambio, comparte el registro y el frame guest que el
caller entrega. `TranscribedBridge` en `recomp/devices/uni_manual.cpp` puede
publicar/recuperar esos registros y ciclos cuando un cuerpo transcrito se usa
con su caller/adaptador correspondiente. Su existencia **no** da automáticamente
esa información a `uni_script_a029`: no hay actualmente un adaptador registrado
para ese caller semántico ni un campo de SP/registros en su llamada a `082616`.

## Receta del frame real en A029 emitido

Sea `S` el SP de entrada del A029 emitido. Las instrucciones `0991BE..0991C8`
guardan `r8`, PR y reservan 24 bytes locales. Antes de llamar a `082616`:

| Punto | SP relativo a `S` |
|---|---:|
| Entrada de A029 | `S` |
| Callsite `099226`, entrada de `082616` | `S-32` |
| Frame local de `082616` | `S-48` |
| Frame local de `0829AC` | `S-84` |
| Tras sus cinco pushes | `S-104` |
| Entrada del parser, tras dos pops a `r6/r7` | `S-96` |
| Frame local del parser (PR + 72 bytes) | `S-172` |

PR de entrada de `082616` es `0x8C09922A`, no un centinela arbitrario. Su propio
frame y los bytes anteriores de pila son observables por los callbacks. El
caller A029 también carga `r3=0x8C082616` antes de la llamada; una futura
composición de registros debe definir cuáles temporales se reproducen y cuáles
están realmente muertos, no asumir equivalencia de `Ctx{}` por ausencia de fallos.

`resource_dispatch_scratch` de `UniSec4Calls` pertenece al bloque saliente de
`0824B8 -> 0C6338`. No es una autorización para inventar otro frame para
`082616`; `transform_scratch/action_scratch` tienen sus propios contratos.

## Medición dirigida del desplazamiento

En un Developer Command Prompt, raíz del repo:

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_082616 --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --frame-contract
```

El modo nuevo no cambia el caller semántico ni registra overrides. Sobre la RAM
capturada intacta y el contexto enlazado del actor `0x8C197594`:

1. Ejecuta la referencia emitida de `082616` y sus cuerpos emitidos dependientes
   con `S=0x8C00E000`, SP del callee `0x8C00DFE0` y PR `0x8C09922A`.
2. Restaura el journal y ejecuta los tres cuerpos C con ese mismo contexto.
   Exige Ctx y los 16 MiB de RAM completos iguales al resultado de referencia.
3. Restaura otra vez y ejecuta el C desplazando solo su SP a `0x8C00E000`,
   omitiendo deliberadamente los 32 bytes del caller. Compara **cada byte** de RAM.

Salida: `artifacts/a029-082616-frame-contract-20261025.txt`.

```text
FRAME_CONTRACT correct_sp=8c00dfe0 shifted_sp=8c00e000 correct_r0=00000000 shifted_r0=00000000 full_ram_mismatches=166 outside_d000_f000=0 excluded_ram_bytes=0 correct_frame_reference_match=1 shifted_frame_equivalence_claimed=0 captured_gate_active=0
```

Los 166 bytes diferentes están dentro de la ventana de pila `D000..F000` en
**este** caso. La clasificación de ubicación es diagnóstica: no se excluyeron
bytes ni se llama PASS a los frames desplazados. Igual retorno y cero diferencias
fuera de esa ventana no prueban que un scratch sea seguro para otros paquetes.
Tampoco se afirma una fuga externa en esta captura: el dato observado es cero.
La captura sigue siendo de gate cerrado; este modo no obtiene evidencia natural
de transición activa ni acepta IRQ, reanudación o `FPSCR!=0`.

## Conclusión de investigación

La sustitución por el cuerpo C recuperado es viable **con un caller/adaptador de
registros y frame guest explícito**, como demuestra la comparación con SP
`S-32`. No está justificada como reemplazo directo en la API semántica actual de
dos argumentos. El trabajo requerido antes de retirarla queda concreto:

1. Extender/definir el contrato de A029 para proporcionar el contexto vivo y
   ejecutar/preservar su frame, o recuperar ese caller como cuerpo de registros.
2. Componer `082616 -> 082664/0829AC` C con los callbacks reales, sin hacer pasar
   una llamada original a `082616` bajo un nombre nuevo como retirada.
3. Comparar el caller completo sin debilitar RAM/trazas; auditar después
   ciclos/IRQ/resume del adaptador y la aceptación runtime por separado.

No es imposibilidad de implementación ni ausencia de fixtures: es una dependencia
de interfaz verificada que falta implementar. La investigación puede continuar
por `0844FC`, siguiente puente de la lista rectora, manteniendo el bridge actual.
No cambian estados por función en este lote, así que no se elevan contadores de
recuperación ni aceptación del inventario.
