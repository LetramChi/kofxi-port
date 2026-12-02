# R03 — Lote opt-in de los 6 destinos observados del despacho UNI

Corte: 2026-10-28. Aceptación runtime de un lote **opt-in** que registra como
override seis destinos del despacho de animación UNI que la
[traza ampliada](r03-uni-dispatch-reachability-2026-10-28.md) observa, que ya
tienen cuerpo C recuperado, pero que hasta ahora solo se ejecutaban como código
emitido. No se cambia el arranque por defecto, no se registra nada con
`default_boot` ni `all`, y no se declara una mejora de rendimiento.

## Qué se añadió

- Transcriber determinista y fail-closed
  `scripts/kofxi/transcribe_uni_observed_regs.py`: extrae el bloque de entrada
  (`L_<addr>:`) de cada unidad recompilada y lo emite con las macros de acceso
  etiquetado (`R8/R16/R32`, `W8/W16/W32`) o rápido (`RF8/RF16/RF32`), rechazando
  cualquier fuga de `static_cast`, `call_guest`, `m.` o `c.`. El archivo de
  salida es un artefacto fijo; para compilar no se necesita el script.
- Seis cuerpos con contrato de registros/pila/ciclos en
  `decomp/kofxi/src/uni_observed_dispatch_regs.c`, declarados en
  `decomp/kofxi/include/uni.h`.
- Adaptadores en `recomp/devices/uni_extra_abi.h`: `call_extra_body_fast`
  (añade `read_fast`, que necesitan los dos `type2`) y los seis envoltorios.
- Registro opt-in tabulado por nombre o `0x` en
  `recomp/devices/uni_manual.cpp`, con un par de contadores por cuerpo y su
  informe `report_observed_dispatch_entries`. El source se enlaza en el target
  `kofxi_devices` (`recomp/CMakeLists.txt`).

| Dirección | Cuerpo | Tablas | Entradas esperadas |
|---|---|---|---:|
| `0x8C08394C` | `uni_extra_noop` | extras/0 | 4146 |
| `0x8C084E7C` | `uni_sec10_record_nop` | primary/0,13; extras'/12 | 4111 |
| `0x8C084E96` | `uni_sec10_record_type0_w0` | primary/1,14; extras'/13 | 5286 |
| `0x8C084F4A` | `uni_sec10_record_type2_w0` | primary/3,16; extras'/15 | 52 |
| `0x8C08506C` | `uni_sec10_record_type2_w2` | primary/6,19 | 75 |
| `0x8C085234` | `uni_sec10_record_type2_w4` | primary/9,22 | 357 |

Los dos primeros solo hacen spills en pila guest y devuelven; los otros cuatro
combinan lecturas y escrituras. Los `type2_w2`/`type2_w4` usan lecturas
`_fast` sin etiqueta además de escrituras etiquetadas.

## Receta

Binario `build/recomp-win-window/games/kofxi/kofxi_boot.exe`
SHA-256 `a933275afeac1b7403c50a209f425c59655a06dc4cd196d9a50916d9e6198b99`.

```text
KOFXI_UNI_TRACE_CALLS=<33 destinos>
KOFXI_C_FUNCS=none                       # control
KOFXI_C_FUNCS=uni_extra_noop,uni_sec10_record_nop,uni_sec10_record_type0_w0,\
uni_sec10_record_type2_w0,uni_sec10_record_type2_w2,uni_sec10_record_type2_w4   # candidata
python scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261022T225839.946421Z \
  --out <dir> --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --headless \
  --allow-binary-mismatch --uni-probe fs_extracted/0004_0000.UNI --uni-calls-only \
  --uni-first 0 --uni-last 3650
```

`--allow-binary-mismatch` es obligatorio: la grabación esperaba el binario
`40240118…`. Los 33 destinos de `KOFXI_UNI_TRACE_CALLS` son los de la traza
ampliada, con la instrumentación idéntica en control y candidata. Replay de 3651
frames, `returncode 0`, sin `--unthrottled`, sin perfilador y sin capturas.

## Resultado — las seis rutas se ejecutan

La candidata seleccionó los seis overrides (stderr, «explicit opt-in») y **cada
uno tiene entradas > 0**, exactamente iguales a las del `guest_call` de la traza,
con `entries == returns` en los seis:

```text
kofxi C uni_extra_noop: entries=4146 returns=4146
kofxi C uni_sec10_record_nop: entries=4111 returns=4111
kofxi C uni_sec10_record_type0_w0: entries=5286 returns=5286
kofxi C uni_sec10_record_type2_w0: entries=52 returns=52
kofxi C uni_sec10_record_type2_w2: entries=75 returns=75
kofxi C uni_sec10_record_type2_w4: entries=357 returns=357
```

`entries == returns` es coherente con seis cuerpos hoja: ninguno retorna de
forma no local.

## Resultado — equivalencia guest

Control, candidata y la sesión de referencia (traza ampliada, binario anterior)
dan **hashes byte-idénticos** en todo el material comparable:

| Artefacto | SHA-256 (control = candidata = referencia) |
|---|---|
| `events.ndjson` | `9b75203277c0405328f8893228e174033e643266eb4a12840c4cd948db51bee3` |
| `uni-probe/events.ndjson` | `13035d7d596860b742d08f91681ba15a9eafac1196224b37a7617e7cae5b8050` |
| `replay-audio.wav` | `ebf0aeb1c479a33fae71977241ef528984aac67e2064f60fafc8b2d4ac423c28` |
| `console-flash-final.bin` | `a0efe818f8d7065b7093ae22d753a3eacda7cd93631ccb5288f76ee53c8e9468` |

- **3651 frames** en los tres, y **0 frames discrepantes** campo a campo.
- **33 313** `guest_call` en los tres, con **0 destinos con diferencia**.
- `report.txt` de control y candidata coinciden en guest (`12182781686` ciclos,
  3651 frames, pc `0x8c058578`), IRQ entregadas (`34936`), traps (`0`) y RTEs de
  cambio de tarea (`3539`); solo difiere el tiempo de host, que no es evidencia.
- Flash: `programs=32768 sector_erases=2 chip_erases=0 … flushes=10` en ambos.

Los hashes de sesión difieren porque `instrumentation_environment` incluye
`KOFXI_C_FUNCS`. La evidencia está en
`artifacts/arcade-runs/r03-observed-optin-{control,candidate}-20261028-01/`.

## Regresiones

- `ctest -R "^kofxi\.(devices|resume)$"`: **2/2 PASS**.
- `git diff --check`: limpio.
- El lote es inerte en arranque: sin `KOFXI_C_FUNCS` o con `none` no se registra
  ninguno de los seis.

## Límites

- Aceptación **por corpus** (replay Duck/Gato de 3651 frames). No demuestra
  equivalencia de CPU/PVR independiente ni cubre caminos que este material no
  ejecuta.
- No se registra `uni_extra_noop` ni los primary como mejora de velocidad: no se
  midió ninguna; los cuerpos reproducen los ciclos del código emitido.
- Siguen sin cuerpo C y sin registrar los 4 destinos exclusivos de `0x8C12A820`
  (`0x8C084DC0`/`0x8C084DDA` se ejecutan; `0x8C084DF4`/`0x8C084E0E` no), porque
  están ausentes del manifiesto: requieren lifting previo.
- 8/9/A/B y E/F siguen sin corpus; no se declaran muertos.

## Enlaces

- [Alcanzabilidad del despacho extra](r03-uni-dispatch-reachability-2026-10-28.md).
- Evidencia legible por máquina: `r03-uni-observed-optin-2026-10-28.json`
  (SHA-256 `3328509daf765da62091ba84da9b2f6ab32b2565d89812c0f197d891c62df3ce`),
  registrada en `function_manifest.json` y `function_runtime_evidence.json` para
  las seis direcciones, con `render_function_manifest_summary.py` regenerado.
- `scripts/kofxi/transcribe_uni_observed_regs.py`,
  `scripts/kofxi/apply_r03_observed_optin_inventory.py`,
  `decomp/kofxi/src/uni_observed_dispatch_regs.c`,
  `recomp/devices/uni_manual.cpp`, `recomp/devices/uni_extra_abi.h`.
- Sesiones `artifacts/arcade-runs/r03-observed-optin-control-20261028-01/` y
  `artifacts/arcade-runs/r03-observed-optin-candidate-20261028-01/`.
