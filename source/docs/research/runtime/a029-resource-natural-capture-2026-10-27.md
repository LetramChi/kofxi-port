# R01 — captura natural de `0A24EE/0A24F8` en arcade run (27-oct-2026)

## Resultado

La grabación arcade nueva contiene 24 entradas a `0A24EE→0A377A` y 24
continuaciones `0A24F8→0C6338`, en frames coincidentes. Esta es una ruta
previamente pendiente observada de forma natural. No se observaron `0A23FE` ni
`0A24C8`. Se capturaron RAM y Ctx de los callees para los primeros dos frames y
RAM/Ctx de entrada de `0A2060` para nueve llamadas con descriptor
`0x42000103`.

El resultado incluye un PASS diferencial dirigido para el estado raíz de frame
11314, pero sigue siendo diagnóstico: no es aceptación runtime, equivalencia
independiente ni cierre de R01. El replay registra un acceso unmapped posterior
desde el frame 36186, que tampoco debe ocultarse ni interpretarse como
aceptación.

## Identidad de la fuente y preservación

- Grabación original intacta: `artifacts/freeplay-windows/20261027T040623.410322Z/`.
- 65.739 frames; `report.txt` termina normalmente al cerrar la ventana.
- SHA-256 de `inputs.csv`:
  `39daa2456da6c6882ac3fdf96f6c4315f83f4f12651157295b22659632aa7`.
- SHA-256 de `events.ndjson`:
  `e2678b636409f4983cd63477eabebad174ecb5a5eb8fd509e2ed1fc14a330bc1`.
  Ambos hashes coinciden con `launch.json`.
- La campaña fue P1 contra CPU: los eventos muestran entrada de P1 y ninguna
  entrada de P2. Es una limitación del input, no de la captura.

## Replay instrumentado y llamada raíz

El primer replay diagnóstico completo es
`artifacts/arcade-runs/a029-resource-natural-20261027T040623-probe-01/`.
Terminó `complete` en 65.739 frames con `KOFXI_C_FUNCS=none`, sonda UNI
`0004_0000.UNI` y trazas simultáneas de `0A2060`, `0A377A` y `0C6338`. La
grabación no fue modificada; la sesión está ejecutada con el build registrado en
`session.json`, no constituye comparación control/candidato. SHA-256 de su
`uni-probe/events.ndjson`:
`7bb61c7ee92c2381e552764c4c6078db011b91fa91b46a6f361a1c35c0d2335e`.

La traza conjunta contiene 24 llamadas desde `0A24EE` a `0A377A` y 24 desde
`0A24F8` a `0C6338`, todas en los mismos frames:

```text
11313, 11314, 11327, 11330,
15760, 15774, 15786, 15814, 15831, 15843, 15848, 15852,
16837, 16850, 16861, 16862, 16880, 16883,
37700, 37711, 37722, 37723, 37724, 38474
```

En esos frames también hay entrada raíz `0A0825B6→0A2060` con `r4=0x42000103`
y `r5` igual al objeto observado por la ruta. Por ejemplo, en frame 11313,
`r5=0x8C19B2AC`; la llamada a `0A377A` llega 187 ciclos después de la entrada
raíz, y la continuación a `0C6338` 216 ciclos después. Estos desplazamientos no
coinciden con la ruta `0A2424/0A242E` (+190/+219), por lo que no se reutiliza su
fixture ni se afirma que los tres snapshots tengan el mismo instante de RAM.

Frames iniciales y acciones P1 reportados por la grabación:

| Frame | Personaje activo / acción | Input P1 | Nota |
|---:|---|---:|---|
| 11313–11330 | Vanessa (`char_id=22`), acciones 193 y 323 | 64 | equipo en point 1 |
| 15760–15852 | Ralf (`char_id=14`), acciones 308, 305, 341 y 340 | 0/64/1088/1092 | varios estados consecutivos |
| 16837–16883 | Vanessa, acciones 24, 305 y 340 | 0/64 | equipo en point 1 |
| 37700–38474 | Vanessa, acciones 52, 320, 361 y 93 | 160/128/1184 | varios estados consecutivos |

