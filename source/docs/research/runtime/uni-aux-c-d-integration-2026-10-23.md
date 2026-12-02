# UNI auxiliares C/D: integración y contrato FPU

## Implementación

- C, entrada `8c084c14`, usa `uni_extra_aux_noop_regs`. Su retorno cero y la
  ausencia de escrituras externas no eliminan los spills de stack originales.
- D, entrada `8c084c2e`, dispone ahora de `uni_extra_aux_reset_float1_regs`.
  Un contexto separado `UniExtraFpuRegs` conserva los bits exactos de FR/XF,
  FPUL y FPSCR, además de registros enteros. No se cambia `UniSec4Regs`.
- Ambos overrides se seleccionan explícitamente por nombre/dirección; no se
  añaden al arranque por defecto ni a `all`.

## D y las parejas de FMOV

En modos bajos 1/2, FLDI1 modifica **FR3**, aunque después `FPSCR.SZ=1` haga que
el FMOV de campo impar 3 tome **XF2/XF3**. Con SZ=0, el store es de 32 bits y
lleva PC `8c084c4e` o `8c084c66`. Con SZ=1, el original recompilado usa
`write_pair`: dos escrituras ordinarias de 32 bits, la mitad alta primero,
sin actualizar la etiqueta de PC. No se sustituyen por un acceso de 64 bits.

`UniExtraMemory` incorpora un callback opcional para esa escritura ordinaria.
Las rutinas enteras no lo usan. El adaptador FPU publica y recupera todo su
contexto en cada acceso. El par y su dirección se capturan antes de la primera
escritura, de modo que una mutación posterior de XF2/XF3 no cambie la segunda
mitad que el original ya había calculado.

El modo 1 consume 26 ciclos del runtime; modo 2, 29; restantes, 18. D reserva
12 bytes. Estos son contratos del recompilado actual, no tiempos de hardware.

## Verificación

El fixture conserva sin cambios el cuerpo emitido original y su hash de
origen. Se comprueba con:

```text
python scripts/kofxi/check_uni_relative_fixture.py --fixture recomp/tools/fixtures/uni_aux_fpu_original.inc --address 8c084c2e
```

`kofxi_verify_uni_aux_fpu` pasó **3072 casos**:

- Combinaciones PR/SZ/FR y los dos valores de RM probados (0 y 1), modos
  bajos y aliases, RAM P1/P2, mezclas RAM/MMIO, destino solapado con stack.
- Puente C y adaptador vivo; clocks de 64 bits.
- Contexto completo al terminar **y antes de cada acceso**, 16 MiB de RAM,
  bytes del dispositivo y secuencia de accesos, incluidas etiquetas intactas
  de las escrituras ordinarias de pareja.
- **1024 mutaciones** de observadores cambian FR3, XF2/XF3 y SZ durante el store.

El oráculo es el cuerpo recompilado original. Los casos PR/SZ que el runtime
admite no demuestran que el hardware los ejecute sin excepción; la fidelidad
de FPU independiente y las excepciones siguen abiertas. El contrato semántico
previo de D se limitaba a FPSCR=0 y no justificaba omitir los registros FPU.

La matriz IRQ de D pasó **4608 casos**, con **192 IRQ/RTE reales por ruta** y
cuatro retornos no locales. Incluye los 16 modos de FPSCR anteriores. C conserva
su matriz de 288 casos, 12 IRQ/RTE por ruta y cuatro retornos no locales.

Los replays individuales pasaron: [C, 8728 entradas/retornos](uni-aux-c-integrated-replay-2026-10-23.json)
y [D, 464](uni-aux-d-integrated-replay-2026-10-23.json).
La [composición 1–7/C/D](uni-nibble1-2-3-4-5-6-7-c-d-combined-2026-10-23.json)
también conserva **3651 frames, 20 binarios y 3360 huellas de render**.
Los nueve contadores son positivos y equilibrados. RAM/CPU se comparan en
los snapshots guardados, incluidos los finales; no en cada instrucción.

[Logs, alcance e identidades](uni-aux-c-d-contract-2026-10-23.json).
La aceptación es por corpus; no equivale a todos los caminos
UNI ni a equivalencia independiente de CPU/PVR.

## Pendientes

E y su helper `8c095110` todavía requieren recuperar FPU, FPUL, accesos
rápidos, llamada calculada, stack, polls y retornos. Los extras 8/9/A/B/E/F
no aparecen en el replay actual. Quedan además la tabla primaria/noop, otras
secciones UNI, reconciliación global, EQ-01 y fullspeed.

[Requisitos concretos para E/helper](uni-extra-e-fpu-recovery-notes-2026-10-23.md).
