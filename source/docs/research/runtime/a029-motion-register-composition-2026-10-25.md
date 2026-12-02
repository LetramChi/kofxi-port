# R01 — Movimiento `0844FC/084142` con frame y FPU vivos

Fecha: 2026-10-25. Base de implementación: `dd2db35`.
Continúa el [contrato investigado](a029-0844fc-contract-2026-10-25.md), no lo
presenta como recuperación previa. Se añaden dos cuerpos C entry-only y se
reutiliza `uni_extra_multiply_parts_regs` (`0840FA`) existente en `uni.c`.
No se duplica la leaf ni se corrige retrospectivamente el informe histórico.

## Implementación y alcance

- `decomp/kofxi/src/uni_a029_motion_regs.c`: `uni_a029_0844fc_regs` conserva su
  frame20, spill byte/sign-extension del descriptor, gate92400, backups y latches,
  todos los rereads y r0 no constante. `uni_a029_084142_regs` conserva frame28,
  r8/PR, orientación XOR, fijo de32 bits con wrap, resto signed, transitorios,
  canales de aceleración/multiplicación y ruta spring con FPUL/FR2/FR3.
- `recomp/devices/uni_a029_motion_abi.h`: publica/importa CPU y FPU en accesos,
  polls y llamadas. Compone los tres sitios de leaf con su cuerpo existente;
  no usa stubs ni intérprete para este cierre local. Conserva salida no local.
- `uni_a029_context_abi.h` selecciona este cierre en el callsite original de
  A029. Solo se activa con `uni_a029_context_regs`/dirección explícitos;
  no se registra override independiente ni entra por default/`all`.
- `uni_manual.cpp` añade tres contadores naturales separados. Los siete del
  lote previo se conservan. El caller semántico no cambia: conserva cinco bridges.
- Con SP inicial de A029=S: caller32, coordinador20, movimiento28, leaf20;
  sus frames están respectivamente en S-32/S-52/S-80/S-100.

Auditoría de sitios estáticos contra el emitido actual: **50 sitios de memoria**
en0844FC y **215 en084142**, mismo orden/tipo/ancho/PC. No se marca revisión ASM
independiente por comparar con el código del emisor.

## PR=1: resultado observado, no corrección de hardware

El emitido y el intérprete del proyecto redondean el registro impar de `FLOAT`
a DR2 en PR=1; `FABS FR3` limpia el bit de signo de esa word, y la comparación
posterior acaba en `DR2 > DR2`. El C mantiene esos efectos (conversión double
finita desde int32, FR2/FR3 en orden high/low), sin sustituirlos por una supuesta
comparación double entre magnitudes distintas. No se usa aliasing de punteros
float/uint: se conservan bits por `memcpy`.

Ahora se compara PR=1 con **ambas referencias del mismo runtime**; no se afirma
que esas instrucciones/encodings sean válidos o equivalentes en SH-4 físico,
ni que se hayan probado excepciones FPSCR,DN/RM/hardware independientes.
Este dominio amplía el estudio previo `PR1_tested=0`, no lo sobrescribe.

## Diferencial reproducible

Desde entorno VS `vcvars64.bat`, en raíz del repositorio:

Snapshot SHA-256 `a9ef445c7a1900cba292a5738ccc6c4395843594ac5807235b791c78c3eb5f04`;
emitido SHA-256 `acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5`.
Las imágenes guest siguen locales,no se publican ROM/snapshots privados.

```text
cmake --build build/recomp-win-window --target kofxi_boot kofxi_verify_uni_a029_motion kofxi_verify_uni_a029_082616 kofxi_devices_tests kofxi_resume_tests --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_motion.exe artifacts\a029-082616-entry-20261025.ram
build\recomp-win-window\kofxi_verify_uni_a029_motion.exe artifacts\a029-082616-entry-20261025.ram --irq
```

`artifacts/a029-motion-regs-20261025.txt`:

```text
PASS motion_registers=2673 main_flag_direction_modes=1024 spring_cases=768 descriptors=1024 state_actor_aliases=32 PR1_same_runtime=1304 guards=18487 full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 whole_instructions=1 call_sites=4 standalone_override=0 independent_CPU=0
```

