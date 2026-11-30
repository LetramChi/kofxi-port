# R01 — replay Versus Shen Woo con inputs activos (29-oct-2026)

Esta variación natural conserva orden BAC, líder slot 2, contrincantes, guion de
202 inputs y duración de la búsqueda Oswald anterior, pero pone a Shen Woo en el
slot activo. El replay produjo 122 entradas raíz `0A0825B6→0A2060`; no hay
llamadas desde ninguno de los cuatro callsites resource-table pendientes, ni
desde `0A11CA` o los dos vecinos conocidos. Se auditaron 32 pares RAM+Ctx
completos y únicos, todos en la frontera raíz. No son estados interiores de
`0A2060` ni fixtures de las guardas. La ausencia en esta ejecución no demuestra
inalcanzabilidad ni acepta la función; R01 permanece abierta.

## Escenario, identidad y receta

- Escenario versionado: [`recomp/scenarios/a029-resource-shen-active-input-600.toml`](../../../recomp/scenarios/a029-resource-shen-active-input-600.toml), SHA-256 `3fadd40ac9fe5aa6bcf40144bf4080878a2f476f9048b1ac1b6967e85041dcab`.
  P1 Ash/Shen-Woo/Oswald, orden BAC, líder slot 2; P2 Kim/Terry/Ryo, ABC;
  202 acciones ordinarias por ambos mandos en 600 frames.
- Captura: `artifacts/versus/a029-resource-shen-active-input-20261029-01/`;
  status `complete`, return code 0, 600 frames. Binario SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee` (proyecto `2cc172ceb963079c2234798813083bb576829ace`),
  UNI `rom_samples/personajes/0008_0002.UNI` SHA-256 `58c536febe05be1584c65208d9e520b9369109bd3e51ebfd639ae5082705dfac`.
- `KOFXI_C_FUNCS=none`; probe UNI frames 0–599; targets instrumentados
  `0A2060,0A377A,0C6338`; snapshots limitados a 32, con `r5!=0`, caller filter
  `0x8C0825B6,0x8C0A11CA,0x8C0A23FE,0x8C0A2424,0x8C0A242E,0x8C0A24C8,0x8C0A24EE,0x8C0A24F8`.
  No se modificaron RAM/registros ni se reemplazaron callees guest.
- Repetición desde el escenario versionado:
  `artifacts/versus/a029-resource-shen-active-input-recipe-check-20261029-01/`;
  también terminó `complete`, 600 frames. Su traza tiene los mismos
  230,243,656 bytes y SHA-256 `20f0590145c2931019190faf6164de305aa709e6cda0fc630756ab0a9a8f82bd` que la captura inicial.

Comando (PowerShell):

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a2060,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '32'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO = '1'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER = '0x8c0825b6,0x8c0a11ca,0x8c0a23fe,0x8c0a2424,0x8c0a242e,0x8c0a24c8,0x8c0a24ee,0x8c0a24f8'
python scripts/run_recomp_versus.py --headless `
  --scenario recomp/scenarios/a029-resource-shen-active-input-600.toml `
  --uni-probe rom_samples/personajes/0008_0002.UNI --uni-first 0 --uni-last 599 `
  --frames 600 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --out artifacts/versus/a029-resource-shen-active-input-20261029-01
