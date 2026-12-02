# R01 — búsqueda instrumentada de rutas resource-table (27-oct-2026)

Esta repetición del replay A029 confirma que el caso capturado de
`0A2424/0A242E` es reproducible, pero no amplía los sitios cubiertos. Los cuatro
callsites `0A23FE`, `0A24C8`, `0A24EE` y `0A24F8` no aparecen en este corpus. El
resultado negativo se limita a esta entrada/replay; no demuestra inalcanzabilidad,
aceptación runtime ni cierre de R01. La traza conjunta calls-only descrita más
abajo enlaza las dos rutas observadas a descriptores raíz en la misma ejecución,
pero no registra RAM/Ctx para esas llamadas y por ello no descubre guardas guest
ni crea fixtures adicionales.

## Receta e identidad

Se repitió dos veces el mismo input capturado, con el ejecutable instrumentado de
`d3c21e5`, `KOFXI_C_FUNCS=none`, y la sonda UNI en modo calls-only. No se alteraron
RAM, tablas, registros ni callees guest; `--allow-binary-mismatch` hace de ambos
replays un diagnóstico, no una comparación control/candidato.

Input: `artifacts/freeplay-windows/20261022T225839.946421Z/`, 3651 frames;
SHA-256 de `inputs.csv` `d698ac4e59126be7a009c831486b1ccf6949deaff5c5f701a6a3878cbe6e022c`.
El registro original `events.ndjson` tiene SHA-256
`a577507c1724e23ef4bb5fa0feadd271e03fcd07e68df504ca799d745fbe041f`.
La sesión fuente declara el binario `40240118508ecb81465d29050e0a79170f925530c06b5637ec2475d2b1ec4381`.

Las dos sesiones instrumentadas terminaron `complete`, `returncode=0`, con 3651
frames y el binario SHA-256
`9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`. Se usó
`KOFXI_UNI_TRACE_CALLS=8c0a2060,8c0a377a,8c0c6338` y el filtro de snapshot por
callers `8c0825b6,8c0a23fe,8c0a2424,8c0a242e,8c0a24c8,8c0a24ee,8c0a24f8`;
para `0A2060`, el filtro adicional fue `r4=0x08000103`, `r5!=0`. Artefactos:

- `artifacts/arcade-runs/a029-resource-path-sites-20261027-01/`
  - NDJSON de llamadas SHA-256
    `bee24ae6f235e5b070421d1cf196983e0bf846d99c60ea011f2db5dc2c90ce8d`.
- `artifacts/arcade-runs/a029-resource-path-sites-20261027-02/`
  - NDJSON de llamadas SHA-256
    `4a48dd8128c7e30378eb2d310761bd3921b9d984b9b8c8dbf78b205d2d166396`.

Ambos registros contienen las mismas 24 llamadas desde `0A2424` a `0A377A` y
24 desde `0A242E` a `0C6338`. La primera pareja observada vuelve a ser frame
1659, ciclos `5537454610` y `5537454639`, con `r4=0x100`/`0x1104` y
`r5=0x8C197594`; la última es frame 3545, ciclos `11829473175` y
`11829473204`, con `r4=0x110`/`0x1104` y `r5=0x8C198398`. No se registró ninguna
llamada desde `0A23FE`, `0A24C8`, `0A24EE` o `0A24F8` a los targets observados.
Cada ejecución guardó los snapshots configurados de `0A2060`, `0A377A` y
`0C6338`; la segunda tenía un límite por target menor, no una ruta distinta.

La RAM de entrada de 16 MiB y los tres contextos del frame 1659 son byte-idénticos
a los artefactos del replay previo `a029-resource-path-same-replay-20261026-02`:

| Artefacto | SHA-256 |
|---|---|
| `call-8c0a2060-8c0825b6-0.ram` | `b054d38e3d2bc586ad27e4acc138ab3fb34458841b604fb90b09265851211133` |
| `call-8c0a2060-8c0825b6-0.cpu.bin` | `f322e787289d0d6e8788a00cbf3027e49286d95b69988f3609e76edd221b91c1` |
| `call-8c0a377a-8c0a2424-0.cpu.bin` | `2c26ea7fa34b5cb67e4b0b390f008af8bc440ea446ddc9ebb293d0726fd480f0` |
| `call-8c0c6338-8c0a242e-0.cpu.bin` | `73aa7ffbbce05a881da6544fad428e3d1774f0dea0c6628a4c26e1e2b7b2a973` |

## Diferencial repetido y límites

Se volvió a ejecutar el verificador dirigido sobre los snapshots de `-01`:

```powershell
build/recomp-win-window/kofxi_verify_uni_a029_event_dispatch.exe `
  artifacts/arcade-runs/a029-resource-path-sites-20261027-01/uni-probe/call-8c0a2060-8c0825b6-0.ram `
  --captured-entry-cpu artifacts/arcade-runs/a029-resource-path-sites-20261027-01/uni-probe/call-8c0a2060-8c0825b6-0.cpu.bin `
  --callee-contexts `
  artifacts/arcade-runs/a029-resource-path-sites-20261027-01/uni-probe/call-8c0a377a-8c0a2424-0.cpu.bin `
  artifacts/arcade-runs/a029-resource-path-sites-20261027-01/uni-probe/call-8c0c6338-8c0a242e-0.cpu.bin
