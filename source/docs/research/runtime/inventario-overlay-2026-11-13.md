# Inventario partido: generado + overlay (13-nov-2026)

**Alcance.** Tarea 1 de [C0](../../plans/packages/C0-inventory.md): separar el
manifiesto en hechos de herramienta y estado hecho a mano, sin perder nada y sin
tocar el manifiesto fusionado que leen los consumidores. **No** desbloquea el
generador (tareas 3 y 4 siguen abiertas).

## Receta

```bash
python3 scripts/kofxi/split_function_manifest.py          # una vez; --force para repetir
python3 scripts/kofxi/render_function_manifest_summary.py # fusiona y renderiza
python3 -m unittest discover -s tests
```

El script se niega a sobrescribir un split existente sin `--force`, y antes de
escribir comprueba que la fusión de los dos archivos es igual al manifiesto que
leyó.

## Archivos

| Archivo | Tamaño | Contenido | Quién escribe |
|---|---:|---|---|
| `function_inventory.generated.json` | 3.993 KB | dirección, nombre, módulo, tamaño y procedencia, firma, llamadas pendientes, provenance y los 8 estados de herramienta | herramientas |
| `function_status.json` | 30 KB | 399 filas, 766 valores: `c_written`, `compared`, `integrated_runtime`, `accepted_scenario`, `asm_reviewed` y los campos de overlay `tier`, `evidence`, `bridges`, `exclusion` | a mano |
| `function_manifest.json` | 4,4 MB | vista fusionada; la siguen leyendo auditoría, tests e informes | `render_function_manifest_summary.py` |

El overlay es **disperso**: un campo ausente significa desconocido, y nunca se
escribe `null`. `c_written: false` se conserva (38 filas: «no hay C», distinto de
«no se sabe»).

## Verificación

- La fusión reproduce `function_manifest.json` **byte a byte** (SHA-256
  `bebacfaa…38c1c6`, idéntico antes y después del split) y el resumen y el
  tracker no cambian.
- 110 tests OK (7 nuevos en `tests/test_unit_manifest_audit.py`):
  - la fusión iguala el manifiesto renderizado;
  - el overlay solo tiene campos de mano y ningún `null`;
  - toda dirección del overlay existe en el generado;
  - el generado no lleva estado de mano;
  - `tier` y `evidence` nuevos sobreviven a la fusión;
  - un campo de mano dentro del generado y una dirección desconocida en el
    overlay se rechazan.

## Límites y reapertura

- `generate_function_manifest.py` sigue escribiendo el manifiesto fusionado y
  sigue bloqueado por los 13 informes sin mapeo dirección→contador. Cuando se
  desbloquee debe escribir `function_inventory.generated.json` y leer el overlay
  en vez de recalcular los cinco estados de mano; hasta entonces el overlay se
  mantiene a mano.
- El split no añade evidencia nueva: `tier` está vacío en las 3.801 filas, tal
  como pedía C1.
- Las direcciones siguen normalizadas a minúscula; las TSV de Ghidra no se
  reescriben.
