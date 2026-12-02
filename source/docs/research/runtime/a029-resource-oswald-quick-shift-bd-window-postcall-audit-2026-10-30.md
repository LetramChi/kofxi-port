# R01 — Quick Shift BD natural con Oswald activo (30-oct-2026)

Se ejecutó y repitió el Quick Shift natural con Oswald activo inicialmente,
manteniendo el medidor natural y cambiando la combinación de cambio a BD
(`x+y`) en el frame 1708. La transferencia selecciona el tercer miembro, Shen.
Ambos Versus completaron 2000 frames; los NDJSON de combate y UNI, y los 336
JSON/RAM/Ctx de las 112 capturas post-retorno, son byte-idénticos entre runs.
Los samples confirman la secuencia Quick Shift `94→85→83`, el impacto (P2
salud `112→104` en fight frame 1711; `→100` al final) y P1 pasa de
`char_id=1/point=1` a `char_id=2/point=2` en el frame 1711.

Las 112 capturas `0A2342→0A0B28` no llegan a satisfacer las guardas: ninguno de
los `SP+24` contiene `0x08000000`, `0x01000000` o `0x02000000`. En 40 retornos
`object+1500 != 0`, pero el único `table+220=0x120` tiene `object+1436=0` y
`object+1500=0`. No hubo llamadas desde los cuatro callsites pendientes ni las
dos fronteras conocidas. Esta variación natural cambia el botón y confirma
Quick Shift a Shen, pero no es fixture, aceptación ni prueba de
inalcanzabilidad.

## Identidad y reproducción

- Escenario versionado:
  [`a029-resource-oswald-quick-shift-bd-window-2000.toml`](../../../recomp/scenarios/a029-resource-oswald-quick-shift-bd-window-2000.toml), SHA-256
  `ab31575298808d95f21c8563831db71167e86c9beae1de77f39fe9abc79dd622`.
  P1 Ash/Oswald/Shen-Woo, orden BAC, líder slot 2; P2 Oswald/Terry/Ryo, ABC,
  líder slot 1. Conserva ventana, pasos previos y equipos de la receta medida;
  BD se pulsa en frame 1708 y la acción `a` de revelación en 1900. Sin
  controles de recursos, salud, reloj o estado guest.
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
  `artifacts/versus/a029-resource-oswald-quick-shift-bd-window-postcall-explore-20261030-01/`
  y
  `artifacts/versus/a029-resource-oswald-quick-shift-bd-window-postcall-replay-20261030-01/`.
  El NDJSON de combate mide 1,227,462 bytes, SHA-256
  `d723d2a892a917aaa4063d2211e1f5784c8a2fbca7bc9bd48be0af50bf577c8a`; el
  escenario nativo mide 163 bytes, SHA-256
  `a78a03d7632198708233e6e22295291cef4625b73a59d7b74fbb6acda8865979`. Ambos
  coinciden entre ejecuciones. El flash inicial también coincide: SHA-256
  `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.
- Cada `uni-probe/events.ndjson` mide 320,434,757 bytes, SHA-256
  `0bdea5bc6a61df4075f0f98055e8dcd288849518189f53471cc278b74193888e`.
  Contiene 335,879 `guest_call`, 112 retornos seleccionados y 112 pares RAM+Ctx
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
    --scenario recomp/scenarios/a029-resource-oswald-quick-shift-bd-window-2000.toml `
    --uni-probe rom_samples/personajes/0006_0001.UNI --uni-first 0 --uni-last 1999 `
    --frames 2000 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
    --out artifacts/versus/a029-resource-oswald-quick-shift-bd-window-postcall-replay-20261030-01
  ```

## Guardas post-retorno

En todos los 112 retornos, `SP+124=0` y `SP+132=SP+140`. `SP+24` toma
`0x6080060A` (37), `0x6080060B` (37), `0x6040060C` (37) y `0x40000602` (1), sin
ninguno de los tres bits de guarda. Los 40 objetos con `object+1500 != 0` tienen
`object+1436=0xF4` (27), `0x30` (8), `0x50` (2), `0xD4` (2) o `0xD8` (1).

`table+220` es cero en 111 retornos y `0x120` en uno. El único valor no nulo
corresponde al índice 102/frame guest 7767: `SP+24=0x40000602`, objeto
`0x8C198D24`, `object+1436=0`, `object+1500=0`. Sus hashes RAM/Ctx son
`8e36e6f9f49d668e01225fba8783abb44ac5933532303db66e5e10173040abc2` y
`39da9b6480608cd3e58aef133e19438bd63c0378515e8c5279255d15b6e39a0f`.

| Índice/frame guest | `SP+24` | objeto | `object+1436` | `object+1500` | `table+220` | RAM SHA-256 | Ctx SHA-256 |
|---|---:|---:|---:|---:|---:|---|---|
| 0 / 5053 | `6080060A` | `8C196C9C` | `30` | `00000000` | `00000000` | `9bb31f10a57372643b303e6dc36c19861ed5119cc38c23390732f0ebfa4d2dca` | `0c903644ea9db2c10c2de92c893ea47a14761abbbf042728dae14f41a29dca53` |
| 102 / 7767 | `40000602` | `8C198D24` | `00` | `00000000` | `00000120` | `8e36e6f9f49d668e01225fba8783abb44ac5933532303db66e5e10173040abc2` | `39da9b6480608cd3e58aef133e19438bd63c0378515e8c5279255d15b6e39a0f` |
| 104 / 7828 | `6080060B` | `8C1964D4` | `F4` | `000000FF` | `00000000` | `d69eb1e4b344a622f0b68616097730861bc7c2c0909ed11ffb43584c52bcea53` | `7dfb33385d7f926ffa0584f63904f39892bbc2101a57be02af1212cb187b53ea` |

## Resultado y límites

Conteo observado: cero llamadas desde `0A23FE→0C6338`, `0A24C8→0C6338`,
`0A24EE→0A377A`, `0A24F8→0C6338`, `0A2424→0A377A` y `0A242E→0C6338`. El
header del probe fija `read_limit=200000` y ambos streams terminan con
`truncated`; no se afirma cobertura exhaustiva de lecturas. El censo de calls y
las 112 capturas seleccionadas sí está completo para esta receta.

No se ejecutó gate/diferencial ni se alteró estado guest. Los cuatro fixtures
siguen bloqueados; no cambia inventario por función ni aceptación. La ausencia
en esta variación no demuestra inalcanzabilidad y R01 permanece abierta.
