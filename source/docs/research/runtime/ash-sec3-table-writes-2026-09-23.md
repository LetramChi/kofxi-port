# Sec3 y el registro runtime de parámetros — 2026-09-23

## Pregunta

La sonda [capture_sec3_table_writes.py](../../../scripts/capture_sec3_table_writes.py)
vigila los campos que `0x8C0BCEE8` consulta como
`0x8C35B21C + class * 0x98`. La hipótesis a probar era que una escritura no
nula en esos campos enlazara directamente una entrada de Sec3 con la tabla de
parámetros runtime.

## Resultado de la primera captura limpia

La captura con ocho clases alcanzó ocho watchpoints consecutivos, todos con
valor posterior `0`, en `PC=0x8C0BBF1A`. Los registros mostraron:

```text
r3 = 0x8C35B1D8
r0 = 0x44, 0x48, 0x4C, ...
effective = r3 + r0 = 0x8C35B21C, 0x8C35B220, ...
```

Ghidra sitúa ese PC dentro de `FUN_8C0BBE64`. Su caller
`FUN_8C0BBDE4` recorre 19 objetos con stride `0x98` y limpia campos de cada
objeto, incluyendo `+0x44`. Por tanto, los watchpoints coinciden con un campo
embebido del registro runtime, pero estos eventos son sólo construcción o
reset; no demuestran una copia desde Sec3.

La repetición corregida de arranque no produjo eventos dentro del timeout. La
lectura con un estado cargado devolvió selectores `FF` y punteros cero, por lo
que tampoco se promueve como evidencia positiva: la conexión ocurrió antes de
que esa instantánea estuviera lista o la ruta no fue restaurada.

## Cambio en la sonda

La sonda ahora toma un snapshot previo a `cont`, registra `nonzero_classes` y
acepta `--nonzero-only`. Esta opción atraviesa los stores de limpieza, pero sólo
cuenta y persiste eventos donde algún campo vigilado queda distinto de cero.
Ejemplo:

```bash
python3 scripts/capture_sec3_table_writes.py \
  --classes 0 1 2 3 4 5 6 7 \
  --count 32 --timeout 20 --nonzero-only \
  --jsonl /tmp/sec3-table-writes.ndjson
```

## Estado de la hipótesis

La relación `Sec3 → tabla runtime` sigue abierta. La captura confirma la
geometría del registro (`stride=0x98`, campo `+0x44`) y elimina el falso
positivo del constructor, pero falta un evento no nulo cuyo PC/caller pueda
cruzarse con una lectura de Sec3 o con el cargador del descriptor.