```

## Conteos y verificación del actor

La traza `uni-probe/events.ndjson` tiene 88,708 eventos `guest_call`; 600
samples confirman `char_selector=2` para el objeto de P1 (Shen Woo activo).
Los samples muestran variación de posición y acciones. Conteos correlacionados
por caller y target dentro de esta misma sesión:

| Caller → target | Llamadas |
|---|---:|
| `0A0825B6 → 0A2060` | 122 |
| `0A11CA → 0A2060` | 0 |
| `0A23FE → 0C6338` | 0 |
| `0A2424 → 0A377A` | 0 |
| `0A242E → 0C6338` | 0 |
| `0A24C8 → 0C6338` | 0 |
| `0A24EE → 0A377A` | 0 |
| `0A24F8 → 0C6338` | 0 |

Esto informa solo el replay: no atribuye semántica a guardas no alcanzadas ni
implica cobertura de la función completa.

## Auditoría de RAM+Ctx y gate estricto

Los 32 snapshots tienen RAM de 16,777,216 bytes y Ctx de 296 bytes, con JSON
vinculado; todos son `caller=0x8C0825B6`, `target=0x8C0A2060`, `pc=0x8C0825B6`,
`pr=0x8C0825BA`. Hay 32 hashes RAM y 32 hashes Ctx distintos. Cubren frames
5613–6063; `r4` presenta 16 valores, `r5` dos (`0x8C197F20`, `0x8C199B6C`) y
SP dos (`0x8C00EE9C`, `0x8C00EF14`). La tabla preserva ambos hashes de cada par;
los archivos completos quedan en el artefacto local ignorado por Git.

| Frame | `r4` | `r5` | SP | Ciclos | RAM SHA-256 | Ctx SHA-256 |
|---:|---:|---:|---:|---:|---|---|
| 5613 | `0x60000234` | `0x8C197F20` | `0x8C00EE9C` | 18728807668 | `805329ae71475980e723bd3f4ee256d2ec7d3fe893b0a7721fa911d73b210ab5` | `6becb8f8674978d5636937160717288ea04858a446172ee95823e22ce2d12aee` |
| 5648 | `0x6000030D` | `0x8C197F20` | `0x8C00EE9C` | 18845600204 | `c27e6e3f36149c573f543c999099bef7f9453abb9349e42e1e533f08cc2724d3` | `f7ccc73f406546d9b484f08fc379e959d6a432f741b42525aa7374acdf07a192` |
| 5698 | `0x20000232` | `0x8C199B6C` | `0x8C00EE9C` | 19012408612 | `c3ce630bd1c3d028ee838418aac9dcf1d28bba02cd6aa5ba13eb4e99dea9a7a6` | `d03814dd93db60777413d277b9f936201d7ff1f7cfee255402776b1095d14575` |
| 5933 | `0xC0000100` | `0x8C197F20` | `0x8C00EE9C` | 19796859900 | `d93456bb56c5caa02fc8a6d9b27d9a9c28a3d65c616554703224262f66acc9b2` | `82400217377a6429faae8101c91e6cc00b1b49faa0121f54a0484bdc13ced840` |
| 5933 | `0x40300200` | `0x8C197F20` | `0x8C00EE9C` | 19796863568 | `28bb47106636fb6ccea09053cce9014be738524f21cd5f9f3502fc1dead6262d` | `bacc6686e4d7d1cabde136059b8b8ccfaf367aed0706f34074e640ab23e09c6a` |
| 5933 | `0x40300200` | `0x8C199B6C` | `0x8C00EE9C` | 19796875621 | `19c4a6d280b79790a1469e155b4456bf2f85209ca9efe7ce7c0a7e3c369f8931` | `fe71db7b65394e2917b311d6552620feb161e77fd978aac58668c6e9585ad3b8` |
| 5939 | `0xC0000100` | `0x8C197F20` | `0x8C00EE9C` | 19816867556 | `00bfe050d5e37d269c9b215a87427b888dd80abf8be9038060a3bfee52a3e9dc` | `12f1f8b230a62b3df1d4d511512cec80b93f9ea1615cf9c1e128351befebaac2` |
| 5939 | `0x40300200` | `0x8C197F20` | `0x8C00EE9C` | 19816871344 | `20803ec5e1faaa79d386d8d01c501d81619ac1ccbe74137ea55279f9d3d68ef7` | `0e9a8ffe6f970845848daac84feb6e34c84004ed31298d8f99264e36d47eef70` |
| 5939 | `0x00000100` | `0x8C199B6C` | `0x8C00EE9C` | 19816884512 | `363467fd3e032122a535104e7b644e152ef6410a4b440db035531d50b233819c` | `f41f35345c4ea9a205eb9c6acb3aacb76947335e8f96ef5dcf202957a9af25d2` |
| 5953 | `0x00300200` | `0x8C199B6C` | `0x8C00EE9C` | 19863646588 | `09d0a120d1d326a6cacdddc9d8422d7eb7d1dd009eed3fd4804faabe8f21f502` | `d380211dfffe782076975ab000e32e4205e0c9483e05ffb100f26c4e3a8c804d` |
| 5955 | `0xC0000104` | `0x8C197F20` | `0x8C00EE9C` | 19870005656 | `ce4f2ea2e7d83168082011b8e87c819ecba1c47f19544c1e9cc64511c6694bf5` | `3abb9435d73266f81cda6d7bf768edb3bbc651c9cf49c4908ec6bb03126f3ca9` |
| 5955 | `0x40300200` | `0x8C197F20` | `0x8C00EE9C` | 19870009324 | `8344ba5c2dad81b96265ea530b6dfdb0ad3805f03e69e5f1f3fd265fc576c5c8` | `0ed1e24c0c356438fc1305dc9bfc107ac8a3607e5f76f289901b4ddb0e555431` |
| 5960 | `0x00000104` | `0x8C199B6C` | `0x8C00EE9C` | 19887002396 | `7098a226151bc74a9ba7d3c98bc845808f8ed398efa654284fce757dedcc8c8c` | `0ded6a17e610a47a306aaa26f8e0e0f62188960833ed31da752f7dbc1bc9325d` |
| 5961 | `0x00100502` | `0x8C197F20` | `0x8C00EF14` | 19890192301 | `0276ad84860149921c33168f0adb7d71988682e4e1bbad43f1cd7b89621e58e4` | `d938afa8c40ba6ce2b5d3f901b93829c1c465a690ffbac789af26954bb27a7a0` |
| 5981 | `0xC0000100` | `0x8C197F20` | `0x8C00EE9C` | 19957038027 | `e6678ca4e8f78208cf06ab9308258d28c3ff53ae3c1130ec259271b94f0c4eec` | `60b5b008a2d6868c50de3e567245a7a183292ec8dfa5373d3e81210eedddb512` |
| 5981 | `0x40300200` | `0x8C197F20` | `0x8C00EE9C` | 19957041696 | `2ab92f89acb428662ea2ab817376dae14e0bd89d13dac7e7d2a242895a3b49a7` | `e7e2b2515f98901f57d7f071680475a50c3495a36f7ad1f0aab571f4591ebfaf` |
| 5985 | `0x40300200` | `0x8C199B6C` | `0x8C00EE9C` | 19970264094 | `8fbdc9968e3a08cc011e2d5645516de5b77702f296b663816618728a015a7ee0` | `c6ab4a40cec27428aba585a4e045966826b406f13ccf8ef7f8db1d8eab4e5daa` |
| 5991 | `0x00000100` | `0x8C199B6C` | `0x8C00EE9C` | 19990431391 | `1cbdc0bab69595f01ce3b92f44bbb764b3bd4b2bee9adfe46a5a678fdb79fd14` | `e6a5d300d676a78debefd37f88a465a962a610fd476888fe786f89d07ec4b5f8` |
| 6005 | `0x00300200` | `0x8C199B6C` | `0x8C00EE9C` | 20037137510 | `d1faf1486e87e91c3d2c86d458ba73f752e7b1dc850f663d9227302607d3c66d` | `6131c7dce01164042fcf931946045b831ca8068fb3a24727d7fff45274d18a86` |
| 6007 | `0xC0000102` | `0x8C197F20` | `0x8C00EE9C` | 20043698784 | `ab23b2326adea89fd85d6ae1e958d6367b2a5b09c663d89e22bf964517cd314d` | `6e66916ff1fdb216ed07102a36b3be931b2027f8b2012a9877e184b7c08e3e9e` |
| 6007 | `0x40300201` | `0x8C197F20` | `0x8C00EE9C` | 20043702452 | `cf4ed0ff26ce303fefba27daf86574a5526a1e0b0808fab708a9ecbf6a7378ac` | `6095e182000232e4d0ef2dbf0adb0c34ae346ee2b478a246f3bf111c1abb98f6` |
| 6012 | `0x00000104` | `0x8C199B6C` | `0x8C00EE9C` | 20060544094 | `49102916d2c3148fef7965080ed80fc9e4063ad5d0e99251f32f638ffa257f18` | `fc1d9d30d4c9db3e5e5afa297214246a632f2ba4251aaa6430620487e64a28ac` |
| 6013 | `0x00100502` | `0x8C197F20` | `0x8C00EF14` | 20063525187 | `4d924e2fce431686f510e6cdd1de0e7b0797ceec51960b0311300e7f55e262bc` | `0fd38b299f7e54e9acb8ea8267c2c0c9a92ae3985be2d70a87e0f9e0c20f8cc4` |
| 6013 | `0x00100503` | `0x8C199B6C` | `0x8C00EF14` | 20063536090 | `32c4ccbc2680501e38b5eb42bb3697993a51923ac79ba51efe20231f296d171d` | `e3bdb36b1ccd7fdef6fd1c719f4efc1f0d2835e146e137f124c45d3bca9439c1` |
| 6033 | `0xC0000100` | `0x8C197F20` | `0x8C00EE9C` | 20130356843 | `155229a5b253bbf307562682e7eecfdfc4cf6f46aa06ffd4f9040aae6037db5d` | `eded7ac3f0a361bd83f5663bfcc590bfcc3124de0e65cc9f204135f1a8c04d1e` |
| 6033 | `0x40300200` | `0x8C197F20` | `0x8C00EE9C` | 20130360511 | `77bd09257713f12557e3f7ba156a3353333ee596a8df5e1c60cdab7b00afe1d5` | `49c59d45967e0e2394e8c8fc64110a9640e31a80d9ca0a0492e39c2cf8c5075f` |
| 6039 | `0xC0000100` | `0x8C197F20` | `0x8C00EE9C` | 20150374884 | `96e1cd6c92657be175178962cdef8575b62a1fadc7188a51ac83d2f8ea0d8929` | `6ae0c56585e9795abcc2843ad8479e19e7c2873e0906ea553b1663e793aeed0b` |
| 6039 | `0x40300200` | `0x8C197F20` | `0x8C00EE9C` | 20150378708 | `3d0a6add2ed8b9fc6b900296a2608180325f8a9e8da8e4196afa8affe0515075` | `a4542a782936919c39b4825dcb7b0460c8d1731f67b19afc104ed33720439461` |
| 6047 | `0x40300201` | `0x8C199B6C` | `0x8C00EE9C` | 20177156861 | `7f896548fa17c69f0e05313b5500fc8241a4be08297db4c6e08f443affd4781c` | `52de5ce44dd63c5506c100f2e44588969782eebade343c0b3dd4592216289a2b` |
| 6053 | `0x00000102` | `0x8C199B6C` | `0x8C00EE9C` | 20197290017 | `7384ca337c3a6e4692c30623094f240633074d1fe0c5abaedbf330065641afcb` | `a3be67db379c907115dab435201de1fac9a5b8d7c6c5545fdd48c3cdf28b0817` |
| 6061 | `0x00000204` | `0x8C197F20` | `0x8C00EE9C` | 20223960019 | `19cf22826d0c9f753054850f54e5731012851a58079811f6f91e4642c92e536b` | `81c54f20a45394d857e487cea00b178d761d9fab5bde7421b83a228f0e4ce266` |
| 6063 | `0x40000106` | `0x8C197F20` | `0x8C00EE9C` | 20230662068 | `5bf942116410463b977adde3f5695f890dccacd6ac667cd6c8256fa4a5f5a57c` | `f353b9629c7b9caf965d33a14670ce76ba59acdb67eb8f4649ba609424e2653a` |

Se pasó el primer RAM+Ctx sin modificar al gate `--captured-entry-cpu`, con los
contextos callees de `a029-resource-path-same-replay-20261026-02`. El verificador
rechazó antes del diferencial:

```text
FAIL captured dispatcher-entry ABI/state is not a recognized unmodified fixture
```

El primer snapshot tiene `r4=0x60000234`, `r5=0x8C197F20`,
`SP=0x8C00EE9C`, caller/PC/PR de entrada raíz; no satisface ninguna de las
firmas exactas reconocidas. No se mezclaron ni normalizaron estados, no se amplió
el gate, y no se ejecutó diferencial entre sesiones.

## Resultado y límites

La variante comprueba un segundo personaje activo bajo inputs naturales y vuelve
a producir entradas raíz diversas y reproducibles. Sigue sin capturar llamadas
ni RAM+Ctx de `0A23FE`, `0A24C8`, `0A24EE` o `0A24F8`; tampoco de los dos vecinos.
Este negativo está acotado a esta receta/replay: no prueba inalcanzabilidad,
aceptación runtime ni cierre transitivo. No se crea fixture. Los cuatro sitios
permanecen bloqueados hasta capturar estado guest dentro de una ruta requerida,
sin sintetizar estados ni intervenir callees originales.
