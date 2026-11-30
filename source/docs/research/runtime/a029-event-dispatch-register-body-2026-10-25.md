# R01 — Dispatcher `0A2060`: cuerpo C de registros, dominio aislado

Fecha:2026-10-25. Base:`90f88ff`. **No integrado en runtime ni aceptado por
escenario.** Continúa la [cola y sondas](a029-event-queue-composition-2026-10-25.md),
sin declarar retirado ninguno de sus38 callees directos ni la transformación tipo5.

## Qué se implementa y qué no significa

`decomp/kofxi/src/uni_a029_0a2060_regs.c` contiene el cuerpo entry-only completo
en C99 de registros/frame/FPU. Es una **transcripción literal inspeccionable del
emitido**,no una referencia semántica independiente ni cierre mantenible H2.
Se conserva el listado de instrucciones como comentarios. El archivo se compila
directamente;no requiere regenerarlo desde el binario para construir el cuerpo.

La conversión inicial se hace con `scripts/kofxi/transcribe_event_dispatch.py`,
específico de esta revisión,con SHA del emitido fijado y conteos de RTS,llamadas
y polls exigidos. No forma parte del build. Rechaza sobrescribir un archivo
existente;`--check` solo contrasta la procedencia y no sustituye revisión ni
pruebas. Cambios futuros se mantienen en el C,con evidencia de sus diferencias.

El cuerpo conserva frame156,spills y rereads,tres argumentos extra apilados
cuando proceden,aritmética wrap/T/MACL,FPU/FPUL,bancos FR/XF en movimientos SZ,
26 RTS,65 sitios directos y el sitio indirecto0A20EE. Todos los callees siguen
callbacks vivos explícitos,no stubs. El puntero tipo5 sigue siendo
`SP_de_entrada-156+132`;no un local host. Mantiene entry poll y backedge0A2578.

`decomp/kofxi/src/uni_a029_event_ops.h` expresa bits float/double por memcpy,
SHAD,ADDC,FTRC saturado,FMAC fused (`fmaf`) y movimientos de pares con selección
FR/XF por bit bajo. Las lecturas/escrituras de pares conservan acceso **plain**
high-word/low-word;no se convierten a tagged o fast. Los otros accesos conservan
fast o tagged y PC/ancho exactos. Hay checks C99 de tamaño float32/double64.
Esto reproduce el contrato del runtime actual,no validación física de FPSCR.

`recomp/devices/uni_a029_event_abi.h` publica/importa registros y FPU alrededor de
memoria,polls y callees;propaga retornos no locales. **Solo se enlaza al nuevo
verificador**. No se añade al override de A029 ni se modifica su selección,
default/`all`,resume o contador runtime.08258C sigue llamando al dispatcher
original en producción. Los cinco bridges semánticos permanecen.

## Receta