La asociación con personajes/acciones describe el evento por frame; **no**
establece que una acción concreta cause la rama.

## Snapshots y guardas verificadas

El límite general de 32 snapshots por target en `probe-01` se consumió antes de
los frames de las llamadas `0A24EE/0A24F8`, pues los targets tienen muchos otros
callers. Por eso se repitió el replay dos veces con filtros acotados:

1. `artifacts/arcade-runs/a029-resource-natural-20261027T040623-probe-02/`
   capturó nueve RAM/Ctx de entrada `0A2060` para `r4=0x42000103`, caller
   `0A0825B6`, en frames 11313, 11314, 11327, 11330, 37700, 37711, 37722,
   37723 y 37724. SHA-256 de `events.ndjson`:
   `36ccedf4883121b7222acbab97f4544f7a387c0a11e37d24ffafbc2cbea34210`.
2. `artifacts/arcade-runs/a029-resource-natural-20261027T040623-probe-03/`
   repitió solo los primeros 11315 frames y capturó RAM/Ctx de ambos callees en
   frames 11313 y 11314. La traza de calls-only tiene SHA-256
   `9938ffabe72ff22d29ef23a2ee6f8a05688a99337a461409ce01e25d6ed432b9`.

Las capturas de entrada raíz (`probe-02`) y los callees (`probe-03`) proceden de
replays instrumentados separados, aunque ambos usan la misma grabación intacta,
seed, flash inicial y build. La igualdad de frame/descriptor/punteros y ciclos
relativos enlaza las fronteras; no se afirma igualdad byte por byte de la RAM
entre esos replays.

En los snapshots de callee, con la base de marco que corresponde a esta
invocación, se observa:

- `SP+24 = 0x42000103`: bit `0x08000000` ausente y bit `0x02000000` presente.
- `SP+124 = 0`, `SP+132 = SP+140 = 0x8C19B2AC`.
- `*(u32*)(SP+132+1500) = 0`, y el byte `SP+132+1436` vale 0 en frames 11313
  y 11314.
- `*(u32*)(SP+140+220) = 0x205`, recibido como `r4` por `0A377A`.
- La primera continuación recibe selector `r4=0x1107` en `0C6338`.

Esto concuerda con las guardas documentadas para las ramas `0A24EE/0A24F8` y
verifica que los punteros observados caen en RAM guest válida en esos snapshots.
No prueba por sí mismo equivalencia semántica, comportamiento de otros campos,
ni toda la cadena de callees.

## Diferencial dirigido de la entrada raíz

El gate previo `--captured-entry-cpu` reconoce fixtures explícitos de la ruta
`0A2424/0A242E` (descriptores `0x08000103`, `0x0800012A` y `0x08000109`); no
acepta el nuevo descriptor `0x42000103` ni debe forzarse para hacerlo.
Se añadió a `recomp/tools/verify_uni_a029_event_dispatch.cpp` el modo
`--captured-root-cpu`, que toma la RAM completa y Ctx pre-prólogo guardados para
la entrada `0A2060`, exige el caller/descriptor observados y que `r5`/`SP`
apunten a RAM guest; solo traduce el PC de callsite `0A0825B6` al PC de entrada
`0A2060`. No rehace
locales de pila ni fabrica estructuras.

Comando reproducible para el fixture del frame 11314:

```powershell
$exe = 'build/recomp-win-window/kofxi_verify_uni_a029_event_dispatch.exe'
$d = 'artifacts/arcade-runs/a029-resource-natural-20261027T040623-probe-02/uni-probe'
& $exe "$d/call-8c0a2060-8c0825b6-1.ram" --captured-root-cpu `
  "$d/call-8c0a2060-8c0825b6-1.cpu.bin"
