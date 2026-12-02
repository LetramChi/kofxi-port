# R01 — captura Oswald post-retorno del callback de `0A2060` (30-oct-2026)

Se repitió el escenario natural Oswald con capturas RAM+Ctx después del retorno
de `0A0B28` a `0A2060`. Ambas ejecuciones completaron los 600 frames y produjeron
trazas instrumentadas byte-idénticas. En los 60 retornos observados, 23 estados
tenían `u32(SP+132+1500) != 0`; sin embargo, sus palabras guest `SP+24` fueron
solo `0x6080060B` o `0x6040060C`, sin los bits `0x08000000`, `0x01000000` ni
`0x02000000` que habilitan las rutas pendientes. No hubo llamadas desde
`0A23FE`, `0A24C8`, `0A24EE` o `0A24F8`. Es evidencia post-callback más directa
que una entrada pre-prólogo, pero no produce fixture para esas ramas, no prueba
inalcanzabilidad y no cambia el estado de R01.

## Identidad y receta

- Escenario versionado: [`a029-resource-oswald-active-input-600.toml`](../../../recomp/scenarios/a029-resource-oswald-active-input-600.toml), SHA-256
  `7788ea0cf523e93122d1ef189b137682c108c2c473bfc714bf010fcc44ccdbd4`.
  P1 Ash/Oswald/Shen-Woo, orden BAC, líder slot 2; P2 Kim/Terry/Ryo, ABC.
  Usa 202 acciones ordinarias y no contiene `resource_controls`.
- Binario: SHA-256 `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`.
  UNI `rom_samples/personajes/0006_0001.UNI`: SHA-256
  `73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`.
- Se usó `KOFXI_C_FUNCS=none`. Los hooks existentes solo capturan el retorno de
  llamadas guest; no escriben memoria/registros ni sustituyen callees. Las
  capturas quedaron en dos directorios ignorados por Git:
  `artifacts/versus/a029-resource-oswald-postcall-all-20261030-01/` y
  `artifacts/versus/a029-resource-oswald-postcall-all-recipe-check-20261030-01/`.
- Las dos trazas `uni-probe/events.ndjson` miden 243,797,326 bytes y tienen el
  mismo SHA-256
  `2e6e3c995e770bb3299525c554efeae59b8d29b946349e2db9b000ee652150c0`. Cada una
  registra 98,239 eventos `guest_call`, 60 `guest_call_return` de
  `0A2342→0A0B28` y 60 pares RAM+Ctx completos para esos retornos. Los 180
  archivos RAM/Ctx/JSON asociados coinciden byte por byte entre repeticiones.
  La sonda marca `read-limit` al llegar a 200,000 eventos `read`; el conteo de
  llamadas/retornos y las capturas de retorno no se filtran por ese límite.
- Receta PowerShell, desde la raíz del repositorio:

  ```powershell
  $env:KOFXI_C_FUNCS = 'none'
  $env:KOFXI_UNI_TRACE_CALLS = '8c0a0a84,8c0a0b28,8c0a377a,8c0c6338'
  $env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '0'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT = '64'
  $env:KOFXI_UNI_TRACE_CALL_RETURN_CALLER = '0x8c0a2342'
  python scripts/run_recomp_versus.py --headless `
    --scenario recomp/scenarios/a029-resource-oswald-active-input-600.toml `
    --uni-probe rom_samples/personajes/0006_0001.UNI --uni-first 0 --uni-last 599 `
    --frames 600 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
    --out artifacts/versus/a029-resource-oswald-postcall-all-20261030-01
  ```
  Para reproducir, cambie `--out` por el directorio `...recipe-check...` indicado
  arriba; ambos resultados se conservaron.

## Locales post-retorno y guardas

Los 60 contextos son de 296 bytes y las 60 RAM son de 16 MiB; en cada par el
caller/target es `0A2342→0A0B28` y el SP del contexto coincide con `post_sp` del
JSON. En los 60 estados `SP+124=0`, `SP+132=SP+140` y `u32(table+220)=0`. De
ellos, 37 tienen `object+1500=0` y 23 tienen ese word no nulo. En estos 23
pares, los valores `SP+24`/byte `object+1436`/word `object+1500` fueron:

| Frame | `SP+24` | `object+1436` | `object+1500` | Cantidad |
|---:|---:|---:|---:|---:|
| 5212 | `6080060B` / `6040060C` | `30` | `E000` / `5A00` | 2 |
| 5294 | `6080060B` / `6040060C` | `30` | `EC00` / `1E00` | 2 |
| 5378 | `6080060B` / `6040060C` | `30` | `5000` / `E600` | 2 |
| 5487 | `6080060B` / `6040060C` | `30` | `AA00` / `A000` | 2 |
| 5533 | `6080060B` | `D8` | `F0` | 1 |
| 5613 | `6080060B` | `50` | `F0` | 1 |
| 5694, 5775 | `6080060B` | `D4` | `F0` | 2 |
| 5855 | `6080060B` | `50` | `F0` | 1 |
| 5936, 6017, 6101, 6182, 6263, 6344, 6426, 6507, 6589, 6670 | `6080060B` | `F4` | `FF` | 10 |

Se validaron directamente en los archivos locales los 60 pares RAM+Ctx. Como
ejemplos identificables se registran dos pares completos:

| Frame/captura | RAM SHA-256 | Ctx SHA-256 |
|---|---|---|
| 5212, `return-8c0a0b28-8c0a2342-4` | `78250e29ff26c92fd8da5930cfea2394eba9f5448ed884ef383b1a9ccd2f9f4d` | `6a155e0b3dfb47c2712c86430f7c4970102a852466e53ddccc3da77f26a45085` |
| 5533, `return-8c0a0b28-8c0a2342-16` | `fc83ee0957802d08abb92f9bcd6c16388c6c5ed62307d79c19e31ac324c8e2c6` | `5020db46ff1c73cd224669df6d1658813e4a28bea05891c5d555828992aa421c` |

En los 23 estados con `object+1500` no nulo, `SP+24` carece de los
bits `0x08000000`, `0x01000000` y `0x02000000`. Aunque uno de esos estados tenga
el bit 8 en `object+1436`, sin `0x01000000` no habilita la ruta que consulta ese
byte. Los valores no nulos tampoco constituyen por sí solos la subrama: faltan
las condiciones de `SP+24` que conducen a `0A23FE` o `0A24C8/0A24EE`. No se
ejecutó el gate/diferencial sobre estos retornos ni se alteró su firma.

## Conteos, resultado y límites

En ambas trazas se completaron 600 frames y hubo 60 retornos del callback
`0A2342→0A0B28`; no se registraron llamadas desde `0A23FE→0C6338`,
`0A24C8→0C6338`, `0A24EE→0A377A` o `0A24F8→0C6338`. Tampoco aparecieron las
fronteras conocidas `0A2424→0A377A` y `0A242E→0C6338` en este flujo. La traza
usa una sonda cuyo registro de lecturas termina al límite configurado, por lo
que el conteo de lecturas no es exhaustivo; el conteo de llamadas por caller y
target se conserva en ambos NDJSON. El modo retorno generó las 60 capturas
esperadas de forma independiente del filtro de capturas de entrada.

Este resultado caracteriza el recorrido de una receta con Oswald, no todos los
estados posibles del dispatcher. No se modificó C, el gate, la RAM guest ni los
callees. No se actualiza el inventario por función: la captura aporta límites de
cobertura, no cambia el estado de implementación/aceptación. Los cuatro
fixtures siguen bloqueados y R01 permanece abierta.
