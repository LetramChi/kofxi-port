# R05 E3 — escaneo de VRAM restringido a páginas de entradas vivas (parche 0063, nulo) — 28-oct-2026

## Resultado

El perfil de IP posterior a `0061` mostró que el bucket externo `vcruntime140`
(6,5 % del host) era en realidad **`memcmp`** (función `0x01da00–0x01dac7`, 199 B,
**5,46 %** de las muestras del host), llamado desde
`TextureCache::invalidate_changed_vram()`, que cada frame recorre **los 8 MB de
VRAM completos en páginas de 4 KB** (~2 048 `memcmp`/frame). El parche `0063`
restringe ese escaneo a las páginas que alguna entrada viva decodifica y adopta
los bytes en la snapshot al decodificar (helper `adopt_texture_source`), de modo
que una página que entra en el conjunto no parezca cambiada en su primer frame
rastreado.

Medido con dos sesiones independientes de **pareja intercalada B-A-B-A** de dos
binarios congelados (única diferencia el parche):

| Sesión | Binario | Host (s) por bloque | Media (s) | Dispersión intra-brazo | Efecto |
|---|---|---:|---:|---:|---:|
| ronda 1 (n=2) | B1/B2 `69010e59…` (solo `0061`) | 105,724 / 107,211 | 106,468 | 1,40 % | — |
| ronda 1 (n=2) | A1/A2 `28c2c1b5…` (`0061`+`0063`) | 107,931 / 101,428 | 104,679 | 6,21 % | **−1,68 %** |
| ronda 2 (n=3) | B1/B2/B3 `69010e59…` | 99,530 / 98,417 / 103,796 | 100,581 | 5,35 % | — |
| ronda 2 (n=3) | A1/A2/A3 `28c2c1b5…` | 96,594 / 97,574 / 104,431 | 99,533 | 7,87 % | **−1,04 %** |

Diferencias pareadas adyacentes A−B (s): ronda 1 `[+2,207, −5,783]`; ronda 2
`[−2,936, −0,843, +0,635]`. Con las cinco diferencias: media **−1,344 s**,
sd 3,123, se 1,397, **t = −0,96**, p unilateral ≈ **0,83**. Las dos sesiones
coinciden en signo (A marginalmente más rápido) pero el efecto **no se separa del
ruido** en ninguna lectura: está por debajo de la dispersión control (3,40 % en
`--headless`, 1,45 % en pareja con ventana del 27-oct) y dentro de la propia
dispersión intra-brazo (hasta 7,9 % en esta máquina).

**Decisión: parche `0063` retirado** (`recomp/patches` devuelto al estado con
`0061` solo). No se conserva un cambio dentro de la variación, igual que `0062`.

## Evidencia de mecanismo (el lever sí hacía trabajo)

Perfil de IP con la receta `immediate + unthrottled + --host-samples`
(`r05-post-0061-profile-01` con el binario `69010e59…` frente a
`r05-post-0063-profile-01` con `28c2c1b5…`, ambos 3 651 frames), resolviendo el
RVA a la función exacta con el directorio `.pdata` del PE:

| Función en `vcruntime140.dll` | Post-`0061` (25 941 muestras) | Post-`0063` (21 790 muestras) |
|---|---:|---:|
| `memcmp` (`0x01da00–0x01dac7`) | 1 416 = **5,46 %** | 543 = **2,49 %** |

El escaneo de VRAM bajó de 5,46 % a 2,49 % del host (~3 pp de CPU eliminada),
dejando como residuo el `memcmp` por solape que introduce el parche `0039` al
comparar el rango cambiado contra cada entrada. Es decir, el lever **hace lo que
dice** (elimina la mayor parte del escaneo ocioso de los 8 MB), pero el método de
tiempo con ventana no resuelve el efecto a 5 200 frames: **la reducción de CPU no
se traduce en una mejora de tiempo host separable**.

## Fidelidad (intacta)

- **Equivalencia guest byte a byte** en las 10 corridas (2 sesiones de pareja,
  4 bloques cada una, más las 2 de `--render-digests`): `events.ndjson`
  `5bbbb580…`, `replay-audio.wav` `2f71a8df…`, `console-flash-final.bin`
  `4f3d3956…`, idénticos entre bloques y con el control del 27-oct.