```

Resultado:

```text
PASS captured_dispatch frame=1659 caller=8c0825b6 target=8c0a2060 complete_ctx=1 full_ram=16777216 emitted_C_ordered_accesses=1 original_callees=1 emitted_C_instructions_architecture=1 instruction_ordered_accesses=unavailable_PC_attribution=0
```

Este PASS reproduce solamente los dos sitios ya cubiertos: estado arquitectónico
completo emitido/C/instrucciones, RAM completa, accesos RAM ordenados emitido/C y
contextos de los callees originales. La atribución PC de datos del intérprete
sigue no disponible; no se infiere equivalencia independiente ni se declara
aceptación natural/runtime. `calls-only` tampoco proporciona una traza de
instrucciones o accesos para afirmar que los cuatro sitios ausentes no se
ejecutaron fuera de esta secuencia instrumentada. Fixtures representativos para
esos sitios aún requieren estado guest capturado válido; no se sintetiza.

## Censo local de trazas A029

Como comprobación de alcance, se buscaron las seis PCs de llamada de la familia
resource-table contra los targets `0A2060`, `0A377A` y `0C6338` en los 123
`events.ndjson` locales bajo `artifacts/arcade-runs/`. Solo cinco logs contenían
llamadas coincidentes; todos pertenecen a replays de la misma sesión fuente
`20261022T225839.946421Z`, y en todos aparecen únicamente `0A2424` y `0A242E`
(24 llamadas desde cada sitio). Ninguno registra `0A23FE`, `0A24C8`, `0A24EE` o
`0A24F8`. Los demás logs del corpus no aportan llamada coincidente. Este censo
reduce la evidencia disponible en los artefactos locales actuales; no descarta
otras entradas/corpus y no permite afirmar inalcanzabilidad.

## Correlación conjunta por frame/ciclos (27-oct-2026)

Se ejecutó además una sola pasada calls-only sobre los mismos 3651 frames, con
los tres targets registrados simultáneamente. Esto evita cruzar invocaciones de
replays independientes, pero sigue siendo una traza de fronteras de llamadas,
no una captura de RAM ni una traza de instrucciones.

- Run: `artifacts/arcade-runs/a029-resource-all-calls-20261027-01/`;
  sesión `complete`, `returncode=0`, 3651 frames. Input fuente:
  `artifacts/freeplay-windows/20261022T225839.946421Z/`, SHA-256 de
  `inputs.csv` `d698ac4e59126be7a009c831486b1ccf6949deaff5c5f701a6a3878cbe6e022c`.
- Configuración: `KOFXI_C_FUNCS=none`,
  `KOFXI_UNI_TRACE_CALLS=8c0a2060,8c0a377a,8c0c6338`,
  `KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT=0`; binario instrumentado SHA-256
  `9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`.
  La fuente declara el binario `40240118508ecb81465d29050e0a79170f925530c06b5637ec2475d2b1ec4381`;
  se usó `--allow-binary-mismatch`, así que esto es diagnóstico y no una
  comparación control/candidato.
- `uni-probe/events.ndjson`: 172407 llamadas registradas; SHA-256
  `28e4e22aa4b9b1f4f339b77265ac6b134392cb01daf559612de42a0f4f2d7361`.
  Hay 340 entradas a `0A2060`, 171856 llamadas a `0A377A` y 211 a `0C6338`.
- Las 24 llamadas `0A2424→0A377A` tienen una entrada previa única desde
  `0A0825B6→0A2060` en el mismo frame, exactamente 190 ciclos antes. Las 24
  `0A242E→0C6338` se emparejan con la misma entrada raíz exactamente 219 ciclos
  antes. El emparejamiento se hizo por frame y por la última entrada raíz previa
  en ciclos; en los 48 casos el caller raíz es `0A0825B6`.
- Los 24 pares contienen descriptores raíz `r4`: `0x08000103` (14),
  `0x08000109` (4), `0x0800012A` (4), `0x88000109` (1) y `0x08000128` (1).
  El `r5` raíz es `0x8C197594` en 22 pares y `0x8C198398` en 2. En la frontera
  de `0A377A`, `r4` vale `0x100` en 22 y `0x110` en 2; `r5` coincide con el
  de la raíz. En `0C6338`, `r4=0x1104` y `r5` vuelve a coincidir con el raíz en
  los 24 casos.
- No se observó ninguna llamada desde `0A23FE`, `0A24C8`, `0A24EE` o `0A24F8`
  al target indicado en el emitido. Los cinco descriptores amplían la diversidad
  de entradas raíz emparejadas, no la cobertura de sitios: todas las rutas
  observadas siguen siendo `0A2424/0A242E`.

La correlación por frame/ciclos no demuestra por sí sola el recorrido de cada
guarda ni el contenido de `SP+24`, `SP+124`, `SP+132`, `SP+140` o de las tablas.
La documentación del contrato/guardas sigue en
[`a029-event-dispatch-coverage-audit-2026-10-25.md`](a029-event-dispatch-coverage-audit-2026-10-25.md).
Como no hay snapshots RAM/Ctx asociados a las 24 invocaciones emparejadas, no se
atribuye una condición guest particular a ningún descriptor ni se amplía el PASS
diferencial ya publicado.

## Replay con controles neutralizados y segundo estado capturado (27-oct-2026)

Para intentar obtener otro estado sin inyectar RAM ni punteros, se conservó el
input original hasta el frame 1599 y se pusieron a neutral ambos mandos desde el
frame 1600. Es una variación de input y un replay diagnóstico con
`--allow-binary-mismatch`, no una comparación contra el original ni aceptación
runtime. Se reutilizó la flash inicial con SHA-256
`7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.

- Input modificado: `artifacts/arcade-runs/a029-resource-input-p1-neutral-after-1600-20261027-01/inputs.csv`,
  3651 frames, SHA-256
  `0673de7f0215720ac0851eff18f62db37764075524dee76a418c41831dda7e19`.
- Replay de llamadas y replay de captura terminaron `complete`, `returncode=0`,
  ambos con 3651 frames y el ejecutable instrumentado SHA-256
  `9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`.
  El replay de captura usó `KOFXI_C_FUNCS=none`, los mismos tres targets y
  snapshots filtrados por `r4=0x08000109` en `0A2060`, `r5!=0` y callers
  `0A0825B6,0A2424,0A242E`, con límite dos por caller.
