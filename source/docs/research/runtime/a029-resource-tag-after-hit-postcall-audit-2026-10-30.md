# R01 — captura post-retorno con tag tras impacto (30-oct-2026)

Se probó un escenario de combate con aproximación, impacto confirmado y tag
posterior para variar el estado del actor después de la ruta Oswald activa. Dos
replays completos de 220 frames dieron trazas idénticas y 46 retornos observados
de `0A2342→0A0B28` cada uno, con RAM+Ctx íntegros. Dieciocho retornos tenían
`object+1500 != 0`, pero sus `SP+24` carecen todos de los bits
`0x08000000`, `0x01000000` y `0x02000000`; en el único snapshot que consulta una
entrada de tabla, `table+220=0x120` pero el objeto no tiene `+1500` no nulo ni
bit 8 en `+1436`. No hubo llamadas desde ninguno de los cuatro callsites
pendientes ni desde las dos fronteras conocidas. El cambio de actor llegó al
muestreo, pero no ejercitó las guardas requeridas. Esto es evidencia diagnóstica
negativa acotada, no fixture, aceptación ni prueba de inalcanzabilidad.

## Identidad y receta

- Escenario versionado: [`f4-teams-tag-after-hit.toml`](../../../recomp/scenarios/f4-teams-tag-after-hit.toml), SHA-256
  `c7857ea2d13da3f07c963f5da10a536d922d3acf7015b2cb86a65682198fa0af`.
  P1 Ash/Oswald/Shen-Woo; P2 Oswald/Terry/Ryo; 220 frames. P1 avanza y conecta
  un golpe con `b` en el frame 75; envía `x+y` en 130, ya fuera del impacto, y
  `a` en 190 para revelar el personaje activo. No contiene `resource_controls`.
- Build ejecutado SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`;
  UNI `rom_samples/personajes/0006_0001.UNI` SHA-256
  `73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`.
- `KOFXI_C_FUNCS=none`. Se usaron los mismos filtros de captura post-retorno:
  targets `0A0A84,0A0B28,0A377A,0C6338`, cero snapshots de entrada, máximo 64
  snapshots de retorno y caller exacto `0A2342`. Los hooks son observacionales:
  no escriben RAM/registros guest ni reemplazan callees.
- Directorios locales ignorados por Git:
  `artifacts/versus/a029-resource-tag-after-hit-postcall-20261030-01/` y
  `artifacts/versus/a029-resource-tag-after-hit-postcall-recipe-check-20261030-01/`.
  La repetición se hizo con la misma receta y cambiando solo `--out` al segundo
  directorio.
- Cada replay completó con return code 0, `ready=true`, y terminó con
  `versus scenario ended`. Cada `uni-probe/events.ndjson` mide 121,115,221 bytes,
  SHA-256 `d05a0280171c8d4ef6ca2931e46aa4febf70ea60e406b01d15ce6082f63d90a8`;
  hay 49,596 eventos `guest_call`, 46 retornos `0A2342→0A0B28` y 46 pares
  RAM+Ctx completos (RAM 16 MiB, Ctx 296 B). Las trazas coinciden y los 138
  archivos JSON/RAM/Ctx asociados son byte-idénticos entre ambos runs.
- Receta PowerShell desde la raíz:

  ```powershell
  $env:KOFXI_C_FUNCS = 'none'
  $env:KOFXI_UNI_TRACE_CALLS = '8c0a0a84,8c0a0b28,8c0a377a,8c0c6338'
  $env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '0'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT = '64'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_CALLER = '0x8c0a2342'
  python scripts/run_recomp_versus.py --headless `
    --scenario recomp/scenarios/f4-teams-tag-after-hit.toml `
    --uni-probe rom_samples/personajes/0006_0001.UNI --uni-first 0 --uni-last 219 `
    --frames 220 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
    --out artifacts/versus/a029-resource-tag-after-hit-postcall-20261030-01
  ```

## Correlación y guardas

Los 46 JSON de retorno indican caller `0A2342`, target `0A0B28` y `post_sp`
igual al SP de Ctx; `SP+124=0` y `SP+132=SP+140` en todos. `SP+24` se
distribuye entre `0x6080060A` (15), `0x6080060B` (15), `0x6040060C` (15) y
`0x40000602` (1); ninguno activa `0x08000000`, `0x01000000` o `0x02000000`.
Dieciocho estados tienen `object+1500 != 0`; sus bytes `object+1436` son
`0x30` (ocho), `0xF4` (cinco), `0x50` (tres), `0xD8` (uno) y `0xD4` (uno).
Solo uno de esos bytes tiene bit 8, pero el correspondiente `SP+24` tampoco
tiene `0x01000000`. `table+220` vale cero en 45 estados y `0x120` en uno; este
último es frame 6230, con `SP+24=0x40000602`, `object+1436=0` y
`object+1500=0`.

Dos snapshots representativos, incluidos sus hashes completos, son:

| Frame/índice | `SP+24` | objeto | `object+1436` | `object+1500` | `table+220` | RAM SHA-256 | Ctx SHA-256 |
|---|---:|---:|---:|---:|---|---|---|
| 5471 / 16 | `6080060B` | `8C1964D4` | `D8` | `000000F0` | `00000000` | `3f873fc6be032b9ae04960dd3f75b7226dc3d82cfe7707194b450e45657cdbbb` | `6115ec8fb6dfd488b2f55c6a41c6342427442ec376f5792c6b6ed939835ec8ac` |
| 6230 / 45 | `40000602` | `8C198D24` | `00` | `00000000` | `00000120` | `1d892d2efe339b70bf1fbf58dbb8bb1401ae3cdbeb355388a12cc493392df6a4` | `a4993169c0271508e6d6b3255925dc107675b566d52fb36498baf01c67c75779` |

En 6230 se observaron en el NDJSON de combate P1 activo como `char_id=2`,
`point=2`; antes del tag era `char_id=0`, `point=0`. Es correlación temporal
con la secuencia del escenario, no una afirmación de que el snapshot de esa
frontera represente el actor intercambiado: el local guest `SP+24` y los campos
del objeto identifican los argumentos efectivos que se inspeccionaron.

## Conteos y límites

No hubo llamadas desde `0A23FE→0C6338`, `0A24C8→0C6338`,
`0A24EE→0A377A` ni `0A24F8→0C6338`; tampoco desde los vecinos ya observados
`0A2424→0A377A` y `0A242E→0C6338`. Las 46 capturas posteriores no producen
estado que satisfaga las guardas de esas rutas. No se usó el gate/diferencial,
no se normalizaron snapshots y no se modificaron RAM, callees ni gate. Este
resultado solo caracteriza el escenario de tag tras impacto; la ausencia de
llamadas no prueba inalcanzabilidad. Los cuatro fixtures siguen bloqueados, no
cambia el inventario por función y R01 permanece abierta.
