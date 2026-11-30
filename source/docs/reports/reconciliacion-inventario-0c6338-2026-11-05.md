# Reconciliación del inventario `0C6338` y `0C0D67xx` — 5 noviembre 2026

## Alcance y resultado

Auditoría del bloque del dispatcher `0C6338` motivada por el cuarto tamaño
desconocido (`0x8C0C3B34`), ampliada a una segunda región `0C0D67xx`. El
manifiesto no tenía **25 entradas** que el traductor y el verificador del
dispatcher tratan como funciones, más un destino directo adicional
(`0x8C086FE0`) y 11 funciones de la segunda región. En total, **37 altas** y
**14 tamaños** del primer bloque incompletos o sin determinar.

| Métrica | Antes | Después |
|---|---:|---:|
| Direcciones únicas | 3754 | **3791** |
| Tamaños conocidos | 3750 | **3791** |
| Tamaños desconocidos | 4 | **0** |
| Entradas con `body_size_source=recomp-function-table-rts-boundary` | 0 | **54** |

No se cambiaron estados de recuperación, C escrito, comparaciones, integración,
aceptación, puentes de R01 ni prioridades.

## Método

1. **Tabla de funciones del traductor.** `build/recomp/.../kofxi.functions.json`
   se genera desde el ROM al compilar; aporta `entry`, `end`, `size` y `origin`
   (`pointer`, `seed`). Es la misma tabla que usa `kofxi_boot` para despachar.
2. **Verificador del dispatcher.** `recomp/tools/verify_uni_a029_0c6338_regs.cpp`
   enumera los 40 callees que las tablas de `0C6338` pueden alcanzar. 25 no
   tenían entrada en el manifiesto.
3. **Confirmación de límite.** Para cada entrada se desensambló el cuerpo con
   Capstone SH-4 y se exigió que el rango termine en `rts` (+ delay slot) dentro
   de los últimos 8 bytes. Las 40 entradas del bloque lo cumplen.
4. **Solapes.** Se ordenaron los 40 rangos con tamaño conocido del bloque
   `0x8C0C0A00..0x8C0C4A00`: **0 solapes**.

No se usó el tamaño de un cuerpo C como sustituto del binario; la fuente es la
tabla emitida y el desensamblado del ejecutable descifrado.

## Entradas añadidas (37)

Todas tienen `origin` `pointer` o `seed` y `rts`+delay al final. El tamaño es el
de la tabla del traductor.

| Dirección | Bytes | Fin | Origen |
|---|---:|---|---|
| `0x8C0C0ACC` | 20 | `0x8C0C0AE0` | pointer |
| `0x8C0C1578` | 554 | `0x8C0C17A2` | seed |
| `0x8C0C17C8` | 402 | `0x8C0C195A` | pointer |
| `0x8C0C1980` | 138 | `0x8C0C1A0A` | seed |
| `0x8C0C1A60` | 146 | `0x8C0C1AF2` | pointer |
| `0x8C0C1C04` | 242 | `0x8C0C1CF6` | pointer |
| `0x8C0C1DB0` | 1426 | `0x8C0C2342` | pointer |
| `0x8C0C2354` | 368 | `0x8C0C24C4` | pointer |
| `0x8C0C24CC` | 82 | `0x8C0C251E` | seed |
| `0x8C0C25B4` | 412 | `0x8C0C2750` | pointer |
| `0x8C0C2954` | 56 | `0x8C0C298C` | pointer |
| `0x8C0C299C` | 384 | `0x8C0C2B1C` | pointer |
| `0x8C0C2B24` | 800 | `0x8C0C2E44` | seed |
| `0x8C0C2E58` | 448 | `0x8C0C3018` | pointer |
| `0x8C0C3710` | 196 | `0x8C0C37D4` | pointer |
| `0x8C0C3960` | 448 | `0x8C0C3B20` | seed |
| `0x8C0C3F04` | 432 | `0x8C0C40B4` | pointer |
| `0x8C0C40D0` | 386 | `0x8C0C4252` | pointer |
| `0x8C0C428A` | 50 | `0x8C0C42BC` | seed |
| `0x8C0C42CC` | 222 | `0x8C0C43AA` | pointer |
| `0x8C0C43C0` | 18 | `0x8C0C43D2` | pointer |
| `0x8C0C4576` | 84 | `0x8C0C45CA` | seed |
| `0x8C0C46C0` | 142 | `0x8C0C474E` | pointer |
| `0x8C0C4884` | 214 | `0x8C0C495A` | seed |
| `0x8C0C496E` | 342 | `0x8C0C4AC4` | seed |
| `0x8C086FE0` | 150 | `0x8C087076` | pointer |

`0x8C0C43C0` es el caso que abrió la investigación: 18 bytes, prólogo propio,
`rts` en `0x8C0C43CE` + delay slot, y destino de tabla del dispatcher. Queda
incorporado como función independiente. Las 25 entradas de esta tabla más
`0x8C086FE0` suman 26; las 11 restantes hasta 37 se detallan en la sección
siguiente.

