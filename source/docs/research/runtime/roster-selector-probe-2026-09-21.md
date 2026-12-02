# Enlace runtime de roster y descriptor

La sonda `scripts/probe_roster_runtime.py` cargó `kofxi_2.state` y leyó la
RAM de la pelea con GDB detenido. La base correcta del team es
`0x8C27CB54/0x8C27CD4C`; las direcciones `+0x50` son un subbloque usado por la
ruta de selección de líder, no el inicio del team struct.

## Lectura observada

| lado | roster completo | slot activo | charID | nombre | `object+0xDC` | `object+0xEA` |
|---|---|---:|---:|---|---:|---:|
| P1 | Ash, Oswald, Shen Woo | 0 | `0x00` | Ash | `0x0100` | `0x0000` |
| P2 | Oswald, Shen Woo, Terry | 0 | `0x01` | Oswald | `0x0105` | `0x0001` |

Una segunda lectura con `kofxi_4.state` mostró Gato activo en P1 y P2:
`charID=0x0D`, `object+0xEA=0x000D`, mientras `object+0xDC` siguió siendo
`0x0100`/`0x0105` según el lado.

La lectura adicional de `kofxi_3.state` amplió la asociación: P1 cargó
`charID=0x18` con `object+0xEA=0x0018` y P2 cargó `charID=0x05` con
`object+0xEA=0x0005`; ambos conservaron `object+0xDC=0x0100/0x0105` según el
lado. Esto confirma que `+0xEA` sigue al personaje activo dentro de varios
estados restaurados y que `+0xDC` codifica el rol normal del objeto.

La construcción estática de `0x8C0CABD6–0x8C0CAD06` predice exactamente esos
dos valores para `group=0`, `index=0` y `group=0`, `index=1` en modo normal:

```text
0x0100 | ((0 & 3) << 2) | ((0 & 3) << 4) | (0 & 3) = 0x0100
0x0100 | ((1 & 3) << 2) | ((0 & 3) << 4) | (1 & 3) = 0x0105
```

La tabla de pares en `0x8C12F320` seguía con sus valores iniciales `0xFF` en
esta lectura. Por tanto, el enlace comprobado aquí es el del roster y el
descriptor; todavía hace falta forzar `point=1/2` o cargar estados con otros
personajes activos para completar `index/group → charID` y luego medir el
daño del mismo ataque contra cada receptor.

## Estado de confianza

- `team+0x150+slot*0x20+0x00` → `charID`: confirmado en vivo.
- `object+0xDC` → selector de descriptor: confirmado en vivo para Ash y Oswald.
- `object+0xEA` → selector de registro: confirmado en vivo para los mismos dos.
- `object+0xEA` → `charID` del receptor: confirmado adicionalmente con Gato en ambos lados.
- nombres para todos los valores del descriptor: pendientes de más capturas;
  la asociación `+0xEA → charID` queda confirmada para `0x00`, `0x01`, `0x05`,
  `0x0D` y `0x18` en estados restaurados.