- La entrada de frame 1920 (`0A0825B6→0A2060`) y ambos contextos de callee
  (`0A2424→0A377A`, `0A242E→0C6338`) quedaron capturados en el mismo replay y
  frame. El raíz presenta `r4=0x08000109`, `r5=0x8C199FE4`,
  `SP=0x8C00EE9C`, `PR=0x8C0825BA`, ciclo `6408039830`. Los callees llegan
  respectivamente a +190 y +219 ciclos con `r4=0x205` y `r4=0x1104`, ambos
  con `r5=0x8C199FE4`.
- RAM raíz (16 MiB) SHA-256
  `a7e3cda33c491a4f3b19513e0b84befe495728a3b3a16f27f7dfe2310c841f61`;
  Ctx raíz (296 bytes)
  `605dbe6cbe0762d4803e4e930b629c2ecb243b5213c1962d188fc12dc5b5c02b`;
  Ctx callee `0A377A`
  `94b797d358be8ea4b09e039891d34110345f6b2a471dbb62177c42f51034c4a3`;
  Ctx callee `0C6338`
  `89cf7c1d02521d44608d0762e6af5a2e38996d82e7247b91b039fbb911db4cac`.
- En el segundo par, frame 2223, RAM raíz SHA-256
  `1475950fe3b68c3d392c236fb90af3c65e2a4a417856cbbb39911ba2f6f779f2`;
  Ctx raíz `e9c0cb16c1cdc3f88cceaae192432d91051dcb854fc62dfeaf925aa0dcdf7b40`.
  Los callees son de nuevo +190/+219 ciclos, con los mismos valores `r4/r5`.
- El verificador dirigido se amplió para reconocer explícitamente el fixture
  anterior (frame 1659) o los dos estados capturados aquí (frames 1920 y 2223).
  En los tres casos conserva los Ctx/RAM recibidos y valida las firmas guest
  explícitas (incluidos ciclo, descriptor, punteros/campos guest y SP/ciclos/
  argumentos de ambos callees); rechaza estados fuera de esas firmas y no
  reescribe campos capturados. No es una prueba criptográfica de procedencia del
  input: los hashes y metadatos de captura arriba identifican los artefactos
  usados en estas ejecuciones. Build MSVC y los tres comandos reproducibles (fixture
  anterior y ambos nuevos) pasan. El resultado de frame 1920 es:

  ```powershell
  cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_event_dispatch --parallel 8
  $exe = "build/recomp-win-window/kofxi_verify_uni_a029_event_dispatch.exe"
  $d = "artifacts/arcade-runs/a029-resource-input-p1-neutral-after-1600-20261027-01/snapshot-replay/uni-probe"
  & $exe "$d/call-8c0a2060-8c0825b6-0.ram" --captured-entry-cpu "$d/call-8c0a2060-8c0825b6-0.cpu.bin" --callee-contexts "$d/call-8c0a377a-8c0a2424-0.cpu.bin" "$d/call-8c0c6338-8c0a242e-0.cpu.bin"
  & $exe "$d/call-8c0a2060-8c0825b6-1.ram" --captured-entry-cpu "$d/call-8c0a2060-8c0825b6-1.cpu.bin" --callee-contexts "$d/call-8c0a377a-8c0a2424-1.cpu.bin" "$d/call-8c0c6338-8c0a242e-1.cpu.bin"
  ```

  ```text
PASS captured_dispatch frame=1920 descriptor=08000109 caller=8c0825b6 target=8c0a2060 complete_ctx=1 full_ram=16777216 emitted_C_ordered_accesses=1 original_callees=1 emitted_C_instructions_architecture=1 instruction_ordered_accesses=unavailable_PC_attribution=0
```

Frame 2223 da el mismo PASS con `frame=2223`, `descriptor=08000109`.

Estos PASS añaden dos capturas frame/RAM distintas bajo la misma variante de
input, con una configuración común, para los mismos dos sitios; no
añade ninguno de `0A23FE`, `0A24C8`, `0A24EE` o `0A24F8`. El replay de llamadas
registró dos pares nuevos, en frames 1920 y 2223, ambos descriptor
`0x08000109`, `r5=0x8C199FE4`; los otros cuatro sitios siguieron ausentes.
Los límites de atribución PC de instrucciones, uso del mismo runtime y falta de
comparación control/candidato se mantienen. Las variantes auxiliares P1 neutral
desde el inicio y P2 neutral no aportaron una ruta distinta: la primera no
registró llamadas UNI y la segunda reprodujo byte por byte el input original,
que ya tenía P2 neutral.

La dependencia para cubrir los cuatro callsites restantes sigue siendo una
captura guest válida que alcance uno de ellos, o evidencia equivalente para
preparar un fixture sin sintetizar estado. La ausencia en este replay y en el
censo local no demuestra inalcanzabilidad ni cierra R01.

## Captura y diferencial del descriptor `0x0800012A` (28-oct-2026)

Se capturó una entrada viva adicional a `0A2060` en el replay diagnóstico
`a029-resource-descriptor-0800012a-callees-20261028-01`, iniciado desde la misma
sesión/input fuente de 3651 frames. Terminó `complete` en los 3651 frames. Se usó
el binario instrumentado SHA-256
`9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`,
`KOFXI_C_FUNCS=none`, `--allow-binary-mismatch`, snapshots de entrada limitados a
`r4=0x0800012A` para target `0A2060` y snapshots de las tres fronteras
`0A2060/0A377A/0C6338`. Por tanto el replay es diagnóstico, no una comparación
control/candidato ni aceptación runtime; no se alteraron RAM, registros guest ni
callees.

