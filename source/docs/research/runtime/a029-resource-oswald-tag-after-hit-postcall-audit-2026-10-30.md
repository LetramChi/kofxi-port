# R01 — tag tras impacto con Oswald como actor inicial (30-oct-2026)

Se repitió desde el escenario versionado la variación de tag-after-hit con
Oswald como líder/actor inicial de P1. El golpe con `b` conecta y reduce la
salud de P2 de 112 a 103; el muestreo posterior al tag registra P1 como
`char_id=2`, `point=2`. Los dos replays completaron 220 frames con trazas
instrumentadas byte-idénticas y 46 capturas RAM+Ctx post-retorno de
`0A2342→0A0B28` cada uno. En 18 retornos `object+1500 != 0`, pero ninguno de
los 46 `SP+24` tiene `0x08000000`, `0x01000000` o `0x02000000`. El único
`table+220=0x120` corresponde a un objeto con `+1436=0` y `+1500=0`. No hubo
llamadas en los cuatro callsites pendientes ni en las dos fronteras vecinas
conocidas. Esta variación sí confirma impacto y cambio de actor, pero no
produce estado guest que habilite las ramas; no es fixture, aceptación ni
prueba de inalcanzabilidad.

## Identidad y receta

- Escenario versionado: [`a029-resource-oswald-tag-after-hit-220.toml`](../../../recomp/scenarios/a029-resource-oswald-tag-after-hit-220.toml), SHA-256
  `f971b1a782b5128cdb8e6e175120ccc37bd3571d766028e36924d02661a036cb`.
  P1 Ash/Oswald/Shen-Woo, orden BAC, líder Oswald en slot 2; P2
  Oswald/Terry/Ryo, orden ABC. P1 camina, ataca con `b` en el frame 75, hace
  tag con `x+y` en el 130 y pulsa `a` en el 190 para revelar el actor activo.
  Capturas del escenario en frames 90 y 219. Sin controles de recursos.
- Build SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`;
  UNI `rom_samples/personajes/0006_0001.UNI` SHA-256
  `73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`.
- Se usó `KOFXI_C_FUNCS=none`; hooks observacionales para
  `0A0A84,0A0B28,0A377A,0C6338`, cero snapshots de entrada, hasta 64 snapshots
  de retorno y caller exacto `0A2342`. No escriben RAM/registros guest ni
  sustituyen callees.
- Primera ejecución y repetición, respectivamente, en los directorios locales
  ignorados por Git:
  `artifacts/versus/a029-resource-oswald-tag-after-hit-postcall-20261030-01/`
  y `artifacts/versus/a029-resource-oswald-tag-after-hit-recipe-check-20261030-01/`.
  Solo se cambió `--out` entre replays.
- Ambos completaron con return code 0, `ready=true` y 220 frames. Cada traza
  `uni-probe/events.ndjson` mide 220,631,609 bytes, SHA-256
  `d0fe58a25782d8fe12c55e51f8373a01015fd1bc7e21db14cefc619eaa8060b5`.
  Contiene 49,612 `guest_call`, 46 retornos del caller/target indicados y 46
  pares RAM+Ctx completos (RAM 16 MiB, Ctx 296 B). Las trazas y los 138
  archivos JSON/RAM/Ctx de las capturas son byte-idénticos entre ejecuciones.
- Receta PowerShell desde la raíz del repositorio:

  ```powershell
  $env:KOFXI_C_FUNCS = 'none'
  $env:KOFXI_UNI_TRACE_CALLS = '8c0a0a84,8c0a0b28,8c0a377a,8c0c6338'
  $env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '0'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT = '64'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_CALLER = '0x8c0a2342'
  python scripts/run_recomp_versus.py --headless `
    --scenario recomp/scenarios/a029-resource-oswald-tag-after-hit-220.toml `
    --uni-probe rom_samples/personajes/0006_0001.UNI --uni-first 0 --uni-last 219 `
    --frames 220 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
    --out artifacts/versus/a029-resource-oswald-tag-after-hit-postcall-20261030-01
  ```

## Evidencia post-retorno

En los 46 retornos, `SP+124=0` y `SP+132=SP+140`. `SP+24` aparece como
`0x6080060A` (15), `0x6080060B` (15), `0x6040060C` (15) y `0x40000602` (1);
ninguno activa las tres máscaras de guarda. Dieciocho estados tienen
`object+1500 != 0`. Entre estos, `object+1436` es `0x30` en ocho, `0xF4` en
cinco, `0x50` en tres, `0xD8` en uno y `0xD4` en uno. El único bit 8 presente
en `object+1436` sigue sin la guarda `0x01000000` en `SP+24`.

`table+220` es cero en 45 retornos y `0x120` en uno. La única entrada no nula
está en el retorno de frame 6230: `SP+24=0x40000602`, objeto `0x8C198D24`,
`object+1436=0`, `object+1500=0`. Como ejemplo del caso contrario, el retorno
de frame 5471 tiene objeto `0x8C1964D4`, `object+1436=0xD8`,
`object+1500=0xF0`, pero `SP+24=0x6080060B` y `table+220=0`.

| Frame/índice | `SP+24` | objeto | `object+1436` | `object+1500` | `table+220` | RAM SHA-256 | Ctx SHA-256 |
|---|---:|---:|---:|---:|---:|---|---|
| 5471 / 16 | `6080060B` | `8C1964D4` | `D8` | `000000F0` | `00000000` | `3f873fc6be032b9ae04960dd3f75b7226dc3d82cfe7707194b450e45657cdbbb` | `6115ec8fb6dfd488b2f55c6a41c6342427442ec376f5792c6b6ed939835ec8ac` |
| 6230 / 45 | `40000602` | `8C198D24` | `00` | `00000000` | `00000120` | `1d892d2efe339b70bf1fbf58dbb8bb1401ae3cdbeb355388a12cc493392df6a4` | `a4993169c0271508e6d6b3255925dc107675b566d52fb36498baf01c67c75779` |

El muestreo de combate corrobora el contexto: P1 empieza como
`char_id=1/point=1`; en fight frame 90 el rival tiene salud 103 tras recibir
el impacto; en fight frame 190 P1 ya aparece como `char_id=2/point=2` después
del tag. Esos observables del combate no reemplazan los argumentos guest
leídos de cada snapshot.

## Resultado y límites

Conteo observado: cero llamadas desde `0A23FE→0C6338`, `0A24C8→0C6338`,
`0A24EE→0A377A`, `0A24F8→0C6338`, `0A2424→0A377A` y `0A242E→0C6338`.
El encabezado del probe fija `read_limit=200000`; cada archivo termina con el
evento `truncated` de lecturas, así que **no** se usa esta traza para afirmar
cobertura exhaustiva de lecturas. El censo completo de `guest_call`/retornos y
las capturas filtradas post-retorno sí se conservaron; todos los 46 retornos
seleccionados tienen su RAM+Ctx completo.

No se ejecutó el gate/diferencial ni se alteraron memoria, callees o gate. Los
cuatro fixtures siguen bloqueados; no cambia el inventario por función, el
estado de aceptación ni R01, que permanece abierta. La ausencia de llamadas en
esta variación no demuestra inalcanzabilidad.
