# Sec3 pendiente: control de subtablas y consumidores en slot 4

## Capturas

Se hicieron dos pruebas separadas sobre `kofxi_4.state` (Gato):

1. `probe_sec3_reads.py --entries 7,9,10,11`, vigilando todos los bytes de
   cada subtabla física.
2. `probe_sec3_consumer_entries.py --entries 1,7,8,9,10,11,12` con transición,
   tag y KO controlado.

Cada prueba usó una sola instancia de Flycast.

## Lectura física de subtablas

No hubo lecturas observables durante la secuencia de neutral, movimiento,
normales y especiales:

| Sec3 físico | Offset en UNI | Bytes vigilados | Hits |
|---:|---:|---:|---:|
| 7 | `0x560` | 12 | 0 |
| 9 | `0x574` | 10 | 0 |
| 10 | `0x57E` | 4 | 0 |
| 11 | `0x582` | 30 | 0 |

Estos cuatro resultados son negativos acotados a slot 4 y a esas acciones; no
demuestran que las subtablas sean inactivas globalmente.

## Consumidores compartidos

El breakpoint `0x8C0BD39E` produjo dos hits:

```text
action=start              r4=1 r5=0x100 r6=0x0D r7=0
action=menu-confirm-start  r4=1 r5=0x100 r6=0x0D r7=0
```

El decompilado del consumidor selecciona la rama según `r4`:

```text
r4=0 → Sec3[7]
r4=1 → Sec3[8]
r4=2 → Sec3[9]
r4=3 → Sec3[10]
```

Por tanto, estos dos hits confirman de nuevo Sec3[8] para el selector de Gato
`0x0D`, pero no permiten promover `[7]`, `[9]` o `[10]`. Los consumidores
`0x8C0BCF8C` (índice 1), `0x8C0BD284` (11) y `0x8C0BD718` (12) tuvieron cero
hits en esta corrida.

## Corrección de nomenclatura

La tabla física de Sec3 contiene 12 offsets válidos, índices `0..11`, seguida
por `0xFFFF`. El índice 12 de la sonda de consumidores es una rama lógica del
resolvedor acotado/sentinel, no una decimotercera subtabla. La documentación
debe mantener ambos dominios separados.

JSON transitorio: `/tmp/sec3_missing_slot4.json` y
`/tmp/sec3_consumers_slot4.json`.