El NDJSON conjunto tiene SHA-256
`edf5d43f0b53f11a2895d7bf91149386d366e0b42e5150d5f08af4ba35e4e814` (273005
filas). En frame 3149, la entrada `0A0825B6→0A2060` ocurrió en ciclo
`10508268276`, con `r4=0x0800012A`, `r5=0x8C197594`, `SP=0x8C00EE9C`. La ruta
capturada conserva la secuencia observada previamente: `0A2424→0A377A` a +190
ciclos (selector/tabla `r4=0x100`) y `0A242E→0C6338` a +219 ciclos (`r4=0x1104`).
En este replay hubo 340 llamadas a `0A2060`, 171856 a `0A377A` y 211 a `0C6338`;
ninguna tuvo como caller `0A23FE`, `0A24C8`, `0A24EE` o `0A24F8`.

La entrada usa RAM SHA-256
`fc8bdb364955ac2cc5ba1789995a72e6d7eb9741e334a97bb6b87bd3866220a8` (16 MiB)
y Ctx SHA-256 `32ec85b4125db34411df1c520d049308921c22474318e64dc0766d2fbe515580`
(296 bytes); el JSON de captura es
`6ca5f7024509a120e0df451b3a45c038a4bcb4036c86d9e202c05887d2aa06c9`. Los dos
Ctx de callee del mismo frame tienen SHA-256 `ec66f6a5e09499fd69959a86a836c84013e99aeb87246d90de01798208f204d0` (`0A377A`) y
`6b30f77d059d0c40d069287ed3382ef128a7a66927de10a99034b91968b0e143`
(`0C6338`). Los hashes RAM/CPU de entrada son idénticos a los del replay anterior
del descriptor; este segundo run confirma la correlación conjunta de callees,
pero no constituye un estado de entrada independiente.

El primer intento del verificador rechazó el Ctx porque el descriptor, ciclo y
word de `SP+24` no estaban en su lista cerrada de firmas conocidas. Se amplió la
lista con una tercera firma exacta —descriptor `0800012A`, `r5=8C197594`,
`SP=8C00EE9C`, `PR=8C0825BA`, ciclo `10508268276`, `u32(r5+0xDC)=0x100` y
`u32(SP+24)=0x04AC02A0`— sin normalizar el contexto ni cambiar la RAM. Build MSVC
del target `kofxi_verify_uni_a029_event_dispatch` correcto; el comando
reproducible para el fixture nuevo es:

```powershell
$exe = "build/recomp-win-window/kofxi_verify_uni_a029_event_dispatch.exe"
$d = "artifacts/arcade-runs/a029-resource-descriptor-0800012a-callees-20261028-01/uni-probe"
& $exe "$d/call-8c0a2060-8c0825b6-0.ram" --captured-entry-cpu "$d/call-8c0a2060-8c0825b6-0.cpu.bin" --callee-contexts "$d/call-8c0a377a-8c0a2424-17.cpu.bin" "$d/call-8c0c6338-8c0a242e-17.cpu.bin"
```

Resultado literal:

```text
PASS captured_dispatch frame=3149 descriptor=0800012a caller=8c0825b6 target=8c0a2060 complete_ctx=1 full_ram=16777216 emitted_C_ordered_accesses=1 original_callees=1 emitted_C_instructions_architecture=1 instruction_ordered_accesses=unavailable_PC_attribution=0
```

Se repitió además el verificador en los fixtures ya publicados de frames 1659,
1920 y 2223; los tres dieron PASS con el build actualizado. El PASS del frame
3149 compara estado completo entre emitido/C/instrucciones, accesos RAM
ordenados emitido/C y contextos de los callees guest originales. La atribución
PC de accesos ordenados del intérprete sigue no disponible; no se declara esa
equivalencia. El nuevo fixture solo valida otra entrada al mismo par de sitios
`0A2424/0A242E`; no cubre ni atribuye guardas a los cuatro callers pendientes.
Su ausencia sigue limitada al replay/corpus revisado, no demuestra
inalcanzabilidad y no cierra R01.

## Búsqueda de la entrada alternativa `0A11CA` (28-oct-2026)

Se repitió el input de `artifacts/freeplay-windows/20261022T225839.946421Z/`
en `artifacts/arcade-runs/a029-resource-11ca-pending-20261028-01/`, con
`KOFXI_C_FUNCS=none`, el binario instrumentado SHA-256
`9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`, y
`--allow-binary-mismatch`. La sesión terminó `complete`, `returncode=0`, 3651 de
3651 frames; el `events.ndjson` tiene SHA-256
`11fdf963455ae293ed87492938138b48ec166247a573174e02de37387846bcee` (273005
filas). La sonda observó `0A2060`, `0A377A` y `0C6338`, con snapshots limitados a
16 por target y callers `0A11CA`, los cuatro callsites alternativos y las dos
rutas ya conocidas. No modificó RAM, registros ni callees guest.

Los conteos del log son 340 llamadas a `0A2060`, 171856 a `0A377A` y 211 a
`0C6338`. No hay llamadas desde `0A11CA` a `0A2060` ni llamadas desde
`0A23FE`, `0A24C8`, `0A24EE` o `0A24F8` a ninguno de esos targets. El límite de
snapshots sí guardó 16 contextos por cada target de las rutas conocidas:
`0A2424→0A377A` y `0A242E→0C6338`. No se generó RAM+Ctx para la entrada raíz
`0A2060` desde `0A11CA` ni para los cuatro sitios alternativos; por lo tanto no
hay un estado nuevo que someter al diferencial. Este resultado negativo solo
describe el input/replay inspeccionado: no demuestra inalcanzabilidad ni altera
el bloqueo de R01. El replay diagnóstico no es comparación control/candidato ni
aceptación runtime. Los metadatos (`session.json`) registran input fuente,
hashes de binario/ROM/flash y variables de instrumentación; no se publican los
artefactos privados del replay.

