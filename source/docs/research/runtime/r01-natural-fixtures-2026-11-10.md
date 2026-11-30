# R01 — intento de fixtures naturales y bloqueo de build (10-nov-2026)

**Alcance:** convertir la captura manual del 9-nov en fixtures RAM+`Ctx` en
los cuatro callsites resource-table. **Resultado: no se generaron.** La
grabación no se reproduce con el binario candidato actual y este entorno no
tiene toolchain para reconstruir el binario de la grabación. Se registra el
bloqueo, la evidencia negativa y lo que queda listo para cuando haya build.

## Qué se intentó

Se reutilizó la grabación versionada
`artifacts/arcade-runs/r01-manual-20261109-02` (24 000 frames, `session.json`
con SHA de binario `26b3ca…`, la misma que cita el informe de la captura
manual). Se lanzó el replay headless con el binario actual
(`e09c7b…`) y la sonda UNI, primero con filtros por callsite:

```sh
KOFXI_UNI_TRACE_CALLS=8c0c6338 \
KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT=1 \
KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER=0x8c0a23fe \
KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT=1 \
KOFXI_UNI_TRACE_CALL_RETURN_CALLER=0x8c0a23fe \
KOFXI_UNI_TRACE_CALL_RETURN_METADATA_ONLY=1 \
KOFXI_UNI_TRACE_CALL_RETURN_FRAME_ANCHOR=0x8C00EE00 \
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/r01-manual-20261109-02 \
  --headless --no-audio --allow-binary-mismatch \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-calls-only --uni-first 0 --uni-last 23999
```

Se repitió para `0A24C8`, `0A24F8` (target `0C6338`) y `0A24EE` (target
`0A377A`). Después se hizo un diagnóstico sin filtros de caller, con
`KOFXI_UNI_TRACE_CALLS=8c0a2060,8c0c6338,8c0a377a`, para ver si la ruta se
alcanzaba en algún frame.

## Resultado

- Los cuatro replays terminaron `complete` con 24 000 frames, pero **no
  produjeron ni un solo `call-*`**: no hubo llamadas a `0C6338`/`0A377A`
  desde esos callers.
- El diagnóstico completo tampoco registró **ninguna** llamada a `0A2060`,
  `0C6338` ni `0A377A`. La traza de la sonda quedó sólo con la cabecera.
- En los 24 000 frames, `scene` se mantuvo en **0** y `sel_phase`/`order_phase`
  en 0: el replay aplica los inputs (se ven los `input_p1` del CSV) pero no
  entra en una escena de selección/combate.
- `KOFXI_C_FUNCS=none` tampoco cambia el resultado; no es un override C el que
  desvía el flujo.

Evidencia resumida (versionada):
[`r01-natural-fixtures-blocker-2026-11-10.json`](r01-natural-fixtures-blocker-2026-11-10.json).
El `session.json` del diagnóstico completo está en
`artifacts/r01-natural-fixtures-2026-11-10/diag-full/session.json` (ignorado
por git; el JSON versionado conserva hashes y conteos).

## Por qué

La grabación se hizo en macOS con el binario `26b3ca…` (commit `2c447f1`). El
binario actual es `e09c7b…` y tiene 48 commits de diferencia; aunque los
cambios recientes son en su mayoría documentación y overrides opt-in, el
replay **no es equivalente de estado** con el binario actual. El propio
informe de la captura manual ya exigía el binario de la grabación; usar el
candidato con `--allow-binary-mismatch` sólo vale para comparar una candidata,
no para sembrar fixtures de referencia.

### Se descartó que fuera falta de toolchain

El entorno no tiene `cmake`/`make`/`g++` nativos, pero **sí tiene Docker**
(`kof02um-build:bookworm`, gcc 12.2/cmake 3.25). Se reconstruyó el commit
`2c447f1` en un worktree:

```sh
docker run --rm -v "$PWD":/work -w /work/recomp kof02um-build:bookworm \
  bash -lc 'cmake --preset linux-x86_64-release && \
            cmake --build --preset linux-x86_64-release --target kofxi_boot --parallel 8'
```

El binario Linux resultante (`bcb138f…`) ejecuta el replay, pero **tampoco
entra en escena**: 12 000 frames con `scene=0`, `sel_phase=0` y 0 llamadas a
`0A2060`/`0C6338`/`0A377A`. Se probaron además:

- inyectar monedas en el CSV de replay (bit 11, `coin_pulses=4`);
- desplazar los inputs +50, +100, +200, +400 y +800 frames.

Ninguna variante salió de `scene=0`. Por tanto el bloqueo **no es de
compilación**: la grabación manual está atada al run de macOS (menú,
selección y timing de esos inputs) y el mismo código compilado en Linux no
reproduce ese estado. El binario macOS `aarch64` no se puede ejecutar en este
Linux/Docker (necesita Darwin, no sólo la CPU).

La conclusión práctica era ejecutar el replay en el Mac o grabar de nuevo.
El script `scripts/kofxi/capture_r01_natural_fixtures.sh` automatiza la
primera opción; los fixtures son RAM+Ctx crudos y se pueden validar aquí
aunque se generen en macOS.

### Captura en el Mac (10-nov): `build/recomp-macos` sí reproduce la ruta

El `find` del Mac no encontró el `26b3ca…` original, pero sí tres builds
posteriores. Se probaron con `scripts/kofxi/r01-mac-capture.sh` (un callsite,
12 000 frames): **`build/recomp-macos/games/kofxi/kofxi_boot`** (SHA
`f76979d9…`) produjo `call-*.ram` en `a23fe`. Con ese binario se corrió la
captura completa de 24 000 frames y los cuatro callsites dieron snapshot:

```text
a23fe  0x8c0a23fe -> 0x8c0c6338  OK
a24c8  0x8c0a24c8 -> 0x8c0c6338  OK
a24f8  0x8c0a24f8 -> 0x8c0c6338  OK
a24ee  0x8c0a24ee -> 0x8c0a377a  OK
```

Los fixtures quedaron en `artifacts/r01-fixtures-2026-11-10/<site>/uni-probe/`
en el Mac, pendientes de empaquetar con
`scripts/kofxi/r01-pack-fixtures.sh` y subir. **Su procedencia es
`f76979d9…`, no `26b3ca…`**: el binario exacto de la grabación ya no está en
ese equipo, así que la validación debe registrar el SHA del build que produjo
los fixtures y no atribuirlos al original. Esto sigue siendo una captura
natural de un build macOS que reproduce la ruta, no una aceptación
independiente ni el cierre de R01.

## Contraste C vs original (10-nov)

Los cuatro fixtures se validaron con
`scripts/kofxi/validate_r01_natural_fixtures.py`:
**4/4 PASS**. Frames y callers coinciden con la tabla del 9-nov, y las guardas
leídas del RAM de retorno en el ancla `0x8C00EE00` son exactamente las mismas:

| Sitio | Frame | `SP+24` | `0x08000000` | `0x02000000` | `SP+1500` |
|---|---:|---|---|---|---|
| `0A23FE → 0C6338` | 7939 | `0x48000109` | sí | no | `0x8C191A20` |
| `0A24C8 → 0C6338` | 7699 | `0x4200030F` | no | sí | `0x8C1917B0` |
| `0A24F8 → 0C6338` | 10289 | `0x42000103` | no | sí | `0` |
| `0A24EE → 0A377A` | 10289 | `0x42000103` | no | sí | `0` |

Resultado en JSON:
[`r01-fixtures-2026-11-10.json`](r01-fixtures-2026-11-10.json).

### `0C6338`: diferencial natural

Se añadió el modo `--natural <ctx.bin>` a
`recomp/tools/verify_uni_a029_0c6338_regs.cpp`. Con el RAM+Ctx exactos de la
entrada, compara el cuerpo C `uni_a029_0c6338_regs` contra la transcripción
emitida del original:

- **Ctx completo, RAM de 16 MiB, 160 accesos ordenados y las llamadas
  registradas iguales** en los tres sitios (`a23fe`, `a24c8`, `a24f8`).
- Salida: `NATURAL_0C6338 ctx=1 ram=1 accesses=1 calls=1`, 160/160 accesos.
- JSON: [`r01-0c6338-natural-2026-11-10.json`](r01-0c6338-natural-2026-11-10.json).
- Receta: `scripts/kofxi/verify_r01_0c6338_natural.py <fixtures> --verifier
  build/recomp-docker/kofxi_verify_uni_a029_0c6338_regs`.

