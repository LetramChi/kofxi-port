# R01 — Shen Woo con secuencias largas: captura de las rutas resource-table conocidas (29-oct-2026)

La secuencia de combate larga de Shen Woo produjo, en una única ejecución
natural y con callees originales, snapshots RAM+Ctx en los dos callsites ya
conocidos: `0A2424→0A377A` y `0A242E→0C6338`. La pareja es del mismo frame y
conserva los ciclos previstos (+190 y +219 desde la entrada raíz a `0A2060`).
En el estado capturado, el valor guest `SP+132+1500` es cero, lo cual explica
por qué se toma la alternativa `0A2424` de campo cero. Es evidencia nueva sobre
una ruta ya observada; no alcanza los cuatro callsites pendientes y no crea un
fixture para ellos. R01 sigue abierta.

## Identidad y reproducción

- Receta existente: [`recomp/scenarios/shen-double-motions.toml`](../../../recomp/scenarios/shen-double-motions.toml), SHA-256
  `57d3f3185af1f6f4cc662a13b304e4ea079a61c075d2076ea1f521245613639c`.
  P1 Shen Woo/Ash/Oswald, orden ABC y líder slot 1; P2 Adelheid/Terry/Ryo.
  La secuencia usa 2316 frames e inputs digitales ordinarios; no tiene
  `resource_controls`.
- UNI `rom_samples/personajes/0008_0002.UNI`, SHA-256
  `58c536febe05be1584c65208d9e520b9369109bd3e51ebfd639ae5082705dfac`.
- Run: `artifacts/versus/a029-resource-shen-double-motions-20261029-01/`;
  `complete`, return code 0, 2316 frames. `KOFXI_C_FUNCS=none`; binario SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`;
  commit del proyecto ejecutado `bd05d2efc4522b6658680cc2801630f699784029`.
- `uni-probe/events.ndjson`: 343,582 eventos `guest_call`, 322,830,458 bytes,
  SHA-256 `86fbe3e63f14029a2aa478c692e66f6800f733deeee4319eed1e7894f4b40906`.
  La repetición desde la receta guardada en
  `artifacts/versus/a029-resource-shen-double-motions-recipe-check-20261029-01/`
  completó también 2316 frames; el NDJSON tiene los mismos bytes y hash.
- Sonda: targets `0A2060,0A377A,0C6338`, límite 32 snapshots, filtro
  `r5!=0`, caller filter
  `0x8C0825B6,0x8C0A11CA,0x8C0A23FE,0x8C0A2424,0x8C0A242E,0x8C0A24C8,0x8C0A24EE,0x8C0A24F8`.

Comando PowerShell:

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a2060,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '32'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO = '1'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0825b6,0x8c0a11ca,0x8c0a23fe,0x8c0a2424,0x8c0a242e,0x8c0a24c8,0x8c0a24ee,0x8c0a24f8'
python scripts/run_recomp_versus.py --headless `
  --scenario recomp/scenarios/shen-double-motions.toml `
  --uni-probe rom_samples/personajes/0008_0002.UNI --uni-first 0 --uni-last 2315 `
  --frames 2316 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --out artifacts/versus/a029-resource-shen-double-motions-20261029-01