Cobertura exacta:

| Grupo | Casos | Condiciones |
|---|---:|---|
| Flags/orientación/modos | 1024 |64 combinaciones (bits1/2/10 por eje),4 orientaciones,4 variantes CPU/FPSCR;768 tienen al menos un eje spring |
| Gates/latches |80| gate0 o cada bit400/2000/10000/80000,4 latches,4 variantes |
| Bordes aritméticos |448| entradas directas de ambos cuerpos,7 perfiles,8 patrones de flags,4 variantes |
| Descriptor |1024| todos los bytes0..255,con bits altos del argumento no nulos y cuatro variantes |
| Alias state/actor |32| state=actor+0/2/8/16/24/48/72/88,cuatro variantes |
| Leaf existente |64| producto cartesiano de8 bordes de cada argumento |
| RAM histórica |1| RAM sin editar,CPU construida;no captura natural de entrada |

Las variantes incluyen SP P1/P2/alineación0/2,actor P1/P2 en los grupos indicados,
FR/XF con patrones de NaN/zero signed,FPUL/MAC/GPR/control no triviales;FPSCR
`0`, `SZ|FR|RM1`, `PR`, `PR|SZ|FR|DN`. Los bordes ejercitan signo/wrap de fijo,
fracciones,aceleración y factores. No son todas las parejas de32 bits ni todos
los solapamientos posibles con el frame.

Referencia: tres cuerpos emitidos extraídos **sin modificar** mediante el
exportador existente. Candidato: adaptador compartido con producción y cierre C
completo. Se exigen Ctx/ciclos completos,RAM16MiB sin excluir pila,accesos RAM
ordenados y Ctx exacto en los cuatro sitios de llamada. Tercera ejecución:
instrucciones completas,sin llamadas traducidas,CPU/ciclos/RAM completos.
Se comprueban RTS0845A6/0844F4/084138 antes de normalizar solo el PC de reporte.

18487 controles negativos: ciclos,r8,FPUL,FR2,byte de frame,valor de acceso y
FPUL del primer contexto callee cuando existe. Las restauraciones por journal
se comprueban contra la RAM de entrada. Cero accesos a dispositivos/faults.

## IRQ y retornos no locales

`artifacts/a029-motion-irq-20261025.txt`:

```text
PASS motion_irq=576 real_deliveries=36 nonlocal_exits=18 full_ctx_cycles_ram=1 exact_polls_callee_contexts=1 shared_FR_FPUL_r8=1
```

576 = retorno normal/no local × flags15/48 × cuatro deadlines × prioridades
0/7/15 × máscaras0/7/15 × BLsí/no × pendingsí/no. Deadlines: nunca,entrada,
entrada del movimiento y leaf; el último se obtiene de la cadena emitida real.
Se exige el primer PC de poll0844FC/084142/0840FA según deadline.

Handler guest real en VBR+600: r8=0x42,FR2=1,FPUL=-2; RTE real por System/INTC.
En el modo no local también modifica PR a0x42. Se comparan Ctx/ciclos,RAM completa,
todos los polls con Ctx completo,contextos callee,IRQ/RTE,pending,INTEVT y destino
de salida.36 entregas reales y18 salidas no locales coinciden con la cobertura
esperada. Esta matriz IRQ usa PR=0; no generaliza IRQ de todos los FPSCR.
Una aserción inicial confundía42 decimal con0x42 del opcode; fue corregida en
la expectativa del arnés, sin modificar la comparación entre referencia y C.

## Replay natural de la composición ampliada

Control `none` y candidato `uni_a029_context_regs` usan el mismo ejecutable:
SHA-256 `4faf957f2e0e1b194990ff9476baf4c2af56eed37741526a98471d0325f08b05`.
Directorios nuevos: `artifacts/arcade-runs/a029-context-motion-{control,candidate}-20261025-01`.
La receta de `run_recomp_arcade.py` del [lote anterior](a029-queue-register-composition-2026-10-25.md)
se conserva, cambiando solo esas salidas: replay3651,render-digests,presentación
immediate,keyframe-every3650 y mismo `kofxi_boot.exe`.