```

Salida verificada:

```text
PASS captured_root_dispatch descriptor=42000103 complete_ctx=1 full_ram=16777216 emitted_C_state=1 emitted_C_ordered_accesses=1 emitted_C_callee_contexts=1 route_0A24EE_0A24F8=1 emitted_instruction_architecture=1 instruction_ordered_accesses=unavailable_PC_attribution=0 independent_CPU=0 runtime_acceptance=0
```

Esto demuestra un diferencial dirigido, mismo runtime, para el estado capturado
del frame 11314: estado completo/RAM/accesos ordenados emitido-vs-C,
contextos de callees y coincidencia arquitectónica con el intérprete. No aporta
atribución PC de accesos del intérprete ni CPU independiente, aceptación temporal
runtime o cierre de la cadena/dependencias de A029.

El mismo modo con el snapshot del frame 11313 termina `PARTIAL`, no PASS:
emisión/C y estado arquitectónico coinciden, pero el reloj raw del scheduler
difiere (`scheduler_now`). Se registra como limitación del fixture/intérprete,
sin normalizar ni excluir ese campo del PASS.

Los snapshots de entrada `0A2060` se toman antes del prólogo, mientras que los
de `0A377A/0C6338` son estados posteriores; no son intercambiables ni comparten
RAM entre los replays separados. Para el frame 11314, el verificador reconstruye
la ruta desde el estado raíz y confirma sus contextos de callees, sin usar los
snapshots tardíos como si fueran simultáneos.

La traza posterior registra el primer unmapped access en frame 36186, PC
`0x8C075006`; los snapshots de los frames tempranos descritos arriba son
anteriores. No se atribuye ese fault a esta rama.

## Receta de captura

Se usaron estas variables y comando para la segunda captura filtrada (los dos
replays posteriores conservaron la misma grabación/seed/flash):

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a2060,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '32'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO = '1'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4 = '0x42000103'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4_TARGET = '0x8c0a2060'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0825b6'
tools\window-sdk\python312\python.exe scripts\run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261027T040623.410322Z `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --keyframe-every 0 --max-frames 65739 --headless --no-audio `
  --uni-probe rom_samples/personajes/0004_0000.UNI `
  --uni-first 0 --uni-last 65738 --uni-calls-only `
  --out artifacts/arcade-runs/a029-resource-natural-20261027T040623-probe-02
```

No se cambió la configuración global ni se modificaron los inputs, flash o
eventos originales.

## Análisis estático de las ramas `0A23FE` y `0A24C8` (27-oct)

Se siguió `uni_a029_0a2060_regs.c` desde el prólogo hasta las dos llamadas aún
no observadas. Es análisis del cuerpo emitido/C, no una nueva ejecución ni una
reconstrucción de estado guest.

### Procedencia de los locales relevantes

- El prólogo guarda el `r4` entrante en `SP+144`, `r5` en `SP+140` e inicializa
  `SP+124=0`. La ruta abierta copia `SP+140` a `SP+132` (`0A20BE..0A20C4`).
  En ese flujo ambos punteros son copias del `r5` entrante; de ahí vienen las
  lecturas de `+1436`, `+1444` y `+1500`.
- El word consultado por las guardas de `0A23FE/0A24C8` en `SP+24` **no** es
  directamente un slot pre-prólogo: `0A2318..0A231C` lo escribe desde el word
  local `SP+144`, que empezó como `r4` y que, según el camino anterior, puede
  haber sido actualizado por el callback tipo 5 o por las operaciones sobre el
  descriptor. Para el descriptor `0x42000103` de esta captura, los snapshots
  posteriores de los callees muestran el valor efectivo `SP+24=0x42000103`;
  esa evidencia post-prólogo, no el contenido casual del slot en `probe-02`,
  permite aplicar sus bits a estos frames.