## Capturas del gate vecino de `0A11CA` (28-oct-2026)

Para localizar por qué el mismo replay no llega a la llamada alternativa se
repitió la sesión fuente con snapshots en `0A11A4→0A0D00` y watch de los callers
posteriores `0A11C0`/`0A11CA`, en
`artifacts/arcade-runs/a029-resource-11ca-neighbor-snapshots-20261028-01/`.
El replay completó 3651 frames, `returncode=0`; conserva la misma entrada,
flash inicial SHA-256
`7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`, ROM UNI
`0004_0000.UNI` SHA-256
`79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9` y binario
instrumentado SHA-256
`9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`.
El log de 101260 filas tiene SHA-256
`68230f50fde0e959f5df2fb5485e470aefcf096b9e08cab7bc1b5f314bb3da10`.
Instrumentación: `KOFXI_C_FUNCS=none`, targets
`8c0a0d00,8c0a082e,8c0a2060`, límite de ocho snapshots y filtro de callers
`0x8c0a11a4,0x8c0a11c0,0x8c0a11ca`. No se altera RAM ni se reemplazan funciones.

Se observaron 94 llamadas a `0A0D00`, de las cuales 52 proceden de `0A11A4`
(frames 2327–3476). Se capturaron las primeras ocho (frames 2327–2334), cada una
con RAM completa de 16 MiB y Ctx de 296 bytes. En los ocho estados el byte global
`u8(0x8C2179A0)` es `3`; la palabra en el argumento `r4=0x8C197594` vale
`0x05A3, 0x05A6, 0x05A8, 0x05A9` (luego permanece en `0x05A9`); el selector `3`
despacha directamente al retorno `r0=1` de `0A0D00`.
El objeto local leído de `SP+60` es `0x8C19EAFC` y su byte `+23` vale `1` en los
ocho snapshots. El emitido compara ese byte con el retorno en `0A11B0` y toma
`BT 0A11E0` desde `0A11B4` cuando coinciden. Por ello en esas llamadas se omiten
los sitios `0A11C0` y `0A11CA`; la traza completa no tiene llamadas desde esos
callers. Esta relación se comprobó leyendo directamente los bytes RAM guardados
y siguiendo las instrucciones emitidas de `0A0D00`/`0A0ED4`, no inferida del PC
muestreado del scheduler.

La tabla explica el desvío de los ocho estados observados de este input, pero no
prueba que el gate nunca cambie ni que `0A11CA` sea inalcanzable en otros estados.
No produce RAM+Ctx de entrada a `0A2060` desde `0A11CA` ni fixtures para
`0A23FE/0A24C8/0A24EE/0A24F8`; tampoco es aceptación runtime, dado
`--allow-binary-mismatch`. La RAM/CTX queda en los artefactos locales ignorados
por Git; primer par de hashes: RAM
`5e1996c16708ba2733a06e8e6af221f065313603817e9f38b8206287ccf7f490`, Ctx
`87417e4de10c6cefb147cde49317fcb20b982dc392bffb0b0927570408443491`.

### Extensión a las 52 llamadas de `0A11A4` (29-oct-2026)

Se repitió esa observación con capacidad para todas las llamadas, en
`artifacts/arcade-runs/a029-resource-11ca-all-neighbors-20261028-01/`. El replay
completó 3651 frames (`returncode=0`) con el mismo input, flash, UNI y binario
instrumentado indicados arriba. La traza tiene 101032 filas, SHA-256
`354436505f2289e9d08ca22e2fff6d98fc208c05eb1aa03943f7e501b4f9a734`; el evento
`0A0D00` suma 94 llamadas (52 desde `0A11A4`, 22 desde `0A1558`, 15 desde
`0A1612`, 5 desde `0A16BA`) y el log registra 340 llamadas a `0A2060`. Se
capturaron 52 RAM de 16 MiB y 52 Ctx de 296 bytes para `0A11A4`, todas con hashes
distintos. Las 52 cubren frames 2327–3476 y cuatro punteros de objeto local
(`8C19EAFC`×10, `8C19F48C`×16, `8C19D434`×24, `8C19D404`×2); el valor word
observado en `r4` va de `0x17D` a `0x5A9`.

En las 52 RAM capturadas, `u8(0x8C2179A0)=3`, `0A0D00` retorna `r0=1` según el
bloque emitido del modo 3, y el byte `u8(object@SP+60+23)=1`. La comparación
emitida en `0A11B2` es igual en las 52 y toma `BT 0A11E0` desde `0A11B4`.
En la misma traza no se observó ninguna llamada desde `0A11CA` a `0A2060` ni
desde `0A23FE/0A24C8/0A24EE/0A24F8` a sus callees. Es una descripción exhaustiva
de los eventos de esta sesión/input, no de otros estados posibles, y no valida
por diferencial la ruta alternativa ni prueba inalcanzabilidad.

Receta reproducible desde la raíz en Windows:

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a0d00,8c0a2060'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '64'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0a11a4,0x8c0a11ca'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261022T225839.946421Z `
  --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --keyframe-every 0 --headless --no-audio `
  --uni-probe rom_samples/personajes/0004_0000.UNI --uni-first 0 --uni-last 3650 `
  --out artifacts/arcade-runs/a029-resource-11ca-all-neighbors-20261028-01
```

## Variaciones digitales adicionales (27-oct-2026)

