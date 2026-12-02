# R01 — Colas `0824B8/0B1804` con frame de registros y hoja existente

Fecha: 2026-10-25. Base `f69b556`. Continúa el caller de registros integrado,
sin recuperar de nuevo las funciones semánticas que ya existían. Se añaden sus
contrapartes de contexto/frame y se compone la hoja079230 de registros existente.

## Contratos preservados

`decomp/kofxi/src/uni_a029_queue_regs.c` añade dos APIs entry-only separadas
de las semánticas `uni_a029_0824b8`/`uni_a029_0b1804` de `uni.c`:

- `uni_a029_0824b8_regs`: guarda PR y12 bytes (16 en total), índice/actor/fila
  en RAM guest. Contador byte unsigned217924 releído, filas stride12 desde217928.
  Conserva cada read del frame tras cada push. Los tres argumentos de0C6338 son
  `u32(entry+0)`, `sx16(entry+8)`, `sx16(entry+10)` en SP+0/+4/+8; selector desde
  entry+4 en r4. Limpia contador al final y devuelve0. El poll de backedge
  `0824C6` conserva tiempo/registros vivos, no se omite por ser un bucle corto.
- `uni_a029_0b1804_regs`: frame16, llama al resolver original0A3806 con el
  descriptor de object+220. Rechaza byte80 en resolved+1264, word80 en object+932
  o contador unsigned word35A99C≥64. Si acepta, añade pareja object/descriptor a
  35A79C/35A7A0 stride8 y aumenta contador. Mantiene los rereads de contador y
  descriptor después de cada write y los fast reads originales. Devuelve0 oFFFF_FFFF.

Auditoría estática: **21 sitios de memoria en cada cuerpo**, misma lista ordenada
de lectura/escritura,ancho,PC para `_at` y clase `fast` para los reads sin PC.
No se declara asm_reviewed por revisar comentarios del emisor.

En A029 con SP inicialS, ambas entran en S-32 y crean frame en S-48. El drenaje
llama al dispatcher en S-60 tras tres pushes. La hoja079230 existente usa16 bytes,
sin nuevo cuerpo duplicado. El adaptador de contexto las selecciona por llamadas
guest reales, conserva IRQ/retorno no local y añade contadores separados.

No desaparecen sus cierres originales: `0C6338` del drenaje y `0A3806` de la pareja
siguen callbacks explícitos en esta selección. El dispatcher/handler ya tienen
overrides opt-in propios; no se atribuye su selección a `uni_a029_context_regs`
solo. Tampoco se llama a una API semántica con scratch host como sustituto del frame.