## Segunda región: `0x8C0D67xx` (11 entradas)

El mismo método se aplicó a una región completa que el manifiesto no tenía:
`0x8C0D6756`..`0x8C0D71C8`, 11 funciones `seed` de 14 a 428 bytes. Las 11
terminan en `rts`+delay, no solapan con nada y el generador no les atribuye
llamadas directas. Se añadieron al manifiesto, al inventario de llamadas y a
la alcanzabilidad; quedan como **potencialmente vivas** por referencia de tabla,
no como aceptadas ni como muertas.

## Tamaños corregidos o resueltos (14 entradas existentes)

| Dirección | Antes | Después |
|---|---:|---:|
| `0x8C0C0AE6` | 1620 | 1796 |
| `0x8C0C1214` | 770 | 826 |
| `0x8C0C1AFA` | 226 | 246 |
| `0x8C0C2524` | 120 | 122 |
| `0x8C0C2758` | 422 | 478 |
| `0x8C0C3044` | 338 | 384 |
| `0x8C0C31CC` | 444 | 468 |
| `0x8C0C33D4` | 370 | 386 |
| `0x8C0C3584` | 338 | 384 |
| `0x8C0C37DC` | 330 | 380 |
| `0x8C0C3B34` | desconocido | **940** |
| `0x8C0C43D2` | 364 | 412 |
| `0x8C0C45D0` | 206 | 214 |
| `0x8C0C4756` | 266 | 270 |

Además se resolvieron los tres tamaños desconocidos fuera del bloque:
`0x8C0556F0`=112, `0x8C075A2C`=296 y `0x8C0CD9C4`=426. Total: **cuatro
desconocidos resueltos**.

`0x8C0C3B34` usa 940 bytes porque el primer `rts` + delay slot termina en
`0x8C0C3EE0`; el fragmento de 10 bytes siguiente es un epílogo duplicado y el
pool de literales empieza en `0x8C0C3EEA`. No se incluye como cuerpo del handler.

## Llamadas y alcanzabilidad

Además de los tamaños, se actualizaron las dos tablas derivadas:

| Tabla | Resultado |
|---|---|
| `call_site_inventory.tsv` | 3791 funciones, **10281** sitios de llamada, 0 directas sin destino, 8192 sin destino estático |
| `function_reachability.tsv` | 3791 funciones, **3207** potencialmente vivas, **3206** solo por referencia, **584** candidatas no alcanzadas |
| Bytes | 606001 totales, 506121 vivos, 99880 no alcanzados |

Método: grafo de llamadas directas resueltas en `call_site_inventory.tsv`;
entradas tomadas como datos = flags históricos para las funciones antiguas más
`origin=pointer` o presencia en las tablas de punteros para las nuevas; cierre desde `0x8c010000`. Las 37 altas
aportan 138 aristas directas (las 11 de `0C0D67xx` no llaman a otras funciones
y entran por referencia de tabla). **No es alcanzabilidad runtime** ni una
reproducción exacta del cierre Ghidra: es una actualización coherente con el
inventario actual.

## Verificación

- `function_manifest.json` válido y con `function_count_address_unique` =
  `body_size_known_count` = 3791.
- Los 40 rangos del bloque tienen tamaño conocido, terminan en `rts` y no se
  solapan.
- `scripts/kofxi/render_function_manifest_summary.py` regenerado: 3791
  direcciones, 0 desconocidos y 54 límites de la nueva procedencia.
- La aritmética de procedencias cuadra: 3365 + 211 + 116 + 7 + 9 + 29 + 54 =
  3791.
- No se ejecutaron pruebas de runtime: el cambio es de metadatos de inventario.

## Límites

- **Se recalcularon** llamadas y alcanzabilidad con el inventario actualizado y
  las entradas nuevas; no son una reproducción exacta del cierre Ghidra.
- No se añadió cuerpo C, comparación ni aceptación para las entradas nuevas.
- La auditoría cubre el bloque del dispatcher `0C6338`; otras regiones pueden
  tener el mismo tipo de omisión y no se revisaron.
- El tamaño de `0x8C0C3B34` excluye el epílogo duplicado de 10 bytes; si se
  demuestra que es una salida compartida, el límite debería revisarse.
- No se modificaron prioridades, R01–R05, puentes ni estados por función.

## Archivos

- `docs/decomp/kofxi/function_manifest.json` (37 altas, 14 tamaños, 2 conteos,
  `call_inventory` y `reachability`).
- `docs/decomp/kofxi/call_site_inventory.tsv` (138 aristas nuevas).
- `docs/decomp/kofxi/function_reachability.tsv` y
  `function_reachability_summary.json` (3791 filas).
- `docs/decomp/kofxi/function_manifest_summary.md` y
  `docs/decomp/kofxi/function_manifest_tracker.tsv` (regenerados).
- `scripts/kofxi/render_function_manifest_summary.py` (nueva procedencia).
- `docs/plans/plan-maestro-decomp-port.md` (cifras y pendientes).
