# R01 — replay de la grabación manual Gato y cobertura resource-table (30-oct-2026)

Se reprodujo la grabación manual existente de Gato con sus inputs originales y
se instrumentaron las entradas a `0A2060`, `0A377A` y `0C6338`. El replay
completó los 3651 frames; la comparación de frames con la captura manual no
encontró diferencias en ninguno de los 23 campos comparados, aunque la build
actual no es la build de origen y se tuvo que habilitar explícitamente
`--allow-binary-mismatch`. La traza instrumentada se repitió byte por byte.

El combate observado incluye Gato en acciones 210, 211 y 212 y mantiene la ruta
conocida `0A2424→0A377A→0A242E→0C6338`: se registraron 24 llamadas por cada
frontera. En los snapshots de esas fronteras vinculados a las acciones 210, 211
y 212, `SP+24` incluye el bit `0x08000000`, `SP+124=0`, `SP+132/SP+140` apuntan al actor
Gato y `object+1500=0`; por ello estos estados toman la alternativa conocida de
campo cero. No se observó ninguno de los cuatro callsites pendientes
`0A23FE/0A24C8/0A24EE/0A24F8`. Esto limita el resultado a este input/replay y no
demuestra inalcanzabilidad. No crea fixture ni levanta el bloqueo de R01.

## Fuente manual e identidad

- Fuente inmutable: `artifacts/freeplay-windows/20261022T225839.946421Z/`.
  `launch.json` declara `recording=true`, `automatic_versus_driver=false`,
  `KOFXI_C_FUNCS=none`, seed RTC 1, binario origen SHA-256
  `40240118508ecb81465d29050e0a79170f925530c06b5637ec2475d2b1ec4381` y flash
  inicial SHA-256 `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.
- `inputs.csv` contiene 3651 frames consecutivos, SHA-256
  `d698ac4e59126be7a009c831486b1ccf6949deaff5c5f701a6a3878cbe6e022c`.
  La sesión observó a Gato P1 (`char_id=13`) con acciones 210/211/212 en frames
  globales 3145/3167/3199; el archivo original se reprodujo directamente, sin
  convertir sus pulsos a un TOML ni modificarlos.
- El replay previo sin sonda ya había comparado 3651/3651 frames y siete pares
  RAM+CPU de keyframes byte-idénticos. En este turno se repitió la comparación
  completa con la nueva captura instrumentada y volvió a dar 3651 frames,
  `difference_counts={}` y `earliest_difference=null` en todos los campos
  publicados. Los ROM hashes de la fuente manual no se guardaron, así que no se
  afirma identidad retrospectiva de ROMs.
- Build actual: SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`, distinto
  del origen. Es obligatorio tratarlo como replay diagnóstico con
  `--allow-binary-mismatch`, no como aceptación control/candidato. El replay
  registra cero traps, cero llamadas untranslated y cero accesos unmapped.
- El directorio UNI de la fuente no incluye `0030_000D.UNI` de Gato. Se usó
  `rom_samples/personajes/0008_0002.UNI` (Shen Woo, SHA-256
  `58c536febe05be1584c65208d9e520b9369109bd3e51ebfd639ae5082705dfac`) solo
  porque el instalador de probe requiere un UNI para activar el hook global de
  llamadas. La ventana fue absoluta 0–3650. No se atribuyen al archivo de Shen
  lecturas, acciones ni semántica UNI de Gato.
- No se usaron `resource_controls`, escrituras guest ni reemplazos de callees;
  `KOFXI_C_FUNCS=none`. Los snapshots son pasivos en la entrada de las llamadas.

## Receta

Desde PowerShell en la raíz, con un directorio de salida nuevo:

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a2060,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '64'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO = '1'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0825b6,0x8c0a11ca,0x8c0a23fe,0x8c0a2424,0x8c0a242e,0x8c0a24c8,0x8c0a24ee,0x8c0a24f8'
python scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261022T225839.946421Z `
  --headless --no-audio --allow-binary-mismatch `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --keyframe-every 0 --max-frames 3651 `
  --uni-probe rom_samples/personajes/0008_0002.UNI `
  --uni-first 0 --uni-last 3650 `
  --out artifacts/arcade-runs/a029-resource-manual-gato-replay-NUEVO

python scripts/compare_arcade_frames.py `
  artifacts/freeplay-windows/20261022T225839.946421Z `
  artifacts/arcade-runs/a029-resource-manual-gato-replay-NUEVO `
  --max-frames 0 --out artifacts/arcade-runs/a029-resource-manual-gato-replay-NUEVO/source-comparison.json
