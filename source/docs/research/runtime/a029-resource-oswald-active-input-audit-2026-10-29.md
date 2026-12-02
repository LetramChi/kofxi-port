# R01 — replay Versus Oswald con inputs activos (29-oct-2026)

Esta búsqueda añade un replay natural de combate con selección/order Oswald y
ataques/movimiento por ambos mandos. La ejecución confirma 90 entradas raíz a
`0A2060` y 32 snapshots RAM+Ctx válidos, pero no observa llamadas desde los
cuatro callsites resource-table pendientes ni desde los dos vecinos conocidos.
Los 32 snapshots son estados de entrada raíz, no estados dentro de `0A2060`.
No se crea fixture para esas guardas; el resultado no demuestra
inalcanzabilidad, no cambia el inventario y no cierra R01.

## Escenario, identidad y receta

- Escenario versionado: [`recomp/scenarios/a029-resource-oswald-active-input-600.toml`](../../../recomp/scenarios/a029-resource-oswald-active-input-600.toml), SHA-256
  `7788ea0cf523e93122d1ef189b137682c108c2c473bfc714bf010fcc44ccdbd4`.
  P1 Ash/Oswald/Shen-Woo, orden BAC y líder slot 2; P2 Kim/Terry/Ryo, ABC.
  Incluye 202 acciones ordinarias de movimiento/ataque distribuidas en 600 frames.
- Captura principal: `artifacts/versus/a029-resource-oswald-active-input-20261029-01/`;
  termina `complete`, return code 0, 600 frames. El binario ejecutado SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`, proyecto
  `6810614ee5b55c133904e4034b7280d0e8d41abc`, UNI
  `rom_samples/personajes/0006_0001.UNI` SHA-256
  `73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`.
- Se ejecutó con `KOFXI_C_FUNCS=none`, la sonda UNI en frames 0–599, snapshots
  limitados a 32 con `r5!=0`, y caller filter
  `0x8C0825B6,0x8C0A11CA,0x8C0A23FE,0x8C0A2424,0x8C0A242E,0x8C0A24C8,0x8C0A24EE,0x8C0A24F8`.
  Los targets instrumentados fueron `0A2060`, `0A377A`, `0C6338`; no se
  modificaron RAM/registros ni se reemplazaron callees guest.
- Receta reproducida después de guardar el TOML en `recomp/scenarios/`: la
  segunda sesión
  `artifacts/versus/a029-resource-oswald-active-input-recipe-check-lf-20261029-01/`
  también terminó `complete`, return code 0, 600 frames. La traza de llamadas
  coincide byte a byte con la primera. La primera copia temporal del escenario
  tenía CRLF y fue normalizada a LF para el archivo versionado; la reproducción
  final usa este archivo ya normalizado.

Comando usado (PowerShell):

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a2060,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '32'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO = '1'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0825b6,0x8c0a11ca,0x8c0a23fe,0x8c0a2424,0x8c0a242e,0x8c0a24c8,0x8c0a24ee,0x8c0a24f8'
python scripts/run_recomp_versus.py --headless `
  --scenario recomp/scenarios/a029-resource-oswald-active-input-600.toml `
  --uni-probe rom_samples/personajes/0006_0001.UNI --uni-first 0 --uni-last 599 `
  --frames 600 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --out artifacts/versus/a029-resource-oswald-active-input-20261029-01
