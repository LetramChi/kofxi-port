# K' sin pelea jugable: lo que sí se puede sacar del UNI (20-oct-2026)

> El frente de K' sigue **bloqueado en runtime**: su entrada cuelga y la ronda
> se cierra sola (ver
> [`kprime-versus-no-arranca-2026-10-20.md`](kprime-versus-no-arranca-2026-10-20.md)).
> Pero con las tablas estáticas se puede **estudiar a K' sin la máquina**,
> y además se explica por qué su crouch HK tiene tres frames de caja de
> ataque.

## Las normales de K' (estático, sin runtime)

Con la tabla de Sec17 (acción → registro) y la Sec3 seq0 de K':

| acción | movimiento | registro | daño base | hitstun | frames con caja de ataque |
|---:|---|---:|---:|---:|---|
| 88 | close LP | 0 | 5 | 6 | 1 |
| 89 | LP lejos | 1 | 6 | 7 | — |
| 90 | crouch LP | 5 | 5 | 6 | — |
| 91 | close LK | 6 | 6 | 8 | 1 |
| 92 | LK lejos | 7 | 7 | 8 | — |
| 93 | crouch LK | 11 | 6 | 8 | — |
| 94 | close HP | 12 | 7 | 7 | 3 |
| 95 | HP lejos | 13 | 15 | 16 | 3 |
| 96 | crouch HP | 17 | 13 | 13 | 2 |
| 97 | close HK | 18 | 12 | 14 | 1 |
| 98 | HK lejos | 19 | 14 | 15 | 3 |
| 99 | crouch HK | 23 | 12 | 12 | 3 |

Comparado con Ash, K' tiene **más frames de caja de ataque** en los golpes
pesados: el close HP y el HK lejos tienen 3 frames de ataque (Ash tiene 1), y el
crouch HK también (Ash: 1). En los ligeros, K' tiene 1 como todo el mundo.

Eso significa, por la regla de cancelación (bit `0x80` de `state+0x18` = hay
caja de ataque activa), que **la ventana de cancelación de los golpes pesados
de K' es más ancha que la del resto del roster** — 3 frames en vez de 1. Es
justo el tipo de propiedad que hace que el dash de K' (un personaje con
movimientos rápidos y ventanas amplias) sea interesante de medir.

## El crouch HK de K' frame a frame

Es el frame que sale en el visor (acción 99 → anim 103):

| frame | frame_id | mask | active | slots activos | define slot 0 |
|---:|---:|---:|---:|---|---|
| 1 | 242 | 0x8 | 0x8 | 3 | no |
| 2 | 243 | 0x0 | 0x8 | 3 | no |
| 3 | 244 | 0x4 | 0xc | 2, 3 | no |
| 4 | 244 | 0x1 | 0xd | 0, 2, 3 | **sí** |
| 5 | 245 | 0x1 | 0xd | 0, 2, 3 | **sí** |
| 6 | 246 | 0x0 | 0xd | 0, 2, 3 | no (heredada) |
| 7 | 247 | 0x0 | 0x8 | 3 | no |
| … | … | … | … | … | … |
| 12 | 252 | 0x0 | 0x8 | 3 | no (FIN) |

Los "3 slots activos" del frame 6 son **una caja de ataque (slot 0) heredada de
los frames 4-5 y dos cajas de cuerpo (vulnerable, slots 2 y 3)**. Las de cuerpo
no tienen nada que ver con la cancelación; la de ataque es la que cuenta, y su
**herencia** es lo que alarga la ventana.

## Lo que queda sin poder medirse de K'

- El **dash**: sigue sin pelea jugable, así que su ventana de cancelación real
  (cuántos frames, qué transiciones) no se puede medir en headless.  Lo que sí
  sabemos es el marco: la clase por acción es estática y ya está en el webapp,
  y el número de frames con caja de ataque se puede tabular por animación.
- El **+1 de daño** del original: sigue sin explicar, pero ahora con menos sitios
  donde mirar, porque el `base` y el `hitstun` del atacante salen del
  propio UNI (y coinciden con lo que medimos).

## Herramientas

```bash
# el daño base y el hitstun de K' desde el UNI
python3 scripts/uni_combat_tables.py k-prime --json /tmp/k.json

# el recuento de frames con caja de ataque, para cualquier acción
python3 - <<'PY'
import sys; sys.path.insert(0, "src"); sys.path.insert(0, "webapp")
from pathlib import Path
from pal_uni_parser import UNIFile, parse_animation_table
from kofxi_web.etl.extractors import parse_sec5_dispatch, parse_sec4_animids
u = UNIFile.parse(Path("fs_extracted/0058_001B.UNI").read_bytes())
disp = parse_sec5_dispatch(u.sections[5].data)
entries = parse_sec4_animids(u.sections[4].data)
anims = {a.anim_id: a for a in parse_animation_table(u.sections[10].data)}
entry, _, _ = disp[99]
an = anims[entries[entry][0]]
print([i for i, r in enumerate(an.records) if r.hitbox_active & 0x01])
PY
```
