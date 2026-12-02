# Inventario: unit generado vs manifiesto (10-nov-2026)

**Alcance:** cruzar la tabla de despacho que usa `kofxi_boot`
(`build/recomp-docker/games/kofxi/gen/kofxi.functions.json`, 5.700 cuerpos)
con `docs/decomp/kofxi/function_manifest.json` (3.791 direcciones). **Resultado:** antes del lote, 1.909 cuerpos del unit no tenían fila en el
manifiesto y 1.209 tamaños declarados diferían del rango emitido; tras añadir
las 10 filas EC94 y corregir 5 tamaños quedan **1.899** y **1.204**; la brecha es heterogénea y **no** son
1.909 funciones perdidas. En el clúster R01 hay tamaños críticos mal declarados.

## Método

Script reproducible (sólo lectura):
`scripts/kofxi/audit_unit_vs_manifest.py`. Indexa ambas tablas por dirección
entera (el manifiesto tiene 11 claves `0x8C0D67xx` en mayúsculas, que un
`.get("0x%08x")` perdería), y separa:

- `unit_only`: entrada del unit sin clave en el manifiesto;
- `absent_from_unit`: dirección del manifiesto sin entrada en el unit;
- `size_mismatches`: `body_size_bytes` distinto del rango `entry..end` del unit;
- `inside_unit`: dirección del manifiesto que cae dentro de un cuerpo emitido
  (interior, no inicio).

El unit no es ground truth: sus orígenes incluyen `seed`, `pointer`, `branch`,
`call` y `sweep`, y algunos rangos están sobreextendidos o son datos. El
manifiesto tampoco es ground truth: varios tamaños terminan antes del `rts`.

## Conteos

| Métrica | Valor |
|---|---:|
| Cuerpos del unit | **5.700** |
| Funciones con nombre (sin `fn_*`) | 89 |
| Direcciones del manifiesto | **3.791** (corte pre-lote; actual 3.801) |
| Presentes como entrada del unit | 3.791 |
| Ausentes del unit | 0 |
| Unit-only (sin fila en manifiesto) | **1.909** (1.899 tras el lote) |
| Tamaños distintos | **1.209** (1.204 tras el lote) |
| Claves del manifiesto en mayúsculas | 11 (`0x8C0D67xx`) |

Origen de los 1.909 unit-only: `pointer` 747, `seed` 630, `sweep` 294,
`branch` 159, `call` 79. Muchos `branch`/`pointer` son fragmentos o datos; no
se deben añadir al manifiesto sin revisar el límite.

Bytes de cuerpo: unit 1.134.168, manifiesto 606.001 antes y 610.727 después. La diferencia bruta
(523.441 tras el lote) **no** es toda cuerpo ausente: incluye solapes y rangos
sobreextendidos.

## Clúster R01/F6

| Dirección | Manifiesto | Unit | Delta | Impacto |
|---|---:|---:|---:|---|
| `0x8C0C6338` | 410 | **444** | +34 | el manifiesto cortaba antes del store final/epílogo; el script lee el tamaño del manifiesto, que ahora es 444 B; revisar JSON cacheados anteriores |
| `0x8C0C6200` | 202 | **210** | +8 | corta antes del store final, `add #20,r15`, `rts` y delay |
| `0x8C0A2060` | 4.884 | **5.522** | +638 | corta en `0A3374`; el unit sigue con stores reales hasta `0A35F2` |
| `0x8C0C5854` | 340 | **378** | +38 | EC94 carácter 24 |
| `0x8C0C5B42` | 210 | **238** | +28 | EC94 carácter 28 |
| `0x8C0C4ACE..5C38` (10) | — | 346..642 | — | EC94 sin fila; el verificador ya los envuelve |
| `0x8C0C5DA4` | — | 242 | — | cierra el clúster EC94 (`0x8C35BDF4/BE00/BE04`) |
| `0x8C0C6056` | — | 206 | — | inicializador que pasan los handlers; vecino de `0C6200` |
| `0x8C0C613C` | — | 178 | — | lee `0x8C12CA1C`, llama `0B1788`/`0B162C` |