## Diferencial de las colas

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_082616 --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --queue-regs
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --queue-irq
```

`artifacts/a029-queues-regs-20261025.txt`:

```text
PASS queue_registers=1120 drains=1024 pairs=96 guards=6716 full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 instructions_cpu_ram=1 original_callees_real=1
```

-1024 drenajes: todos los contadores byte0..255 × P1/P2 × alineación0/2. Filas
  válidas con contexto/actor scratch guest explícitos y selector1000, words de
  frontera7FFF/8000 y0/FFFF. **El dispatcher original se ejecuta completo**, no
  un stub; su gate de tres slots queda acotado por datos como en el estudio
  semántico anterior. No afirma cubrir todos sus selectors.
-96 parejas: counts `{0,1,63,64,7FFF,8000,FFFE,FFFF}` × tres gates (ninguno,
  byte de resuelto80,word del objeto80) × P1/P2 × alineación0/2. El resolver real
  se ejecuta en todos los casos, incluso rechazos. No se omite por parecer puro.
- Ctx/ciclos completos y16MiB RAM sin excluir pila contra emitido extraído;
  accesos RAM ordenados y contexto por callee. Se exige cuenta de llamadas
  exacta y resultado0/-1,contador limpio o actualizado. Instrucciones completas
  CPU/ciclos/RAM coinciden tras verificar RTS082510/0B1874/0B187E y normalizar
  solo el PC de reporte.
-6716 controles negativos: ciclos,r8,byte de frame,byte de actor,valor de acceso
  y SP de contexto callee. Los cuatro drenajes de count0 no tienen callee que
  mutar: cinco controles en esos cuatro casos,seis en los demás. La inspección
  de outcomes se hace con hooks de traza desactivados, sin contaminar el comparador.

## IRQ del drenaje

`artifacts/a029-queues-irq-20261025.txt`:

```text
PASS queue_irq=432 real_deliveries=21 counts=0,1,255 entry_loop_callee_polls=1 full_ctx_cycles_ram=1 polls_callee_contexts=1
```

Tres counts × tres prioridades × tres máscaras × BLsí/no × pendingsí/no × cuatro
deadlines `{nunca,0,33,50}` con ciclos iniciales32. Primer poll exigido en entrada
0824B8,backedge0824C6 o callee0C6338 según deadline. Count0 sin poll de backedge
no entrega una IRQ artificial al terminar. Handler real dirigido cambia r8 a42
y retorna por RTE;21 entregas/RTE comprobados con INTC/scheduler de System.

Referencia/candidato coinciden en Ctx/ciclos,RAM completa,polls exactos,contextos
de llamadas,IRQ/RTE,pending e INTEVT. No es prueba de todos los puntos de IRQ del
dispatcher ni IRQ específica de todas las rutas de append/alias de la pareja.

## Composición y regresiones

Los modos del caller usan el mismo header que producción y ahora componen
también drenaje,pareja y hoja. La referencia extrae los emitidos de las dos colas
y la hoja para comparar sus registros/PC, sin convertir una diferencia de PC del
intérprete callee en exclusión de CPU. Las instrucciones completas siguen siendo
la tercera ejecución de control. Otros callees son instrucciones originales.

Regresiones repetidas bajo `artifacts/a029-queues-final-*-20261025.txt`:
caller60/360,IRQ108/6 entregas,IRQ activa216/15,no locales180/12 salidas,
resume original4 continuaciones y0829AC348/2088. No se cambian comparadores ni
se acepta R01 por estas matrices.
Auditoría final: `git diff --check` limpio, hashes de los16 informes indexados
verificados y resumen regenerado (3754 direcciones,18 aceptaciones indexadas).
`ctest --test-dir build/recomp-win-window --output-on-failure` desde el entorno
`vcvars64.bat`: ocho pruebas pasan,`dcdisc.pytest` omitida; cero fallos.

## Replay ampliado aceptado en el corpus

Se repitieron control `KOFXI_C_FUNCS=none` y candidato
`KOFXI_C_FUNCS=uni_a029_context_regs` con el mismo ejecutable SHA-256
`9108944b9df5aa13e54afe44c3312a6f9fcca32627765b3b148902694547e25c`.
Receta desde PowerShell (cada valor de selección usa un directorio nuevo):

```powershell
$env:KOFXI_C_FUNCS='none' # repetir luego con uni_a029_context_regs y salida candidate
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261022T225839.946421Z --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --render-digests --present-mode immediate --keyframe-every 3650 --out artifacts/arcade-runs/a029-context-queues-control-20261025-01
```

Control y candidato: `artifacts/arcade-runs/a029-context-queues-{control,candidate}-20261025-01`.
El comparador `scripts/compare_uni_override_replay.py` conserva sus criterios:
`--expected-renders 3360`, los siete `--address`, siete `--expect-counter`
según la tabla y `--expect-log-line 'kofxi C override selected: 0x8c0991be uni_a029_context_regs (explicit opt-in)'`.
Se usa el CSV de renders del control como `--render-reference`.

| Contador `kofxi C` | Entradas / retornos |
|---|---|
| a029_context | 12825 / 12825 |
| a029_context_082616 | 12825 / 12825 |
| a029_context_082664 | 256 / 256 |
| a029_context_0829ac | 12825 / 12825 |
| a029_context_0824b8 | 12825 / 12825 |
| a029_context_0b1804 | 12825 / 12825 |
| a029_context_079230 | 12825 / 12825 |

**PASS:**3651 frames completos,20 binarios iguales (RAM/CPU finales del frame3650,
audio y flashes incluidos),3360 renders iguales,sin errores. Evidencia publicada:
[JSON del comparador](a029-context-queues-replay-2026-10-25.json), SHA-256
`d27616dd4340703707e37dd9b29754e1cc03940d5c7301efdc019b99ebab46a4`.
Los contadores de cola prueban entradas, no drenajes no vacíos ni appends exitosos.
Las256 entradas del helper prueban actividad natural en este corpus, no captura
completa de entrada ni todas sus ramas. Las dos colas cambian a integración y
aceptación por escenario en el manifiesto; no añaden direcciones al inventario.

## Alcance pendiente

Aliasing extremo de las colas,selectors generales del dispatcher,PR1 y cierre
transitivo original siguen fuera de las matrices anteriores.
Siguiente R01: `0844FC/084142` con FPU viva, conservando explícitos los demás
callees originales y el resume emitido. No se retiran los cinco bridges de la
API semántica ni se declara cierre R01 por este replay del mismo runtime.