- En `0A20EE` el callback tipo 5 recibe `r4` como descriptor y `r5=SP+132`; su
  retorno se guarda en `SP+144` (`0A20F2..0A20F6`). Por tanto, para entradas que
  recorren ese callback no se puede sustituir el valor post-callback por el
  descriptor de entrada sin observar/verificar el retorno. Los otros casos
  pueden además modificar `SP+144` antes de que se forme `SP+24`.

### Predicados necesarios, en orden

La rama `0A23FE` solo se alcanza por la ruta con `SP+124==0` y `SP+132!=0`,
seguida de bit `0x08000000` **presente** en `SP+24`. En esta ruta no se
consulta `SP+132+309` ni se exige el bit `0x10000000`: esas comprobaciones
pertenecen al camino alternativo que se toma cuando `SP+124!=0`. Se aplica
`SP+144 &= 0xF7FFFFFF`, se pone el bit `2` en el byte `SP+132+1436`, se copia
el word resultante a `SP+132+1444`, y solo si
`u32(SP+132+1500)!=0` se llama `0C6338` en `0A23FE` (selector `0x1104`). Si el
campo `+1500` es cero, el flujo no toma esa llamada y sigue por `0A2408` hacia
`0A377A`.

Para `0A24C8`, `SP+124` debe ser cero y `SP+132` no nulo; tampoco se consulta
`SP+132+309` en esta ruta. El bit `0x08000000` de `SP+24` debe estar
**ausente**. En `0A2464`, si el bit
`0x01000000` está activo, se exige `(u8)(SP+132+1436) & 8`; si está inactivo,
esa comprobación se omite. A continuación `0A2488` exige el bit `0x02000000`.
Finalmente, `u32(SP+132+1500)!=0` selecciona `0A24C8` (selector `0x1107`);
el campo cero toma la alternativa `0A24EE→0A377A→0A24F8`.

La muestra tardía de `0A24C8` tendría que conservar el puntero guest y
demostrar simultáneamente el valor efectivo de `SP+24`, el bit `0x08000000`
ausente, el bit `0x02000000`, el byte `+1436` si aplica y un campo `+1500` no
nulo en RAM válida. La muestra tardía de `0A23FE` requiere el bit
`0x08000000` presente y `+1500` no nulo. No se deriva ninguno de esos valores
post-callback a partir de `r4` pre-prólogo por sí solo.

### Contraste con la evidencia conservada

En los snapshots de callee de frames 11313/11314 consta
`SP+24=0x42000103`, `SP+124=0`, `SP+132=SP+140=0x8C19B2AC`,
`u32(pointer+1500)=0` y byte `pointer+1436=0`. Esto satisface el prefijo común,
el bit `0x10000000` está ausente, `0x01000000` también está ausente y
`0x02000000` está presente; el campo cero explica la ruta observada por
`0A24EE/0A24F8`. El valor de `+1436` no impide esa ruta porque su prueba de bit
8 solo se ejecuta cuando `0x01000000` está activo.

Las 49 entradas pre-prólogo auditadas antes (21 estados RAM+Ctx únicos) no
aportan por sí solas una muestra post-callback para `SP+24`. Sus 48 casos
`0x08000103/109/12A` sí muestran `r5+1500=0`, lo que descarta el predicado no
cero de `0A23FE` únicamente si `SP+132` conserva ese mismo puntero; no informa
la rama de campo cero ni los gates posteriores. El único `0x10000605` tiene
`r5+1500` no nulo, pero no fija `SP+24` después del callback. Esta conclusión
coincide con la [auditoría pre-prólogo](a029-event-dispatch-preprologue-audit-2026-10-26.md)
y la [auditoría de cobertura](a029-event-dispatch-coverage-audit-2026-10-25.md).

Por tanto, el emitido reduce las condiciones necesarias y explica la ruta ya
observada, pero no aporta fixture natural ni demuestra alcanzabilidad o
inalcanzabilidad de `0A23FE`/`0A24C8`. La captura natural post-prólogo de ambas
rutas sigue pendiente; R01, la aceptación runtime y la equivalencia
independiente permanecen abiertas.