```

Las dos ejecuciones instrumentadas de este turno usaron la misma receta: ambas
`complete`, 3651/3651 frames, 172407 eventos `guest_call` y NDJSON de
48573145 bytes, SHA-256
`bde867e083c8e31a71f67d1e2431cc185e60837739ae4c37daccfc9190bfbdec`; sus trazas
son byte-idénticas.

## Conteos y fronteras observadas

| Caller → target | Llamadas |
|---|---:|
| `0A0825B6 → 0A2060` | 245 |
| `0A11CA → 0A2060` | 0 |
| `0A23FE → 0C6338` | 0 |
| `0A2424 → 0A377A` | 24 |
| `0A242E → 0C6338` | 24 |
| `0A24C8 → 0C6338` | 0 |
| `0A24EE → 0A377A` | 0 |
| `0A24F8 → 0C6338` | 0 |

Las 48 llamadas interiores se correlacionan con entradas raíz en el mismo frame:
190 ciclos antes para `0A2424`, 219 para `0A242E`. Ejemplos que cubren el
combate natural de Gato:

| Frame | Acción Gato en el sample | Frontera/caller | `SP+24` | `SP+124` | Objeto de `SP+132` | objeto+1436 | objeto+1444 | objeto+1500 | tabla+220 | RAM SHA-256 | Ctx SHA-256 |
|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|---|---|
| 3149 | 210 | `0A2424→0A377A` | `0x0800012A` | 0 | `0x8C197594` | `0x02` | `0x12A` | 0 | `0x100` | `13e8206a59a8fb8330625b453673a309567a2aab2cc973d94a831e6ed9b7940e` | `ec66f6a5e09499fd69959a86a836c84013e99aeb87246d90de01798208f204d0` |
| 3149 | 210 | `0A242E→0C6338` | `0x0800012A` | 0 | `0x8C197594` | `0x02` | `0x12A` | 0 | `0x100` | `be9e06b07c1445100522768d2399212d2f9ff7ad0c6f5d1b1a04fbf401ca5ed0` | `6b30f77d059d0c40d069287ed3382ef128a7a66927de10a99034b91968b0e143` |
| 3179 | 211 | `0A2424→0A377A` | `0x0800012A` | 0 | `0x8C197594` | `0x02` | `0x12A` | 0 | `0x100` | `649778a1ac6800672a28e52974c119691654891d9fe8ea89bfc6cd3ce43071a0` | `a99b10a0ec9bb4359d01e8af3a692c74bde7501f1781f35ee251e5fec6bc11e3` |
| 3179 | 211 | `0A242E→0C6338` | `0x0800012A` | 0 | `0x8C197594` | `0x02` | `0x12A` | 0 | `0x100` | `eedb8cd561339d60d2b71ca4edf20abfe39504470ac8d342f5f7feffe41eb32a` | `7dca5b1d6a52414427957ec935c7ac7e9e511604758f1090eca8263afe785a90` |
| 3236 | 212 | `0A2424→0A377A` | `0x08000128` | 0 | `0x8C197594` | `0x02` | `0x128` | 0 | `0x100` | `2bf116e814f8be079781f2c606f254528c95a53309c6a15b6bae8f915581ec3a` | `d922963ad984e0db5b2cd2de57b13ebbb2b5fc0865100c02d95f7914bb308d7e` |
| 3236 | 212 | `0A242E→0C6338` | `0x08000128` | 0 | `0x8C197594` | `0x02` | `0x128` | 0 | `0x100` | `d87cc3bafc4f6674cfc8d4f04ccb2d4bf38706f149992f98b7681c88561b9c17` | `a63020043546fe27c4c186824778260fa0bf68a4c077f3e50063f3f679ca503e` |

Nota de alcance: `object+1444` se reporta como palabra completa leída desde RAM
(`0x12A`/`0x128`). En todas las filas `SP+132=SP+140=0x8C197594`; la captura es en la
entrada de cada callee original. El descriptor de entrada raíz asociado en los
frames 3149, 3179 y 3236 es `0x0800012A`, `0x0800012A` y `0x08000128`;
`r5=0x8C197594`.

## Alcance y siguiente dependencia

Este replay aporta una repetición instrumentada determinista de una secuencia
manual existente, no un escenario nuevo ni una comparación independiente con
Flycast/hardware. La igualdad observada frente a la grabación se limita a los
campos de `events.ndjson` que compara la herramienta; el binario distinto y la
falta de hashes ROM de la fuente permanecen como límites explícitos. Los tres
estados nuevos con acciones 210–212 toman la ruta de campo cero ya conocida;
ninguno satisface `object+1500!=0`. No se corrió el verificador diferencial de
`0A2060` con una nueva firma ni se alteró su gate. Se mantienen bloqueados los
fixtures de `0A23FE`, `0A24C8`, `0A24EE` y `0A24F8`; continuar buscando una llamada
guest real dentro de esas ramas, sin crear estado ni tocar callees.
