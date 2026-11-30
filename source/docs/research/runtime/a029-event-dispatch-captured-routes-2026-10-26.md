# R01 — rutas capturadas de `0A2060` (26-oct-2026)

Esta ampliación aporta un caso guest vivo para dos sitios vecinos de la familia
resource-table y un diferencial dirigido del estado capturado. No cierra los otros
sitios, la cobertura transitiva, R01, la aceptación runtime ni la equivalencia
independiente.

## Identidad y captura

- Replay diagnóstico completo: `artifacts/arcade-runs/a029-resource-path-same-replay-20261026-02/`,
  `status=complete`, 3651 frames. Input desde
  `artifacts/freeplay-windows/20261022T225839.946421Z`; se ejecutó con
  `--allow-binary-mismatch`, no como comparación control/candidato ni aceptación.
- Ejecutable de captura SHA-256:
  `9116641ebba2150d2d89d99a72bf1e2dc8c013f245396a83555bea4d90959f54`;
  ejecutable fuente registrado por la sesión:
  `40240118508ecb81465d29050e0a79170f925530c06b5637ec2475d2b1ec4381`.
- UNI SHA-256 `79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9`.
  La sesión registra `KOFXI_C_FUNCS=none` y la sonda de llamadas; la captura es
  observación de ejecución original, no de integración del cuerpo C en el juego.
- Estado en la entrada `0A0825B6 → 0A2060`, frame 1659, ciclo `5537454420`:
  `r4=0x08000103`, `r5=0x8C197594`, `SP=0x8C00EE9C`, `PR=0x8C0825BA`.
  RAM (16 MiB) SHA-256
  `b054d38e3d2bc586ad27e4acc138ab3fb34458841b604fb90b09265851211133`;
  contexto binario `Ctx` (296 bytes) SHA-256
  `f322e787289d0d6e8788a00cbf3027e49286d95b69988f3609e76edd221b91c1`.
- La misma ejecución observó `0A2424 → 0A377A` a +190 ciclos (`r4=0x100`)
  y `0A242E → 0C6338` a +219 ciclos (`r4=0x1104`), ambos con `r5=0x8C197594`.
  El NDJSON completo registra 24 llamadas desde cada uno de esos dos callsites;
  estos son alcances observados en este replay, no un conteo de invocaciones C.
  Se conservaron los contextos caller completos (296 bytes) en los archivos
  `call-8c0a377a-8c0a2424-0.cpu.bin` y
  `call-8c0c6338-8c0a242e-0.cpu.bin`; SHA-256 `2c26ea7fa34b5cb67e4b0b390f008af8bc440ea446ddc9ebb293d0726fd480f0`
  y `73aa7ffbbce05a881da6544fad428e3d1774f0dea0c6628a4c26e1e2b7b2a973`,
  respectivamente. Los metadatos sitúan ambos en frame 1659.
  La llamada de tabla confirma el valor guest `table+220=0x100`. Los RAM snapshots
  guardados en las fronteras de los callees son distintos; el diferencial de
  entrada inicia desde el snapshot raíz de `0A2060` y contrasta los contextos de
  callee capturados, sin confundir ni emparejar esos RAM por nombre/sufijo.

## Diferencial reproducible

El verificador requiere la RAM+`Ctx` de entrada y los dos `Ctx` capturados de los
callees; rehúsa un tamaño/ABI diferente y comprueba bytes de entrada, campos guest,
frame/ciclos y contextos exactos observados. No sintetiza tabla, punteros ni estado
guest. Compilar desde la raíz:

```powershell
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_event_dispatch --parallel 8
build/recomp-win-window/kofxi_verify_uni_a029_event_dispatch.exe `
  artifacts/arcade-runs/a029-resource-path-same-replay-20261026-02/uni-probe/call-8c0a2060-8c0825b6-0.ram `
  --captured-entry-cpu artifacts/arcade-runs/a029-resource-path-same-replay-20261026-02/uni-probe/call-8c0a2060-8c0825b6-0.cpu.bin `
  --callee-contexts `
  artifacts/arcade-runs/a029-resource-path-same-replay-20261026-02/uni-probe/call-8c0a377a-8c0a2424-0.cpu.bin `
  artifacts/arcade-runs/a029-resource-path-same-replay-20261026-02/uni-probe/call-8c0c6338-8c0a242e-0.cpu.bin
```

Resultado verificado:

```text
PASS captured_dispatch frame=1659 caller=8c0825b6 target=8c0a2060 complete_ctx=1 full_ram=16777216 emitted_C_ordered_accesses=1 original_callees=1 emitted_C_instructions_architecture=1 instruction_ordered_accesses=unavailable_PC_attribution=0
```

El modo compara emitido y C con RAM/VRAM/ARAM completas, estado de dispositivos
observado por el arnés, contexto final (con el PC de salida alineado al convenio
de entrada del cuerpo), accesos RAM ordenados completos, polls, ciclos de acceso
a dispositivo y cada contexto de callee original. El run instrucción por
instrucción coincide en RAM/estado completo observado y efectos de dispositivo.
Su trace ordenado de accesos **no** se declara equivalente: el intérprete mezcla
fetch de opcode y lecturas de datos y la atribución PC de las lecturas aparece como
cero en el observador. Tampoco hay aquí comparación de instrucciones ejecutadas
con atribución PC de datos fiable ni oráculo SH-4 independiente. El verificador usa
el mismo runtime/intérprete para la referencia de instrucciones.

El PASS confirma una ruta para cada uno de los dos sitios observados (`0A2424` y
`0A242E`) en un único status/replay diagnóstico. No cubre `0A23FE`, `0A24C8`,
`0A24EE` ni `0A24F8`; no prueba todos los argumentos, rechazos, faults, límites,
tipos, llamadas indirectas ni aceptación natural. La traza de replay con
`--allow-binary-mismatch` tampoco sustituye replay de control/candidato con
identidad validada. Inventario/aceptación por función no cambian.
