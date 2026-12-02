# Inventario: clases de los huecos unit vs manifiesto (13-nov-2026)

**Alcance.** Etiquetar cada cuerpo del unit que no tiene fila en el manifiesto
(1.899) y cada tamaño declarado que difiere del rango emitido (1.204), con
evidencia de bytes del binario descifrado. Cierra las tareas 2, 5 y 6 de
[C0](../../plans/packages/C0-inventory.md) en su parte estática. **No** regenera el
manifiesto, no ejecuta nada y no reclama alcanzabilidad.

## Receta

```bash
python3 scripts/kofxi/audit_unit_vs_manifest.py \
  --out docs/research/runtime/unit-vs-manifest-classes-2026-11-13.json
python3 scripts/kofxi/render_function_manifest_summary.py
python3 -m unittest discover -s tests
```

Entradas, con hash:

| Entrada | SHA-256 |
|---|---|
| `decrypted/ax3201p01.fmem1.dec` | `6374d8cf…cc9657` |
| `build/recomp-docker/games/kofxi/gen/kofxi.functions.json` | `1de0881d…cfd8f8` |
| `docs/decomp/kofxi/function_manifest.json` | `bebacfaa…38c1c6` |
| Salida `unit-vs-manifest-classes-2026-11-13.json` | `b8573019…687386` |

Artefactos conservados: el JSON de salida y el script. RAM y sesiones no aplican.

## Método

- **Direcciones.** El manifiesto indexa el archivo completo desde `0x8C00FF00`;
  el offset de archivo es `dirección − 0x8C00FF00`. Comprobación: los 2.597
  cuerpos cuyo tamaño coincide con el unit terminan en `rts`+delay en el 91,5 %
  de los casos, así que el mapeo y el detector de `rts` son correctos.
- **Contención.** Índice de intervalos ordenado: un inicio dentro de otro cuerpo
  emitido es fragmento interior; un cuerpo que contiene otros inicios es
  sobre-extensión. No se usa `bisect` ingenuo (devuelve el predecesor aunque no
  cubra la dirección).
- **Final de cuerpo.** `rts_delay` (`0b 00` en los últimos 4 bytes), `rts_only`
  (en los últimos 2: el tamaño excluye el delay slot), `none`, `unreadable`.
  Una llamada de cola también termina sin `rts`, así que `none` es candidato, no
  veredicto.

## Resultados: 1.899 cuerpos unit-only

| Clase | Cuerpos | Bytes | Qué muestra |
|---|---:|---:|---|
| `function_boundary` | 1.380 | 212.002 | sin contención y termina en `rts` |
| `interior_fragment` | 386 | 77.294 | su inicio cae dentro de otro cuerpo emitido |
| `data_or_pool` | 109 | 7.332 | sin `rts` y sin contención: candidatos a datos o tail call |
| `over_merge` | 24 | 66.968 | contienen otro inicio del unit o del manifiesto |

Por origen del unit (los cuatro grupos):

| Origen | `function_boundary` | `interior_fragment` | `data_or_pool` | `over_merge` |
|---|---:|---:|---:|---:|
| `pointer` | 576 | 126 | 30 | 8 |
| `seed` | 544 | 59 | 15 | 9 |
| `sweep` | 243 | 21 | 29 | 1 |
| `branch` | 7 | 147 | 5 | 0 |
| `call` | 10 | 33 | 30 | 6 |

**112** inicios unit-only caen además dentro de un cuerpo del manifiesto
(95 de ellos ya interiores al unit): señal de que el manifiesto fusionó dos
cuerpos. De los 1.380 `function_boundary`, 3 caen dentro de una fila del
manifiesto y 1.377 no están cubiertos por ninguna: son cuerpos que el manifiesto
no tiene, no duplicados.

## Resultados: 1.204 tamaños distintos

| Clase | Casos | Lectura |
|---|---:|---|
| `unit_end_is_return` | 1.115 | el final del unit es un retorno y el del manifiesto no |
| `both_ends_are_returns` | 60 | dos finales válidos: fusionado en una de las dos tablas |
| `no_return_evidence` | 23 | ninguno de los dos finales es retorno |
| `manifest_end_is_return` | 5 | el final del manifiesto es retorno y el del unit no |
| `bytes_unavailable` | 1 | rango fuera de la imagen |

Por dirección (delta = unit − manifiesto): `unit_longer` 1.183, `unit_shorter` 21.