Se probaron dos variaciones de input desde el frame 1640, conservando los frames
0–1639, la flash inicial y el resto del estado de arranque. Son replays de
diagnóstico con `--allow-binary-mismatch`; no son comparaciones
control/candidato ni aceptación runtime. Se registraron simultáneamente los
targets `0A2060`, `0A377A` y `0C6338`, con snapshots filtrados por los cuatro
callers pendientes `0A23FE`, `0A24C8`, `0A24EE` y `0A24F8`, `r5!=0` y límite
ocho. `KOFXI_C_FUNCS=none`; binario instrumentado SHA-256
`9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`, flash
inicial SHA-256
`7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.

Para reproducir las llamadas en Windows desde la raíz, con el build/ROM/UNI
locales ya presentes (los artefactos de replay no se publican en Git):

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a2060,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '8'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO = '1'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0a23fe,0x8c0a24c8,0x8c0a24ee,0x8c0a24f8'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py `
  --replay artifacts/arcade-runs/a029-resource-input-p2-buttons-only-diag-01 `
  --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --keyframe-every 0 --headless --no-audio `
  --uni-probe rom_samples/personajes/0004_0000.UNI --uni-first 0 --uni-last 3650 `
  --uni-calls-only `
  --out artifacts/arcade-runs/a029-resource-input-p2-buttons-only-diag-01/call-replay
```

Para la variación P1, se repite el comando cambiando los dos paths con el
componente `p2-buttons-only` por `p1-buttons-neutral-1640`. La preparación de
cada `inputs.csv` conserva todas las filas y solo cambia la columna declarada
en `prepared.json`; se copiaron los dos nombres de flash desde la sesión fuente,
ambos con el SHA anterior. Los SHA-256 de inputs y logs se indican abajo.

### P2 digital replica los botones de P1

La variante `artifacts/arcade-runs/a029-resource-input-p2-buttons-only-diag-01/`
deja intactos P1, los triggers y los cuatro ejes; solo copia el campo digital de
botones de P1 al campo de botones P2 desde el frame 1640. El CSV tiene 3651
frames, SHA-256
`e2e6cf01e97d54cafba8a4c7e17c253f958d5616f8532f2116997a00f3663778`; P2 cambia
en 867 filas. El replay `call-replay` terminó `complete`, `returncode=0`, 3651
frames; su `uni-probe/events.ndjson` tiene SHA-256
`e6332ebf8e7df785ea5c67923f51771bb6f1dddcd52a4a642d8cafe7c1cc936d`, con
172407 llamadas totales a los tres targets: 340 a `0A2060`, 171856 a `0A377A`
y 211 a `0C6338`. Persisten 24 llamadas `0A2424→0A377A` y 24
`0A242E→0C6338`; no se observan llamadas desde los otros cuatro callers y no se
generan snapshots para ellos.

Una primera variante exploratoria, `a029-resource-input-p2-mirror-diag-01`,
copió por error también las columnas `joy2_x/joy2_y` a sí mismas desde los ejes
P1; el formato CSV no contiene ejes P2. Por tanto no era una variante de P2
exclusivamente. Su traza de llamadas objetivo tiene el mismo SHA-256 que la
variante digital corregida, pero no se usa como evidencia de efecto exclusivo de
P2. Se conserva en artifacts sin presentarla como prueba independiente.

### Botones digitales P1 neutralizados

La variante `artifacts/arcade-runs/a029-resource-input-p1-buttons-neutral-1640-diag-01/`
pone a cero únicamente la columna de botones P1 desde el frame 1640 y conserva
triggers, ejes, P2, flash y prefijo. El CSV tiene 3651 frames, SHA-256
`9283a7f1a2b90495df1ede5555cc9c94df9d6584d2f76204c6f5c3667b8d9ba6`; cambian
867 filas. Su replay terminó `complete`, `returncode=0`, 3651 frames; el log
calls-only tiene SHA-256
`2ba4b86f0376375b2ffe69f5058cf6d083de4c118156fc686f76db6341e42979` y 331506
llamadas a los tres targets: 75 a `0A2060`, 331405 a `0A377A` y 26 a `0C6338`.
Las entradas desde `0A0825B6` bajan a 40; se observan dos llamadas desde cada
uno de los sitios ya conocidos `0A2424` y `0A242E`. Ninguna llamada proviene de
los cuatro callers pendientes y no hay snapshots. Los eventos por frame muestran
que el combate sí evoluciona de forma distinta (por ejemplo, P1 permanece en
acción 0 al frame 1659 en esta variación frente a acción 190 en la fuente), así
que esta ausencia solo caracteriza el input explorado.

En ambas variaciones, la observación negativa está limitada al replay/log
instrumentado. No demuestra inalcanzabilidad; no se fabrican fixtures ni se
atribuyen guardas guest a partir de la ausencia. Se mantiene como dependencia
una captura RAM+Ctx real de uno de los cuatro callsites o evidencia equivalente
que permita prepararla sin sintetizar estado.

## Otros callers de `0A0D00` (29-oct-2026)

Para caracterizar las entradas restantes de `0A0D00` se repitió el replay fuente
con snapshots RAM+Ctx filtrados por `0A1558`, `0A1612` y `0A16BA`, en
`artifacts/arcade-runs/a029-resource-other-callers-20261029-01/`. Completó 3651
frames (`returncode=0`) con el mismo input `20261022T225839.946421Z`, flash inicial
SHA-256 `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`, UNI
SHA-256 `79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9` y
binario instrumentado SHA-256
`9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`. El
`events.ndjson` contiene 100692 filas, SHA-256
`5b7a16e4772e701b0ec4a3a24b0309818427fd0a659b45fbf56c2bea9e1351ac`.
Instrumentación: `KOFXI_C_FUNCS=none`, target `8c0a0d00`, límite 64 capturas y
filtro de callers `0x8c0a1558,0x8c0a1612,0x8c0a16ba`. No se alteró RAM ni se
reemplazaron callees. Los artefactos de snapshots son locales e ignorados por
Git; no se publican las imágenes RAM/CPU.

Receta desde la raíz en Windows, con el replay/ROM/build locales disponibles:

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a0d00'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '64'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0a1558,0x8c0a1612,0x8c0a16ba'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261022T225839.946421Z `
  --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --keyframe-every 0 --headless --no-audio `
  --uni-probe rom_samples/personajes/0004_0000.UNI --uni-first 0 --uni-last 3650 `
  --out artifacts/arcade-runs/a029-resource-other-callers-20261029-01