El modo natural **desactiva la entrega de IRQ** (`next_event = ~0`) para
comparar el mismo flujo de instrucciones. La continuación del 10-nov añadió un
caso separado con TMU0 armado, handler `RTE` y testigos `r8/FR2`; pasa 3/3 en
los tres sitios con `FPSCR=0x00040000` y entrega en el poll de entrada o en el
de `0C6200`. Detalle:
[informe IRQ](r01-0c6338-irq-2026-11-10.md). Los registros volátiles en una
partida real, la reanudación interna y el replay completo siguen abiertos.

### `0A377A`: del contrato de resultado al diferencial instrucción a instrucción

`0A377A` es un helper de una sola lectura de tabla:
`u32[0x8C27CC0C + bank*504 + slot*4]`. El fixture tiene descriptor `0x205`
(bank 1, slot 0), dirección `0x8C27CE04`, y el cuerpo C devuelve
`0x8C190DF0`, exactamente el `post_r[0]` registrado por el original. JSON
original: [`r01-0a377a-natural-2026-11-10.json`](r01-0a377a-natural-2026-11-10.json).

El 10-nov se sustituyó ese contrato de resultado por el diferencial completo:
`verify_uni_parent_context --natural <ram> <ctx>` ejecuta el `inc` emitido y
el adaptador C sobre el fixture natural y compara Ctx completo, 16 MiB de RAM
y 8 accesos ordenados (pila privada incluida), con coste 24 y 4 controles
negativos. Pasa. Detalle y límites:
[informe instrucción a instrucción](r01-0a377a-instruction-2026-11-10.md),
JSON [`r01-0a377a-instruction-2026-11-10.json`](r01-0a377a-instruction-2026-11-10.json).

### Lo que este contraste NO cierra

- Es una sesión, un build (`f76979d9…`) y un equipo; no demuestra todas las
  ramas ni todos los personajes.
- El caso IRQ/`FPSCR!=0` se midió para `0C6338` (3/3), no para los diez
  callees de `0C3B34`; los registros volátiles en una partida real siguen
  abiertos.
- No se re-ejecutó el replay completo con los overrides C activos; el
  diferencial es sobre las cuatro entradas, no sobre toda la sesión.
- `0A377A` ya tiene diferencial de accesos, pero sigue siendo opt-in y sin
  activación en partida.
- R01 sigue abierto: faltan las ramas no cubiertas, la composición transitiva
  y la aceptación natural/runtime.

## Lo que queda listo

- `scripts/kofxi/validate_r01_natural_fixtures.py` valida los cuatro fixtures:
  `session.json` completo, UNI/ROM, un snapshot de entrada y uno de retorno,
  RAM de 16 MiB, bytes de entrada contra ROM y guardas del retorno. Pasó 4/4.
- `scripts/kofxi/verify_r01_0c6338_natural.py` corre el diferencial natural
  `0C6338` sin IRQ y los casos `--natural-irq` (deltas 0 y 1) con el verificador
  en Docker, y escribe el JSON. Pasó 3/3 + 6/6.
- `scripts/kofxi/verify_r01_0a377a_natural.py` corre el diferencial instrucción
  a instrucción de `0A377A` (Ctx, RAM y accesos) sobre el fixture natural.
  Pasó.
- `scripts/kofxi/capture_r01_natural_fixtures.sh` y
  `scripts/kofxi/r01-mac-capture.sh` capturan los fixtures en el Mac cuando
  exista un build que reproduzca la grabación.
- `scripts/kofxi/r01-pack-fixtures.sh` empaqueta solo los `call-*`/`return-*`
  y `session.json`, sin keyframes.

## Límites

- El binario exacto de la grabación (`26b3ca…`) ya no está en el Mac. La
  captura usó `build/recomp-macos` (`f76979d9…`), que reproduce la ruta pero
  no es el binario original; la procedencia queda registrada.
- El build Linux de `2c447f1` en Docker no reproduce la grabación (scene=0);
  la captura válida es la del Mac.
- El caso IRQ natural de `0C6338` ya se midió (3/3 con `FPSCR=0x00040000`); no
  cubre los callees de `0C3B34`, la reanudación interna ni los registros
  volátiles en una partida. `0A377A` no tiene caso IRQ.
- Es una sesión, un build y un equipo; no cubre todas las ramas, personajes
  ni la partida completa.
- Los fixtures de 16 MiB no se versionan; el JSON versionado sólo guarda
  hashes y metadatos.
- Esto **no cierra R01** ni retira puentes; retira el bloqueo de captura y
  deja abierto el cierre transitivo, IRQ y la aceptación natural/runtime.