```

## Cobertura de llamadas

La traza `uni-probe/events.ndjson` tiene 243,775,140 bytes, SHA-256
`a32ef61a79680dbf42938c09aac2eb762151752825a38e20acfbf538fb693b1b`, y 98,178
eventos `guest_call`. Conteos de sitios, correlacionados por caller y target en
esta misma ejecución:

| Caller → target | Llamadas |
|---|---:|
| `0A0825B6 → 0A2060` | 90 |
| `0A11CA → 0A2060` | 0 |
| `0A23FE → 0C6338` | 0 |
| `0A2424 → 0A377A` | 0 |
| `0A242E → 0C6338` | 0 |
| `0A24C8 → 0C6338` | 0 |
| `0A24EE → 0A377A` | 0 |
| `0A24F8 → 0C6338` | 0 |

La selección del actor fue efectiva en los samples: P1 tiene `char_id=1`
(Oswald) y `point=1`; los samples cada 60 frames informan acciones no nulas y
cambios de posición/vida durante el combate. Esta evidencia describe el replay,
no la semántica de las guardas internas de `0A2060`.

## Auditoría de los snapshots y del gate

Los 32 índices tienen sus archivos `.ram`, `.cpu.bin` y JSON vinculados:
cada RAM mide 16,777,216 bytes, cada Ctx 296 bytes, cada JSON identifica
`caller=0x8C0825B6`, `target=0x8C0A2060`, `pc=0x8C0825B6`,
`pr=0x8C0825BA`, `SP=0x8C00EE9C` y ciclo/frame. Los 32 hashes RAM y los 32
hashes Ctx son distintos. Cubren frames 5653–6306; los valores raíz observados
abarcan 19 valores distintos de `r4` y tres de `r5` (`0x8C197F20`,
`0x8C199B6C`, `0x8C1A0DEC`).

| Frame | `r4` | `r5` | Ciclos | RAM SHA-256 | Ctx SHA-256 |
|---:|---:|---:|---:|---|---|
| 5653 | `0x60000234` | `0x8C197F20` | 18862262554 | `ffa5706caa5b1574aa9d2c262f1e2ad9c69ab4cf7ecb853b87fcd81d8bb8761b` | `cfc38687e6cc52c532bcf47c1dee34e2a882abff29c2000569e40fa75324abd6` |
| 5698 | `0x20000232` | `0x8C199B6C` | 19012440464 | `899a8d51bf1c2ed5b5873977ec8e7c3d4d42f20c412a598a220a1f64fb5731c1` | `b8ab1e6e4f58a712ffef0ad255e361bff200f126fd8f5cf3e55b68bfb60defa3` |
| 6099 | `0x40300200` | `0x8C199B6C` | 20350597606 | `b3a8de84dc9080ce4bbfca3a64a0dea482e1fb8d7e63685b45aa428f7adbe6b0` | `4d857e73b01740af08409071f2f963cd4770b63bde8d217b94936fadf796c305` |
| 6105 | `0x40000205` | `0x8C197F20` | 20370829540 | `0062ec166678b35d7bdfae6c6076bdff610ee92533fbd3dfa1d13bdee8ce35f2` | `b1a9c9806809d1168d68f5f495d8cdea9ba88ea37449476863307e4c690ccc6d` |
| 6105 | `0x00000100` | `0x8C199B6C` | 20370976040 | `0b00abaf47dc7616fe5e0b1c84bdceb6db3bb67542e402ca05ec79b22bc39e0e` | `53c210ceccd93c360d4b858f209fcaf74c34955bbcb30ff41fa438f479ee8cca` |
| 6119 | `0x00300200` | `0x8C199B6C` | 20417591703 | `7c146a5e73c1afdde5a3f3c23ea00d175449dd0707af72d271f365023885b4e0` | `38e6c652e7045ff712f407232822ccb40795e3e65e24582396d5ab28bb528c81` |
| 6126 | `0x00000104` | `0x8C199B6C` | 20440971727 | `68cc30e877920458363c3d8353ffec69c18efecd2023bd7e8ac35d82c4ae96fd` | `debd703417e31432065dd3dcacfed4eab1d165419482adf3882755df7a191491` |
| 6132 | `0x40000301` | `0x8C197F20` | 20460981680 | `7b50888a8d82da751105d145d1da705160408545fce5c5621fa794ebec8d935f` | `9f0bf3ca9318a0b9265faa0808f452c4810d3be0815eeb146ae68c8a1579cb4e` |
| 6137 | `0x4000031A` | `0x8C1A0DEC` | 20477732744 | `06ab947f38c2c7ff6fc8441bd279e18cf0f498150f73019f9dfcfc04d52344b9` | `5cba32f4e23be9071c98903d44e9d168f2c20f42c019a3f0f88697e7641ca3cd` |
| 6141 | `0x4000031A` | `0x8C1A0DEC` | 20491048113 | `b5290da140618059293382bb32c166b902c1909306c14a7f15794bbe9b0a8b82` | `8c06bea2b78bc31af8faeec03c8bcf85d7043b6e9c59b8e5539cc047b12cbdc9` |
| 6147 | `0x40300200` | `0x8C199B6C` | 20511000219 | `a0e0f49c9f3faad267a9a7faaad1ec10ffd8855131a0dbadc9eb56179db1e313` | `2455ba1a48a368569cad7630612c49fd80f7786cdb0197b543b6a36821fbe93f` |
| 6154 | `0x00000100` | `0x8C199B6C` | 20534376148 | `dacf61f145dbef68b9ee8c65e2e9bf1f48e52e5a078808e1fd6c22d03f7e6057` | `634368cff6522789e46f0da2fc1a970ec7ba9c3b1974933c980538bbb6d8f67e` |
| 6168 | `0x00300200` | `0x8C199B6C` | 20580803384 | `0228d011d9050d4334aa1d48ef864074db2a147a33190598b29b643f09caee1f` | `c16acbbeea62bbc3ef86a00a9b6ef908b66bf0b74327a88e89c13db54efa628d` |
| 6170 | `0xC0300200` | `0x8C197F20` | 20587425284 | `197f37aabfe7e974707b7a7cd0d210d5991210815153d3e957f757cb41a7d144` | `6b0220f7684a0269594ba86f57eabe34cb4a9a9363f41969d7bbbf7b9d78270e` |
| 6170 | `0x40000104` | `0x8C197F20` | 20587507962 | `c3cfd3b911889efb1c8827607c7fba8f7ff716191f210fe04c7d3fe0e6293c63` | `f5a5a225e57b37bf132468446587fd8ede0f36d2f83aa09a8b5ff093f63f3b76` |
| 6175 | `0x00100502` | `0x8C199B6C` | 20604304017 | `5c719f29ebccd0e1e83653f74643600060320857f4fa8329a21a6538703064de` | `2301d9a055e45c6ebe6bba17525293c57aaf8bc1dccd7137752f8e2fea860b03` |
| 6195 | `0x40300200` | `0x8C199B6C` | 20671114066 | `3fe78ddd47543958482255f0a7d6db46aa530450a49654a3acc064ea418cf9c5` | `9fd8cdf3cf72d307f21c78c38a7a97675f2a6287fb69426c5e7c8334f6957a2e` |
| 6199 | `0xC0300200` | `0x8C197F20` | 20684278107 | `1f120710a59811e5c7a1324a9ddef86df72547b95046632df13c7c4465558c8f` | `51b602fd803ea83b5f8bd10601c69a7a35a65f56158e67b2fea95cf4555be50b` |
| 6199 | `0x40000300` | `0x8C197F20` | 20684278456 | `82641275ccc5d21d4f601739e6c8505fbfa53406655c96061811d81f6f9c7723` | `a31e6a24086a5e4bb776cbf6f7a2b474febec5ddb1d35190f237a8b26b865f36` |
| 6201 | `0x00100502` | `0x8C199B6C` | 20691023900 | `36a70c42890fcb8630d1bb31eb80c43534711870042d8dbd070cc88fe8a44c34` | `151ea83f0cdf7850bb84a5abc58163c746007f6ac3a62246ce9da070bec758f1` |
| 6223 | `0xC0300201` | `0x8C197F20` | 20764185243 | `92abe1e133d4742bbfbf68b5a7cca4605fff9f33aee3e2ac2f8c3e633e8f0b53` | `95f9f9bb20bfb87d025e64915676483388ffe4d9471897d095cff178909db822` |
| 6223 | `0x40000301` | `0x8C197F20` | 20764185592 | `ec1cf21713cda3edd2c0c7cc8edf7463458d93899b060816172e46ea6607f9c7` | `6c4083bf6bf2836bce0df4a5e7e805cddc9ddc32fa4fd8391a8ddcbb17526f86` |
| 6228 | `0x40000204` | `0x8C199B6C` | 20781259163 | `cf9089b0467cf40b3babfe7e06cff7948d1d2b11712c40bfddeccdd8bbd9247a` | `cc6d82717833cf8fcf649116362d5338c2a8451cb42f67f7f27dc9fbc88c099b` |
| 6237 | `0x00000106` | `0x8C199B6C` | 20811278728 | `96211ce56f2ca000b5b8bc5d1a471a4ba745d24c8a8759de3476fd1c735ec16e` | `18bf06343d7db77e9e209a8bdd39ac6f202e0efc9514e54e3241512ebef1b169` |
| 6257 | `0xC0300201` | `0x8C197F20` | 20877805510 | `56d5c0ded1731d67aa99f8468ae3d18e3d6049a19348589faea4c48d75eec2d0` | `a7b4ce81255252e40befe59e5e304388138912349ea790b952e48c72430fc468` |
| 6257 | `0x40000301` | `0x8C197F20` | 20877907230 | `2df663eb9c439462f24edf7871a251ee4485edaaf4dc3d6fb302660243ef865e` | `7d2e1f5e89746a13fbf3cb3279b38a3daad19bbc7e34a5dd165f469b4ec054d9` |
| 6261 | `0x40300201` | `0x8C199B6C` | 20891201724 | `19d93099e6abe99653fff316a6023a50e730402a24dfbced91e4676fdb1e9b3d` | `b07f3fd4094c99e15b73f0a9e292886d8482fb6b556d927c531b22a3ba23ccdf` |
| 6266 | `0x00000102` | `0x8C199B6C` | 20908063598 | `4520a2b7c0d70e5a666c8c5bb5200b9e58338183fe1b08f19b403dc8e6d96cb6` | `a961492c5d5598b485f850948956f3956cee5c04379fe5457a9c18809be2cec9` |
| 6268 | `0x00100503` | `0x8C199B6C` | 20914614830 | `90e8e81feea19be92a6e9d19b0a982797b831448e62d38c60dd899f3fd00b8fb` | `eb0708c89639d7cd912684cdad855933f14c213635fe8e17fb17b76efb0b8059` |
| 6300 | `0x40300200` | `0x8C199B6C` | 21021355541 | `beb5ecd57df46639412b2161d99ac425a9408d9d6ec97d5e80f551a0e407642c` | `59359ee5f48a6ea61db15be5a7828a605f362676833402bda17e07481c5a9209` |
| 6306 | `0x40000205` | `0x8C197F20` | 21041458964 | `c25b287e7fb78f2837f0441920d3e3f94686b2539a218238a3358a2b2cbc8a77` | `f454097407dd58164b2e560d1373f71edd19aa0c807987bde2e5e4c83b1247c4` |
| 6306 | `0x00000100` | `0x8C199B6C` | 21041603075 | `593e7e5f85aee2d009194e6516192a29c5042a1a1b10c058807fcf2a7d5ea5a7` | `92395cd417a81ac1bfdd7e4d9257667cd7ee1e0ce4e0a495a18ee9c1ee371bb7` |

Para probar el gate existente se pasó el primer par RAM+Ctx, sin modificarlo, al
verificador junto con contextos `0A377A/0C6338` de la sesión publicada
`a029-resource-path-same-replay-20261026-02`. El resultado fue el rechazo
esperado antes de ejecutar el diferencial:

```text
FAIL captured dispatcher-entry ABI/state is not a recognized unmodified fixture
```

El primer contexto raíz contiene `r4=0x60000234`, `r5=0x8C197F20`,
`SP=0x8C00EE9C`, ciclos `18862262554`; por tanto no coincide con ninguna de las
firmas exactas reconocidas por el verificador ni con los callees de otra sesión.
No se ejecutó un diferencial entre sesiones y no se amplió/relajó el gate.
Tampoco se interpretan los locales pre-prólogo como los locales internos de
`0A2060`.

La traza reproducida desde el TOML guardado ya normalizado tiene los mismos bytes
y SHA-256 que la primera. Esto valida la receta local. Los artefactos grandes bajo
`artifacts/versus/` están ignorados por Git y se mantienen locales; este informe
registra el hash y los paths, no pretende publicarlos como artefactos versionados.

## Resultado y límites

El replay agrega diversidad de entradas raíz naturales con Oswald activo y
acciones, además de verificar reproducibilidad y el passthrough de filtros del
launcher. No aporta llamadas ni RAM+Ctx dentro de `0A23FE`, `0A24C8`, `0A24EE`
o `0A24F8`. La ausencia está limitada a esta secuencia; no prueba
inalcanzabilidad, no permite inferir cobertura de guardas y no acepta
`0A2060`. Los cuatro fixtures siguen bloqueados hasta obtener estado guest
capturado dentro de una ruta requerida, sin sintetizar estado ni intervenir
callees originales.