```

## Eventos y correlación en frame 7998

En los 2315 samples del objeto P1, `char_selector=2` (Shen Woo) en todas las
observaciones; el sample de frame 7998 muestra `actionID=216` y posición
`x_raw=1287`. Dentro de esa misma ejecución:

| Frame | Caller → target | Ciclos | `r4` | `r5` | `SP` | Snapshot |
|---:|---|---:|---:|---:|---:|---|
| 7998 | `0A0825B6 → 0A2060` | 26686297304 | `0x08000128` | `0x8C19711C` | `0x8C00EE9C` | no guardado por el límite de 32 snapshots raíz |
| 7998 | `0A2424 → 0A377A` | 26686297494 | `0x00000100` | `0x8C19711C` | `0x8C00EDF8` | `call-8c0a377a-8c0a2424-0.ram/.cpu.bin` |
| 7998 | `0A242E → 0C6338` | 26686297523 | `0x00001104` | `0x8C19711C` | `0x8C00EDF4` | `call-8c0c6338-8c0a242e-0.ram/.cpu.bin` |

La relación de ciclos en la misma traza es exactamente 190 y 219 desde la
entrada raíz. Los JSON, Ctx de 296 bytes y RAM de 16,777,216 bytes de ambas
capturas coinciden en frame/caller/target; sus hashes son:

| Caller | RAM SHA-256 | Ctx SHA-256 |
|---|---|---|
| `0A2424 → 0A377A` | `2497d27286dad538960063b41418b2ea200aab782b89f6fadae0148053436773` | `446918b6eeabfa6c21e326fcbee870dcbf4c297d3a8f84bdbf4910d92557d150` |
| `0A242E → 0C6338` | `f5df0f48c18b2de2f1ea2d8a6101856c65506992722e277dbfa8fe62ace4309a` | `2b710c3dde54b5bfc774f8ed4159352b98a6e1daaba4372ea3cd89750d4b296c` |

Ambas capturas corresponden al mismo frame-base guest `SP=0x8C00EE00`: el
primer contexto está en el callsite `0A2424` con SP ocho bytes más bajo por los
dos argumentos ya apilados; el segundo está en `0A242E` con SP doce bytes más
bajo, después de apilar además el retorno de `0A377A`. Se verifica directamente
en sus RAM:

| Lectura guest | Valor |
|---|---:|
| `SP+24` | `0x08000128` |
| `SP+124` | `0x00000000` |
| `SP+132` | `0x8C19711C` |
| `SP+140` | `0x8C19711C` |
| `SP+144` | `0x00000128` |
| `SP+148` | `0x8C0825BA` |
| `u8(*(SP+132)+1436)` | `0x1A` |
| `u32(*(SP+132)+1444)` | `0x00000128` |
| `u32(*(SP+132)+1500)` | `0x00000000` |
| `u32(*(SP+140)+220)` | `0x00000100` |

El word `SP+24` contiene el bit `0x08000000`, `SP+124` es cero y el puntero en
`SP+132` es válido para estas lecturas. El valor de +1500 es cero, así que el
flujo emitido bifurca desde `0A23DA` a `0A2408`, carga `table+220=0x100` y llama
a `0A377A` en `0A2424`; su retorno se apila antes de llamar a `0C6338` en
`0A242E`. El byte +1436 y la rama posterior de `0A2464/0A2488` no son
determinantes en esta ruta, porque `0x08000000` está activo. Esta es evidencia
de los predicados de esta captura concreta, no de todos los casos de las
funciones.

## Sitios faltantes y límites

Conteos correlacionados por caller/target en la traza completa:

| Caller → target | Llamadas |
|---|---:|
| `0A0825B6 → 0A2060` | 58 |
| `0A11CA → 0A2060` | 0 |
| `0A23FE → 0C6338` | 0 |
| `0A2424 → 0A377A` | 1 |
| `0A242E → 0C6338` | 1 |
| `0A24C8 → 0C6338` | 0 |
| `0A24EE → 0A377A` | 0 |
| `0A24F8 → 0C6338` | 0 |

Hay 32 snapshots raíz adicionales de `0A0825B6→0A2060`; no constituyen
entradas a los cuatro sitios pendientes. El verificador estricto rechazó el
primer snapshot raíz con `FAIL captured dispatcher-entry ABI/state is not a
recognized unmodified fixture`; no se amplió su lista de firmas ni se ejecutó
el diferencial. La ruta conocida sí está capturada por completo en las dos
fronteras de llamada indicadas, pero esto no añade una aceptación nueva de
`0A2060` ni un fixture dirigido para las ramas pendientes.

El resultado negativo se limita a esta receta, UNI y ejecución. No demuestra
inalcanzabilidad. `0A23FE`, `0A24C8`, `0A24EE` y `0A24F8` siguen requiriendo
estado guest capturado dentro de sus rutas; no se sintetiza estado, no se
reemplazan callees ni se cambia el inventario de aceptación.
