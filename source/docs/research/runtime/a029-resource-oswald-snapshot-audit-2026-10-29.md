# R01 — auditoría de snapshots Versus Oswald para `0A2060` (29-oct-2026)

Esta pasada valida la captura RAM+Ctx y el passthrough de filtros UNI del
launcher Versus. Produce nueve entradas guest completas a `0A2060`, pero no
captura ninguno de los cuatro callsites resource-table pendientes. No se crea ni
se adapta un fixture: R01 y la cobertura de esos sitios siguen abiertas.

## Identidad y receta

- Run: `artifacts/versus/a029-resource-oswald-tag-snapshot-20261029-01/`;
  Versus completado, 200 frames de pelea, build ejecutado con
  `KOFXI_C_FUNCS=none`. El escenario usa Ash/Oswald/Shen-Woo contra
  Oswald/Terry/Ryo. UNI `rom_samples/personajes/0006_0001.UNI`, SHA-256
  `73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`.
- Binario: SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`;
  commit de proyecto registrado `ebbe143ea74cca133b884772506ef06169497d6d`.
- Traza `uni-probe/events.ndjson`: 48,748 eventos `guest_call`, 122,366,771
  bytes, SHA-256
  `274bd221e7b82a89431b7e13c942958255d67b4730b1c6c0db4a4042f4b53340`.
- El launcher `scripts/run_recomp_versus.py` ahora preserva los filtros de
  captura/retorno RAM+Ctx al limpiar el entorno. Receta reproducible con los
  artefactos/build locales:

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a2060,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '16'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO = '1'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0825b6,0x8c0a11ca,0x8c0a23fe,0x8c0a2424,0x8c0a242e,0x8c0a24c8,0x8c0a24ee,0x8c0a24f8'
python scripts/run_recomp_versus.py --headless `
  --scenario recomp/scenarios/f4-teams-tag-order-abc.toml `
  --uni-probe rom_samples/personajes/0006_0001.UNI --uni-first 0 --uni-last 199 `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --out artifacts/versus/a029-resource-oswald-tag-snapshot-20261029-01
```

El comando terminó con 200 frames de pelea. No se cambió memoria guest ni se
sustituyó ningún callee. Los filtros se verifican por los nueve pares escritos
en `uni-probe/` (cada RAM = 16 MiB, cada Ctx = 296 bytes) y por sus metadatos
vinculados a target/caller/frame.

## Resultado de cobertura y auditoría

Los nueve snapshots son `0A0825B6 → 0A2060`, en frames 5531, 5592, 6052, 6093,
6120, 6132 (dos entradas) y 6202 (dos entradas). Sus `r4` son respectivamente
`0x20000235`, `0x60000234`, `0x40000214`, `0x122`, `0x40000506`,
`0xC0000100`, `0x40300200`, `0xC0000102` y `0x40300201`; `r5` es distinto de
cero en los nueve. El log contiene 45 llamadas `0A08A4A4 → 0A2060`, diez
`0A068304 → 0A2060` y nueve `0A0825B6 → 0A2060`. No hay llamadas a `0A377A`
ni `0C6338` desde ninguno de `0A23FE`, `0A24C8`, `0A24EE` o `0A24F8`.

Checksums de los nueve pares (RAM completa / `Ctx`):

| Frame | RAM SHA-256 | Ctx SHA-256 |
|---:|---|---|
| 5531 | `68a1d7ccf6b2c49ba7fa39a48076831bb69b1ca7a6a153ecf54b1dd4b9905e96` | `e1033acf5a1b81c15616740004558a3a623d9e9168d6c11b628099dbef5a262b` |
| 5592 | `aa10707fbc4ce368c0bae23202792db4e40659372a856cbcd2810627e5746fb1` | `fd06786db5f8f80779c5574afd1596b38b79d937ceff004e2278c6d798850114` |
| 6052 | `7f420ddfe1ea5183e791416321096ae5dc44aaa541f8245412ec0479b60aec18` | `10dd1a78fe5dc8597a7a80ca6f4ede5ab5943e60b790ca941729a2dcf2528fb9` |
| 6093 | `f8af32472a5f595db7230487bc342b67a887e370a78e826c7b1b2c1211ff53d4` | `99de1e841730e9a724aefce8b913a6e7a3f9df49bde90d3107e5dcc178c4c60b` |
| 6120 | `82017d630d7887798d56f988df51c1e11c81bf5c5bc80c96915b2fcba89d30ab` | `d950c9c5c9766b061aa4b40c5420d1f69c719aeb89ad7b62fe94da5806048297` |
| 6132 (1) | `87031d9b679707268177425901b775b4a5a339089203c355c0279bf77947f204` | `bc1f770dafde31e78148d159f6929a255de1028b8df6c5039e7102b0a9281796` |
| 6132 (2) | `ee673aa6dc90916e8e203b37e2276aedd02ecb61fc1596998ef9c13fb75f9980` | `08debf4e0f77b83d4c15ceee7c3d9dcfbf534fab0c8c49bf3159ca742ce3bd86` |
| 6202 (1) | `609bd9149402be72862da3f09c4deded89a61dccda1f37e8b85fe02793890e67` | `662ca3bcb013f12cbf03cd8b3246a86f145fa4e30a9144047c33839ef55fc636` |
| 6202 (2) | `1017dafb933d8d4ab633c1c453164076466dd9a84577b6575c0fecf88d1c6915` | `6d2b582007fd6912e0d298764540decdc957e36b9189d116fe7c9acbee586237` |

Se inspeccionaron las nueve imágenes RAM y sus Ctx sin escribirlas. Ninguna
coincide con las firmas exactas aceptadas hoy por
`kofxi_verify_uni_a029_event_dispatch`: los nuevos `r4` no son los descriptores
de fixture registrados, `r5` no es `0x8C197594`, y los ciclos/estado RAM son
otros. La invocación del diferencial con el noveno par y los contextos de callee
de la captura A029 existente fue rechazada con
`captured dispatcher-entry ABI/state is not a recognized unmodified fixture`.
Esto es el comportamiento esperado del gate estricto, no un fallo del snapshot;
no se ampliaron firmas ni se normalizó Ctx/RAM. Se verificó además el gate con
las rutas a los archivos de callee de la sesión A029, pero la entrada se rechazó
antes de ejecutar el diferencial; por tanto, no se compararon estados de sesiones
distintas.

Los locales `SP+124/+132/+140/+144/+148` examinados en estas capturas raíz no
son una muestra válida de los locales del frame interno de `0A2060`, que aún no
ha ejecutado su prólogo. Sus valores no se usan para decidir ninguna guarda de
la tabla resource-table. En particular, `r5!=0` es solo el filtro de captura,
no prueba las condiciones guest sobre `SP+24`, `SP+124`, `SP+132` ni los offsets
`+1436/+1444/+1500` descritos por el emitido.

La evidencia confirma que el passthrough del launcher funciona y añade nueve
estados naturales de entrada raíz para estudio futuro. No permite un diferencial
con el verificador existente ni aporta RAM+Ctx dentro de los cuatro callsites
pendientes. La ausencia en este run no demuestra inalcanzabilidad, no modifica
el inventario por función y no desbloquea fixtures dirigidos. Se requiere una
captura guest natural que satisfaga una de esas rutas; no sintetizar estado ni
intervenir callees.
