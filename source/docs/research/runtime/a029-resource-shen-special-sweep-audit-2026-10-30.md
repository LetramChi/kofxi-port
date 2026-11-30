# R01 — Shen: barrido natural de movimientos especiales y capturas resource-table conocidas (30-oct-2026)

El escenario versionado `shen-special-sweep.toml` produjo una nueva ejecución
completa sin controles de host sobre recursos, RAM ni registros guest. Se
capturaron tres pares RAM+Ctx en cada uno de los dos callsites ya cubiertos,
incluidos estados de las acciones Shen 216 y 217. En los tres estados el objeto
apuntado por `SP+132` conserva `+1500=0`, por lo que el flujo toma la alternativa
conocida `0A2424→0A377A→0A242E→0C6338`; ninguno de los cuatro callsites pendientes
apareció. El gate de `0A2060` rechazó la nueva entrada raíz por firma no
reconocida. No se ejecutó un diferencial, no se cambió el gate ni se creó fixture.
R01 permanece abierta.

## Identidad y reproducción

- Escenario existente: [`recomp/scenarios/shen-special-sweep.toml`](../../../recomp/scenarios/shen-special-sweep.toml), SHA-256
  `55ea7d03c2c617970c814e7caf075cea600ba5930d9a4da71d0f3f70c7a9da8f`.
  Duración 3078 frames; P1 Shen Woo/Ash/Oswald (ABC, líder slot 1), P2
  Adelheid/Terry/Ryo. Tiene inputs digitales ordinarios para movimientos
  especiales y no declara `resource_controls`.
- UNI `rom_samples/personajes/0008_0002.UNI`, SHA-256
  `58c536febe05be1584c65208d9e520b9369109bd3e51ebfd639ae5082705dfac`.
- Ejecución: `artifacts/versus/a029-resource-shen-special-sweep-natural-20261030-01/`;
  `complete`, return code 0, 3078 frames. `KOFXI_C_FUNCS=none`; binario SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`, proyecto
  `6127077c0c7e2969c12d1dc7846280c7e9f89f9f`, UNI y flash inicial según arriba
  y `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.
- `uni-probe/events.ndjson`: 428558 eventos `guest_call`, 349707284 bytes,
  SHA-256 `b025ba1c3e50d77135ffafeee7571177b7023ac232639502af0f6d5b0a741484`.
  La repetición de la receta, en
  `artifacts/versus/a029-resource-shen-special-sweep-natural-recipe-check-20261030-01/`,
  completó los mismos 3078 frames y produjo un NDJSON byte-idéntico con el mismo
  tamaño y SHA-256.
- Sonda: targets `0A2060,0A377A,0C6338`; máximo 64 snapshots por target;
  filtro `r5!=0`; caller filter
  `0x8C0825B6,0x8C0A11CA,0x8C0A23FE,0x8C0A2424,0x8C0A242E,0x8C0A24C8,0x8C0A24EE,0x8C0A24F8`.

Comando PowerShell:

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a2060,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '64'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO = '1'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0825b6,0x8c0a11ca,0x8c0a23fe,0x8c0a2424,0x8c0a242e,0x8c0a24c8,0x8c0a24ee,0x8c0a24f8'
python scripts/run_recomp_versus.py --headless `
  --scenario recomp/scenarios/shen-special-sweep.toml `
  --uni-probe rom_samples/personajes/0008_0002.UNI --uni-first 0 --uni-last 3077 `
  --frames 3078 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --out artifacts/versus/a029-resource-shen-special-sweep-natural-20261030-01
```

## Conteos y estado del actor

Los 3077 samples disponibles muestran `char_selector=2` para el objeto P1. El
registro completo tiene estos conteos, por caller/target:

| Caller → target | Llamadas |
|---|---:|
| `0A0825B6 → 0A2060` | 98 |
| `0A11CA → 0A2060` | 0 |
| `0A23FE → 0C6338` | 0 |
| `0A2424 → 0A377A` | 3 |
| `0A242E → 0C6338` | 3 |
| `0A24C8 → 0C6338` | 0 |
| `0A24EE → 0A377A` | 0 |
| `0A24F8 → 0C6338` | 0 |

La instrumentación guardó 64 snapshots raíz y los seis snapshots interiores
correspondientes a las tres llamadas de cada sitio conocido. Los seis son RAM
completa de 16 MiB y Ctx de 296 bytes. En frames 8094, 8790 y 8916, las llamadas
interiores se emparejan con una entrada raíz `0A0825B6→0A2060` en el mismo frame,
190 ciclos antes para `0A2424` y 219 ciclos antes para `0A242E`. Las entradas raíz
tienen `r5=0x8C19711C`; sus descriptores `r4` son respectivamente
`0x08000109`, `0x08000128` y `0x08000128`. Los samples del frame informan
acciones Shen 160, 216 y 217.