```

| Caller a `0A0D00` | Llamadas/capturas | Frames | Punteros vistos en `r4` | Palabras guest en `*r4` | Modo en `0x8C2179A0` |
|---|---:|---:|---|---:|---:|
| `0A1558` | 22/22 | 1682–3381 | `0x8C197594` (19), `0x8C19ADE8`, `0x8C198398`, `0x8C19BBEC` | 269–1492 (22 valores distintos) | 3 en las 22 |
| `0A1612` | 15/15 | 1952–3491 | `0x8C199FE4` (9), `0x8C19ADE8` (3), `0x8C197594`, `0x8C19BBEC` (2) | 24–1512 (11 valores distintos) | 3 en las 15 |
| `0A16BA` | 5/5 | 2327–3475 | `0x8C197594` (3), `0x8C198398` (2) | 394–1450 (5 valores distintos) | 3 en las 5 |

Las 42 parejas RAM+Ctx son distintas por hash dentro de cada tipo. Se leyó la
palabra little-endian en la dirección guest de `r4`; los tres bloques llamadores
cargan allí el selector mediante `mov.l @r4,r4` antes de `0A0D00`. El código
emitido de `0A0D00` despacha modo 3 al retorno literal `r0=1`, sin depender de
esa palabra. Esto determina el retorno previsto por el emitido para las 42
entradas; las firmas de control se comprobaron en el bloque emitido, no con un
segundo ejecutor diferencial. El hook captura el contexto de entrada al callee y
no una muestra posterior al retorno.
Primeras capturas por caller: frame 1682 RAM/Ctx
`8f18d8142082f924888012efc34bce4e3ea50a4d13eaef4d52718856a46c0f9a` /
`d2d48212582a35775fd8f9794f8c2aa36a9557cae3c19a165d9d7f5a66afc8ad`; frame
1952 `eb7b818418a9efb4b8633720828ae23b0800b19324f0d75fc07d8ee2cce0c200` /
`d0ac9faceb7e72a0ea63cd18da99b07748d3863d6efe7b794ac0af3e7811ee87`; frame
2327 `6b5cbcd0d9a7027e7a3200392692738b6d6993c3288e8360eb0b0fc1e02fa1f8` /
`1cbdd644e14e862dbb59aa07dc6d86e31226aae66eac4b3303e4b14581a203cc`.

Las tres direcciones son sitios distintos de llamada a `0A0D00`, no los cuatro
callsites faltantes de `0A2060`; tampoco aparece en esta traza una captura de
entrada a `0A2060` desde `0A11CA` o desde `0A23FE/0A24C8/0A24EE/0A24F8`. Los
wrappers tienen continuaciones emitidas diferentes que consumen el resultado,
pero estos snapshots por sí solos no prueban si alguna continuación puede
conducir a una ruta de dispatcher útil en otro estado. El resultado solo
caracteriza las 42 llamadas observadas en este replay diagnóstico con
`--allow-binary-mismatch`: no demuestra inalcanzabilidad y no desbloquea los
fixtures/transitivos de las cuatro ramas pendientes.

## Captura natural Versus Oswald para `0A2060` (29-oct-2026)

Se corrigió el launcher `scripts/run_recomp_versus.py`: al limpiar el entorno
ahora conserva los filtros `KOFXI_UNI_TRACE_CALL_SNAPSHOT_*` y
`KOFXI_UNI_TRACE_CALL_RETURN_*` necesarios para que la sonda escriba RAM+Ctx.
La prueba usó un escenario Versus natural de Ash/Oswald/Shen-Woo contra
Oswald/Terry/Ryo y UNI `rom_samples/personajes/0006_0001.UNI` (SHA-256
`73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`), con
`KOFXI_C_FUNCS=none`; completó 200 frames de pelea.

Artefactos en `artifacts/versus/a029-resource-oswald-tag-snapshot-20261029-01/`.
El binario tiene SHA-256
`2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee` y la
traza de 48,748 `guest_call`, 122,366,771 bytes, SHA-256
`274bd221e7b82a89431b7e13c942958255d67b4730b1c6c0db4a4042f4b53340`. Se
capturaron nueve RAM+Ctx de `0A0825B6→0A2060` (frames 5531, 5592, 6052, 6093,
6120, 6132×2, 6202×2); cada RAM mide 16 MiB y cada Ctx 296 bytes, con metadatos
enlazados por nombre a target/caller/frame. Los hashes SHA-256 de los nueve
pares están en la [auditoría Oswald](a029-resource-oswald-snapshot-audit-2026-10-29.md);
las imágenes se excluyen de Git como artefactos locales.

La traza también cuenta 45 llamadas `0A08A4A4→0A2060` y diez
`0A068304→0A2060`. No registra llamadas de ninguno de los cuatro sitios
pendientes (`0A23FE`, `0A24C8`, `0A24EE`, `0A24F8`) a `0A377A` o `0C6338`.
Los nueve `r4` raíz son `20000235`, `60000234`, `40000214`, `122`, `40000506`,
`C0000100`, `40300200`, `C0000102`, `40300201`; `r5` no es cero por el filtro
de captura. Ninguna muestra coincide con las firmas estrictas actuales del
verificador (descriptor, `r5`, ciclos y palabras guest). La prueba del gate
rechaza el nuevo estado como fixture no reconocido; no se añadieron firmas ni se
normalizó el estado. Se pasaron rutas a los callees de otra sesión al verificar
el rechazo, que ocurre antes de ejecutar diferencial alguno; no se compararon
estados entre sesiones.
Los offsets de frame observados en estas entradas raíz preceden al prólogo de
`0A2060`, por lo que no caracterizan sus locales internos ni las guardas de la
tabla. El run confirma el passthrough y añade entradas naturales raíz, pero no
aporta fixture para los cuatro sitios. Ausencia limitada al replay, no
inalcanzabilidad ni aceptación runtime. Receta, checksums completos de RAM/Ctx
y límites: [auditoría Oswald](a029-resource-oswald-snapshot-audit-2026-10-29.md).

## Entradas a los wrappers de `0A0D00` (29-oct-2026)

Para reconstruir caller y argumentos de los tres bloques anteriores se capturó
la entrada de las funciones completas `0A1548`, `0A1602` y `0A16AA` en
`artifacts/arcade-runs/a029-resource-wrapper-entry-20261029-01/`. Replay
diagnóstico: `complete`, 3651 frames, `returncode=0`; mismo input fuente, flash
inicial SHA-256 `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`,
UNI SHA-256 `79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9`,
binario instrumentado SHA-256
`9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`. El log de
100640 filas tiene SHA-256
`c6efe32c273797a22245c4afc458239f421ddb1c2a11f1b23947bba199daf8b6`. Se armó
`KOFXI_C_FUNCS=none`, targets `8c0a1548,8c0a1602,8c0a16aa` y límite 64 snapshots;
no se modificó RAM ni se sustituyeron callees. Las 42 capturas (22/15/5) tienen
RAM y Ctx distintos por hash. Este hook se dispara en la llamada directa antes
de ejecutar el wrapper: la `caller` del evento identifica por tanto el sitio
guest que llama al wrapper, mientras que el contexto conserva `PR` de retorno y
los registros/stack previos al prólogo.

| Entrada | Cantidad y frames | Caller y `PR` | Args observados (`r4`, `r5`) |
|---|---|---|---|
| `0A1548` | 22; 1682–3381 | todas desde `0A20EE`, `PR=0A20F2` | selector `r4=0x506` (21) o `0x40000506` (1); el sitio prepara `r5=0x8C00EE84`, recursos en `r7` |
| `0A1602` | 15; 1952–3491 | todas desde `0A20EE`, `PR=0A20F2` | selector `r4=0x508`; el sitio prepara `r5=0x8C00EE98` (12), `0x8C00EEFC` (2), `0x8C00EE20` (1); recursos/callbacks en `r7` |
| `0A16AA` | 5; 2327–3475 | todas desde `0A20EE`, `PR=0A20F2` | selector `r4=0x70000509`; el sitio prepara `r5=0x8C00EE84`, recursos en `r7` |

Las primeras RAM/Ctx de entrada son, respectivamente: frame 1682
`8ab517a372d1431f2641162ffe3c0a7d65ff2ec8454ed1a70e5eb5e954d69d67` /
`cf570bf091eaccc9cd1d2b82ef146fc16b6d06658904099ba0f466374872d22d`; frame 1952
`99b9d416b8e0ac363a9862c8c92b5e15c394040f070e0910e7a7f366a5cdaeff` /
`6b0095b8f1197c43fe0a428538e7a4229b317b8486373496aacd62012945e8a2`; frame
2327 `4a46681877e9bdfb9f513afa9bc7c5d793a0d91f6214332f9774cf30bbf5cd8a` /
`cbc41bd5ae60f41f38a7e61244e84b845251aa898206e1d318b4c0140fb6ffc6`.

La receta desde la raíz (PowerShell) fue:

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a1548,8c0a1602,8c0a16aa'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '64'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261022T225839.946421Z `
  --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --keyframe-every 0 --headless --no-audio `
  --uni-probe rom_samples/personajes/0004_0000.UNI --uni-first 0 --uni-last 3650 `
  --out artifacts/arcade-runs/a029-resource-wrapper-entry-20261029-01