Con la regla estricta —el final del manifiesto es un retorno probado y el unit
sigue más allá— hay **62 sobre-extensiones del unit**; las mayores:

| Dirección | Manifiesto | Unit | Delta | Clase |
|---|---:|---:|---:|---|
| `0x8c0e6fd0` | 464 | 45.288 | +44.824 | `manifest_end_is_return` |
| `0x8c078f80` | 382 | 21.806 | +21.424 | `both_ends_are_returns` |
| `0x8c0ebeec` | 628 | 21.684 | +21.056 | `manifest_end_is_return` |
| `0x8c0532e0` | 428 | 11.842 | +11.414 | `manifest_end_is_return` |
| `0x8c0dadfc` | 1.274 | 9.372 | +8.098 | `both_ends_are_returns` |

En el otro sentido, **5 sobre-declaraciones del manifiesto** (el unit termina en
retorno antes): la mayor `0x8c0f2f00`, manifiesto 1.114 B y unit 614 B.

### Por qué el sesgo es del manifiesto y no del unit

De los 2.597 cuerpos con tamaño idéntico al unit, solo 220 (8,5 %) no terminan en
retorno; entre los 1.204 discrepancias, 1.115 terminan en retorno solo por el
lado del unit y 60 por ambos. La asimetría no se explica por la tasa base. Aun
así, un unit que hubiera fusionado una secuencia de fragmentos pequeños que
termina en `rts` produce la misma firma, y en 14 de los 1.115 casos hay otro
inicio del unit dentro del rango. Por eso la clase es candidata a tamaño
equivocado del manifiesto, no corrección aceptada.

Además, **50 tamaños del manifiesto terminan en `rts` sin el delay slot**
(`rts_only`): 43 en `headless-auto-analysis`, 5 en
`headless-restored-annotated-boundary` y 2 en
`headless-decoded-asm-annotated-boundary`. Es una convención distinta dentro de
la misma tabla y hay que unificarla antes de comparar bytes.

| Procedencia del tamaño | `rts_delay` | `rts_only` | `none` |
|---|---:|---:|---:|
| `headless-auto-analysis` | 2.065 | 43 | 1.252 |
| `headless-restored-annotated-boundary` | 146 | 5 | 60 |
| `headless-decoded-asm-annotated-boundary` | 83 | 2 | 31 |
| `recomp-function-table-rts-boundary` | 69 | 0 | 0 |
| `headless-decoded-runtime-table-entry` | 26 | 0 | 3 |
| `headless-split-overmerged-boundary` | 3 | 0 | 6 |
| `headless-decoded-unbacked-annotation` | 0 | 0 | 7 |

## Cambios en el inventario

- **Claves canónicas.** Las 11 claves `0x8C0D67xx`/`0x8C0D71xx` pasan a
  minúscula; el conteo no cambia (3.801). Test nuevo:
  `tests/test_unit_manifest_audit.py`. Las TSV y `call_targets.json` que produce
  Ghidra conservan mayúsculas en esas filas: los consumidores normalizan a
  entero, y no se reescriben salidas de herramienta.
- **Estancamiento declarado.** `docs/decomp/kofxi/derived_tables_staleness.json`
  fija los dos conteos (3.801 y 3.791) y el motivo.
  `render_function_manifest_summary.py` se niega a renderizar si las tablas
  derivadas cubren otro conjunto de direcciones sin declaración que coincida, y
  también si la declaración ya no cuadra o si sobra. El aviso del resumen cita el
  motivo declarado en lugar de una frase suelta.
- **Niveles de aceptación.** La tabla T1–T3 y sus reglas quedan en
  [`decomp/CONVENTIONS.md`](../../decomp/CONVENTIONS.md#niveles-de-aceptación-t1t3).

## Límites

- Sin Ghidra en este host: no se regeneró ninguna TSV ni el manifiesto; los
  1.380 `function_boundary` no tienen nombre, firma ni xrefs todavía.
- Clasificación estática: no prueba que un cuerpo se ejecute, ni que un rango
  `data_or_pool` sea dato. Un `rts` solo dice que el rango termina en retorno.
- El unit es el `kofxi.functions.json` del build `recomp-docker` del 13-nov;
  otro build puede cambiar los rangos.
- Las tareas 1 (overlay), 3 (generador) y 4 (proyecto Ghidra reconciliado) de C0
  siguen abiertas: sin ellas el manifiesto no se puede regenerar.
