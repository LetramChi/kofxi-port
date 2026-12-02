# R01 — Quick Shift natural con Oswald activo inicial (30-oct-2026)

Se repitió dos veces el escenario natural de ventana Quick Shift con Oswald como
actor inicial de P1 y la cancelación medida durante un ataque conectado. Ambos
Versus completaron 2000 frames; tanto el NDJSON de combate como el stream
instrumentado UNI y los 336 archivos JSON/RAM/Ctx de las 112 capturas
post-retorno son byte-idénticos. El muestreo confirma el impacto (P2 salud
`112→104` en el frame 1712, y `→100` al final) y la transición Quick Shift de
P1: action `94→85→83`, con cambio de `char_id=1/point=1` a `char_id=0/point=0`
en el frame 1714.

Las 112 capturas `0A2342→0A0B28` incluyen 10 retornos posteriores al cambio de
actor. En 40 `object+1500 != 0`, pero ninguno de los 112 valores `SP+24` contiene
`0x08000000`, `0x01000000` o `0x02000000`. El único `table+220=0x100` tiene
`object+1436=0` y `object+1500=0`. No se observaron llamadas a los cuatro
callsites pendientes ni a las dos fronteras conocidas. Esta variación confirma
impacto y Quick Shift natural, pero no produce estado que habilite las ramas;
no es fixture, aceptación ni prueba de inalcanzabilidad.

## Identidad y reproducción

- Escenario versionado:
  [`a029-resource-oswald-quick-shift-window-2000.toml`](../../../recomp/scenarios/a029-resource-oswald-quick-shift-window-2000.toml), SHA-256
  `4d59a91475a4a3fc92725360b77f4b49972d127a14e23bf6f6149759e1220645`.
  Es el escenario natural aceptado `f4-teams-quick-shift-window.toml` con los
  mismos equipos, duración e inputs; solo cambia el orden/líder de P1 a `BAC`,
  líder slot 2 (Oswald activo al inicio). P2 mantiene `ABC`, líder slot 1. No
  hay controles de recursos, salud, reloj ni estado guest.
- Build SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`; UNI
  `rom_samples/personajes/0006_0001.UNI` SHA-256
  `73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`.
- Instrumentación: `KOFXI_C_FUNCS=none`; targets
  `8c0a0a84,8c0a0b28,8c0a377a,8c0c6338`; cero snapshots de entrada, hasta 128
  snapshots post-retorno y caller exacto `0x8c0a2342`. Sin stubs, escritura de
  RAM/registros guest ni sustitución de callees.
- Dos replays completos, en directorios locales ignorados por Git:
  `artifacts/versus/a029-resource-oswald-quick-shift-natural-postcall-all-explore-20261030-01/`
  y
  `artifacts/versus/a029-resource-oswald-quick-shift-window-postcall-replay2-20261030-01/`.
  En ambos `status=complete`, `returncode=0`, `ready=true`, 2000 frames. El
  escenario nativo mide 160 bytes (SHA-256
  `ec10619824b5b358e1da2ab6266509e4fb16ff439c5d026b9ad476d269528f7f`), y los
  eventos de combate 1,227,457 bytes (SHA-256
  `4d78d34459136df4d02c98d3ca2466d063c9c693fc9c59393585ee4d4cd40d0e`), ambos
  idénticos entre runs. El flash inicial también coincide, SHA-256
  `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.
- Cada stream `uni-probe/events.ndjson` mide 320,395,185 bytes y tiene SHA-256
  `9648593ff0a7c1ac67f6e5d9346ba91e0c12dbb786a25b3d9ffae479f3760ead`.
  Contiene 335,797 `guest_call`, 112 retornos seleccionados y exactamente 112
  pares RAM+Ctx completos (16 MiB y 296 bytes). Los 336 JSON/RAM/Ctx son
  byte-idénticos entre ejecuciones. El origen de captura es frame 6030; el
  intervalo relativo de probe es 0..1999 y sus eventos llegan al frame guest
  8029.
