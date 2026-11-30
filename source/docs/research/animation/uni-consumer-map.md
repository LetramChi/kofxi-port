# Mapa estático de consumidores UNI

Fuente: `disasm/ax3201p01_full.txt` (sin sesión Ghidra/Flycast).

## Descriptor de personaje

Stride confirmado por los getters: `0x98` bytes.

| Sección | Offset | Getter/dispatcher | Callers directos |
|---|---:|---|---|
| Sec3 | `+0x24` | `0x8c0bca26` (direct descriptor-field getter; class remap + 0x98 stride) | (ninguno directo) |
| Sec2 | `+0x20` | `0x8c0bc7f0` (two-level u16 offset getter) | 0x8c0bc866, 0x8c0bc8b0 |
| Sec17 | `+0x38` | `0x8c0bc748` (two-level u16 offset getter) | 0x8c0bd2d0 |
| Sec1 | `+0x00` | `0x8c0bce5c` (two-level u16 offset getter) | 0x8c0bceaa |

## Selectores de tablas externas

Estas funciones no se cuentan como getters directos de Sec3.

| Dirección | Rol | Tabla/stride | Callers directos |
|---|---|---|---|
| `0x8c0bcee8` | runtime parameter-table selector | `0x8c35b058`, `0x98` | 0x8c0bcb22, 0x8c0bcf36 |

## Dispatcher de scripts Sec4/Sec6/Sec8

`0x8c0bc8e8` selecciona el campo según flags; callers directos: (ninguno directo).

| Campo | Offset | Literal observado |
|---|---:|---|
| Sec4 | `+0x08` | `0x8c35b200` |
| Sec6 | `+0x10` | `0x8c35b208` |
| Sec8 | `+0x18` | `0x8c35b210` |

## Alcance

Esto prueba quién resuelve los punteros de sección y cómo se seleccionan. No prueba todavía el significado de cada registro interno de Sec2/Sec6/Sec8 ni todos los callers indirectos (`jsr @rN`).