- **Equivalencia de render:** A/B con `--render-digests` (Immediate + linear,
  `scale=1`, 5 200 frames) dieron **4 881 / 4 881 huellas offscreen idénticas**
  (SHA-256 `1bf03f2c…`); 0 frames distintos.
- `boot_tree` reproducido byte a byte contra el staging canónico (29/29) con
  `0063` aplicado; `ctest -R '^kofxi\.(devices|resume|texture_cache)$'` **3/3 PASS**;
  `git diff --check` limpio.

## Identidad, receta y límites

| Elemento | Valor |
|---|---|
| Parche (retirado) | `0063-texture-scan-live-entry-pages.patch`, SHA-256 `be903016f8fc12e5736817e2df1edb66b4a61fe47c4e5cfe564af5092a3ba635`, 4 645 B |
| Binario antes (B) | `kofxi_boot_before0063.exe` SHA-256 `69010e59762748da2be31c099cf5e5f7d2d41dc725225f0668b8418409bfdf48` |
| Binario después (A) | `kofxi_boot_0063.exe` SHA-256 `28c2c1b587bf79f3d5f355bf6b2553efbc1c63c80b614b91f7744f2713a0aca2` |
| Input | replay `artifacts/freeplay-windows/20261027T040623.410322Z`, 5 200 frames, RTC seed 1 |
| Receta | ventana Immediate + linear, `scale=1`, `--smooth-present`, audio, `--host-frame-times`, `KOFXI_C_FUNCS=none` |
| Directorios | `artifacts/performance/r05-texscan-20261028-ab-{B1,A1,B2,A2}`, `…-ab2-{B1,A1,B2,A2,B3,A3}`, `…-equiv-{B,A}`; perfiles en `artifacts/arcade-runs/r05-post-006{1,3}-profile-01` |
| Compilador | MSVC 14.44.35207 (`cl` 19.44), `Release`, `/O2 /Ob2 /DNDEBUG`, `-std:c++20`, Ninja |

Límites:

- **Deriva ambiental no estacionaria:** dentro de una misma sesión el tiempo host
  por bloque varió hasta 5,4 % (ronda 2: 98,4–103,8 s) y el nivel absoluto entre
  sesiones fue ~99 s frente a ~106 s. Es la razón por la que el efecto se calcula
  **sólo** con parejas intercaladas y aun así queda dentro del ruido.
- El efecto de ~3 % de CPU proviene del perfil de IP (muestras de tiempo de
  pared, no tiempo exclusivo): es una cota de mecanismo, no una medición de
  tiempo host con ventana.
- Dominio: tramo libre de 5 200 frames, un replay, equipo declarado (i7-9750H /
  RTX 2070 Max-Q); no cubre combate largo ni sesión completa.
- **No cambia el inventario de funciones.** R05 permanece abierto: la corrida
  sigue por debajo de fullspeed.

## Por qué no se conserva

La puerta del frente E exige que el efecto aislado supere la dispersión control
(3,40 %) —y la variación de pareja con ventana, 1,45 %— con fidelidad intacta.
Aquí el mejor estimador aislado es −1,3 % (pareado, n=5) con un intervalo que
cruza cero hasta +1,4 %: por debajo de la barra. El hallazgo útil que queda es
que **el escaneo completo de VRAM ya no es un hotspot tras restringirlo** y que
el residuo de esta familia es el `memcmp` por solape de `0039` (~2,5 % del host);
cualquier reintento debe buscarse con un método de menor ruido, no con esta
receta.

## Referencias

- [Frente E: stores directos a RAM (parche `0061`)](r05-fast-ram-writes-2026-10-28.md)
- [Extensión 8/16 bits (parche `0062`, nulo)](r05-fast-ram-writes-816-2026-10-28.md)
- [Subplan de hotspots R05](../../plans/plan-r05-hotspots-windows-2026-10-27.md)
- [Perfil de IP de referencia (immediate + unthrottled)](r05-windows-performance-baseline-2026-10-27.md)