Los cuerpos C de `0A2060` y `0C6200` **sí** llegan al epílogo; el error está en
el manifiesto, no (por lo medido) en la transcripción. No se debe recortar el C
para “cuadrar” con el tamaño declarado.

## Estado tras el lote del 10-nov

Ya aplicado en `function_manifest.json`:

- `0C6338` 410→444, `0C6200` 202→210, `0A2060` 4.884→5.522, `0C5854`
  340→378 y `0C5B42` 210→238.
- Las 10 filas EC94 ausentes se añadieron con
  `body_size_source=recomp-function-table-rts-boundary`.
- El manifiesto pasa a **3801** direcciones y **610.727** bytes.
- `call_inventory`/`reachability`/`function_body_union` **no** se regeneraron:
  siguen calculados sobre 3791 y el resumen lo advierte.
- `0C5DA4`, `0C6056` y `0C613C` siguen fuera; no forman parte de los 12 EC94.

## Interpretación

- **Unit-only ≠ función perdida.** La tabla de despacho incluye fragmentos y
  datos; hay que clasificar cada rango (código, branch, puntero, pool) antes de
  añadir filas.
- **Size mismatch ≠ tamaño correcto del unit.** Hay casos de +44 KB
  (`0x8C0E6FD0` 378→45.288) que huelen a sobreextensión/over-merge; otros son
  subestimaciones reales (`0C6338`, `0C6200`, `0A2060`).
- **Impacto en R01:** cualquier hash de identidad de cuerpo basado en
  `body_size_bytes` (p. ej. `verify_a029_resource_dispatch.py:71-76`) usa un
  rango distinto del código ejecutado. Antes de aceptar un cuerpo hay que fijar
  el límite con `rts`/delay/epílogo y actualizar el hash.
- **Manifiesto y alcanzabilidad:** añadir 10 entradas EC94 sin regenerar
  llamadas/alcanzabilidad deja contadores inconsistentes; la regeneración
  completa sigue bloqueada por `0x8c0991be`.

## Siguiente acción

1. ~~Corregir tamaños críticos `0C6338`, `0C6200`, `0A2060`, `0C5854`, `0C5B42`~~
   (hecho el 10-nov); revisar los hashes derivados que se hayan cacheado.
2. ~~Añadir las 10 filas EC94~~ (hecho); quedan `0C5DA4`/`0C6056`/`0C613C` y
   la regeneración de call/reachability.
3. Triar los size mismatches grandes como over-merges (empezar por
   `0x8C0E6FD0`, `0x8C078F80`, `0x8C0EBEEC`) antes de tocar el manifiesto.
4. No usar el unit como ground truth de funciones; su origen `pointer/branch`
   no demuestra que el cuerpo sea alcanzable.

## Límites

- Auditoría estática; no ejecuta el juego ni prueba alcanzabilidad.
- El unit puede absorber pools/alineación; el manifiesto puede cortar antes del
  `rts`. Ninguno de los dos es aceptación por sí solo.
- Las direcciones interiores (`0A23FE`, `0A24C8`, `0A24EE`, `0A24F8`,
  `0A2424`, `0A242E`) no son entradas y este cruce no las evalúa.
- No se regeneró `call_site_inventory.tsv` ni la alcanzabilidad.

## Evidencia

- JSON: [`unit-vs-manifest-2026-11-10.json`](../research/runtime/unit-vs-manifest-2026-11-10.json).
- Script: `scripts/kofxi/audit_unit_vs_manifest.py`.
- Unit: `build/recomp-docker/games/kofxi/gen/kofxi.functions.json` y
  `kofxi.report.txt`.
- Manifiesto: `docs/decomp/kofxi/function_manifest.json`.
