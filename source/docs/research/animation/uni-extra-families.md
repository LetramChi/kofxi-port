# Familias de payload extra de Sec10

Este inventario se generó con `inventory_uni_extras.py` y se resume con
`report_uni_extra_families.py`. Agrupa por `xflags`, longitud y hash exacto;
un valor de `xflags` no se trata como un formato semántico único.

## Resultado del corpus

Los 43 archivos contienen 134.244 registros de frame. 64.973 tienen payload
extra, con 654.480 bytes y 471 valores distintos de `xflags`. La cobertura de
los tres archivos reducidos es pequeña: `0083_0028.UNI` no tiene extras,
`0087_0030.UNI` tiene 1 y `0089_0031.UNI` tiene 28.

| `xflags` | Registros | Longitudes principales | Archivos |
|---:|---:|---|---:|
| `0x0077` | 37.440 | 4 B (33.938), 28 B (487), 34 B (305), 52 B (250) | 40 |
| `0x8000` | 4.104 | 4 B (2.685), 8 B (1.335), 24 B (18) | 40 |
| `0x8064` | 2.293 | 12 B (2.229), 16 B (48), 4 B (14) | 40 |
| `0x0020` | 1.859 | 2 B (1.838), 12 B (4), 36 B (3) | 40 |
| `0x0055` | 1.762 | 4 B (1.760) | 40 |
| `0x8011` | 1.604 | 4 B (1.400), 8 B (186) | 41 |
| `0x0070` | 1.393 | 2 B (1.360), 14 B (14), 38 B (6) | 40 |
| `0x8034` | 851 | 10 B (835), 14 B (11), 4 B (3) | 40 |
| `0x0000` | 734 | 68 B (64), 388 B (54), 2 B (51), 20 B (45) | 40 |
| `0x0071` | 651 | 2 B (641), 14 B (5), 182 B (2) | 40 |
| `0x0034` | 584 | 6 B (584) | 40 |
| `0xC011` | 493 | 8 B (330), 4 B (86), 12 B (68) | 40 |
| `0x4077` | 462 | 8 B (462) | 40 |
| `0x0022` | 439 | 4 B (434), 6 B (4), 166 B (1) | 18 |
| `0xC000` | 385 | 12 B (199), 8 B (112), 170 B (29) | 40 |

## Ash

Ash (`0004_0000.UNI`) tiene 1.620 registros con extra y 16.140 bytes. Sus
familias más frecuentes son:

| `xflags` | Registros | Longitudes principales |
|---:|---:|---|
| `0x0077` | 935 | 4 B (846), 40 B (13), 28 B (12) |
| `0x8000` | 94 | 4 B (50), 8 B (44) |
| `0x8064` | 57 | 12 B (56), 16 B (1) |
| `0x8011` | 54 | 4 B (49), 8 B (5) |
| `0x0055` | 44 | 4 B (44) |
| `0x0070` | 34 | 2 B (34) |
| `0x0020` | 27 | 2 B (27) |
| `0x8034` | 19 | 10 B (19) |

## Interpretación y siguiente captura

La mayoría de `0x0077` tiene exactamente los 4 bytes que explica la regla
actual del lector; sus colas largas quedan separadas como payload no
clasificado. `0x8000`, `0x8064`, `0x8011` y `0x8034` presentan longitudes
dominantes suficientemente estables para priorizar lectores y controles
negativos. Los grupos `0x0000` y los valores específicos de pocos personajes
requieren una segmentación independiente.

Esto reduce la deuda de extras a familias medibles, pero no les asigna efecto
de gameplay. La próxima captura debe seleccionar un ejemplo corto y uno largo
de cada familia prioritaria, comprobar el límite de lectura en RAM y observar
qué campo del estado del jugador cambia.

Reproducir:

```bash
python3 scripts/inventory_uni_extras.py --json /tmp/uni-extras.json
python3 scripts/report_uni_extra_families.py /tmp/uni-extras.json \
  --output docs/research/animation/uni-extra-families.md --top 20 \
  --max-families 15
```