```

El emitido de `0A20EE` lee desde su frame (local `SP+16`) el valor selector,
toma su byte bajo como índice para `0x8C12B328`, prepara `r4=índice`,
`r5=SP+132` y hace `jsr @r3`. En las RAM de entrada, índices 6, 8 y 9 resuelven
respectivamente a los wrappers observados `0A1548`, `0A1602` y `0A16AA`; el `r3`
de entrada capturado confirma el destino. No son callbacks de `0A2060`; el
hallazgo identifica callbacks de la tabla que despacha `0A20EE`. Los snapshots
muestran caller, selector, contexto y callback objetivo reales, pero no aportan
una ruta alternativa ni estado de entrada a `0A2060`.

**Cautela ABI:** los campos `r4/r5` de la tabla resumen son los registros al
entrar a cada callback desde `0A20EE`: `r4` lleva el selector y `r5` apunta a
`SP+132` del caller. Al entrar al wrapper, `r4` se guarda como selector local y
`r5` como el puntero al frame del caller; luego el wrapper carga el selector
para `0A0D00` siguiendo ese puntero (`mov.l @r4,r4` en la preparación). No
confundir estos registros con lo que `0A0D00` recibe tras la preparación, ni
generalizar el ABI de `0A20EE` al de los callsites de `0A2060`.

La observación describe callbacks efectivamente seleccionados en este corpus,
pero no demuestra que `0A20EE` alcance las cuatro ramas pendientes; el run usa
`--allow-binary-mismatch`. Mantener bloqueados los fixtures hasta obtener
RAM+Ctx válida en una rama requerida o evidencia equivalente no sintetizada.
