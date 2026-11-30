# R05 E2 — extensión del store directo a RAM a 8/16 bits — 28-oct-2026

## Resultado

Extensión del camino rápido aceptado en el frente E (`0061`) a los stores de 8 y
16 bits del código emitido (`write8_at`: 7 316 sitios; `write16_at`: 6 799
sitios) con el parche `0062-fast-main-ram-writes-8-16.patch`. Medido con la misma
**pareja intercalada B-A-B-A** de dos binarios congelados, misma sesión, única
diferencia el parche:

| Bloque | Binario | Host (s) | Guest/Host | p50 (ms) | > plazo guest |
|---|---|---:|---:|---:|---:|
| B1 / B2 | `02c1f5b3…` (solo `0061`) | 112,2942 / 112,2190 | 0,7724 / 0,7729 | 21,061 / 20,947 | 4 964 / 4 947 |
| A1 / A2 | `eefd9a63…` (`0061`+`0062`) | 112,6310 / 111,9227 | 0,7701 / 0,7750 | 21,094 / 20,939 | 4 905 / 4 904 |
| mediana | — | 112,2566 → 112,2769 | — | — | — |

**Efecto: +0,02 % (nulo).** La mediana “después” es marginalmente *peor* que la
“antes”; la dispersión intra-pareja es 0,067 % (B) y 0,633 % (A). El efecto no se
separa de la variación en ninguna lectura.

**Decisión: parche retirado** (`0062` eliminado de `recomp/patches`; árbol
devuelto al estado con `0061` solo). No se conserva un cambio dentro de la
variación.

## Por qué era predecible (y por qué el frente E era distinto)

El propio perfil de IP pre-`0061` (`artifacts/arcade-runs/cached-immediate-profile-01`,
25 050 muestras) explica el techo: `DcMemory::write8` era **0,371 %** de las
muestras y `DcMemory::write16` **0,287 %** (0,66 % combinado). El frente E tocaba
`DcMemory::write32`, que era **10,06 %** del host —un orden de magnitud mayor—.
El camino rápido de 8/16 bits sólo puede eliminar el despacho virtual de una
franja cuyo total ronda el 0,7 %, por debajo de la resolución de la pareja.

## Identidad, receta y equivalencia

| Elemento | Valor |
|---|---|
| Parche (retirado) | `0062-fast-main-ram-writes-8-16.patch`, SHA-256 `59a127f85d248e407273e394c8e7ad179bbc5de427e2f0b379c78e4db4ce8212`, 1 272 B |
| Binario antes | `kofxi_boot_0061.exe` SHA-256 `02c1f5b37903c7449cfa1ad246f1ba9515efe367473c3b76d81fea1f75129ebb` |
| Binario después | `kofxi_boot_0061_0062.exe` SHA-256 `eefd9a630409f17bbe7518cecdd949b171280c97b177e748dcc35d8e8e458418` |
| Input | replay `artifacts/freeplay-windows/20261027T040623.410322Z`, 5 200 frames, RTC seed 1 |
| Receta | ventana Immediate + linear, `scale=1`, audio, `--host-frame-times`, `KOFXI_C_FUNCS=none` |
| Directorios | `artifacts/performance/r05-fastwrite-816-20261028-ab-{B1,A1,B2,A2}` |

Equivalencia: las 4 corridas dieron salidas **byte-idénticas** entre sí y con el
control (`events.ndjson` `5bbbb580…`, `replay-audio.wav` `2f71a8df…`,
`console-flash-final.bin` `4f3d3956…`, keyframes `41e3be22…`/`ad1baa93…`).
`boot_tree` reproducido byte a byte contra el staging canónico (29/29) con `0062`
aplicado, y `ctest -R '^kofxi\.(devices|resume)$'` 2/2 PASS.

## Límites

- Mismo dominio que el frente E (tramo libre de 5 200 frames, un replay, equipo
  declarado); no cubre combate largo ni sesión completa.
- **Deriva ambiental entre bloques:** esta pareja corrió a ~112 s, mientras la
  pareja del frente E midió 99–108 s con los mismos binarios/comparables. Es la
  misma razón por la que el efecto se calcula sólo con la pareja intercalada.
- El techo de 0,7 % se deriva de un perfil de IP **pre-`0061`**; es una cota de
  plausibilidad, no una medición del parche nuevo.

## Referencias

- [Frente E: stores directos a RAM (parche `0061`)](r05-fast-ram-writes-2026-10-28.md)
- [Subplan de hotspots R05](../../plans/plan-r05-hotspots-windows-2026-10-27.md)
- [Perfil de IP de referencia (immediate + unthrottled)](../research/runtime/r05-windows-performance-baseline-2026-10-27.md)