Comparador sin modificar: `scripts/compare_uni_override_replay.py`, CSV de renders
del control,`--expected-renders 3360`,diez direcciones/diez contadores exigidos y
línea exacta de selección opt-in del caller. **PASS**3651 frames completos,
20 binarios (incluidos RAM/CPU finales frame3650,audio,flashes) y3360 renders iguales.

Receta del comparador en PowerShell:

```powershell
$control='artifacts/arcade-runs/a029-context-motion-control-20261025-01'
$candidate='artifacts/arcade-runs/a029-context-motion-candidate-20261025-01'
$argsCompare=@($control,$candidate,'--render-reference',"$control/render-digests.csv",'--expected-renders','3360')
$counts=@{'a029_context'=12825;'a029_context_082616'=12825;'a029_context_082664'=256;'a029_context_0829ac'=12825;'a029_context_0824b8'=12825;'a029_context_0b1804'=12825;'a029_context_079230'=12825;'a029_context_0844fc'=12825;'a029_context_084142'=12199;'a029_context_0840fa'=206}
foreach($name in $counts.Keys) {$argsCompare+=@('--expect-counter',"kofxi C ${name}:$($counts[$name])")}
foreach($address in @('0x8c0991be','0x8c082616','0x8c082664','0x8c0829ac','0x8c0824b8','0x8c0b1804','0x8c079230','0x8c0844fc','0x8c084142','0x8c0840fa')) {$argsCompare+=@('--address',$address)}
$argsCompare+=@('--expect-log-line','kofxi C override selected: 0x8c0991be uni_a029_context_regs (explicit opt-in)','--out','docs/research/runtime/a029-context-motion-replay-2026-10-25.json')
tools/window-sdk/python312/python.exe scripts/compare_uni_override_replay.py @argsCompare
```

| Contador `kofxi C` | Entradas / retornos |
|---|---|
| a029_context / _082616 / _0829ac / _0824b8 / _0b1804 / _079230 |12825/12825 cada uno|
| a029_context_082664 |256/256|
| a029_context_0844fc |12825/12825|
| a029_context_084142 |12199/12199|
| a029_context_0840fa |206/206|

[JSON completo](a029-context-motion-replay-2026-10-25.json), SHA-256
`58cd9332c2c07e6527ccae76c1c9537a78d97e3e05bcc2cd291c6cd4d455817d`.
La diferencia exterior/movimiento confirma gates naturales; no prueba cada gate,
ruta spring o FPSCR.206 entradas de leaf no son206 escenarios independientes.

## Checklist de aceptación y siguiente dependencia

- [x] Dos cuerpos nuevos,leaf existente reutilizada;sin stubs/scratch host.
- [x] Frame/registros/FPU/ciclos y cuatro callsites:2673 diferenciales y18487 guardas.
- [x] IRQ/no locales:576 casos,36 entregas y18 salidas reales.
- [x] Caller compuesto:regresiones `--caller-routes/--caller-irq/--caller-active-irq/--caller-nonlocal/--caller-resume/--0829ac/--queue-regs/--queue-irq` pasan;salidas `artifacts/a029-motion-final-*-20261025.txt`.
- [x] Replay natural positivo con final/RAM/CPU/audio/flashes/renders y diez contadores.
- [ ] Cierre global R01/equivalencia independiente/todos los FPSCR/resume C:pendientes.

Auditoría final: Python `test_a029*.py`13/13;CTest8 pasan y `dcdisc.pytest`omitida,
cero fallos. `git diff --check`limpio,19 hashes de evidencia indexada comprobados,
resumen regenerado:3754 direcciones,325 cuerpos C,227 comparados,21 aceptaciones
por escenario (sin sumar cuerpos nuevos por reutilizar0840FA).

Siguiente en el orden del maestro:08258C y su cadena0A2060,después076808/078F80
y dependencias transitivas aún originales (incluido082D78). La composición
de0844FC queda cerrada solo en el dominio anterior; no se presenta como cierre
de los cinco bridges semánticos,de R01 ni del port.