Desde entorno VS `vcvars64.bat`:

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_event_dispatch --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram
build\recomp-win-window\kofxi_verify_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --irq
build\recomp-win-window\kofxi_verify_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --ops
python scripts/kofxi/transcribe_event_dispatch.py build/recomp-win-window/games/kofxi/gen/kofxi.cpp decomp/kofxi/src/uni_a029_0a2060_regs.c --check
```

Snapshot SHA-256 `a9ef445c7a1900cba292a5738ccc6c4395843594ac5807235b791c78c3eb5f04`;
emitido `acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5`.
No se publican ROM/snapshots. Las tres salidas se retienen en
`artifacts/a029-dispatch-{regs,irq,ops}-20261025.txt` y en el JSON enlazado abajo.

## Matriz de registros:465 casos,3916 controles

Se toman los155 retornos limpios del perfil System+G2 del sondeo anterior
(71 sin rechazo y84 rechazos),desde el JSON previo con hash fijado. Los otros
101 descriptores (51 límites y50 faults de Holly) **no se aceptan ni desaparecen**.
No se escoge un subconjunto de resultados del C candidato para fabricar fixtures.

Cada descriptor se ejecuta con tres variantes:

1. CPU original del sondeo dirigido,SP P1 alineado0,FPSCR0.
2. SP/actor P2,alineación2,GPR/MAC/FPUL/FR/XF no triviales,ciclos64 altos,PR=SZ=0.
3. SP/actor P1,registros no triviales,FPSCR.FR/DN/RM1,PR=SZ=0.

Las variantes2/3 no son capturas nuevas ni conservan necesariamente el mismo
retorno/RTS que la variante1:el stack físico y la CPU inicial han cambiado.
Se comparan contra sus propias ejecuciones originales. Solo la variante1 exige
también el resultado/RTS exacto del sondeo histórico. En total hay196 retornos
no rechazados,31 de66 sitios del cuerpo alcanzados,30 direcciones callee
distintas **incluidos destinos tipo5** y72 llamadas tipo5 con el puntero de
frame real exigido. No confundir30 destinos dinámicos con30/38 callees directos.

Referencia:emitido de0A2060 extraído sin modificar,cuyos wrappers ejecutan
instrucciones originales completas de los callees. Candidato:adaptador de
producción propuesto,con las mismas llamadas guest originales,incluido tipo5.
El guest-call hook captura ambos en la misma frontera;no compara un wrapper de
un lado con un punto posterior del otro. System/TMU y G2Dma son modelos reales
en reset,no RegisterFile ni retorno sintético. El gate inicial se abre y CPU/
descriptor/contexto se preparan explícitamente:dominio dirigido,no natural.

Emitido/C coinciden en:

- Ctx completo y ciclos,RAM16MiB,VRAM8MiB y ARAM2MiB,sin excluir pila.
- Accesos RAM ordenados y Ctx completo en cada callee y cada poll.
- Secuencia de ciclos de accesos a dispositivos,G2,transferencias,IRQ y reloj
  crudo del scheduler. No se normaliza ese reloj entre emitido y C.
- Restauración de SP/PR/r8 y resultado.3916 controles negativos detectan ciclos,
  FPUL,FR2,byte de frame/actor,valor de acceso,SP callee,reloj del scheduler y
  ciclo de dispositivo cuando hay acceso. No se omiten bytes para pasar.

Una tercera ejecución interpreta todas las instrucciones sin llamar traducciones.
Se exige Ctx/ciclos,RAM/VRAM/ARAM,G2,IRQ y transferencias iguales. Se comprueba
que termina en uno de los26 RTS y,para la variante histórica,en su RTS exacto,
antes de normalizar únicamente el PC de reporte. Su reloj interno tiene la
diferencia explícita que se describe a continuación;no es una aceptación temporal.

## Diferencia retenida de polls del intérprete:cuatro casos,no cierre temporal

Descriptores0706/0707/0708/0709,variante histórica:

| Campo | Emitido y C | Intérprete completo |
|---|---:|---:|
| Ciclos CPU finales |27677|27677|
| Último acceso a dispositivo |25293|25293|
| Último poll observado |079918 @25432|07993A @25461|
| Scheduler.now al retornar |25432|25461|
| Ctx/RAM/VRAM/ARAM/G2 finales |iguales|iguales|

079918 llama al helper079C7C en079936 y retorna de él a07993A. La ejecución
dividida por fronteras guest consulta al entrar en079918;la interpretación
completa consulta después de la llamada interna. El calendario diferente queda
observado,**sin adelantar/normalizar scheduler ni excluirlo del emitido/C**.
El último acceso al dispositivo es el mismo:la diferencia se localiza en polls,
no en una lectura TMU distinta. No se modifica upstream ni se atribuye a una
divergencia introducida por el C del dispatcher. Su aceptación temporal
independiente sigue abierta y se enlaza con la puerta de calendario R04.

El verificador separa expresamente ambas afirmaciones:
`source_C_device_cycles_G2_raw_scheduler=1`,
`interpreter_raw_scheduler_differences=4` y `interpreter_temporal_acceptance=0`.
Un PASS dirigido no borra esa diferencia ni los101 inputs todavía no válidos.

## IRQ:576 casos,42 entregas,18 salidas no locales

Descriptores0000 (tabla nula,rechazo) y0505 (transformación tipo5 y recorrido
soportado),retorno normal/PR modificado,prioridades0/7/15,máscaras0/7/15,BLsí/no,
pendingsí/no,deadlines nunca/0/33/100,ciclos iniciales32,FPSCR.PR=SZ=0.

Handler guest real: r8=0x42,FR2=1,FPUL=-2;en modo no local también PR=0x42,
con RTE real por System. Se exigen esos efectos antes de RTE. Se comparan estado
completo de CPU/memorias/G2/scheduler,polls/contextos callee,accesos RAM y ciclos
de dispositivo,entregas/RTE,IPRA/pending TMU/INTEVT y destino no local. Se alcanzan entrada del dispatcher,
entrada del gate y callees posteriores. No se afirma IRQ de todas las rutas ni
del backedge0A2578 en esta matriz.

**Hallazgo de cobertura:**0505 atraviesa secciones críticas de biblioteca que
restauran SR y rearman `next_event=0`. Por ello hay IRQ real incluso con el
deadline inicial «nunca». Si la modificación de PR ocurre en ese punto tardío,
el frame ya lo tenía guardado y lo restaura:no fuerza salida no local. Las
expectativas distinguen esa IRQ de las de entrada,con42 entregas/18 salidas.

El primer intento de no-local en el arnés interpretaba un callee hasta su PR
antiguo y acababa ejecutando0x42. Se rechazó:para IRQ se extraen **sin modificar**
los emitidos originales de0A0A84,0BC688 y0A14A0 y se usan sus fronteras reales
de NonLocalReturn. No se cambia el cuerpo C ni se simula el resultado del callee.
Las pruebas465 anteriores y la tercera ejecución siguen siendo instrucciones.

## Primitivas C99:10976 casos

Se comparan contra las ops del runtime:SHAD,ADDC,FLOAT single/double,FTRC,
FMAC fused,preservación de bits float y movimientos de pares.14 valores de
frontera incluyenNaN,infinito,zero signed y límites de conversión;los16 campos
FR/XF se ejercitan en pares,con selección odd/even y orden plain high/low exigido.
No se fuerza pair a single para pasar. Es igualdad contra las mismas ops host,
no hardware/semántica independiente de todos los FPSCR.

## Auditoría estática y evidencia retenida

`scripts/kofxi/audit_event_dispatch_regs.py` compara el orden de695 formas
estáticas de memoria (incluye alternativas SZ,pair plain y fast/tagged),tipo,
ancho y PC cuando existe. Los66 sitios/targets de llamada y26 retornos coinciden;
entry/backedge polls presentes. Esto **no** equivale a revisar todas las
instrucciones SH-4 independientemente ni a ejecutar los35 callsites no cubiertos.

```text
python scripts/kofxi/audit_event_dispatch_regs.py --generated-source build/recomp-win-window/games/kofxi/gen/kofxi.cpp --c-source decomp/kofxi/src/uni_a029_0a2060_regs.c --helper decomp/kofxi/src/uni_a029_event_ops.h --register-output artifacts/a029-dispatch-regs-20261025.txt --irq-output artifacts/a029-dispatch-irq-20261025.txt --ops-output artifacts/a029-dispatch-ops-20261025.txt --out docs/research/runtime/a029-event-dispatch-register-audit-2026-10-25.json
```

[JSON con identidades,sitios y salidas completas](a029-event-dispatch-register-audit-2026-10-25.json).
SHA-256 `d3ecd4a152377e6c72b5fbcbfa0a5091910c2e5b257f15a8a644f710286c0904`.
El manifiesto añade C escrito/comparado en ese dominio,**sin** integración ni
aceptación por escenario,sin revisión ASM independiente y sin retirar callbacks.

Auditoría final en Windows/MSVC:Python `test_a029*.py`20/20;CTest8 pasan,
`dcdisc.pytest`omitida,cero fallos. `--check` de procedencia no modifica el C;
hashes de fuentes/ayudantes y20 informes runtime indexados comprobados;
`git diff --check`limpio. Resumen regenerado:3754 direcciones,327 cuerpos C,
229 comparados,22 aceptaciones por escenario (sin nueva aceptación de0A2060).
No se atribuye build/regresión GCC/Clang/otras plataformas a esta ejecución.

## Checklist y trabajo pendiente

- [x] Cuerpo entry-only completo,frame/FPU/memoria/callees explícitos.
- [x]465 diferenciales/3916 controles y31 sitios realmente ejecutados.
- [x]576 IRQ/42 entregas/18 salidas y10976 comparaciones de primitivas.
- [x] Diferencia de reloj/polls del intérprete retenida,no normalizada ni aceptada.
- [ ]35 callsites no cubiertos,101 descriptores limitados/faulting y tipos restantes.
- [ ]FPSCR.PR/SZ activos en el cuerpo completo y alias/frame extremos.
- [ ]Poll de backedge0A2578 con IRQ real y reanudación interna.
- [ ]Integración del dispatcher con08258C/A029 y replay natural positivo.
- [ ]Cierre transitivo de sus38 callees/tabla,puertas R01/R04 y port global.

Continuar por cobertura/dispositivos Holly de las rutas pendientes y contrato
temporal/FPU del dispatcher antes de activarlo en el caller. No adelantar076808/
078F80 ni presentar este cuerpo literal como recuperación global de la lógica.