## RAM+Ctx correlacionados

Los dos callsites tienen SP distinto por los argumentos ya apilados; al
reconstruir el frame-base guest `SP=0x8C00EE00`, las tres parejas muestran:

| Frame | Acción | `SP+24` | `SP+124` | `SP+132` / `SP+140` | byte objeto+1436 | word objeto+1444 | word objeto+1500 | tabla+220 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 8094 | 160 | `0x08000109` | 0 | `0x8C19711C` | `0x02` | `0x00000109` | 0 | `0x100` |
| 8790 | 216 | `0x08000128` | 0 | `0x8C19711C` | `0x1A` | `0x00000128` | 0 | `0x100` |
| 8916 | 217 | `0x08000128` | 0 | `0x8C19711C` | `0x1A` | `0x00000128` | 0 | `0x100` |

RAM y Ctx de cada frontera:

| Frame/caller | RAM SHA-256 | Ctx SHA-256 |
|---|---|---|
| 8094, `0A2424→0A377A` | `06911366d300f7bf15cc505ab7c9380e29e8d9dbb7273829dfcf712bbca3d74f` | `b2228a0ad95af4f710f925a37725d63ae2bf18681e5497fcf6b2d7b32ebde397` |
| 8094, `0A242E→0C6338` | `18eeeeb9dab09bf76fc0596d1ac7d9bfdc8359273e0809fe64f65925c533b159` | `d29ccd8b8b28ae906b44e555545190b2378f2508ad4a11ce8e6c7d24d0707a70` |
| 8790, `0A2424→0A377A` | `ac767211ac14fab8ababdc9e2a471c4af9f6671a6396bf3935f3db39f2dfd8b8` | `d49b1ec6baf2436ff1f0c140c7dbe893f008816a411ea688dc23beda813fd095` |
| 8790, `0A242E→0C6338` | `5c6f17817eae71a81b1be8fa300773bf9adf003618c3669da195297f60038c08` | `bd6c30d358a3db569b16c25bf4fdd0ce4311744baead7a7f20de03090a23cb9d` |
| 8916, `0A2424→0A377A` | `ffefd8b524e2775056c765d186a61c20947d3ac198bd1b5e790076fb2ee87966` | `130048038c555fad826222cc80a190f1512e2dcb1d3041692616714635d6e5ba` |
| 8916, `0A242E→0C6338` | `dc81b3f4f84744b1292dd50c212689d0df4e0b13a37c27e38dd4b90c00e48365` | `1f4667816487b5d3d91bcea216e155a209286d30c2cd1335b5d55fffc68e6a5a` |

El bit `0x08000000` está activo en `SP+24`, `SP+124=0` y el puntero en
`SP+132` permite las lecturas. En estos tres estados, `u32(object+1500)=0`, que
selecciona la salida por `0A2408` y explica las llamadas observadas a
`0A2424→0A377A`; `table+220=0x100` es el valor cargado en `r4`. El retorno de
`0A377A` se apila antes de `0A242E→0C6338`. Esto solo describe los tres estados
capturados: no ejercita el caso no nulo de +1500 ni decide las guardas de
`0A24C8/0A24EE/0A24F8`.

## Gate, alcance y límites

Se pasó sin modificar el snapshot raíz frame 8094 (`call-8c0a2060-8c0825b6-56`)
al verificador estricto, junto con los callees originales frame 8790. Resultado:

```text
FAIL captured dispatcher-entry ABI/state is not a recognized unmodified fixture
```

El estado raíz tiene `r4=0x08000109`, `r5=0x8C19711C`, `SP=0x8C00EE9C` y ciclos
27006788425. No coincide con una firma ya aceptada. El gate no se amplió, no se
mezclaron estados de distintas sesiones, y no se ejecutó el diferencial.

La traza completa no observa `0A23FE`, `0A24C8`, `0A24EE` ni `0A24F8`. Es una
ausencia acotada al escenario y a esta ejecución; no demuestra inalcanzabilidad.
Tampoco crea fixture dirigido para esos cuatro sitios, no amplía aceptación
runtime ni cambia el inventario. No se sintetiza estado guest ni se interviene
ningún callee original. Las rutas pendientes siguen bloqueadas a la espera de
capturas reales dentro de sus ramas.
