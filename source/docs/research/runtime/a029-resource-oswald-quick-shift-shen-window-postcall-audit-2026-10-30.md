# R01 — Quick Shift natural Oswald→Shen (30-oct-2026)

Se ejecutó y repitió una variación natural del Quick Shift con Oswald activo
inicialmente y orden P1 `BCA`, de modo que la combinación AC hace entrar a Shen
en vez de Ash. Ambos Versus completaron 2000 frames; los eventos de combate y
UNI, y los 336 JSON/RAM/Ctx correspondientes a 112 capturas post-retorno, son
byte-idénticos entre runs. Los samples confirman el impacto (P2 salud
`112→104` en fight frame 1711 y `→100` al final) y la transferencia durante
Quick Shift: P1 pasa de `char_id=1/point=1` a `char_id=2/point=2` en fight frame
1714, después de la transición de acción `94→85→83`.

Las 112 capturas `0A2342→0A0B28` incluyen retornos posteriores al cambio de
actor. En 40 `object+1500 != 0`, pero ninguno de los `SP+24` tiene
`0x08000000`, `0x01000000` o `0x02000000`. El único `table+220=0x120` tiene
`object+1436=0` y `object+1500=0`. No hubo llamadas desde los cuatro callsites
pendientes ni las dos fronteras conocidas. La variación cambia el compañero
que entra, pero no produce estado guest que habilite las ramas; no es fixture,
aceptación ni prueba de inalcanzabilidad.

## Identidad y reproducción

- Escenario versionado:
  [`a029-resource-oswald-quick-shift-shen-window-2000.toml`](../../../recomp/scenarios/a029-resource-oswald-quick-shift-shen-window-2000.toml), SHA-256
  `06d09330d8fac8995a9f812044b1922bf7f7524f52e18616cf1431d2142048b9`.
  Basado en `f4-teams-quick-shift-window.toml`; mismos equipos, duración,
  acciones, medidor natural y rival. Solo cambia P1 a orden `BCA`, líder slot 2
  (Oswald). P2 permanece `ABC`, líder slot 1. Sin controles de recursos, salud,
  reloj ni estado guest.
- Build SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`; UNI
  `rom_samples/personajes/0006_0001.UNI` SHA-256
  `73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`.
- Instrumentación: `KOFXI_C_FUNCS=none`; targets
  `8c0a0a84,8c0a0b28,8c0a377a,8c0c6338`; cero snapshots de entrada, hasta 128
  snapshots post-retorno y caller exacto `0x8c0a2342`. No se escriben RAM ni
  registros guest, no hay stubs ni sustitución de callees.
- Dos ejecuciones completas (`status=complete`, `returncode=0`, `ready=true`),
  en directorios locales ignorados por Git:
  `artifacts/versus/a029-resource-oswald-quick-shift-shen-window-postcall-explore-20261030-01/`
  y
  `artifacts/versus/a029-resource-oswald-quick-shift-shen-window-postcall-replay-20261030-01/`.
  El NDJSON de combate mide 1,227,455 bytes, SHA-256
  `58b67960f9086f9b1a7df156dcc241147acca03c9c74d1be344309fe7bdc830e`; el
  escenario nativo mide 160 bytes, SHA-256
  `c1fa1e7d4b332007e90e770cae190db3060f9d9990d06797d9a7a85a126d989d`. Ambos
  coinciden entre runs. El flash inicial también coincide: SHA-256
  `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.
- Cada `uni-probe/events.ndjson` mide 320,409,610 bytes, SHA-256
  `c2cccb9dfca1189199b7023364abb2a1be36316484dcfd3cd2841372f03800df`.
  Contiene 335,811 `guest_call`, 112 retornos seleccionados y 112 pares RAM+Ctx
  completos (RAM 16 MiB, Ctx 296 B). Los 336 archivos JSON/RAM/Ctx son
  byte-idénticos entre ejecuciones. Probe origin frame 6030; rango relativo
  0..1999, observaciones hasta guest frame 8029.
- Receta PowerShell desde la raíz:

  ```powershell
  $env:KOFXI_C_FUNCS = 'none'
  $env:KOFXI_UNI_TRACE_CALLS = '8c0a0a84,8c0a0b28,8c0a377a,8c0c6338'
  $env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '0'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT = '128'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_CALLER = '0x8c0a2342'
  python scripts/run_recomp_versus.py --headless `
    --scenario recomp/scenarios/a029-resource-oswald-quick-shift-shen-window-2000.toml `
    --uni-probe rom_samples/personajes/0006_0001.UNI --uni-first 0 --uni-last 1999 `
    --frames 2000 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
    --out artifacts/versus/a029-resource-oswald-quick-shift-shen-window-postcall-replay-20261030-01
  ```

## Guardas post-retorno

En los 112 retornos, `SP+124=0` y `SP+132=SP+140`. `SP+24` toma
`0x6080060A` (37), `0x6080060B` (37), `0x6040060C` (37) y `0x40000602` (1);
ninguno contiene alguno de los tres bits de guarda. Los 40 objetos con
`object+1500 != 0` tienen `object+1436=0xF4` (27), `0x30` (8), `0x50` (2),
`0xD4` (2) o `0xD8` (1).

`table+220` es cero en 111 retornos y `0x120` en uno. El único valor no nulo
corresponde al índice 102/frame guest 7769: `SP+24=0x40000602`, objeto
`0x8C198D24`, `object+1436=0`, `object+1500=0`. Los hashes RAM/Ctx son
`497ae5942cddd37979ea67ba838dc68ed308016eaf44f3d5a81af61aa19f4937` y
`28b571d963495e4aa12799fcc37a2f07a676e93f619a248bed51f26baffe0e4c`.

| Índice/frame guest | `SP+24` | objeto | `object+1436` | `object+1500` | `table+220` | RAM SHA-256 | Ctx SHA-256 |
|---|---:|---:|---:|---:|---:|---|---|
| 0 / 5053 | `6080060A` | `8C196C9C` | `30` | `00000000` | `00000000` | `9bb31f10a57372643b303e6dc36c19861ed5119cc38c23390732f0ebfa4d2dca` | `0c903644ea9db2c10c2de92c893ea47a14761abbbf042728dae14f41a29dca53` |
| 102 / 7769 | `40000602` | `8C198D24` | `00` | `00000000` | `00000120` | `497ae5942cddd37979ea67ba838dc68ed308016eaf44f3d5a81af61aa19f4937` | `28b571d963495e4aa12799fcc37a2f07a676e93f619a248bed51f26baffe0e4c` |
| 104 / 7828 | `6080060B` | `8C1964D4` | `F4` | `000000FF` | `00000000` | `e7710bafae1303b653c736f82b873b09200a53ccdaeabd9098fc40394c8ab437` | `940045ec68c75763021f01f8c3745848166011c61ee490e4455a20b79e3c07aa` |

## Resultado y límites

Conteo observado: cero llamadas desde `0A23FE→0C6338`, `0A24C8→0C6338`,
`0A24EE→0A377A`, `0A24F8→0C6338`, `0A2424→0A377A` y `0A242E→0C6338`. El
header del probe fija `read_limit=200000` y ambos streams terminan con
`truncated`; por tanto, no se afirma cobertura exhaustiva de lecturas. El censo
de calls y las 112 capturas seleccionadas sí está completo para esta receta.

No se ejecutó gate/diferencial ni se alteró estado guest. Los cuatro fixtures
siguen bloqueados; no cambia inventario por función ni aceptación. La ausencia
en esta variación no demuestra inalcanzabilidad y R01 permanece abierta.