- Receta PowerShell desde la raíz del repositorio:

  ```powershell
  $env:KOFXI_C_FUNCS = 'none'
  $env:KOFXI_UNI_TRACE_CALLS = '8c0a0a84,8c0a0b28,8c0a377a,8c0c6338'
  $env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '0'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT = '128'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_CALLER = '0x8c0a2342'
  python scripts/run_recomp_versus.py --headless `
    --scenario recomp/scenarios/a029-resource-oswald-quick-shift-window-2000.toml `
    --uni-probe rom_samples/personajes/0006_0001.UNI --uni-first 0 --uni-last 1999 `
    --frames 2000 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
    --out artifacts/versus/a029-resource-oswald-quick-shift-window-postcall-replay2-20261030-01
  ```

Un primer intento con la misma receta terminó durante la selección, con código
4, `ready=null` y sin `report.txt` ni eventos UNI; no se atribuye una causa y no
se considera replay. La repetición indicada arriba completó correctamente y es
la que se usa para la comparación byte a byte.

## Estado guest post-retorno

En los 112 retornos, `SP+124=0` y `SP+132=SP+140`. `SP+24` aparece como
`0x6080060A` (37), `0x6080060B` (37), `0x6040060C` (37) y `0x40000602` (1); en
ninguno está activo alguno de los tres bits de guarda. Cuarenta objetos tienen
`object+1500 != 0`: su byte `object+1436` es `0xF4` en 27, `0x30` en 8, `0x50`
en 2, `0xD4` en 2 y `0xD8` en 1.

`table+220` es cero en 111 retornos y `0x100` en uno. El outlier es el índice
102/frame guest 7769: `SP+24=0x40000602`, objeto `0x8C19711C`,
`object+1436=0`, `object+1500=0`. Sus hashes RAM/Ctx son respectivamente
`e1c0f95f215327311b7f66e85e778dad4bb25a957efe829e206956dd472270d1` y
`68f446eccc834993432ffc110b2843b0803889570fdede9b21e8f2be5f868b1c`.

| Índice/frame guest | `SP+24` | objeto | `object+1436` | `object+1500` | `table+220` | RAM SHA-256 | Ctx SHA-256 |
|---|---:|---:|---:|---:|---:|---|---|
| 0 / 5053 | `6080060A` | `8C196C9C` | `30` | `00000000` | `00000000` | `9bb31f10a57372643b303e6dc36c19861ed5119cc38c23390732f0ebfa4d2dca` | `0c903644ea9db2c10c2de92c893ea47a14761abbbf042728dae14f41a29dca53` |
| 102 / 7769 | `40000602` | `8C19711C` | `00` | `00000000` | `00000100` | `e1c0f95f215327311b7f66e85e778dad4bb25a957efe829e206956dd472270d1` | `68f446eccc834993432ffc110b2843b0803889570fdede9b21e8f2be5f868b1c` |
| 104 / 7828 | `6080060B` | `8C1964D4` | `F4` | `000000FF` | `00000000` | `e7710bafae1303b653c736f82b873b09200a53ccdaeabd9098fc40394c8ab437` | `940045ec68c75763021f01f8c3745848166011c61ee490e4455a20b79e3c07aa` |

Los samples de combate de ambos runs coinciden en frames 0, 1700, 1710, 1712,
1714, 1900 y 1999. En 1712 P2 registra el daño y la cancelación está en acción
85; en 1714 P1 queda como `char_id=0/point=0`, confirmando que el cambio ocurrió
durante Quick Shift, no por el tag ordinario.

## Resultado y límites

Conteo observado: cero llamadas desde `0A23FE→0C6338`, `0A24C8→0C6338`,
`0A24EE→0A377A`, `0A24F8→0C6338`, `0A2424→0A377A` y `0A242E→0C6338`. El header
del probe fija `read_limit=200000`; cada stream termina con `truncated`, así
que **no** se afirma cobertura exhaustiva de lecturas. El censo de calls y las
112 capturas seleccionadas sí están completos para esta receta.

No se ejecutó gate/diferencial ni se alteraron RAM, callees o estado guest. Los
cuatro fixtures siguen bloqueados; no cambia el inventario por función ni la
aceptación. La ausencia de llamadas en esta variación no demuestra
inalcanzabilidad y R01 permanece abierta.
