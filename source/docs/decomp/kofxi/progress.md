# Progreso decompilación: kofxi

> Tablero y punto de entrada: `../README.md`.
> Hoja de ruta y criterios vigentes: [plan maestro](../../plans/plan-maestro-decomp-port.md).
> Actualizarlo junto con el inventario al cerrar un lote o cambiar prioridades;
> las filas verificadas aquí no equivalen por sí solas a una fase cerrada.
> Gemelas PS2 (MIPS) de cada función: `ps2_pairs.json`, no se duplican en
> esta tabla (`../README.md` § Segunda fuente).

| addr | nombre | módulo | estado | archivo C | notas |
|------|--------|--------|--------|-----------|-------|
| 0x8C079230 | uni_a029_079230_regs | uni | accepted independent/nested opt-in (recorded corpus only) | decomp/kofxi/src/uni.c | Existing leaf reused,not recovered again.12825 nested entries/returns under register caller;3651 frames,20 binaries incl final RAM/CPU/audio/flashes,3360 renders equal control. Earlier independent/origin and semantic2816-case evidence retained. See a029-queue-register-composition-2026-10-25.md and prior a029-079230-integration-2026-10-24.md |
| 0x8C0824B8 | uni_a029_0824b8_regs / uni_a029_0824b8 | uni | accepted register composition opt-in (recorded corpus only) | decomp/kofxi/src/uni_a029_queue_regs.c; decomp/kofxi/src/uni.c | Semantic1024-case recovery retained. New register frame:1024 Ctx/cycles/RAM16MiB/ordered-access/callee-context/instruction cases;21 static sites;432 IRQ cases/21 deliveries at entry/backedge/callee. Nested12825 entries/returns in3651-frame replay;20 binaries and3360 renders equal control. Original0C6338 explicit;entry counts include empty drains. See a029-queue-register-composition-2026-10-25.md |
| 0x8C082616 | uni_a029_082616_regs | uni | accepted opt-in nested composition | decomp/kofxi/src/uni_a029_082616_regs.c | Historical directed body/frame evidence retained; production context adapter composes caller/082616/082664/0829AC. Duck/Gato3651 frames:12825 C entries/returns;20 binaries incl final RAM/CPU/audio/flashes and3360 renders equal control.60 caller routes,108 closed/216 active IRQ,180 nonlocal cases and4 original-resume continuations. Parser/other callees original; semantic bridge unchanged. No independent/all-route/PR1/C-internal-resume acceptance. See a029-context-integration-2026-10-25.md |
| 0x8C082664 | uni_a029_082664_regs | uni | accepted opt-in nested composition | decomp/kofxi/src/uni_a029_082616_regs.c | Directed mask/cmp-hs/boundary evidence retained.256 natural C entries/returns from context caller in3651-frame replay; state/audio/flashes/3360 renders equal control. Confirms active-gate helper execution,not captured active-entry CPU/RAM nor all success/rejection paths. Original082330 retained;no global/independent/PR1 acceptance. See a029-context-integration-2026-10-25.md |
| 0x8C0829AC | uni_a029_0829ac_regs | uni | accepted opt-in nested composition | decomp/kofxi/src/uni_a029_0829ac_regs.c | Historical348 cases/2088 controls and193 matching static sites retained.12825 C entries/returns under context caller in3651-frame replay,20 binaries and3360 renders equal control; active IRQ/nonlocal/frame composition directed tests pass. Nine original call sites incl seven-argument082D78 remain explicit. No parser recovery,all-route,independent/PR1/C-internal-resume acceptance. See a029-context-integration-2026-10-25.md |
| 0x8C0B1804 | uni_a029_0b1804_regs / uni_a029_0b1804 | uni | accepted register composition opt-in (recorded corpus only) | decomp/kofxi/src/uni_a029_queue_regs.c; decomp/kofxi/src/uni.c | Semantic426005-case/alias evidence retained. New register frame:96 count/gate/P1-P2/alignment cases,21 static sites,within1120-case/6716-control queue matrix with full Ctx/cycles/RAM/access/callee-context/instruction comparison.12825 nested entries/returns in3651-frame replay,state20 binaries and3360 renders equal control. Resolver0A3806 explicit;entries not successful appends;not all alias/IRQ paths. See a029-queue-register-composition-2026-10-25.md |
| 0x8C0C6200 | uni_a029_0c6200 | uni | verified (semantic ordinary-RAM domain; composed with 0C6338 in directed tests) | decomp/kofxi/src/uni.c | 393236 isolated instruction comparisons plus the 0C6338 queue-path matrix. Fourth argument r7 explicit; null-context r0 unspecified and excluded in five isolated cases. No CPU override or A029 bridge removal. See a029-resource-chain-2026-10-24.md and a029-resource-dispatch-2026-10-24.md |
| 0x8C0C6338 | uni_a029_0c6338_regs / uni_a029_0c6338 | uni | verified (isolated full-frame dispatcher contract); explicit opt-in runtime acceptance composed with 0C3B34 | decomp/kofxi/src/uni_a029_0c6338_regs.c | Entry-only register transcription with the private guest frame, emitted cycle charges and all four call sites explicit. 5540 cases over 14 selectors, four actors, four allocation/gate profiles, two stack aliases, fast/ordinary RAM, two argument alignments and extreme words; full 16MiB RAM without stack exclusion, complete Ctx, ordered all-RAM accesses and exact per-call context compared against emitted/interpreted original. All four RTS sites and 35836 negative guards. The low-selector site routes 0C3B34 through the caller override to the verified register body; every other target stays original. No IRQ, FPSCR!=0 or resume acceptance. Explicit opt-in runtime integration: Duck/Gato 3651-frame replay, 211 entries/returns with 61 PR=0x8C0824F0 0824B8 origins, handler composed 4/4, 20 binaries incl. final RAM/CPU and 3360 render fingerprints. See a029-0c3b34-0c6338-integration-2026-10-25.md and a029-resource-dispatch-regs-2026-10-24.md |
| 0x8C0BF2B8 | uni_a029_0bf2b8 | uni | verified (isolated semantic ordinary-RAM domain; resource-handler integration pending) | decomp/kofxi/src/uni.c | Mandatory first helper of normal resource 003A handler 0C3B34. 1064961 instruction comparisons: all u16 input words, four modes, 256 flags, eight P1/P2 alias layouts and null actor. Flags reread between output stores; no live CPU/cycle/IRQ acceptance or A029 bridge removal. See a029-resource-003a-adjust-2026-10-24.md |
| 0x8C0C3B34 | uni_a029_0c3b34_regs / uni_a029_0c3b34 | uni | verified (isolated full-frame register contract); rejected prototype kept; explicit opt-in runtime acceptance with dispatcher composed | decomp/kofxi/src/uni_resource_regs.c | Frame-preserving register/FPU transcription of the complete handler. 960 cases over four actors, three selectors, four allocation/gate profiles, two stack aliases, fast/ordinary RAM, two argument alignments and extreme words; full 16MiB RAM without stack exclusion, complete Ctx, ordered all-RAM accesses and exact per-call context compared against emitted/interpreted original. All four RTS sites and 6720 negative guards. Ten callees stay original; no IRQ, FPSCR!=0 or resume acceptance. Explicit opt-in runtime integration: Duck/Gato 3651-frame replay, 4 entries/returns with 4 PR=0x8C0C6482 dispatcher origins, 20 binaries incl. final RAM/CPU and 3360 render fingerprints. See a029-0c3b34-0c6338-integration-2026-10-25.md. The former host-local semantic prototype (uni.c, lifted) fails command RAM under BF808 -> 010978 -> 02A4C0. Body size still unknown. See a029-resource-handler-regs-2026-10-24.md |
| 0x8C084C86 | uni_extra_aux_operand_float_regs | uni | verified (directed FPU/register/memory/IRQ contract; runtime acceptance pending) | decomp/kofxi/src/uni.c | Full FPU nested-call body; E/helper matrix: 18432 cases and 3072 observer mutations in total. IRQ: 6912 cases, 384 real deliveries per route and six nonlocal cases. No runtime override registration or scenario acceptance. See uni-extra-e-recovery-2026-10-24.md |
| 0x8C095110 | uni_extra_u8_8_to_float | uni | verified (65536 u16 operands; directed FPU/memory and IRQ nested under E) | decomp/kofxi/src/uni.c | Full Ctx and 32-byte stack window match emitted helper and instruction interpreter; mathematical u8.8 oracle in simple precision. Joint E/helper matrix: 18432 cases, 3072 observer mutations. Full FPU live bridge reused by E; no independent CPU proof or runtime acceptance. See uni-extra-e-recovery-2026-10-24.md |
| 0x8C083D80 | uni_extra_flag8_channel16 | uni | verified (directed semantic/register/memory/IRQ contract; runtime acceptance pending) | decomp/kofxi/src/uni.c | 132798 semantic cases; 612 register/stack/RAM/MMIO cases, 288 IRQ cases and four nonlocal cases. No selected override/replay acceptance. See uni-late-extras-contract-2026-10-23.json |
| 0x8C083E0E | uni_extra_shift_right8_channel16 | uni | verified (directed semantic/register/memory/IRQ contract; runtime acceptance pending) | decomp/kofxi/src/uni.c | 132798 semantic cases; 612 register/stack/RAM/MMIO cases, 288 IRQ cases and four nonlocal cases. No selected override/replay acceptance. See uni-late-extras-contract-2026-10-23.json |
| 0x8C083EA4 | uni_extra_flag16_pair16 | uni | verified (directed semantic/register/memory/IRQ contract; runtime acceptance pending) | decomp/kofxi/src/uni.c | 263870 semantic cases; 612 register/stack/RAM/MMIO cases, 288 IRQ cases and four nonlocal cases. No selected override/replay acceptance. See uni-late-extras-contract-2026-10-23.json |
| 0x8C083F64 | uni_extra_flag16_triplet16 | uni | verified (directed semantic/register/memory/IRQ contract; runtime acceptance pending) | decomp/kofxi/src/uni.c | 394942 semantic cases; 612 register/stack/RAM/MMIO cases, 288 IRQ cases and four nonlocal cases. No selected override/replay acceptance. See uni-late-extras-contract-2026-10-23.json |
| 0x8C084C14 | uni_extra_aux_noop | uni | verified (explicit opt-in accepted in Duck/Gato replay, 8728 entries) | decomp/kofxi/src/uni.c | Original stack effects retained. Directed register/memory/IRQ contract and individual/composed replay: 3651 frames, 20 binaries, 3360 renders. See uni-aux-c-d-integration-2026-10-23.md |
| 0x8C084C2E | uni_extra_aux_reset_float1 | uni | verified (explicit opt-in accepted in Duck/Gato replay, 464 entries) | decomp/kofxi/src/uni.c | Full FPU bridge: 3072 register/memory cases, 1024 observer mutations, 4608 IRQ cases and four nonlocal cases. Tagged/untagged pair stores preserved; PR/SZ/FR/RM runtime scope, not hardware legality. See uni-aux-c-d-integration-2026-10-23.md |
| 0x8C084D02 | uni_extra_aux_pair_scaled4 | uni | verified (directed semantic/register/memory/IRQ contract; runtime acceptance pending) | decomp/kofxi/src/uni.c | 263870 semantic cases; 612 register/stack/RAM/MMIO cases, 288 IRQ cases and four nonlocal cases. No selected override/replay acceptance. See uni-late-extras-contract-2026-10-23.json |
| 0x8C083AFC | uni_extra_scaled_pair16 | uni | verified (opt-in aceptado en replay Duck/Gato, 89 entradas) | decomp/kofxi/src/uni.c | Nibble 4: dos s16, primero x256 y segundo x16; contrato y replay de 3651 frames, 20 binarios y 3360 renders. Ghidra independiente: 154 bytes. Ver uni-nibble4-integrated-replay-2026-10-23.json |
| 0x8C0839E8 | uni_extra_raw_channel16 | uni | verified (opt-in accepted in Duck/Gato replay, 24 entries) | decomp/kofxi/src/uni.c | Nibble 2: signed16 at 0x28/0x2c, flag 1. Contract and replay: uni-nibble2-contract-2026-10-23.json; uni-nibble2-integrated-replay-2026-10-23.json. |
| 0x8C083A70 | uni_extra_scaled_channel256 | uni | verified (opt-in aceptado en replay Duck/Gato, 71 entradas) | decomp/kofxi/src/uni.c | Nibble 3: s16 x256 en +0x18/+0x1c; +0x28/+0x2c se limpian. Contrato dirigido y replay de 3651 frames, 20 binarios y 3360 renders; composición 1/3/4/5 conservada. Ver uni-nibble3-integrated-replay-2026-10-23.json |
| 0x8C083C20 | uni_extra_scaled_pair_relative | uni | verified (explicit opt-in accepted in Duck/Gato replay, 45 entries) | decomp/kofxi/src/uni.c | C semántico y de registros; contrato vivo conjunto: 1904 RAM/MMIO, 432 IRQ y seis retornos no locales. Replay individual y composición 1–7: 3651 frames, 20 binarios, 3360 renders. Alcance y diferencia de polls en uni-nibble6-live-integration-2026-10-23.md |
| 0x8C0840FA | uni_extra_multiply_parts_regs / uni_extra_multiply_parts | uni | accepted nested register composition opt-in (recorded corpus only) | decomp/kofxi/src/uni.c | Existing leaf reused,not recovered again. Historical151162 arithmetic cases/live extra6 contract retained in uni-nibble6-live-contract-2026-10-23.json. New motion closure2673/18487 includes64 leaf pairs;576 IRQ/36 deliveries/18 nonlocal exits.206 natural nested entries/returns under A029 context opt-in,3651 frames/20 binaries/3360 renders equal control. Not all32-bit pairs or independentCPU. See a029-motion-register-composition-2026-10-25.md |
| 0x8C084142 | uni_a029_084142_regs | uni | accepted nested register composition opt-in (recorded corpus only) | decomp/kofxi/src/uni_a029_motion_regs.c | Frame28/r8/PR/FPU/fixed-point paths and three existing0840FA C sites preserved;215 static memory sites.2673-case/18487-control closure matrix,1304 PR1 same-runtime cases;576 IRQ/36 deliveries/18 nonlocal exits.12199 entries/returns in3651-frame replay,20 binaries/3360 renders equal control. No hardware/all-FPSCR/internal-resume/global proof. See a029-motion-register-composition-2026-10-25.md |
| 0x8C0844FC | uni_a029_0844fc_regs | uni | accepted nested register composition opt-in (recorded corpus only) | decomp/kofxi/src/uni_a029_motion_regs.c | Frame20,byte descriptor,gate92400/backups/latches/rereads/r0 retained;50 static memory sites. Motion closure2673/18487 includes all descriptor bytes and32 state/actor aliases;576 IRQ/36 deliveries/18 nonlocal exits.12825 entries/returns in3651-frame replay,20 binaries/3360 renders equal control. Semantic bridge unchanged. See a029-motion-register-composition-2026-10-25.md |
| 0x8C083CF2 | uni_extra_flag4_channel16 | uni | verified (opt-in accepted in Duck/Gato replay, 28 entries) | decomp/kofxi/src/uni.c | Nibble 7: signed16 at 0x40/0x44, flag 4. Contract and replay: uni-nibble7-contract-2026-10-23.json; uni-nibble7-integrated-replay-2026-10-23.json. |
| 0x8C083B9C | uni_extra_scaled_channel16 | uni | verified (opt-in aceptado en replay Duck/Gato, 13 entradas) | decomp/kofxi/src/uni.c | 397992 casos semánticos, 864 de registros/stack, 160 RAM/MMIO por API y adaptador, 288 IRQ y 4 retornos no locales. Replay: 3651 frames, 19 binarios y 3360 renders conservados. Alcance en uni-nibble5-integrated-replay-2026-10-23.json; no equivalencia CPU universal ni todas las ramas |
| 0x8C07FFD8 | uni_8c07ffd8 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C080034 | uni_8c080034 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C080842 | uni_8c080842 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C080A6C | uni_8c080a6c | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C080CD0 | uni_8c080cd0 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C080D10 | uni_8c080d10 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C080D84 | uni_8c080d84 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C080DD0 | uni_8c080dd0 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C0A36EA | uni_8c0a36ea | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C07A210 | uni_8c07a210 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C07A3E2 | uni_8c07a3e2 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C07A920 | uni_8c07a920 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C07DD9C | uni_8c07dd9c | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C07F724 | uni_8c07f724 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C080764 | uni_8c080764 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C0A3668 | uni_8c0a3668 | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C0A3CAC | uni_8c0a3cac | uni | verified (1 entrada real capturada, escenario f3-ash-b-hit-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py (puente de fichero de registros, ciclos exactos) |
| 0x8C07914E | uni_8c07914e | uni | verified (4/4 entradas sinteticas sobre un RAM real, con los argumentos que le pasa su llamante; sin captura viva) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito; sus ramas dependen de bits de tabla que ningun guion probado activa |
| 0x8C080120 | uni_8c080120 | uni | verified (1 entrada real capturada, escenario f4-input-sweep-ash-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py |
| 0x8C08026C | uni_8c08026c | uni | verified (1 entrada real capturada, escenario f4-input-sweep-ash-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py |
| 0x8C0803D8 | uni_8c0803d8 | uni | verified (1 entrada real capturada, escenario f4-input-sweep-ash-oswald) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py |
| 0x8C080488 | uni_8c080488 | uni | verified (1 entrada real capturada, escenario shen-recorded-motion-adelheid) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py |
| 0x8C080534 | uni_8c080534 | uni | verified (1 entrada real capturada, escenario shen-recorded-motion-adelheid) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py |
| 0x8C0805E0 | uni_8c0805e0 | uni | verified (1 entrada real capturada, escenario shen-recorded-motion-adelheid) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito con scripts/uni_transcode.py |
| 0x8C080688 | uni_8c080688 | uni | verified (2/2 entradas sinteticas sobre un RAM real, con los argumentos que le pasa su llamante; sin captura viva) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito; sus ramas dependen de bits de tabla que ningun guion probado activa |
| 0x8C080828 | uni_8c080828 | uni | verified (2/2 entradas sinteticas sobre un RAM real, con los argumentos que le pasa su llamante; sin captura viva) | decomp/kofxi/src/uni.c | Lote de input de combate: transcrito; sus ramas dependen de bits de tabla que ningun guion probado activa |
| 0x8C0A4A38 | uni_8c0a4a38 | uni | verified (16 entradas: rejilla completa banco×ranura sobre un RAM real con la guarda del commit forzada; sin captura de entrada viva) | decomp/kofxi/src/uni.c | Ayudante de índice del commit de acción: banco (bits 2..3) y ranura (bits 4..5) sobre la tabla 0x8C27CCA0 con paso 32 y byte con signo en +1. La ruta natural (rama de commit del driver 0x8C075A2C) no la ejecuta ningún escenario actual, así que la entrada se construyó sobre una instantánea real |
| 0x8C0BCA62 | uni_8c0bca62 | uni | verified (6 entradas muestreadas: selectores 0/1/2/0x10/0x64/0xFFFF sobre un RAM real; sin captura de entrada viva) | decomp/kofxi/src/uni.c | Cuerpo transcrito con scripts/uni_transcode.py: índice por los 16 bits bajos en la tabla de bytes 0x8C35B058, devuelve 0x8C35B1D8 + (byte & 0xFF) * 152. Misma ruta de commit que 0x8C0A4A38 |
| 0x8C0B6388 | uni_action_classification | uni | verified | decomp/kofxi/src/uni.c | Cuerpo semántico ya existente (además del adaptador de runtime con la tabla de clases del nibble alto); la transcripción mecánica de ese cuerpo se descartó por duplicada |
| 0x8C076EAC | uni_0x8c076eac | uni | verified (1 entrada real capturada del escenario f4-movement-ash-oswald) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros (UniSec4Regs + invoke_regs): 12 cuerpos del tramo de movimiento; pasa retorno, accesos ordenados y RAM completa |
| 0x8C076EDE | uni_0x8c076ede | uni | verified (1 entrada real capturada del escenario f4-movement-ash-oswald) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros (UniSec4Regs + invoke_regs): 12 cuerpos del tramo de movimiento; pasa retorno, accesos ordenados y RAM completa |
| 0x8C0773F8 | uni_0x8c0773f8 | uni | verified (1 entrada real capturada del escenario f4-movement-ash-oswald) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros (UniSec4Regs + invoke_regs): 12 cuerpos del tramo de movimiento; pasa retorno, accesos ordenados y RAM completa |
| 0x8C07CBD8 | uni_0x8c07cbd8 | uni | verified (1 entrada real capturada del escenario f4-movement-ash-oswald) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros (UniSec4Regs + invoke_regs): 12 cuerpos del tramo de movimiento; pasa retorno, accesos ordenados y RAM completa |
| 0x8C09EB60 | uni_0x8c09eb60 | uni | verified (1 entrada real capturada del escenario f4-movement-ash-oswald) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros (UniSec4Regs + invoke_regs): 12 cuerpos del tramo de movimiento; pasa retorno, accesos ordenados y RAM completa |
| 0x8C0A4A78 | uni_0x8c0a4a78 | uni | verified (1 entrada real capturada del escenario f4-movement-ash-oswald) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros (UniSec4Regs + invoke_regs): 12 cuerpos del tramo de movimiento; pasa retorno, accesos ordenados y RAM completa |
| 0x8C0CF610 | uni_0x8c0cf610 | uni | verified (1 entrada real capturada del escenario f4-movement-ash-oswald) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros (UniSec4Regs + invoke_regs): 12 cuerpos del tramo de movimiento; pasa retorno, accesos ordenados y RAM completa |
| 0x8C0BCA26 | uni_0x8c0bca26 | uni | verified (1 entrada real capturada del escenario f4-movement-ash-oswald) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros (UniSec4Regs + invoke_regs): 12 cuerpos del tramo de movimiento; pasa retorno, accesos ordenados y RAM completa |
| 0x8C0DCAA8 | uni_0x8c0dcaa8 | uni | escrito, sin verificar (cero capturas: no se ejecuta en el escenario de movimiento) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros; necesita un escenario o una captura de la ruta que lo use (contiene llamada indirecta) |
| 0x8C0DCB04 | uni_0x8c0dcb04 | uni | escrito, sin verificar (cero capturas: no se ejecuta en el escenario de movimiento) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py en la forma de fichero de registros; necesita un escenario o una captura de la ruta que lo use (contiene llamada indirecta) |
| 0x8C076870 | uni_8c076870 | uni | verified (2 entradas reales capturadas: r4 0x8C19711C y 0x8C197F20) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py: cuerpo de la ruta de movimiento (189 instrucciones) llamado por el driver de estado; pasa el diferencial con retorno, accesos ordenados y RAM completa |
| 0x8C0DC6B4 | uni_8c0dc6b4 | uni | verified (2 entradas reales capturadas: r4 0x8C19711C y 0x8C197F20) | decomp/kofxi/src/uni.c | Transcrito con scripts/uni_transcode.py: 447 instrucciones, objetivo del envoltorio 0x8C075952; usa shad (uni_shad, semántica de ops.h: cuenta no negativa desplaza a la izquierda) y un poll de IRQ dentro de una rama |
| 0x8C06E3A8 | uni_8c06e3a8 | uni | verified (2 entradas reales capturadas: r4 0x8C19711C y 0x8C199B6C; retorno, accesos ordenados y RAM completa salvo pila privada; reconfirmado en la forma de fichero de registros) | decomp/kofxi/src/uni.c | Primera función transcrita con scripts/uni_transcode.py: update de estado con el commit 0x8C06E538 que conduce 0x8C075A2C (421 instrucciones, 12 llamadas). Los cuerpos transcritos no modelan ciclos ni IRQ: eso queda en el adaptador de runtime |
| 0x8C0A377A | uni_8c0a377a | uni | verified (3 entradas reales capturadas: r4 0x100) | decomp/kofxi/src/uni.c | Recuperado en esta sesión: ayudante de índice — banco (bits 2..3) y ranura (bits 4..5) del argumento, devuelve la word en 0x8C27CC0C + banco*504 + ranura*4 |
| 0x8C075952 | uni_8c075952 | uni | verified (2 entradas reales capturadas: r4 0x8C19711C y 0x8C197F20) | decomp/kofxi/src/uni.c | Recuperado en esta sesión: envoltorio que llama a 0x8C0DC6B4(actor) y devuelve su resultado, sin accesos externos propios |
| 0x8C0A4410 | uni_8c0a4410 | uni | verified (entrada real capturada: r4 0x8C19711C; retorno, accesos ordenados y RAM completa salvo pila privada) | decomp/kofxi/src/uni.c | Recuperado en esta sesión: dispatcher de acción — elige tabla y cuenta por dos flags (actor+0x494 bit0 → 6 en 0x8C12B450; si no, actor+0x48C bit 0x00020000 → 8 en 0x8C12B430; si no, 21 en 0x8C12B3DC), escribe el índice en 0x8C3599C0 y llama tabla[i](actor); -1 continúa, otro valor se devuelve con signo, agotar devuelve 0xFFFFFFFF |
| 0x8C0A42C8 | uni_8c0a42c8 | uni | verified (4 entradas reales capturadas: r4 0/5/0x100/0x100; retorno, accesos ordenados — sólo la word de tabla — y RAM completa salvo pila privada) | decomp/kofxi/src/uni.c | Recuperado en esta sesión: selector de 2 bits en la tabla 0x8C27CBB6 con paso 504, usado por el driver de estado 0x8C075A2C. El original relee el valor de r4 desde su marco, no lo desreferencia |
| 0x8C0BD2BA | uni_8c0bd2ba | uni | verified (4 entradas reales: r4 0/1, r5 2/0) | decomp/kofxi/src/uni.c | Callee del update de estado; despacho `--state-driver <ram> <r4> 0x8C0BD2BA <r5>` |
| 0x8C0BC748 | uni_8c0bc748 | uni | verified (4 entradas reales: r4 0/1) | decomp/kofxi/src/uni.c | Callee del update de estado; despacho `--state-driver <ram> <r4> 0x8C0BC748` |
| 0x8C0BD116 | uni_8c0bd116 | uni | verified (4 entradas reales: r4 0x100/0x105, r5 0/1, r6 0, r7 1, mode 0/1 leido de la pila) | decomp/kofxi/src/uni.c | Callee del update de estado, metadatos de accion con signo. Despacho: `--state-driver <ram> <r4> 0x8C0BD116 <r5> <r6> <r7> <mode>` |
| 0x8C0BCC3A | uni_8c0bcc3a | uni | verified (4 entradas reales: r4 0x100/0x105, r5 0/1, r6 0; 4.º parámetro C = marco nativo sp-16) | decomp/kofxi/src/uni.c | Callee del update de estado, lookup de stream; mismo patrón de marco que 0x8C0BC976 |
| 0x8C0BC976 | uni_8c0bc976 | uni | verified (4 entradas reales capturadas: r4 0x100/0x105, r5 0/1, r6 0, r7 0/0/1/0x8C198D24; el 4.º parámetro C es el marco nativo sp-16, no r7) | decomp/kofxi/src/uni.c | Callee del update de estado. Despacho: `--state-driver <ram> <r4> 0x8C0BC976 <r5> <r6> <r7>` |
| 0x8C0CD84C / 0x8C0CD9C4 / 0x8C0CECEC / 0x8C0CED80 / 0x8C0EB008 / 0x8C0EB054 | uni_8c0cd84c / uni_8c0cd9c4 / uni_8c0cecec / uni_8c0ced80 / uni_8c0eb008 / uni_8c0eb054 | uni | verified (comparador dirigido: 4096 selectores + 65594 lookups + 4096 updates; dispatcher 11264 dependencias + 8192 selector/dispatcher) | decomp/kofxi/src/uni.c | Selector 0CD84C con lookups 0EB008/0EB054 y updates 0CECEC/0CED80 reales; dispatcher 0CD9C4 en `f4-scene-continuation-selector` y `f4-scene-dispatcher-c`. Aislado: sin invocación temporal, ABI/SR/IRQ ni activación boot |
| 0x8C0CEC4A / 0x8C0CEE14 / 0x8C0CEEC4 / 0x8C095732 | uni_8c0cec4a / uni_8c0cee14 / uni_8c0ceec4 / uni_8c095732 | uni | verified (4096 casos: 256 índices × 4 layouts × 4 funciones) | decomp/kofxi/src/uni.c | Retiro de lado; accesos externos ordenados y RAM completa salvo pila del fixture. Evidencia `f4-side-retirement-2026-10-10`. Sin composición del dispatcher ni ejecución temporal |
| 0x8C0A3AF0 / 0x8C0A3B50 | uni_8c0a3af0 / uni_8c0a3b50 | uni | verified (8192 diferenciales de retorno/accesos) | decomp/kofxi/src/uni.c | Consultas de actividad y coincidencia por lado (`f4-scene-side-queries-2026-10-10`). Sin prueba de invocación ni ganador |
| 0x8C095568 / 0x8C095600 / 0x8C095668 / 0x8C095718 / 0x8C095814 / 0x8C079B32 / 0x8C079B50 / 0x8C0CEC3C / 0x8C0A39C8 | uni_8c095568 / uni_8c095600 / uni_8c095668 / uni_8c095718 / uni_8c095814 / uni_8c079b32 / uni_8c079b50 / uni_8c0cec3c / uni_8c0a39c8 | uni | lifted | decomp/kofxi/src/uni.c | Dependencias de escena con cuerpo C; el runner de 44 RAM valida el compuesto selector/dispatcher (ramas 1/2/4), no la ejecución de cada hoja: falta diferencial dirigido por función |
| 0x8C04B3D4 / 0x8C055784 / 0x8C05567C / 0x8C0556F0 | uni_8c04b3d4 / uni_8c055784 / uni_8c05567c / uni_8c0556f0 | uni | verified (44 capturas + 96 dirigidos + 50 confirmaciones; scripts/verify_recomp_request_consumer.py) | decomp/kofxi/src/uni.c | Cadena de solicitudes: consumidor/traslado/envío/confirmación sobre RAM originales con SHA verificado. Callees originales explícitos; sin ABI/SR/IRQ ni boot |
| 0x8C01CFA8 / 0x8C022BC8 / 0x8C022BE0 / 0x8C031EB0 / 0x8C06EAE4 / 0x8C06EDDC / 0x8C079108 / 0x8C079176 | uni_8c01cfa8 / uni_8c022bc8 / uni_8c022be0 / uni_8c031eb0 / uni_8c06eae4 / uni_8c06eddc / uni_8c079108 / uni_8c079176 | uni | | decomp/kofxi/src/uni.c | Cuerpo C presente y compilado; comparación por función no registrada en el tracker (sin determinar, ni afirmada ni negada) |
| 0x8C079474 / 0x8C07961E / 0x8C079850 / 0x8C079918 / 0x8C079C7C / 0x8C079CB4 / 0x8C079CD8 / 0x8C079E08 | uni_8c079474 / uni_8c07961e / uni_8c079850 / uni_8c079918 / uni_8c079c7c / uni_8c079cb4 / uni_8c079cd8 / uni_8c079e08 | uni | | decomp/kofxi/src/uni.c | Cuerpo C presente y compilado; comparación por función no registrada en el tracker (sin determinar, ni afirmada ni negada) |
| 0x8C07F328 / 0x8C082330 / 0x8C0823C0 / 0x8C08408C / 0x8C0849A0 / 0x8C084E28 / 0x8C0854E0 / 0x8C08D170 | uni_8c07f328 / uni_8c082330 / uni_8c0823c0 / uni_8c08408c / uni_8c0849a0 / uni_8c084e28 / uni_8c0854e0 / uni_8c08d170 | uni | | decomp/kofxi/src/uni.c | Cuerpo C presente y compilado; comparación por función no registrada en el tracker (sin determinar, ni afirmada ni negada) |
| 0x8C08D9C8 / 0x8C08DA18 / 0x8C08DAAE / 0x8C0950CC / 0x8C095B80 / 0x8C095D36 | uni_8c08d9c8 / uni_8c08da18 / uni_8c08daae / uni_8c0950cc / uni_8c095b80 / uni_8c095d36 | uni | | decomp/kofxi/src/uni.c | Cuerpo C presente y compilado; comparación por función no registrada en el tracker (sin determinar, ni afirmada ni negada) |
| 0x8C0965A4 | uni_8c0965a4 | uni | verified (resolver suite: 225 cases) | decomp/kofxi/src/uni.c | Resolver suite: 225 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09660A | uni_8c09660a | uni | verified (resolver suite: 225 cases) | decomp/kofxi/src/uni.c | Resolver suite: 225 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0967F0 / 0x8C096AB0 / 0x8C0A3836 / 0x8C0A5E94 | uni_8c0967f0 / uni_8c096ab0 / uni_8c0a3836 / uni_8c0a5e94 | uni | | decomp/kofxi/src/uni.c | Cuerpo C presente y compilado; comparación por función no registrada en el tracker (sin determinar, ni afirmada ni negada) |
| 0x8C0AAE3E / 0x8C0AAEAC / 0x8C0B0CCC / 0x8C0B114C / 0x8C0B11A6 / 0x8C0B13FC / 0x8C0B16D4 / 0x8C0B18F4 | uni_8c0aae3e / uni_8c0aaeac / uni_8c0b0ccc / uni_8c0b114c / uni_8c0b11a6 / uni_8c0b13fc / uni_8c0b16d4 / uni_8c0b18f4 | uni | | decomp/kofxi/src/uni.c | Cuerpo C presente y compilado; comparación por función no registrada en el tracker (sin determinar, ni afirmada ni negada) |
| 0x8C0CF0D8 / 0x8C0CF110 / 0x8C0DC5DC / 0x8C0E23BC | uni_8c0cf0d8 / uni_8c0cf110 / uni_8c0dc5dc / uni_8c0e23bc | uni | verified (4 entradas reales capturadas cada uno, escenario projectile-control-ash) | decomp/kofxi/src/uni.c | Cuerpo de configuración de actor/objeto: pasan el diferencial con retorno, accesos ordenados y RAM completa. La ruta natural es la creación de efectos/proyectiles, no el escenario de movimiento |
| 0x8C075A2C | uni_8c075a2c | uni | verified (8 entradas reales capturadas por la sonda: frames 5958..5961, ambos jugadores; retorno, accesos ordenados y RAM completa salvo pila privada) | decomp/kofxi/src/uni.c | Lote Movimiento: commit de estado 0x8C06E538; transiciones 0->1 caminar, 0->4 agacharse, 4->5->6->0, 0->8->0x0b->0x17->2->0; L_AC8 va dentro del guardián (bug de flujo corregido). Falta 0x8C06E3A8 |
| 0x8C0A3836 | uni_8c0a3836 | uni | verified (4 entradas reales capturadas por la sonda en el escenario de movimiento: r4 0x100/0x110/0x120/0x105; retorno, accesos ordenados y RAM completa salvo pila privada) | decomp/kofxi/src/uni.c | Callee del update de estado (0x8C06E3A8), que a su vez lo llama el driver de movimiento 0x8C075A2C. Verificado con `--state-driver <ram> <r4> 0x8C0A3836` |
| 0x8C0A5E94 | uni_8c0a5e94 | uni | verified (4 entradas reales: r4 0/1 y r5=0; retorno no aplica — cuerpo void —, accesos ordenados y RAM completa salvo pila privada) | decomp/kofxi/src/uni.c | Callee del update de estado, actividad por lado con incremento. Cubre r5=0: la ruta de incremento no esta capturada |
| 0x8C079B32 | uni_8c079b32 | uni | verified (4 entradas reales: callback 0x8C096074, tarea 0x8C1906A0/0x8C190910; void, sin comparacion de retorno) | decomp/kofxi/src/uni.c | Callee del update de estado. Verificado con `--state-driver <ram> <r4> 0x8C079B32 <r5>` |
| 0x8C079176 | uni_8c079176 | uni | verified (4 entradas reales: r4 los dos luchadores 0x8C19711C/0x8C199B6C, r5 1/0; void) | decomp/kofxi/src/uni.c | Callee del update de estado, accion por actor. Verificado con `--state-driver <ram> <r4> 0x8C079176 <r5>` |
| 0x8C082D78 | uni_decode_animation | uni | verified (Ash anim80/81) | decomp/kofxi/src/uni.c | 252 casos sobre tres capturas y 256 sintéticos con auxiliares C; retorno, accesos intercalados y RAM externa. Otros callbacks pendientes. Ver informe Ash 2026-10-01 |
| 0x8C08394C / 0x8C084E7C | uni_extra_noop / uni_descriptor_noop | uni | verified (cadena Ash) | decomp/kofxi/src/uni.c | handlers vacíos originales; comparación integrada |
| 0x8C083966 | uni_extra_reset_channel | uni | verified (opt-in aceptado en replay Duck/Gato, 5228 entradas) | decomp/kofxi/src/uni.c | Contrato de registros/stack, memoria con PC, IRQ y retorno no local. 3651 frames, 19 binarios y 3360 renders conservados; ver uni-nibble1-integrated-replay-2026-10-23.json. No todas las rutas ni CPU independiente |
| 0x8C084E96 | uni_descriptor_reset | uni | verified (cadena Ash) | decomp/kofxi/src/uni.c | comparación integrada con variantes de flags |
| 0x8C082408 / 0x8C082528 | uni_queue_extended_position / uni_queue_extended_value | uni | verified (cadena Ash y matriz) | decomp/kofxi/src/uni.c | colas reales, efectos externos comparados |
| 0x8C0BD30E | uni_resolve_body_record | uni | verified (cadena Ash y matriz) | decomp/kofxi/src/uni.c | registro externo y fallback; sin atribución a Sec3 |
| 0x8C0C5FCC / 0x8C0C5FE0 | uni_prepare_collision_work / uni_reset_collision_work | uni | verified (cadena Ash y matriz) | decomp/kofxi/src/uni.c | preparación de colisión comparada; resolución del contacto pendiente |
| 0x8C0BC8E8 | uni_select_script_section | uni | verified | decomp/kofxi/src/uni.c | remap u16→u8, stride 0x98, prioridad Sec4/Sec6/Sec8; fallback signed; ASM + comparación SH-4. Ver `uni.md` |
| 0x8C096016 | uni_resolve_script_entry | uni | verified | decomp/kofxi/src/uni.c | offsets u16 relativos al payload; count antes del offset; sin guard de límites. Ver `uni.md` |
| 0x8C0825E4 | uni_request_animation | uni | verified | decomp/kofxi/src/uni.c | ID u16 en state+0xC, luego read/OR/write bit 8 en state+8; solicitud diferida. Ver `uni.md` |
| 0x8C097E5A | uni_script_a001 | uni | verified | decomp/kofxi/src/uni.c | gate object+0x438/2, operand animID, state=object+0x268, retorno 1; lectura positiva nativa. Ver `uni.md` |
| 0x8C098A54 / 0x8C097D08 | uni_script_a01b / helper | uni | verified (SH-4 comparator) | decomp/kofxi/src/uni.c | 2.048 casos del handler (256 gates × 4 masks × 2 values) y 65.536 values del helper; `object+0x281` gate, sentinel `0xFFFF` fija bit 2 en `+0x438`, valor normal escribe `+0xF2` |
| 0x8C098AAE | uni_script_a01c | uni | verified (SH-4 comparator) | decomp/kofxi/src/uni.c | 65.586 casos: todo el u16 de escala, signo/fracciones, NaN/Inf y saturación `FTRC`; stores `+0x442/+0x444/+0x446`, activa `+0x46C` |
| 0x8C098E20 | uni_script_a024 | uni | verified (SH-4 comparator) | decomp/kofxi/src/uni.c | 65.536 thresholds u16; gate unsigned `operand[1] <= u16(object+0x400)`, helper A01B |
| 0x8C099450 | uni_script_a02c | uni | verified (SH-4 comparator) | decomp/kofxi/src/uni.c | 65.566 casos; compara signed `object+0x1C` con `operand[1]<<16`, incluye límites signed y wrap del umbral |
| 0x8C09BE06 | uni_script_a06a | uni | verified (SH-4 comparator) | decomp/kofxi/src/uni.c | 262.144 casos; lee siempre operand[0], calcula lado desde `object+0xDC`, barre todos los gate words u16 de las cuatro tablas y delega en `0x8C097D08` |
| 0x8C09BE64 | uni_script_a06b | uni | verified (SH-4 comparator) | decomp/kofxi/src/uni.c | 262.144 casos; cuatro lados × todo u16 inicial de `0x8C27CBB6 + side*0x1F8`, activa bit 1 |
| 0x8C09CC98 | uni_script_a080 | uni | verified (SH-4 comparator) | decomp/kofxi/src/uni.c | 131.078 casos; dos ramas de `uni_interp_resolve_slot`, dominio u16 de gate, comparación con selector y mismatches |
| 0x8C0991BE | uni_script_a029 / uni_a029_context_regs | uni | accepted register caller opt-in (recorded corpus only) | decomp/kofxi/src/uni.c; decomp/kofxi/src/uni_a029_context_regs.c |32-byte frame,composed082616/082664/0829AC/0824B8/0B1804/079230/08258C plus0844FC/084142/existing0840FA C. New3651-frame replay:caller/08258C12825/12825,all ten prior counters positive;20 binaries incl final RAM/CPU/audio/flashes and3360 renders equal control. Prior regressions repeat;event queue2096/12560,432 IRQ/21 deliveries. Exact-name/address opt-in,never default/all. Five semantic bridges,0A2060/0C6338/0A3806/082D78/other pending original callees and original resume retained. No R01/global/independent/all-FPSCR acceptance. See a029-event-queue-composition-2026-10-25.md and prior motion/queue/context reports |
| 0x8C08258C | uni_a029_08258c_regs | uni | accepted nested register queue opt-in; entry-only override composes the C dispatcher (original0A2060 retained) | decomp/kofxi/src/uni_a029_queue_regs.c | Frame16/global byte count rereads/stride8/order/ABI preserved,15 static sites.2096 cases/12560 guards,261200 original0A2060 calls per run,40 explicit counter interventions;full Ctx/cycles/RAM16MiB/access/callee contexts/instructions.432 IRQ/21 deliveries.Directed transitive composition08258C->0A2060:C queue+C dispatcher vs emitted pair,2432 cases/14328 guards,261280 entries.Explicit runtime opt-in uni_a029_event_dispatch/0x8c08258c:3651-frame replay16003 queue entries/returns(all three call sites),245 real C dispatcher entries all from the queue call site,20 binaries/3360 renders equal control. Not default/all,nested callees/type5 and original resume retained,five bridges remain,no temporal acceptance/R01 closure. See a029-event-dispatch-replay-2026-10-25.md and a029-event-queue-dispatch-composition-2026-10-25.md |
| 0x8C0A2060 | uni_a029_0a2060_regs | uni | verified isolated source-C register transcription (not separately registered; composed behind queue opt-in) | decomp/kofxi/src/uni_a029_0a2060_regs.c | Complete literal entry-only C99/frame156/FPU body,not independent semantic recovery.695 static memory forms/66 callsites/26 returns match.465 cases/3916 guards,31 sites/30 actual targets incltype5,72 frame-pointer calls;Ctx/cycles/RAM/VRAM/ARAM/accesses/callee-poll contexts/device cycles/G2/raw scheduler equal emitido. Whole instructions architecture equal;four raw scheduler/poll differences retained (079918@25432 vs07993A@25461),no temporal acceptance.576 IRQ/42 deliveries/18 exits,10976 primitive cases.101 probe inputs/35 sites/active PR-SZ/backedge IRQ/resume/closure pending. Production08258C still calls original0A2060;no separate0A2060 registration,bridge retirement or natural acceptance. See a029-event-dispatch-register-body-2026-10-25.md;historical probes unchanged.Runtime opt-in uni_a029_event_dispatch composes this body behind08258C:245 real C dispatcher entries in the3651-frame replay,all from the queue call site;nested callees/type5 and original resume retained. See a029-event-dispatch-replay-2026-10-25.md |
| 0x8C08D738 | uni_deferred_mode_valid | uni | verified | decomp/kofxi/src/uni.c | 23 casos en tags válidos, no válidos y máscara low-byte |
| 0x8C08D898 | uni_queue_deferred_object | uni | verified (ruta válida; panic conserva bridge) | decomp/kofxi/src/uni.c | 51 casos: 17 tags × contadores 0, 1, 127; retorno guest `0x8C217FD0`, accesos de cola y contador |
| 0x8C0B1788 | uni_interp_forward_object | uni | verified (estado sintético válido) | decomp/kofxi/src/uni.c | 1 comparación completa con SH-4, incluyendo el acceso a `object+0x10`, la liberación por `0x8C079A54` y la cola; el fixture de actor no incluye BSS del allocator |
| 0x8C095FD6 | uni_restart_saved_script | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 1.024 casos, retorno, lecturas/escrituras y estado del objeto |
| 0x8C099166 | uni_script_a028 | uni | verified | decomp/kofxi/src/uni.c | tabla 12B0B0[28]; SH-4/C: 1.024 casos, ambos gates y efectos del objeto |
| 0x8C0BCEE8 | uni_select_external_parameters | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 256 remap cases |
| 0x8C0BCF20 | uni_resolve_external_parameter | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 2.305 cases: truncation, sentinel, missing table |
| 0x8C0BCFEE | uni_read_external_combat_parameter | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 13.064 casos, registros de 18 bytes, pares de bytes, campos signed y words, truncado, campo inválido, NULL/sentinel. Lote de resolvers: 36.615 PASS |
| 0x8C0A3614 | uni_opponent_side | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 6 cases, invalid-side fallback |
| 0x8C0A3644 | uni_descriptor_opponent_side | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 16 descriptors |
| 0x8C0A377A | uni_descriptor_fighter_context | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 256 descriptors x tabla presente/ausente; r0, accesos ordenados, sin escrituras externas, coste 24; alias `uni_8c0a377a` coincide (09-nov) |
| 0x8C0A3806 | uni_8c0a3806 | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 256 descriptors x tabla presente/ausente; r0, accesos ordenados, sin escrituras externas, coste 38 (contexto nulo) / 40, incluido el 24 de 0x8C0A377A; adaptador ABI completo (09-nov) |
| 0x8C0BC6D4 | uni_8c0bc6d4 | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 5 valores, una lectura de word en 0x8C35BD38, acceso ordenado y coste 4 (09-nov) |
| 0x8C0BC714 | uni_8c0bc714 | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 5 valores, una lectura de word en 0x8C35BD48, acceso ordenado y coste 4 (09-nov) |
| 0x8C0BC734 | uni_8c0bc734 | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 5 valores, una lectura de word en 0x8C35BD50, acceso ordenado y coste 4 (09-nov) |
| 0x8C0A082E | uni_8c0a082e | uni | verified (78 casos sintéticos; sistema nulo) | decomp/kofxi/src/uni.c | SH-4/C: modos kind1 (índices 0-5) y kind0 (0-31), registros presentes/ausentes, puentes reales 0A0648/0x8C01CFA8/0x8C0336A8, accesos ordenados y RAM completa salvo pila privada (09-nov) |
| 0x8C0A0906 | uni_8c0a0906 | uni | verified (78 casos sintéticos; sistema nulo) | decomp/kofxi/src/uni.c | SH-4/C: barrido de 6 registros kind1 y 32 kind0, puentes reales, accesos ordenados y RAM completa salvo pila privada (09-nov) |
| 0x8C0A37B8 | uni_descriptor_opponent_context | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 16 descriptors |
| 0x8C0A422E | uni_fighter_horizontal_distance | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 1.024 cases, signed x and binary32 exactness |
| 0x8C07FF10 | uni_normal_attack_is_far | uni | verified | decomp/kofxi/src/uni.c | SH-4/C: 8.192 cases, button priority, near/far threshold |
| 0x8C010000 | kofxi_start | startup | verified | decomp/kofxi/src/startup.c | noreturn; entry de la cabecera; pools verificados byte a byte |
| 0x8C0100E4 | startup_disable_cache | startup | verified | decomp/kofxi/src/startup.c | `CCR = 0`; se llama por alias P2 |
| 0x8C0100F0 | startup_configure_cache | startup | verified | decomp/kofxi/src/startup.c | `CCR = (CCR & 0x89AF) \| 0x0800` (ICI); se llama por alias P2 |
| 0x8C010200 | startup_vector_entry | startup | verified | decomp/kofxi/src/startup.c | noreturn; CCR, `SP = 0x8C00F000` y **jmp** (salto de cola) a crt_entry |
| 0x8C010268 | crt_entry | startup | verified | decomp/kofxi/src/startup.c | noreturn; 2 marcas `SEGA` (pila y guard de BSS); llama 0x8C05AA44 |
| 0x8C0102A0 | crt_init_sections | startup | verified | decomp/kofxi/src/startup.c | cuatro rangos zero/copy; while (test antes de la 1ª iteración) |
| 0x8C0102FA | startup_install_vectors | startup | verified | decomp/kofxi/src/startup.c | firma cerrada; 8 dwords de stubs SH-4 a 0x8C000000; rama de monitor de depuración muerta en retail |
| 0x8C010344 | crt_run_init_array_0 | startup | verified | decomp/kofxi/src/startup.c | tabla vacía en esta imagen; filtra 0 y 0xFFFFFFFF; despacha por `kofxi_call_void` |
| 0x8C010374 | crt_run_init_arrays | startup | verified | decomp/kofxi/src/startup.c | init 0 + init 1 (1 entrada: 0x8C05D0D0); caller `FUN_8c05aa20` |
| 0x8C0103A8 | crt_run_fini_array_0 | startup | verified | decomp/kofxi/src/startup.c | tabla vacía; despacha por `kofxi_call_void` |
| 0x8C0103D8 | crt_run_fini_arrays | startup | verified | decomp/kofxi/src/startup.c | fini 0 + fini 1 (ambas vacías); caller `FUN_8c05aa2e` |
| 0x8C0FC4F4 | libc_movmem_words | libc | verified | decomp/kofxi/src/libc.c | helper del compilador; ABI no estándar r1=dst, r2=src, r0=len; escalera segmentada + tabla de saltos |
| 0x8C05C9C4 | dbgmenu_build_ui | dbgmenu | analyzed | — | construye la UI del menú; string "Debug Menu"; define el modelo `flags[group] & bit`. No levantada: depende del sistema de widgets |
| 0x8C05D0D0 | dbgmenu_init_labels | dbgmenu | verified | decomp/kofxi/src/dbgmenu.c | único constructor de init 1; instala los 63 nombres del **menú de debug**; los dos pools y sus 63 escrituras están cubiertos. Ver `docs/research/kofxi_debug_menu.md` |
| 0x8C0FC8A0 | libc_memset | libc | verified | decomp/kofxi/src/libc.c | loop byte a byte, un `mov.b` por byte; r4=dst, r5=value, r6=len; devuelve dst |
| 0x8C0FC8B8 | libc_rand | libc | verified | decomp/kofxi/src/libc.c | LCG de 32 bits sobre el estado guest en `0x8C1327EC`; wrap, estado y salida verificados |
| 0x8C0FC970 | libc_srand | libc | verified | decomp/kofxi/src/libc.c | almacena la semilla de 32 bits en `0x8C1327EC`; una escritura y ninguna lectura |
| 0x8C0FC9A4 | libc_strlen | libc | verified | decomp/kofxi/src/libc.c | cuenta bytes hasta el primer NUL, incluyéndolo en las lecturas pero no en el largo |
| 0x8C0FC9B4 | libc_strncmp | libc | verified | decomp/kofxi/src/libc.c | bytes sin signo; conserva las relecturas de lhs y del par final observables por la HAL |
| 0x8C0FC9F4 | libc_strncpy | libc | verified | decomp/kofxi/src/libc.c | peek + relectura de cada byte no NUL; copia NUL y completa el padding |
| 0x8C0FC218 | libc_sdiv | libc | verified | decomp/kofxi/src/libc.c | división con signo 32b (`__sdivsi3`); ABI no estándar r0=divisor,r1=dividendo→r0=cociente; div0 escribe `g_libc_last_error`; INT_MIN/-1 hace wraparound, confirmado con simulación bit-exacta del ASM (aritmética en uint32_t para evitar UB). Ver `libc.md` |
| 0x8C0FC2CC | libc_udiv | libc | verified | decomp/kofxi/src/libc.c | división sin signo 32b (`__udivsi3`); ABI no estándar r0=divisor,r1=dividendo→r0=cociente; div0 escribe `g_libc_last_error`. Ver `libc.md` |
| 0x8C0FC374 | libc_smod | libc | verified | decomp/kofxi/src/libc.c | resto con signo 32b, signo sigue al dividendo (C99); ABI no estándar r0=divisor,r1=dividendo→r0=resto; r1=cociente confirmado sin uso en 24 call sites muestreados de ~168 (confianza subida de M a A, TODO(quotient) se mantiene en el C por si aparece un caller que sí lo lea). Ver `libc.md` |
| 0x8C0FC43C | libc_umod | libc | verified | decomp/kofxi/src/libc.c | resto sin signo 32b; ABI no estándar r0=divisor,r1=dividendo→r0=resto; r1=cociente confirmado sin uso en call sites muestreados (confianza subida de M a A, TODO(quotient) se mantiene en el C). Ver `libc.md` |
| 0x8C0FC658 | libc_movmem_bytes | libc | verified | decomp/kofxi/src/libc.c | hermano de libc_movmem_words para len no múltiplo de 4; ABI no estándar r0=len,r1=dst,r2=src; desenrollado ×4 con chequeo por byte, equivalente a copia byte a byte hacia adelante. Ver `libc.md` |
| 0x8C0FC7E0 | libc_memmove | libc | verified | decomp/kofxi/src/libc.c | memmove real, ABI estándar SH (r4=dst,r5=src,r6=len→r0=dst); dirección por solapamiento (cmp/hs sin signo), 3 bucles por alineación, los 6 caminos verificados instrucción por instrucción. Ver `libc.md` |
| 0x8C03F04C | cart_io_release_init_lock | cart_io | verified | `src/cart_io.c` | release del candado acquire/release; un store `g_cart_io_op_busy = 0`. El acquire es 0x8C03F000 (lote 3). Revisión de equivalencia: PASS, único store confirmado contra el pool (`0x8C148154`). Ver `cart_io.md` |
| 0x8C03F05C | libc_strncasecmp | libc | verified | `src/libc.c` | **vive dentro del rango de cart_io** pero es hoja de libc: sin globals ni HW, 2 callers externos. Devuelve solo 0/-1, no el signo. Es un **`do..while`**: con `n==0` igual lee y compara el byte 0 de ambas cadenas (el `for` original del C lo omitía — corregido). Ver `cart_io.md` § Lote 1 |
| 0x8C03F0FA | cart_io_set_irq_mask | cart_io | verified | `src/cart_io.c` | primitiva de CPU sobre IMASK del `SR` (bits 7:4); devuelve el valor anterior. Lee `SR` **dos veces** (`stc` en 0x8C03F0FE y 0x8C03F110) y lo escribe una: el número de accesos es observable y se replica. Nombre provisional: hoy sus 9 xrefs son internas al módulo |
| 0x8C03F364 | cart_io_dma_abort | cart_io | verified | `src/cart_io.c` | `SB_GDEN = 0; g_cart_io_dma_active = 0`. Registro de Holly, no de Atomiswave. Revisión de equivalencia: PASS, orden MMIO→global confirmado contra el pool (`0x8c03f384`=`SB_GDEN`, `0x8c03f388`=global, en ese orden) |
| 0x8C03F374 | cart_io_dma_abort_if_idle | cart_io | verified | `src/cart_io.c` | igual pero gateado por `SB_GDST & 1`: si el DMA está ocupado no toca nada y devuelve 0. Revisión de equivalencia: PASS, una sola lectura de `SB_GDST` confirmada (rama ocupada no escribe nada), mismo orden MMIO→global que `cart_io_dma_abort` en la rama idle |
| 0x8C03FBD4 | cart_io_select_mpr_bank | cart_io | verified | `src/cart_io.c` | centinela EPR y banco; cuatro stores de 16 bits, espejo sin máscara de 2 bits; prueba de orden y ancho |
| 0x8C03F12A | cart_io_start_mpr_record_dma | cart_io | verified | `src/cart_io.c` | GD-DMA completo; guards, wrap de longitud, exclusión de caché P2/P4 y secuencia MMIO probados; invalidación abstraída por HAL |
| 0x8C03EFE2 | cart_io_get_reader_context | cart_io | verified | `src/cart_io.c` | lectura única de `0x8C148144`; confianza M en la semántica del valor |
| 0x8C03EDFC | cart_io_handle_seek | cart_io | verified | `src/cart_io.c` | bug original conservado mediante frame guest; argumento C adicional `entry_sp` (r15 al entrar), sin equivalente en r7; caller pendiente de lift |
| 0x8C021DFE | timer_get_ticks | timer | verified | `src/timer.c` | `return ~TCNT0` (SH-4 TMU, 0xFFD8000C, confirmado vs flycast tmu.cpp:194). TCNT0 descuenta, el complemento lo vuelve ascendente. **~60 call sites en ~25 módulos**: es la base de tiempo del juego. Ver `timer.md` |
| 0x8C021E08 | timer_elapsed_ticks | timer | verified | `src/timer.c` | `return fin - inicio`; tres instrucciones, sin memoria. ABI estándar SH |
| 0x8C021E0E | timer_scale_ticks | timer | verified | `src/timer.c` | `t * 128 / 100`, partido en cociente y resto para no desbordar 32 bits; usa `libc_udiv`/`libc_umod`. Unidad de salida **sin confirmar** (depende del prescaler TCR0), por eso el nombre no dice µs ni ms |
| 0x8C0390FC | registry_register_handler | registry | verified | `src/registry.c` | servicio compartido (~30 call sites). Lista enlazada por prioridad sobre un pool de 256 entradas de 16 B, una lista por categoría (`id>>4`). Con `priority == 0x10` habilita una IRQ real de Holly, instala el trampolín en VBR+0x224/0x22C y **siempre inserta a la cabeza**. Bit de A/B = `(id&0xFF)>>5` (+12 en A), corrige la nota. Devuelve índice de slot. `test_registry.c`, 20/21 mutaciones, la restante equivalente. Revisión de equivalencia: PASS. Ver `registry.md` § Levantamiento |
| 0x8C03931C | registry_dispatch_category | registry | verified | `src/registry.c` | recorre la lista de una categoría llamando `pfn_handler(p_user_data)`; es el broadcast del registro. Confirmó el layout de `RegistryEntry` |
| 0x8C039342 | irq_dispatch_trampoline | registry | verified | `src/registry.c` | **manejador central de interrupciones**, instalado en VBR+0x224/0x22C. `INTEVT>>4`: 0x32 → IMASK 6, ERR (0xC00+b*16) y luego NRM (0x900+b*16, bits 19-21 con -7); 0x36 → IMASK 4, NRM>>12 bits 0-6 (0xA00+b*32), EXT (0xB00+b*32) sólo si NRM vacío. No restaura IMASK (lo hace el `rte`). 19/19 mutaciones. Revisión de equivalencia: PASS. Ver `registry.md` § Levantamiento de `irq_dispatch_trampoline` |
| 0x8C042AA0 | gfx_irq_handler | gfx | verified | `src/gfx.c` | handler compartido de las **14 IRQ de gráficos**: marcador de fuente en curso (anida), apaga CHCR2 con 0x12, ACK por tabla estática `{reg,bits}` en `0x8C121E84`, y `pfn(&g_gfx_irq_last_source, arg)` (arg en +8). `source_id >= 32` cuelga (`hal_sh4_halt`). `void(uint32_t)`: el r0 lo descarta el único caller. 13/14 mutaciones. Revisión de equivalencia: PASS. Ver `gfx.md` § Levantamiento |
| 0x8C043D14 | gfx_pvr_reset_core | gfx | verified | `src/gfx.c` | `SOFTRESET = 2` y luego 0 (salto de cola, devuelve 1); 6 callers. Renombrada en Ghidra |
| 0x8C044100 | gfx_ta_list_desc_init | gfx | verified | `src/gfx.c` | descriptor de transferencia de una lista al FIFO del TA (0x10000000) por ch2-DMA; espera fin de DMA (0x8000) y fin de la lista de su tipo. Args 5-6 por la pila. 8/9 mutaciones, la restante equivalente. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C025F00 | gfx_ta_desc_alloc | gfx | verified | `src/gfx.c` | reserva un descriptor de transferencia (0x40 B) de uno de los 3 anillos de `GfxTaState`; abre la sección crítica (IMASK=0xF) y la deja abierta; id de asignación que vuelve a 1 en 0x80000000. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C026640 | gfx_ta_desc_submit | gfx | verified | `src/gfx.c` | contraparte de `gfx_ta_desc_alloc`: `+0x28 = 2`, baja la profundidad, llama a `FUN_8c026500` y restaura IMASK al llegar a 0. Devuelve r0 = id (descartado). Revisión de equivalencia: PASS |
| 0x8C0269A0 | gfx_ta_desc_set_callback | gfx | verified | `src/gfx.c` | `desc->+0x18 = callback`. Revisión de equivalencia: PASS |
| 0x8C043EA0 | gfx_ta_desc_set_list | gfx | verified | `src/gfx.c` | `desc->+0x2C = lista`. Revisión de equivalencia: PASS |
| 0x8C039DEA | gfx_dma_src_translate | gfx | verified | `src/gfx.c` | `(a & 0xFFFFFF) \| base`, base 0x10000000 si `a >= 0xE1000000` (sin signo), si no 0x8C000000. Revisión de equivalencia: PASS |
| 0x8C02809E | gfx_slot_arm_mask | gfx | verified | `src/gfx.c` | bit del slot a la máscara de clear de fin de render, con el flag puesto sólo durante la escritura; con el modo 0x8C14BDC0 alterna 0x8C14BDBC. Revisión de equivalencia: PASS |
| 0x8C0266A0 | gfx_pvr_read_field | gfx | verified | `src/gfx.c` | bit 10 de SPG_STATUS (campo del entrelazado); sin argumentos, resuelve el pendiente de `FUN_8c0266a0`. Revisión de equivalencia: PASS |
| 0x8C040694 | gfx_mem_zero | gfx | verified | `src/gfx.c` | borra `len` bytes con el ancho que da la alineación de `dst\|len` (8/4/2/1); `len == 0` se desbordaría en el original (`hal_sh4_halt`). Revisión de equivalencia: PASS |
| 0x8C026260 | gfx_ta_xfer_start | gfx | verified | `src/gfx.c` | arranca la transferencia de un descriptor por su modo (`+0x08`, 0-7): canal 2 del DMAC, PVR-DMA, o YUV (reset del TA + registros del convertidor); termina con `+0x24 = TCNT0`, `+0x28 = 3`. Modos 1 y 2 llaman antes a `FUN_8c044320`/`FUN_8c040e20`. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C026500 | gfx_ta_xfer_schedule | gfx | verified | `src/gfx.c` | planificador de transferencias: 3 anillos de `GfxTaState`, canal TA/PVR por el bit 3 de `+0x04`; los anillos 0 y 1 usan los punteros de canal leídos al entrar, el 2 los relee. Devuelve 0x102 con la sección de construcción abierta. Revisión de equivalencia: PASS |
| 0x8C0281AE | gfx_slot_alloc | gfx | verified | `src/gfx.c` | primer slot libre de la máscara de uso de fin de render (0x8C14ABBC), tras aplicar la máscara pendiente 0x8C14ABC8; con el modo 0x8C14BDC0 sólo el 0/1 de 0x8C14BDBC. Devuelve -1 si no hay. El argumento del caller no se usa. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C028040 | gfx_vblank_slot_busy | gfx | verified | `src/gfx.c` | aplica la máscara pendiente de vblank y devuelve el bit `slot` de la de uso (`shld` con cuenta negativa); es la compuerta del estado 4. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C053C20 | gfx_ctx_valid | gfx | verified | `src/gfx.c` | 1 si el puntero es una entrada de la tabla de contextos gráficos (0x8C15B1BC: cuenta en +0x0C, entradas de 0x8C B desde +0x18). Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C045906 | gfx_ctx_set_bit3 | gfx | verified | `src/gfx.c` | bit 3 de `+0x04` del bloque sombra (`*(ctx+0x88)`); 0xEEEE si el contexto no es válido. Revisión de equivalencia: PASS |
| 0x8C0445E0 | gfx_ctx_set_pair_a | gfx | verified | `src/gfx.c` | `shadow+0x14 = ((high & 0x7FF) << 16) \| (low & 0x7FF)`. Revisión de equivalencia: PASS |
| 0x8C04461E | gfx_ctx_set_pair_b | gfx | verified | `src/gfx.c` | ídem en `shadow+0x18`. Revisión de equivalencia: PASS |
| 0x8C044040 | gfx_ctx_set_callback | gfx | verified | `src/gfx.c` | `ctx->+0x14 = cb`; 0xEEEE si el contexto no es válido o cb == 0. Revisión de equivalencia: PASS |
| 0x8C043EC0 | gfx_ctx_set_mode | gfx | verified | `src/gfx.c` | bits 17-18 de `shadow+0x24`: se borran, se pone el 17 y con `high` también el 18. Revisión de equivalencia: PASS |
| 0x8C040D20 | gfx_display_update | gfx | verified | `src/gfx.c` | reescribe VO_CONTROL (0xE8) con FB_R_CTRL (0x44) apagado durante el cambio; con `blank == 1` suma el bit 3. Revisión de equivalencia: PASS |
| 0x8C04526E | gfx_fog_table_upload | gfx | verified | `src/gfx.c` | con el bit 2 de las banderas de niebla (0x8C148E40) sube las 128 palabras de 0x8C148C40 a FOG_TABLE (PVR 0x200). Devuelve 0x78 (constante). Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C0452E0 | gfx_fog_flush | gfx | verified | `src/gfx.c` | vuelca la niebla pendiente: tabla (bit 2), FOG_COL_VERT (bit 3), FOG_COL_RAM (bit 0), FOG_DENSITY (bit 1). Sin argumentos. Revisión de equivalencia: PASS |
| 0x8C045860 | gfx_ctx_set_low3 | gfx | verified | `src/gfx.c` | bits 0-2 de `shadow+0x04` según el modo (0→1, 1→0, 2→2, 3→3, 4→4, 5→6, otro→1). Revisión de equivalencia: PASS |
| 0x8C044160 | gfx_ctx_set_low16 | gfx | verified | `src/gfx.c` | 16 bits bajos de `shadow+0x24` = tabla de 35 entradas por `braf` (0x400 por defecto). El export de Ghidra no trae la tabla: se resolvió desensamblando la imagen. Revisión de equivalencia: PASS |
| 0x8C044320 | gfx_ta_ctx_list_init | gfx | verified | `src/gfx.c` | programa el TA con la imagen de registros de un contexto (reset, tile clip, alloc, bases y límites) y TA_LIST_INIT; modo 1 de `gfx_ta_xfer_start`. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C040E20 | gfx_ta_ctx_list_cont | gfx | verified | `src/gfx.c` | continuación de la lista con el par n de `ctx+0x48+8n` y TA_LIST_CONT; salto de cola a `gfx_pvr_read_reg(0x144)`; modo 2. Revisión de equivalencia: PASS |
| 0x8C0418F6 | gfx_fb_set_sof | gfx | verified | `src/gfx.c` | fija FB_R_SOF1/SOF2 con la VRAM (`+0x1C`) de dos framebuffers, o de uno más los desfases 0x8C148B24/28; con el modo 0x8C148B48 == 1 también FB_W_SOF1/SOF2. Devuelve 0 o 0xEEEE. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C0444E0 | gfx_render_start | gfx | verified | `src/gfx.c` | programa los registros de render desde el bloque sombra del contexto y el framebuffer destino y lanza STARTRENDER; reset del núcleo si cambió el campo bajo de `shadow+0x24`. Revisión de equivalencia: PASS |
| 0x8C0443E0 | gfx_render_start_at | gfx | verified | `src/gfx.c` | variante de `gfx_render_start` con destino por dirección y ancho (`FB_W_LINESTRIDE = (w<<4)>>6`, `FB_W_SOF1 = addr + 0x1000000`); sólo con el modo de framebuffer 0x8C148B48 a 0. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C047760 | gfx_render_state_apply | gfx | verified | `src/gfx.c` | aplica el estado de render pendiente de 0x8C14BDC4 (bloqueo, pendientes, banderas por slot) llamando a nueve rutinas sin levantar; bucle de dos vueltas sobre las dos palabras de sched+0x7D8. Revisión de equivalencia: PASS |
| 0x8C040640 | gfx_mem_copy | gfx | verified | `src/gfx.c` | copia `len` bytes con el ancho que da la alineación de `dst\|src\|len` (8/4/2/1); cada lado por la HAL de memoria o de MMIO según la dirección; `len == 0` se desbordaría (`hal_sh4_halt`). Hermana de `gfx_mem_zero`. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C026B18 | gfx_palette_flush | gfx | verified | `src/gfx.c` | vuelca la paleta pendiente al PVR (0xA05F9000) según las banderas de 0x8C14A228: PAL_RAM_CTRL, todas las entradas, o los grupos de 16 marcados. Sin argumentos. Revisión de equivalencia: PASS |
| 0x8C043A00 | gfx_fog_params_pack | gfx | verified | `src/gfx.c` | serializa el bloque de parámetros de niebla (`node+0x1CC`, hasta 24 palabras según tres bits de la cabecera) en el buffer 0x8C149148, con su longitud en `+4`. Sin hardware. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C052CE0 | gfx_list_transfer_complete | gfx | verified | `src/gfx.c` | callback de 9 fuentes (PVR-DMA, ch2, YUV, 6 listas): bit de fuente en `+0x1E`, captura de punteros del TA en las listas, barrera `+0x1C`, arranque de la siguiente transferencia por ch2-DMA o PVR-DMA, o cierre (anillo, tiempo, callback, `FUN_8c026500` sin levantar). 32/32 mutaciones. Revisión de equivalencia: PASS. Ver `gfx.md` § Levantamiento de `gfx_list_transfer_complete` |
| 0x8C040700 | gfx_pvr_write_reg | gfx | verified | `src/gfx.c` | `*(0xA05F8000 + offset) = value; return 1`; ~150 call sites indirectos. Renombrada en Ghidra |
| 0x8C04070A | gfx_pvr_read_reg | gfx | verified | `src/gfx.c` | `return *(0xA05F8000 + offset)`; 14 call sites indirectos en el driver de gráficos. Renombrada en Ghidra |
| 0x8C058A60 | gfx_ta_capture_pointers | gfx | verified | `src/gfx.c` | `dst+0x40 = TA_ITP_CURRENT`, `dst+0x44 = TA_NEXT_OPB`. Caller directo: `gfx_list_transfer_complete`; además `FUN_8c026500` la pasa como callback (sin verificar). Renombrada en Ghidra |
| 0x8C0282C6 | gfx_vblank_in_handler | gfx | verified | `src/gfx.c` | fuente 0x1D. Contador de diferimiento; al quedar negativo, tipo 8 y bit `+0x24` a una de dos máscaras. Siempre: watchdog, planificador(1), fase 1, contador de vblanks. 27/27 mutaciones (con EoR). Revisión de equivalencia: PASS. Ver `gfx.md` § Levantamiento de los handlers |
| 0x8C028260 | gfx_render_watchdog | gfx | verified | `src/gfx.c` | con fin de render pendiente baja `0x8C14BDB4`; al llegar a 0 fuerza el fin de render, resetea el núcleo del PVR, `FUN_8c041460` ×2 (salvo período 1) y recarga. Renombrada en Ghidra. 13/13 mutaciones (con los dos helpers). Revisión de equivalencia: PASS. Ver `gfx.md` § Levantamiento del watchdog |
| 0x8C028396 | gfx_end_of_render_handler | gfx | verified | `src/gfx.c` | fuente 0x14 (y el watchdog). Anillo de 8 tiempos, tipo 6, `FUN_8c045860` si `+0x08 == 0` (corrige la nota), máscaras salvo que `0x8C14BDC0` != 0, última entrada, planificador(0), fase 0. Revisión de equivalencia: PASS. Ver `gfx.md` § Levantamiento de los handlers |
| 0x8C027F02 | gfx_frame_node_find_head | gfx | verified | `src/gfx.c` | primer nodo activo sin anterior de la tabla de 8 nodos (0x8C14ABDC, 0x230 B); ignora r4. Renombrada en Ghidra |
| 0x8C028F80 | gfx_frame_node_retire_if_done | gfx | verified | `src/gfx.c` | 1 si vivo; si llegó al estado final suelta sus 3 bits a sus máscaras, lo marca inactivo y lo desenlaza. Renombrada en Ghidra |
| 0x8C0290A0 | gfx_frame_node_submit_lists | gfx | verified | `src/gfx.c` | estado 2 → 3: reserva slot y encola las listas de display (5 tipos = las 5 listas del TA) con marca de inicio y callback de fin. Array local en la pila y llamada de 6 argumentos. 17/17 mutaciones. Revisión de equivalencia: PASS. Renombrada en Ghidra. Ver `gfx.md` § Levantamiento del estado 2 |
| 0x8C029360 | gfx_frame_node_start_render | gfx | verified | `src/gfx.c` | estado 4 → 5: arranca el render (dos caminos según `+0x08`), deja el nodo esperando su fin de render con el watchdog cargado; 0 si arrancó, 0xEEEE si no. 32/32 mutaciones. Revisión de equivalencia: PASS. Renombrada en Ghidra. Ver `gfx.md` § Levantamiento del estado 4 |
| 0x8C0296A0 | gfx_frame_node_arm_vblank | gfx | verified | `src/gfx.c` | estado 6 → 7: arma el vblank (pendiente, diferimiento, entrada en curso) y llama a `FUN_8c0418f6`/`FUN_8c040d20` según modo. Renombrada en Ghidra |
| 0x8C029740 | gfx_frame_scheduler_finish | gfx | verified | `src/gfx.c` | cierre del planificador: con `0x8C14BDC0` y fuera de la fase 0, hace las máscaras que el handler de fin de render se saltó y, si no se despachó nada, reintenta el estado 4 (salto de cola a `FUN_8c029360`). 16/16 mutaciones. Revisión de equivalencia: PASS. Renombrada en Ghidra |
| 0x8C0298A0 | gfx_frame_scheduler_run | gfx | verified | `src/gfx.c` | planificador del pipeline de frame: recorre los nodos y despacha por estado (2, 4, 6). 30/30 mutaciones (con sus helpers). Revisión de equivalencia: PASS. Renombrada en Ghidra. Ver `gfx.md` § Levantamiento del planificador de frame |
| 0x8C052F88 | gfx_ta_overflow_handler | gfx | verified | `src/gfx.c` | desbordes del TA: `0x1B` → `GfxTaState+0x10`, `0x1C` → `+0x14`, cada uno opcional, con el descriptor `+0x1C` (leído siempre). Devuelve 1. Revisión de equivalencia: PASS. Ver `gfx.md` § Levantamiento |
| 0x8C026FE0 | gfx_hblank_in_handler | gfx | verified | `src/gfx.c` | 14 bytes: `gfx_frame_phase_dispatch(2)` y **devuelve 1**, no el 0 del despachador (el valor sale del delay slot del `rts`). Creada a mano |
| 0x8C026FEE | gfx_hazard_strip_handler | gfx | verified | `src/gfx.c` | idéntica a la anterior con fase 4. Creada a mano |
| 0x8C043CA0 | gfx_frame_phase_dispatch | gfx | verified | `src/gfx.c` | cuarto nivel de despacho: por id de fase contra una tabla en RAM (`0x8C148E74`, ≥6 entradas, leída en runtime). Las fases 0 y 5 apuntan a `0x8C010C74`/`0x8C010C8A`, las dos funciones que el README citaba como alcanzables solo por tabla |
| 0x8C084EF0 | uni_sec10_record_type1_w0 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C084F4A | uni_sec10_record_type2_w0 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C084FA4 | uni_sec10_record_type3_w0 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C085000 | uni_sec10_record_type1_w2 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C08506C | uni_sec10_record_type2_w2 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0850D0 | uni_sec10_record_type3_w4 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C085160 | uni_sec10_record_type1_w4 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C085234 | uni_sec10_record_type2_w4 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0852A2 | uni_sec10_record_type1_w6 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0853D6 | uni_sec10_record_type2_w6 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C08544C | uni_sec10_record_type3_w6 | uni | verified (resolver suite: 108 cases) | decomp/kofxi/src/uni.c | Resolver suite: 108 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C098094 | uni_script_a006 | uni | verified (resolver suite: 1048576 cases) | decomp/kofxi/src/uni.c | Resolver suite: 1048576 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0980CE | uni_script_a007 | uni | verified (resolver suite: 262144 cases) | decomp/kofxi/src/uni.c | Resolver suite: 262144 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09811A | uni_script_a009 | uni | verified (resolver suite: 262144 cases) | decomp/kofxi/src/uni.c | Resolver suite: 262144 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C098160 | uni_script_a00a | uni | verified (resolver suite: 262144 cases) | decomp/kofxi/src/uni.c | Resolver suite: 262144 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C098510 | uni_script_a00d | uni | verified (resolver suite: 4 cases) | decomp/kofxi/src/uni.c | Resolver suite: 4 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09879C | uni_script_a010 | uni | verified (resolver suite: 256 cases) | decomp/kofxi/src/uni.c | Resolver suite: 256 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0987CC | uni_script_a011 | uni | verified (resolver suite: 65536 cases) | decomp/kofxi/src/uni.c | Resolver suite: 65536 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C098912 | uni_script_a015 | uni | verified (resolver suite: 16777216 cases) | decomp/kofxi/src/uni.c | Resolver suite: 16777216 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0989DE | uni_script_a01a | uni | verified (resolver suite: 60 cases) | decomp/kofxi/src/uni.c | Resolver suite: 60 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C098B8A | uni_script_a01e | uni | verified (resolver suite: 197376 cases) | decomp/kofxi/src/uni.c | Resolver suite: 197376 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C098CD6 | uni_script_a021 | uni | verified (resolver suite: 197376 cases) | decomp/kofxi/src/uni.c | Resolver suite: 197376 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C098D44 | uni_script_a022 | uni | verified (resolver suite: 197376 cases) | decomp/kofxi/src/uni.c | Resolver suite: 197376 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0995EE | uni_script_a02f | uni | verified (resolver suite: 37 cases) | decomp/kofxi/src/uni.c | Resolver suite: 37 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0997CC | uni_script_a033 | uni | verified (resolver suite: 983280 cases) | decomp/kofxi/src/uni.c | Resolver suite: 983280 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C099846 | uni_script_a034 | uni | verified (resolver suite: 196608 cases) | decomp/kofxi/src/uni.c | Resolver suite: 196608 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C099886 | uni_script_a035 | uni | verified (resolver suite: 393216 cases) | decomp/kofxi/src/uni.c | Resolver suite: 393216 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C099E34 | uni_script_a03f | uni | verified (resolver suite: 4 cases) | decomp/kofxi/src/uni.c | Resolver suite: 4 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09A126 | uni_script_a042 | uni | verified (resolver suite: 256 cases) | decomp/kofxi/src/uni.c | Resolver suite: 256 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09A92C | uni_script_a04d | uni | verified (resolver suite: 131072 cases) | decomp/kofxi/src/uni.c | Resolver suite: 131072 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09B6FC | uni_script_a05c | uni | verified (resolver suite: 768 cases) | decomp/kofxi/src/uni.c | Resolver suite: 768 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09B860 | uni_script_a060 | uni | verified (resolver suite: 6 cases) | decomp/kofxi/src/uni.c | Resolver suite: 6 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09B892 | uni_script_a061 | uni | verified (resolver suite: 6 cases) | decomp/kofxi/src/uni.c | Resolver suite: 6 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09C6B8 | uni_script_a075 | uni | verified (resolver suite: 784 cases) | decomp/kofxi/src/uni.c | Resolver suite: 784 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09C8F8 | uni_script_a078 | uni | verified (resolver suite: 12 cases) | decomp/kofxi/src/uni.c | Resolver suite: 12 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C09D8E8 | uni_script_a093 | uni | verified (resolver suite: 20 cases) | decomp/kofxi/src/uni.c | Resolver suite: 20 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0B1370 | uni_place_object_from_source | uni | verified (resolver suite: 100 cases) | decomp/kofxi/src/uni.c | Resolver suite: 100 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C0966B2 | uni_8c0966b2 | uni | verified (resolver suite: 75 cases) | decomp/kofxi/src/uni.c | Resolver suite: 75 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |
| 0x8C096722 | uni_8c096722 | uni | verified (resolver suite: 75 cases) | decomp/kofxi/src/uni.c | Resolver suite: 75 executed cases; return (where defined), interleaved external accesses and actor/RAM window; hit trace KOFXI_VERIFY_TRACE_FUNCTIONS. Not runtime/natural acceptance. See r01-resolvers-reconcile-2026-11-09.md |

Las primeras trece pasaron la revisión de equivalencia instrucción por
instrucción contra el ASM (`decomp-verifier`): **PASS en todas**. Detalles de
lo que cubrió y las dos correcciones que salieron de ahí: `startup.md` §
Revisión de equivalencia.

Las otras seis (del séptimo lote, ver más abajo) se revisaron contra
`disasm/ax3201p01_full.txt`, sin abrir Ghidra ni flycast. La revisión cerró
estos observables: los dos pools y las 63 escrituras de `dbgmenu_init_labels`;
estado, wrap y máscara de salida del LCG; el acceso único de `srand`; lectura
hasta NUL de `strlen`; orden y número de lecturas de `strncmp`; y peek,
relectura, truncado y padding de `strncpy`. Encontró y corrigió una diferencia
real en `strncmp`: el C devolvía el mismo resultado, pero omitía las
relecturas que hace el SH-4 y que la HAL permite observar. No se modificó
Ghidra.

El séptimo lote (las cuatro rutinas de división bit-serial `libc_sdiv`,
`libc_udiv`, `libc_smod`, `libc_umod`, más `libc_movmem_bytes` y
`libc_memmove`) se revisó con `decomp-verifier` contra el ASM y, para las
cuatro divisiones, además con una simulación bit-exacta de
`div0s`/`div0u`/`div1`/`subc`/`addc`/`rotcl`/`rotcr`/`shar` (semántica tomada
de `flycast/core/hw/sh4/interpr/sh4_opcodes.cpp` y validada contra el test
unitario propio de flycast para `div1`), corrida contra 3 millones de pares
aleatorios más todas las combinaciones de un conjunto de casos límite
(incluido `INT_MIN`/`-1`): **PASS en las seis, 0 discrepancias**. El primer
intento de simulación tenía dos errores propios del modelo de verificación
(a `libc_sdiv`/`libc_udiv` les faltaba el `rotcl` extra que el ASM ejecuta
tras el 32° `div1`, y a `libc_umod` se le invirtió el sentido del `bf` final);
una vez corregidos, el C ya lifted coincidió exactamente con el ASM en los
tres millones de casos.

La revisión cerró estos observables: escritura única de `0x0000044E` en
`g_libc_last_error` por las cuatro rutinas de división, confirmada leyendo
los cuatro pools de literales byte a byte directamente de la imagen (no solo
por inspección visual del ASM); ausencia de caso especial para `INT_MIN/-1` e
`INT_MIN%-1` en el algoritmo bit-serial (no hay ninguna comparación contra
`0x80000000` ni `-1` en las cuatro rutinas); signo del resto de `libc_smod`
siguiendo al dividendo (semántica C99); y, en `libc_memmove`, los 6 caminos
(2 direcciones × 3 alineaciones) instrucción por instrucción, incluyendo el
orden lectura-antes-de-escritura en cada elemento y el uso de `cmp/hs` (sin
signo) para decidir la dirección de copia. También se amplió el muestreo de
call sites de `libc_smod`/`libc_umod` de 5 a 24 (de ~246 combinados): en
ninguno se lee r1, y tres funciones independientes (conversión de tiempo en
`FUN_8c03a02c`, promedio más conversión en `FUN_8c0f6654`, y `FUN_8c021e0e`)
muestran el mismo patrón estructural — piden el cociente con una llamada
**separada** a la rutina de división hermana en vez de leer r1 de la llamada
a mod — lo que sube la confianza de "r1 no es un cociente utilizable" de M a
A para ambas funciones.

Cobertura por mutación de las seis (`ctest` sobre `test_startup.c`): **7/7
detectadas, 0 escapadas**. Las siete: inversión de signo en `libc_sdiv`,
código de error compartido alterado, corrección de signo del resto quitada en
`libc_smod`, operandos invertidos en `libc_umod`, escritura desplazada un
byte en `libc_movmem_bytes`, dirección de copia invertida en `libc_memmove`, y
comparación de dirección de `libc_memmove` pasada de sin signo a con signo.

La séptima **escapó en la primera pasada** y se cerró después: ningún caso de
prueba distinguía `cmp/hs` (sin signo) de una comparación con signo, porque
todas las direcciones del test estaban en `0x8Cxxxxxx` — todas del mismo lado
de `0x80000000`, así que ambas comparaciones coincidían. El caso que lo fija
aprovecha que el stub colapsa los alias del SH-4 (`physical = addr &
0x1FFFFFFF`): pasa `dst` por P1 (`0x8C006A02`) y `src` por P0 (`0x0C006A00`),
que son el **mismo buffer físico solapado** pero quedan a lados opuestos del
límite de signo. Sin signo copia hacia atrás y preserva los datos; con signo
copia hacia adelante y los corrompe. Comprobado en los dos sentidos: el caso
pasa con el C correcto y falla con la mutación aplicada.

Con este lote el tracker queda en **25 `verified`, 0 `lifted` y 1
`analyzed`**. No se modificó Ghidra ni flycast.

## Revisión de equivalencia — lote 1 `cart_io` (`decomp-verifier`)

Las 5 hojas del lote 1 (`cart_io_release_init_lock`, `libc_strncasecmp`,
`cart_io_set_irq_mask`, `cart_io_dma_abort`, `cart_io_dma_abort_if_idle`) se
revisaron instrucción por instrucción contra `decomp/_ghidra_export/kofxi/
8C03F*.asm`, con los literales de pool leídos byte a byte de
`decrypted/ax3201p01.fmem1.dec` (no del decompilado de Ghidra, que para este
Sleigh SH-4 falla incluso en estas funciones triviales — ver el `.c` exportado
de `cart_io_set_irq_mask`, que ni siquiera reconstruye el parámetro). **PASS
en 3, NEEDS CHANGES en 2.**

**PASS**: `cart_io_release_init_lock` (0x8C03F04C), `cart_io_dma_abort`
(0x8C03F364) y `cart_io_dma_abort_if_idle` (0x8C03F374). La revisión cerró los
tres observables que pedía el orquestador: (1) el orden MMIO→global es
idéntico en el ASM y en el C — `SB_GDEN` se escribe antes que el global
espejo (`g_cart_io_dma_active`) tanto en `cart_io_dma_abort` como en la rama
idle de `cart_io_dma_abort_if_idle`, confirmado leyendo los cuatro punteros de
pool (`0x8c03f384`/`0x8c03f388` y `0x8c03f3dc`/`0x8c03f3e0`); (2) la rama
"ocupado" de `cart_io_dma_abort_if_idle` no escribe absolutamente nada (ni
MMIO ni global) y lee `SB_GDST` **una sola vez** (un único `mov.l @r3,r0` en
0x8C03F376, sin relectura); (3) `cart_io_release_init_lock` es un único store
incondicional al puntero correcto (`0x8C148154`).

**NEEDS CHANGES en `cart_io_set_irq_mask` (0x8C03F0FA)**: el ASM hace **dos**
lecturas de `SR` — `stc SR,r0` en 0x8C03F0FE (para extraer el IMASK anterior)
y `stc SR,r3` en 0x8C03F110 (para recuperar los bits a conservar antes de
combinarlos con el nuevo IMASK) — y una sola escritura, `ldc r0,SR` en
0x8C03F118. El C (`decomp/kofxi/src/cart_io.c:38-45`) llama a
`hal_sh4_read_sr()` una sola vez y reutiliza ese valor para ambos usos. El
resultado final es idéntico porque nada modifica `SR` entre las dos `stc` del
ASM dentro de esta función, pero el número de accesos observables a `SR` no
coincide (2 lecturas hardware vs. 1 en el C) — el mismo tipo de hueco que ya
se había encontrado y corregido en `libc_strncmp`. El resto del algoritmo es
correcto: enmascara `new_mask` a 4 bits (`and #0xf,r0`), toca solo los bits
7:4 de `SR` (máscara de pool `0x8c03f128` = 16 bits `0xFF0F`, sign-extendida
por `mov.w` a `0xFFFFFF0F` = `~0xF0`) y devuelve el IMASK **anterior**, no el
nuevo. **Corrección propuesta**: llamar `hal_sh4_read_sr()` una segunda vez
justo antes de calcular `new_sr`, en vez de reutilizar `sr`.

**NEEDS CHANGES en `libc_strncasecmp` (0x8C03F05C)**: el ASM
(`0x8C03F064`-`0x8C03F068`) inicializa `i=0` y entra al cuerpo del bucle
(`LAB_8c03f068`) **sin comprobar `n` antes de la primera iteración** — es un
`do { ... } while (n > 0)`, no un `for`/`while` con test previo. El contador
de bytes restantes solo se decrementa y se comprueba (`cmp/pl`) al final de
cada vuelta. Consecuencia: con `n == 0` el ASM **igual lee y compara** el
byte 0 de `s1` y `s2` (y puede devolver `-1` si difieren) antes de salir por
agotamiento del contador. El C actual (`decomp/kofxi/src/libc.c:471`) usa
`for (i = 0u; i < n; i++)`, que con `n == 0` no ejecuta el cuerpo, no toca
memoria y devuelve `0` directo — comportamiento distinto del original en ese
caso límite. El resto coincide exactamente: una sola lectura de cada byte de
`s1`/`s2` por iteración (sin relecturas), el tratamiento del par con NUL
(comparación sin uppercasing, igual-ambos-0 → 0, distinto → -1 inmediato,
verificado que el `bt`/`bf` combinado del ASM en 0x8C03F07C/0x8C03F082
implementa exactamente `a==0 || b==0`), el uppercasing solo para `[a-z]` con
comparación `cmp/ge`/`cmp/gt` con signo sobre bytes sign-extendidos por
`mov.b` (irrelevante para el rango ASCII usado), y que nunca devuelve el
signo de la diferencia, solo `0`/`-1`. **No hay ningún caller conocido en
este lote que use `n == 0`**, pero por convención (`CONVENTIONS.md`: "nada de
mejorar el algoritmo original") el defecto se replica, no se omite.
**Corrección propuesta**: reestructurar el bucle a `do { ... } while
((int32_t)restante > 0)`, ejecutando el cuerpo antes del primer test de `n`.

Ninguna de las dos correcciones se aplicó (esta revisión no edita código C).
Sus filas de la tabla se dejan en `lifted`; las otras tres pasan a
`verified`. Tracker tras corregir las dos NEEDS CHANGES: **30 `verified`, 0 `lifted`, 5 `analyzed`** (cuatro del lote 2 de `cart_io` y `dbgmenu_build_ui`).

### Corrección de las dos NEEDS CHANGES y cierre de los huecos de cobertura

Las dos diferencias que encontró la revisión se corrigieron en el C y quedaron
fijadas por test:

- **`cart_io_set_irq_mask`**: ahora llama a `hal_sh4_read_sr()` **dos veces**,
  como los dos `stc` del ASM. El valor final no cambia (nada modifica `SR`
  entre medias), pero el número de accesos sí es observable.
- **`libc_strncasecmp`**: pasó de `for` a `do..while`, así que con `n == 0`
  vuelve a leer y comparar el primer par de bytes igual que el original, y
  puede devolver `-1`. La comparación de cierre es con signo (`cmp/pl`).

Además se cerraron los **dos huecos de cobertura reales** que la revisión
destapó con mutaciones finas (mutantes que el código correcto sobrevivía
porque ningún test los distinguía):

- el **orden** entre la escritura a `SB_GDEN` y la del global en SDRAM de
  `cart_io_dma_abort`;
- el **número de lecturas** de `SB_GDST` en la rama idle de
  `cart_io_dma_abort_if_idle`.

Para poder fijarlos hizo falta ampliar la HAL stub de tests (solo
`decomp/kofxi/tests/`, no `decomp/hal/`):

- `KofxiMmioEvent.mem_writes_before` — sella cada acceso MMIO con cuántas
  escrituras a memoria del guest lo precedieron, lo que hace observable el
  **orden relativo MMIO ↔ SDRAM**. Ni el estado final ni los contadores por
  separado lo distinguían.
- `KofxiStubState.sr_read_count` — cuenta lecturas de `SR`, que antes no se
  registraban (solo las escrituras).

Mutación de este lote de correcciones: **4/4 detectadas**. Las cuatro son
orden de escrituras invertido, relectura de `SB_GDST`, `set_irq_mask` con una
sola lectura de `SR`, y `strncasecmp` con semántica de `for`. Antes de los
tests nuevos, las dos primeras escapaban.

### Mutación — lote 1 `cart_io` (mutaciones finas, no las del `c-lifter`)

Además de las 5 mutaciones ya reportadas por `c-lifter` (5/5 detectadas), se
probaron 5 mutaciones más finas, apuntadas a huecos de orden/cardinalidad de
accesos en vez de a errores de cálculo. Cada una: aplicada a mano, compilada
(`cmake --build`), corrida con `ctest`, y revertida con `touch` sobre los dos
archivos para no dejar el build desfasado.

1. **Invertir el orden de las dos escrituras de `cart_io_dma_abort`** (global
   antes que `SB_GDEN`, al revés del ASM): **escapa**. Ningún test comprueba
   el orden relativo de las dos escrituras, solo que ambas ocurran. Hueco de
   cobertura real.
2. **`cart_io_dma_abort_if_idle` relee `SB_GDST` una segunda vez** en la rama
   idle (después del `if` de "ocupado"): **escapa**. El test de la rama
   "ocupado" sí exige `mmio_count == 1`, pero el de la rama idle no cuenta
   los accesos a `SB_GDST`. Hueco de cobertura real.
3. **`cart_io_set_irq_mask` devuelve el `new_mask` en vez del anterior**:
   **detectada** (3 `CHECK` de `test_cart_io_set_irq_mask` fallan).
4. **`libc_strncasecmp` devuelve `1` en vez de `-1` para "distintos"**:
   probada en las dos ramas donde aparece el `-1` (la del par con NUL y la de
   la comparación tras uppercasing) — **detectada en ambas**.
5. **Aplicar el uppercasing también al par que contiene NUL** (mover las dos
   conversiones `a-z`→`A-Z` antes del chequeo de NUL en vez de después):
   **escapa, pero es un mutante equivalente**. `0x00` nunca cae en el rango
   `['a','z']`, así que la conversión nunca cambia si un byte es NUL o no —
   ni el valor de retorno ni el número de lecturas de memoria pueden verse
   afectados por este cambio de orden, con ninguna entrada posible. No es un
   hueco real de cobertura.

Resultado: **3 detectadas, 2 escapadas (1 y 2), 1 mutante equivalente (5)**.
Las mutaciones 1 y 2 son huecos de cobertura genuinos — no defectos del C,
que en ambos casos ya es correcto (orden y cardinalidad de accesos
verificados arriba contra el ASM) — pero la suite no los blindaría si un
futuro refactor los rompiera.

## Build y tests en host

`decomp/kofxi/CMakeLists.txt`, C99, `-Wall -Wextra -Wpedantic -Werror`:

```
cmake -S decomp/kofxi -B build/kofxi \
  -DKOFXI_CART_IMAGE=$PWD/decrypted/ax3201p01.fmem1.dec
cmake --build build/kofxi && (cd build/kofxi && ctest --timeout 300)
```

| Test | Qué comprueba |
|---|---|
| `kofxi_startup` | las siete hojas de `libc`, los 63 pares completos de `dbgmenu_init_labels`, el despachador de direcciones guest, y el arranque completo `kofxi_start` → `startup_vector_entry` → `crt_entry` contra la HAL stub |
| `kofxi_dispatch_table_al_dia` | que `src/dispatch_table.c` (generado y commiteado) no esté desfasado de los headers |
| `kofxi_sin_codigo_automodificable` | barrido de marcadores `ocbp`/`ocbwb`/`ocbi`/`icbi` sobre la imagen; falla si aparece un caso de código automodificable fuera de las tablas de `scan_code_write_markers.py`. Solo se registra si hay `KOFXI_CART_IMAGE` y Python |

La HAL stub (`decomp/kofxi/tests/kofxi_stub.c`) modela los 16 MiB de SDRAM
colapsando los alias P0/P1/P2/P3, y carga la imagen del cart leyendo la
cabecera `SYSTEM_X_APP` igual que `boot_launch_game` de la BIOS (destino
`0x8C010000`, longitud `0x122820`), así que la RAM fuera de la imagen queda
como la deja el hardware. Antes de cada corrida se envenenan con `0xAA` las
regiones que el arranque debe rellenar o limpiar, y se siembra `CCR = 0xFFFF`.

Lo que el test fija, además del estado final de la memoria:

- el **volumen exacto** de escrituras a SDRAM (575 624 de 32 bits, 181 660 de
  8 bits, 0 de 16 bits), derivado a mano de los rangos y confirmado por la
  corrida: así un rango mal calculado que acabe con el mismo contenido igual
  falla;
- el **orden de las fases**, por el inicio de cada región contigua escrita con
  `write32`: marca de pila → guard de BSS → stubs de RAM baja → zero de dwords;
- la **secuencia** de escrituras a `SR` (incluido el valor intermedio que
  después se sobreescribe) y a `CCR` (`0x89AF` → `0` → `0x800`);
- la rama del monitor de depuración en sus dos sentidos: con la imagen real no
  se toma, y plantando la firma en `0x8C004000` sí.

Cobertura medida por mutación: **17/17 detectadas, 0 escapadas**. A las 11 de
`startup.c` y las dos hojas antiguas de `libc.c` se sumaron 6: constante del
LCG, semilla alterada, avance incorrecto de `strlen`, relecturas omitidas en
`strncmp` y `strncpy`, y último par omitido en `dbgmenu_init_labels`.

Límites de la cobertura: no hay todavía comparación contra una traza de
flycast como la de la BIOS, así que los valores de referencia son los pools de
la imagen y la derivación a mano de los rangos, no una captura del hardware.

## Cómo retomar (estado al 2026-09-20)

- El mapa inicial está en `README.md`; la nota del módulo en `startup.md`.
- **Paso 1 del orden de trabajo (`startup`) cerrado en Ghidra.** Las cinco
  funciones que faltaban (`0x8C010000`, `0x8C0100E4`, `0x8C0100F0`,
  `0x8C010200`, `0x8C010268`) están creadas; las seis del CRT y el helper
  `0x8C0FC4F4` están renombradas, igual que `libc_memset` (`0x8C0FC8A0`). Las
  13 llevan comentario de cabecera con
  propósito, algoritmo y confianza, y las regiones de datos
  (`0x8C010114`, `0x8C010238`, `0x8C01040C`) tienen comentario.
- Exportado con `scripts/ghidra/export_annotations.py kofxi`:
  `ghidra_symbols.json` trae 3582 funciones (13 con nombre propio), 2 labels,
  2 datos y 16 comentarios. El proyecto Ghidra quedó guardado.
- Hallazgos nuevos de esta vuelta, todos en `startup.md`: los valores de todos
  los pools, las dos marcas de agua `SEGA` (pila `0x8C00C000..0x8C00F000` y
  guard de BSS `0x8C38DC60..0x8C38DC80`), el ABI del helper `libc_movmem_words`
  y el contenido de los stubs de RAM baja, incluida la rama de monitor de
  depuración que se demuestra muerta en Atomiswave retail usando la BIOS ya
  verificada. También los callers de las tablas init/fini (`FUN_8c05aa20` y
  `FUN_8c05aa2e`), que cierran la duda de "sin caller conocido".
- **C escrito, probado y revisado** para `startup`, las siete hojas de `libc`
  y `dbgmenu_init_labels`, con build host propio y la HAL nueva. Las 19
  funciones levantadas están en `verified`.
- La revisión offline de las seis últimas corrigió las relecturas de
  `libc_strncmp` y reforzó la prueba de `dbgmenu_init_labels` para cubrir los
  63 pares. No se modificó Ghidra ni se actualizaron sus anotaciones.
- De la revisión salió un nombre equivocado: `0xA05F811C` no es un registro de
  reset, es `PT_ALPHA_REF` del PVR (base `0xA05F8000` + `0x11C`). Ya está
  catalogado en `hal_regs.h` como `PVR_PT_ALPHA_REF`.

### HAL: lo que se agregó en esta vuelta

- `decomp/hal/hal_common.h`: `NORETURN`, compartido por los dos targets.
  `bios_common.h` ahora lo incluye, para no tocar las unidades de la BIOS ya
  verificadas (se comprobó: los 19 tests de la BIOS siguen pasando).
- `decomp/hal/hal_mem.h`: acceso a la memoria del guest por dirección de 32
  bits. Es la pieza que faltaba para KOF XI, porque el juego usa direcciones
  absolutas de SDRAM constantemente. Regla mantenida: una dirección del SH-4
  es un `uint32_t`, nunca un puntero del host.
- `decomp/hal/hal_sh4.h`: se agregaron `hal_sh4_read_sr`,
  `hal_sh4_write_vbr`, `hal_sh4_write_fpscr` y
  `hal_sh4_set_stack_pointer`.

### Pendiente inmediato

El tablero `../README.md` tiene la lista completa agrupada por la herramienta
que necesita cada tarea. Resumen:

**Sin Ghidra ni flycast** — esto es lo que se puede tomar ahora mismo en
paralelo, y hay bastante:

1. **Revisar el C del lote 2 de `cart_io`**: las cuatro funciones ya están
   `lifted`, con pruebas host sin imagen (`kofxi_cart_io`). Ver `cart_io.md`
   § Lote 2 — implementación C. El bug de seek usa un frame guest explícito;
   su caller deberá pasar `entry_sp`. El stub verifica el lanzamiento GD-DMA,
   todavía no transfiere bytes del cart. Estado actual: **30 `verified`,
   4 `lifted`, 1 `analyzed`** (`dbgmenu_build_ui`).
2. **Backend real de la HAL** (`hal_mmio`, `hal_sh4`) para una plataforma;
   SDL2 cubre Linux, Windows y macOS de una. Es el camino para que el port
   llegue a mostrar algo.
3. **Herramientas offline sobre la imagen** (ver el tablero): cruzar los
   strings `sx_*` con sus tablas para delimitar `sx_core`, y buscar más tablas
   de punteros.
4. **El frente de UNI y animaciones**, independiente de todo esto.

**Con Ghidra**: crear las ~700 candidatas del escaneo, el **lote 3 de
`cart_io`** (`F000` el acquire del candado, `E8C0`, `E954`, `E984`, `EA58`,
`EC10`, `ED94`, `F3A6` — varias tocan la tabla de handles recién descubierta),
las plantillas de handler de `FUN_8c039780`, y el sistema de widgets que
bloquea `dbgmenu_build_ui` y los menús. En `libc` quedan los 5 wrappers FPU,
los trampolines y las dos tablas de saltos que Ghidra no reconstruyó
(esas son tarea de GUI, el MCP no borra datos definidos).

**Con flycast**: sólo lo que no se resuelva estáticamente. Fijar el timer con
`refill.py` en cualquier experimento largo, o la ronda termina.


## Integración HAL — primera vez que las dos mitades del port se tocan

`decomp/kofxi/tests/test_integration_host.c` corre **código del juego
levantado contra el backend real de la HAL** (`decomp/hal/host/`), no contra
`kofxi_stub.c`. Hasta ahora el código levantado solo se probaba contra la
stub, y el backend solo con un test sintético; esto los junta.

Qué cubre: `timer_get_ticks`/`elapsed`/`scale` contra el modelo de TMU del
backend (incluido el wrap de 32 bits), el recorrido de
`registry_dispatch_category`, y la cadena de interrupciones de punta a punta
— el juego pone la máscara, el hardware levanta el bit, el `IMASK` decide, y
el sink recibe el código de excepción correcto.

Mutación del lote: **4 de 5 detectadas**. La que escapaba era usar `id >> 8`
en vez de `id >> 4` para la categoría en `registry_dispatch_category`, porque
el test no podía recorrer una lista no vacía: con todas las listas vacías los
dos desplazamientos dan el mismo resultado observable.

**Cerrada** (ver § gfx, abajo). `test_la_categoria_correcta_si_despacha`
planta una lista de verdad en la categoría 0xA0 y comprueba que el handler
corre con SU `user_data`. Con `id >> 8` la categoría sería 0xA, que está
vacía, y no se llamaría a nadie: la mutación ahora falla el test.

El handler que se planta es `libc_srand`. No es un handler real del registro
— los reales son cosas como `gfx_irq_handler`, todavía sin levantar — pero
tiene la firma exacta (`void(uint32_t)`) y deja su argumento en un global, que
es lo que hace la llamada observable. Nota: la familia `void(uint32_t)` de la
tabla de despacho **no estaba vacía** como decía la versión previa de esta
sección; `libc_srand` entró con el lote de libc. Lo que faltaba era usarla.

## gfx — el despachador por fase de frame, levantado

Tres funciones de `gfx.md` pasan de `analyzed` a `lifted`, en
`decomp/kofxi/src/gfx.c`: `gfx_frame_phase_dispatch` (0x8C043CA0) y los dos
callbacks de IRQ triviales, `gfx_hblank_in_handler` (0x8C026FE0) y
`gfx_hazard_strip_handler` (0x8C026FEE).

**Corrección sobre el análisis previo: los dos handlers devuelven 1, no lo
que devuelve `gfx_frame_phase_dispatch`** (que es 0). El valor sale del
`mov #1,r0` en el delay slot del `rts`, o sea después de la llamada, así que
pisa r0. `gfx.md` los documentaba como `return gfx_frame_phase_dispatch(2);`,
que daría 0; está corregido allí también.

Otras dos cosas que el ASM fija y que el C conserva:

- **El callback de fase recibe UN argumento.** Sólo se carga r4, y el delay
  slot del `jsr` lo pisa con `entrada.arg`. El decompilado de Ghidra muestra
  tres argumentos, pero es una suposición suya. Por eso el despacho va por la
  familia `void(uint32_t)`.
- **La base de la tabla es una constante del pool, no una global.**
  `mov.l 0x8C043CE0,r3` carga el long que hay en 0x8C043CE0, que vale
  0x8C148E74. Quien cambie la tabla cambia su contenido, nunca su dirección,
  así que en el C es un `#define` y no una lectura por `hal_mem`.

No hay comprobación de rango ni de NULL en el original y no se añade: con los
ids reales (0, 1, 2, 4) se cae dentro de las 6 entradas pobladas.

Ninguna de las tres entra en las tablas de `dispatch_table.c`: sus firmas no
son `void(void)` ni `void(uint32_t)`, y su llamador (`gfx_irq_handler`) aún no
está levantado. El generador las reporta bajo "levantadas con otra firma".

Pruebas: `decomp/kofxi/tests/test_gfx.c` (contra la stub, 4 casos) y dos
casos nuevos en el test de integración contra el backend real de la HAL.
**Mutación: 8 de 8 detectadas** — id de fase equivocado en cada handler (2→1,
4→0), entradas de 4 bytes en vez de 8, `arg` leído del offset de `pfn`,
`return 1` cambiado por el 0 del despachador en los dos handlers, el
despachador devolviendo 1 en vez de 0, y el handler que no despacha nada.
Más la de `registry_dispatch_category` (`id>>4`→`id>>8`) que este lote cierra.

Tracker tras el lote: **30 `verified`, 11 `lifted`, 8 `analyzed`**. Tests
kofxi: **7/7** (entra `kofxi_gfx`). No se modificó Ghidra ni flycast.

## Revisión de equivalencia — las 11 `lifted` pasan a `verified`

Tres `decomp-verifier` en paralelo (uno por módulo, todos read-only) contra el
ASM SH-4. **Veredicto: PASS en las 11, sin un solo cambio de código.** El
tracker queda en **41 `verified`, 0 `lifted`, 8 `analyzed`**.

| módulo | funciones | veredicto |
|---|---:|---|
| `cart_io` lote 2 | 4 | PASS |
| `timer` | 3 | PASS |
| `registry_dispatch_category` | 1 | PASS |
| `gfx` | 3 | PASS |

Que no saliera ningún bug de código no significa que la ronda no rindiera:
salieron **cuatro correcciones de documentación**, y son el tipo de error que
envejece peor que un bug, porque nadie los vuelve a mirar.

**1. Ghidra tenía guardada una hipótesis ya refutada.** Los plate comments de
`gfx_frame_phase_dispatch` y `gfx_hazard_strip_handler` seguían diciendo
"tabla de 4 entradas en 0x8C043CE0, solo la 0 válida, phase=4 cae fuera" —
exactamente el error de leer el *pool* como si fuera la tabla, que `gfx.md`
había corregido en la sesión anterior. La nota se arregló y la herramienta no.
Reescritos los dos, cada uno diciendo qué afirmaba la versión vieja y por qué
estaba mal. `save_program` corrido.

**2. `timer.c` emparejaba los pools al revés.** El comentario listaba
"libc_udiv y libc_umod (punteros de pool 0x8C021F14 y 0x8C021F18)", que se lee
como 0x8C021F14→udiv. Es al revés: `0x8C021F14`→`0x8C0FC43C` = **umod** y
`0x8C021F18`→`0x8C0FC2CC` = **udiv**. Verificado leyendo los dos longs.

**3. `timer_scale_ticks` diverge del original en el orden de evaluación.** El
ASM llama `umod, udiv, udiv`; el C llama `udiv, umod, udiv`. Es equivalente
—las tres son puras, y su único efecto lateral (`g_libc_last_error`) vive en
la rama de divisor cero, inalcanzable con el literal 100— así que ningún
acceso observable por la HAL cambia de orden. Pero es **deuda de la fase de
matching**, y ahora está escrita como divergencia consciente en el comentario
en vez de esperando a que alguien la redescubra.

**4. El tamaño de `cart_io_handle_seek` estaba mal, en dos sitios que se daban
la razón.** La tabla de inventario decía 344 bytes y el texto de la nota decía
"344 bytes — coincide con el tamaño del inventario". El cuerpo real es
`0x8C03EDFC-0x8C03EEE5` = **234 bytes** (`get_function_by_address`). Lo que
sobraba era un bloque muerto sin saltos que lo alcancen más la función vecina.
Dos fuentes citándose mutuamente no son dos confirmaciones.

Además se documentó en `../../../decomp/CONVENTIONS.md` una excepción que
estaba en el código sin estar en la convención: las aserciones de layout no
pueden usar `_Static_assert` (es C11 y el build es C99 estricto), así que van
como `typedef char X_check[cond ? 1 : -1]`, como ya hacía `cart_io.h`.

### Sobre el método

Los tres informes trajeron algo útil, y **dos de los tres traían además un
número mal**: el tamaño de `cart_io_handle_seek` se reportó como 238 bytes
(es 234), y el rango de `gfx` se describió con un byte de más. Ninguno cambia
la conclusión, y en ambos casos la conclusión *era* correcta — pero confirma
la regla de que hay que comprobar las cifras concretas, no solo el veredicto.
Todas las afirmaciones falsables de esta ronda (los cuatro pools, los dos
punteros de la tabla de fases, el rango de función) se verificaron a mano
antes de aceptarlas.
