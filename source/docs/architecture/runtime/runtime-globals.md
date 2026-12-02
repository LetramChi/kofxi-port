# Punteros globales de runtime (KOF XI Atomiswave) — RESUELTOS

> Cierra el **BLOQUEANTE** de `flycast-dojo-training/PLAN.md` (§2, §4-5): las
> direcciones del *player struct vivo* (posición/facing/acción/hitboxes) no eran
> fijas porque se accede por una **tabla de punteros global**. Aquí están la
> tabla, la cámara y la regla para seguir a los luchadores activos.
>
> Método: análisis **offline** sobre el framecap existente
> `kof-combo-hitboxes/aw_data/sessions/framecap_20260408_201428`
> (frame_base.bin 16 MB + deltas.bin, 4800 frames). Sin emulador.
> Script reutilizable: `scripts/find_globals.py`.

## 1. Globales (direcciones fijas, leer con BASE = 0x0C000000 + offset)

| Global | Offset crudo | SH-4 | Contenido |
|--------|--------------|------|-----------|
| **playerTablePtr** | `0x217FD0` | `0x8C217FD0` | 12 punteros u32 SH-4 a structs de entidad |
| **camera** | `0x27CAA8` | `0x8C27CAA8` | `X` @ +0 (s16), `Y` @ +2 (s16) |

La tabla **no** es `playerTablePtr -> [puntero] -> array`; es directamente el
array de 12 punteros en `0x217FD0`. Cada entrada es un puntero SH-4
(`0x8C19xxxx`); para usarlo con `BASE`: `raw = (ptr & 0x1FFFFFFF) - 0x0C000000`.

### Layout de las 12 entradas
- **[0..5]** = entidades de combate de ambos equipos (3 chars P1 + 3 chars P2, no
  siempre en ese orden exacto; ver regla de abajo).
- **[6..11]** = proyectiles / efectos / copias nulas (animPtr = 0, posiciones
  basura tipo (320,240) o (0,0)).

## 2. Offsets internos del player struct (idénticos a PS2, verificados en AW)

| Offset | Campo | Tipo | Notas |
|--------|-------|------|-------|
| `+0x000` | posX | s16 | world |
| `+0x002` | posY | s16 | world; **suelo = 672 = 0x2A0** |
| `+0x08C` | facing | u16 | **0 = izq, 2 = der**; entidades NO-luchador traen `0x3C`/`0x3E` |
| `+0x0EC` | actionID | u16 | |
| `+0x200` | animDataPtr | u32 | puntero SH-4; **!=0 (>>24==0x8C) => slot vivo** |
| `+0x204` | actionCategory | u16 | el char en banca trae `0xFF` |
| `+0x226` | charBankSelector | u16 | |
| `+0x2A4` | animFrameIndex | u16 | |
| `+0x2A8/+0x2AA` | spriteOffsetX/Y | s16 | (objetivo A, aparte) |
| `+0x314` | hitboxes[7] | 7×10 B | |
| `+0x39E` | hitboxesActive | bitmask | p.ej. `0x3F0C` |

## 3. Regla para identificar a los 2 luchadores activos (sin team.point)

Recorrer las 12 entradas y quedarse con las que cumplen **ambas**:
1. `animDataPtr (+0x200)` es puntero SH-4 válido (`>>24 == 0x8C`), y
2. `facing (+0x8C) ∈ {0, 2}`.

El char **en punta** (point) trae `actionCategory != 0xFF` y `facing ∈ {0,2}`;
los compañeros **en banca** traen `actionCategory == 0xFF` y `facing` en
`0x3C/0x3E`. **Los índices activos CAMBIAN** con tag/KO (idx2/idx3 al inicio,
luego idx1/idx5, etc.) → **escanear la tabla cada frame, nunca hardcodear índice.**

## 4. Verificación contra ground truth

`rom_samples/kof_xi_hitboxes_20260330_204609.ndjson` (equipo Ash/Oswald/Shen):
frame 0 dice `P1 world_x≈1437 facing der`, `P2 world_x=1504 facing izq`,
`camera_x=896`.

En el framecap, **frame 1000** (cam = **(896, 224)**):

```
[2] LIVE base=0x19A464 pos=(1444,672) face=R act=24   <- P1 activo (≈1437, der)
[3] LIVE base=0x19C0B0 pos=(1504,672) face=L act=190  <- P2 activo (=1504, izq)
```

Coincidencia exacta de posición/facing/cámara → cadena confirmada.

## 5. Proyección caja/posición (de `game.lua` PS2, válida en AW)

```
centerX = playerX + rel.x * 2 * facingSign      (facingSign: der=+1, izq=-1)
centerY = playerY - rel.y * 2
w = width * 2 ;  h = height * 2
```
`facingSign` desde `+0x8C`: `2 -> +1`, `0 -> -1`. Suelo en `posY = 672`.

## 6. Qué desbloquea (para `flycast-dojo-training/kofxi.lua`)

1. **Facing automático**: leer `+0x8C` del luchador activo (quitar el flip manual).
2. **Posición real**: `+0x000/+0x002`.
3. **Overlay de hitboxes**: por cada luchador activo, recorrer `hitboxes[0..6]`
   (`+0x314`, 10 B) filtrando con `hitboxesActive (+0x39E)`, proyectar con §5 y la
   cámara (`0x27CAA8`), dibujar rects.
4. **Estado/máquina de estados por frame**: `actionID (+0xEC)`,
   `actionCategory (+0x204)`, `animFrameIndex (+0x2A4)` ya accesibles por la cadena.

### Receta Lua (deref)
```lua
local TABLE = 0x217FD0
local function deref(off) -- lee puntero SH-4 -> offset usable con BASE
    local p = flycast.memory.read32(BASE + off)
    if (p >> 24) ~= 0x8C and (p >> 24) ~= 0x0C and (p >> 24) ~= 0xAC then return nil end
    return (p & 0x1FFFFFFF) - 0x0C000000
end
-- cada frame: for i=0,11 do local b = deref(TABLE + i*4)
--   if b then local animPtr = read32(BASE+b+0x200); local face = read16(BASE+b+0x8C)
--     if (animPtr>>24)==0x8C and (face==0 or face==2) then -> luchador activo end end end
```

## 7. Pendiente (afinable EN VIVO, no por captura)

- ~~**Mapa exacto índice→(lado, char-slot)** y el offset de `team.point`~~:
  **`team.point` = `team+0x53`** (= `0x27CBA4+3`), resuelto el 19-oct-2026 por el
  programa traducido (el motor lo lee en `fn_8c074824` para colocar a los
  luchadores y lo escribe en `0x8C075778`) y por los volcados `failure.ram`. El
  índice activo de la tabla `0x217FD0` sigue cambiando con tag/KO, así que para
  **dibujar** se mantiene la regla §3. Ver
  [ord01-cierre-point-2026-10-19.md](../../research/runtime/ord01-cierre-point-2026-10-19.md).
- **charID por entidad**: el offset limpio no se aisló desde el dump (Ash=0x00
  colisiona con ceros); usar el `PlayerExtra` del team struct
  (`team+0x150 + slot*0x20 + 0`) que ya es 100% fiable en `kofxi.lua`.
