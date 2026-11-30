# Mapeo Hitbox UNI ↔ Runtime PS2 — Correlación con Emulador

## Resumen

Este documento correlaciona los datos de hitbox almacenados en los archivos `.UNI`
(sección 10, cabecera de frame) con los datos capturados en runtime desde el
emulador PS2 via el visor Lua (`lua/game/pcsx2/kof_xi/`). Se utilizó un log de
6007 frames de gameplay con Ash, Shen Woo y Oswald como referencia de validación.

## Hallazgo AW: Gato act 94/97 (2026-08-27)

### Supers de Gato: 236236A/C (2026-08-27)

El input real de los supers de Gato no corresponde a las acciones 206/207:
`236236A` produce `action=204` y `236236C` produce `action=205`. Ambas rutas
terminan en `fid=187`, donde el UNI contiene canónicamente `boxID=0x32` en
slot 0 (`xflags=0x8030`) y runtime activa la máscara `0x0D`. Los extras
`0x8000`/`0xC000` de los frames de preparación son datos auxiliares y no la
fuente de esa caja.

En una prueba directa con Flycast-GDB, el visor de cajas declaradas del UNI de
Gato (`0x0D`) no muestra una caja de ataque para act 94 (anim 92) ni para act
97 (anim 98): sus cabeceras sólo exponen las cajas vulnerables. Al estudiar los
spans posteriores de Section 10 aparecen, sin embargo, subregistros de seis
bytes dentro de esos spans; son la fuente estática que el visor antiguo estaba
descartando. El runtime sí materializa la caja de ataque. En `fid 124` se
observó:

```text
player 1: action=94, hitboxesActive=0x0F
slot 0: boxID=0x21, rel=(36,66), half=(22,12), full=44x24
slot 1: boxID=0x01, half=(22,16)
slot 2: boxID=0x01, half=(14,14)
slot 3: boxID=0x02, half=(20,34)
```

`boxID 0x21` pertenece al rango de ataque (rojo). Esto demuestra que la
representación estructurada que consumía el parser antiguo no era equivalente
a la representación completa del UNI: el dato vive en un span extendido y el
runtime lo materializa durante el dispatch de la acción. No es evidencia de un
parche externo al UNI. La captura inicial de act 97 quedó contaminada por una
transición a act 95; la captura pointblank posterior sí confirmó act 97 y se
documenta más abajo. Los casos hit, block y whiff deben seguir registrándose
frame a frame.

### Comparación de tablas observada

La extracción actual del UNI produce estas secuencias:

```text
act 94 -> Sec4 #66 -> anim 92:
  fid 122: active=0x0C, vuln 0x01/0x02
  fid 123: active=0x0E, vuln 0x01
  fid 125: active=0x0C, vuln 0x01/0x02
  fid 126: active=0x0C, sin definiciones

act 97 -> Sec4 #69 -> anim 98:
  fid 104: active=0x0C, vuln 0x01/0x02
  fid 104: active=0x0C, sin definiciones
  fid 150: active=0x0C, vuln 0x01
  fid 151: active=0x0C, vuln 0x01/0x02
  fid 152: active=0x0C, sin definiciones
```

En cambio, durante act 94 runtime escribió `fid 124`, que no aparece en la
lista estática anterior, y activó slot 0 con `boxID 0x21`. En el mismo frame
runtime también sustituyó el contenido de slot 1 por `boxID 0x00`, mientras
que el UNI describe slot 1 como `boxID 0x01`. Esto apunta a una diferencia de
índice/playlist o a una rutina que recompone las cajas al entrar en la acción;
no debe atribuirse todavía al frontend.

### Matriz runtime reproducida

Con ambos Gato en Flycast, posiciones fijadas y refill de vida/timer/super antes
de cada caso, se obtuvieron estas observaciones:

| Caso | Runtime observado | Slot de ataque | Resultado |
|------|-------------------|----------------|-----------|
| act 94 / C, ventana activa | `act=94`, `fid=124`, máscara `0x0F` | `0x21`, `rel=(36,66)`, `44x24` | confirmado |
| act 94 / C, block pointblank | `act=94`, `fid=124`, máscara `0x0F` | `0x21`, `rel=(36,66)`, `44x24` | caja presente; reacción por aislar |
| act 94 / C, roll AB simultáneo | `act=94`, `fid=124`, máscara `0x0F` | `0x21`, `rel=(36,66)`, `44x24` | confirmado como whiff |
| act 97 / D, ventana activa | `act=97`, `fid=148`, máscara `0x0D` | `0x21`, `rel=(6,54)`, `32x48` | confirmado |
| act 97 / D, block | `act=97`, `fid=148`, máscara `0x0D` | `0x21`, `rel=(6,54)`, `32x48` | caja presente; repetir con reacción aislada |
| act 97 / D, roll AB | `act=97`, `fid=149`, máscara `0x0C` | slot 0 ausente | observación provisional; lectura posterior a `fid=148` |

El resultado más fuerte hasta ahora es que la caja roja no depende de que el
golpe conecte: act 94 conserva slot 0 durante el roll simultáneo. En ambos
ataques el `boxID` runtime es `0x21`, aunque el UNI de Gato no contiene esa
definición en anim 92/98. Las lecturas deben conservar el dump completo de
`player+0x314..+0x39D`, no solamente la máscara, porque los slots vulnerables
también cambian durante la acción.

En el whiff de D, una lectura posterior del mismo ensayo encontró `fid 149`
sin slot 0. Esto no demuestra que D carezca de caja durante el roll: el frame
activo observado sin roll es `fid 148`, por lo que falta una captura sincronizada
entre `fid 148` y `fid 149` para determinar si el roll suprime la caja o si la
lectura simplemente llegó tarde.

## Fuentes de Datos

| Fuente | Archivo | Descripción |
|--------|---------|-------------|
| **Runtime PS2** | `kof_xi_hitboxes_*.ndjson` | Hitboxes leídos desde RAM del PS2 via Lua |
| **UNI Estático** | `rom_samples/personajes/0004_0000.UNI` | Datos binarios de Ash (char 0x00) |
| **Lua Tipos** | `lua/game/pcsx2/kof_xi/types.lua` | Definición del struct hitbox PS2 |
| **Lua Boxtypes** | `lua/game/pcsx2/kof_xi/boxtypes.lua` | Tabla de clasificación de box_id |

## Estructura del Hitbox en Runtime PS2 (10 bytes)

Definido en `types.lua` como struct dentro del jugador en offset `+0x314`:

```c
typedef struct {
    coordPair position;       // +000h: (word x, word y) = 4 bytes
    byte      padding[2];     // +004h: 2 bytes desconocidos
    byte      unknown;        // +006h: byte desconocido
    byte      boxID;          // +007h: Tipo de hitbox (boxtypes.lua)
    ubyte     width;          // +008h: Mitad del ancho (half-width)
    ubyte     height;         // +009h: Mitad del alto (half-height)
} hitbox;   // Total: 10 bytes × 7 slots = 70 bytes
```

### Slots de Hitbox (7 total)

| Slot | Nombre PS2      | Offset Player | Bit en bitmask | Tipo Usual        |
|------|-----------------|---------------|----------------|-------------------|
| 0    | `attackBox`      | +0x314        | bit 0 (0x01)   | attack, projVuln  |
| 1    | `vulnBox1`       | +0x31E        | bit 1 (0x02)   | vulnerable, counterVuln |
| 2    | `vulnBox2`       | +0x328        | bit 2 (0x04)   | vulnerable        |
| 3    | `vulnBox3`       | +0x332        | bit 3 (0x08)   | vulnerable        |
| 4    | `grabBox`        | +0x33C        | bit 4 (0x10)   | throw             |
| 5    | `hb6`            | +0x34C        | bit 5 (0x20)   | (raro)            |
| 6    | `collisionBox`   | +0x350        | separado*       | collision         |

\* El collision box se controla por un flag separado en `playerFlags.collisionActive`.

### Bitmask `hitboxesActive` (byte en +0x39E)

```
Bit 0 = slot 0 (attackBox)
Bit 1 = slot 1 (vulnBox1)
Bit 2 = slot 2 (vulnBox2)
Bit 3 = slot 3 (vulnBox3)
Bit 4 = slot 4 (grabBox)
Bit 5 = slot 5 (hb6)
```

### Transformación de Coordenadas (runtime → pantalla)

```lua
-- deriveBoxPosition en game.lua
centerX = playerX + (position.x * 2 * facing)   -- facing: -1 o +1
centerY = playerY - (position.y * 2)             -- Y positivo = arriba
width   = hitbox.width * 2                       -- duplicar para dimensión real
height  = hitbox.height * 2                       -- duplicar para dimensión real
```

## Formato Hitbox UNI (6 bytes) — Layout CORREGIDO

Bytes 20-31 de la cabecera de frame de 32 bytes contienen **dos definiciones de
hitbox de 6 bytes cada una**. La correlación cruzada con los datos runtime reveló
que el layout es:

```
Byte   Nombre Real        Tipo   Descripción
+0     visual_param       u8     Parámetro visual/rango (NO es half_width de colisión)
+1     box_id             u8     Clasificación del hitbox (boxtypes.lua)
+2     y_center           u8     Posición Y centro: position.y = y_center * 2
+3     x_center           s8     Posición X centro: position.x ≈ x_center (con ajuste)
+4     collision_half_h   u8     Mitad del alto de COLISIÓN real (runtime height)
+5     collision_half_w   u8     Mitad del ancho de COLISIÓN real (runtime width)
```

### Errores en la Documentación Anterior

La documentación previa etiquetaba los campos como:

| Byte | Etiqueta Anterior | Etiqueta Correcta     | Evidencia                       |
|------|-------------------|-----------------------|---------------------------------|
| +0   | `half_width`      | `visual_param`        | Valor 63 constante en idle; no coincide con runtime width |
| +2   | `half_height`     | `y_center`            | byte2 × 2 = position.y del PS2  |
| +4   | `extra1`          | `collision_half_h`    | Coincide exactamente con runtime half_h |
| +5   | `extra2`          | `collision_half_w`    | Coincide exactamente con runtime half_w |

## Evidencia de Correlación

### Ejemplo: Ash Frame 1 (Idle) vs Runtime

**UNI Frame 1 — Hitbox 0 (vulnBox2):**
```
Bytes: 3F 01 2F 04 0A 0A
  visual_param  = 0x3F = 63
  box_id        = 0x01 (vulnerable)
  y_center      = 0x2F = 47  →  position.y = 47 × 2 = 94
  x_center      = 0x04 = 4   →  position.x ≈ 4 (raw)
  collision_h/2 = 0x0A = 10  →  full_h = 20
  collision_w/2 = 0x0A = 10  →  full_w = 20
```

**Runtime NDJSON (Ash idle, vulnBox2):**
```json
{
  "slot": 2, "slot_name": "vulnBox2",
  "box_id": "0x01", "box_type": "vulnerable",
  "rel_x": 16, "rel_y": 188,
  "half_w": 10, "half_h": 10,
  "full_w": 20, "full_h": 20
}
```

**Verificación:**
- `box_id`: 0x01 = 0x01 ✓
- `half_h`: UNI byte 4 = 10, runtime = 10 ✓
- `half_w`: UNI byte 5 = 10, runtime = 10 ✓
- `position.y`: UNI byte 2 × 2 = 94, runtime rel_y/2 = 188/2 = 94 ✓

**UNI Frame 1 — Hitbox 1 (vulnBox3):**
```
Bytes: 3F 02 17 00 2E 14
  visual_param  = 0x3F = 63
  box_id        = 0x02 (vulnerable)
  y_center      = 0x17 = 23  →  position.y = 23 × 2 = 46
  x_center      = 0x00 = 0
  collision_h/2 = 0x2E = 46  →  full_h = 92
  collision_w/2 = 0x14 = 20  →  full_w = 40
```

**Runtime NDJSON (Ash idle, vulnBox3):**
```json
{
  "slot": 3, "slot_name": "vulnBox3",
  "box_id": "0x02", "box_type": "vulnerable",
  "rel_x": 0, "rel_y": 92,
  "half_w": 20, "half_h": 46,
  "full_w": 40, "full_h": 92
}
```

**Verificación:**
- `box_id`: 0x02 = 0x02 ✓
- `half_h`: UNI byte 4 = 46, runtime = 46 ✓
- `half_w`: UNI byte 5 = 20, runtime = 20 ✓
- `position.y`: UNI byte 2 × 2 = 46, runtime rel_y/2 = 92/2 = 46 ✓
- `position.x`: UNI byte 3 = 0, runtime rel_x = 0 ✓

## Tabla de Tipos de Hitbox (box_id → Clasificación)

Transcrita desde `lua/game/pcsx2/kof_xi/boxtypes.lua`:

| Rango       | Tipo          | Color Visor    | Descripción                    |
|-------------|---------------|----------------|--------------------------------|
| 0x00        | dummy         | transparente   | Sin hitbox                     |
| 0x01-0x02   | vulnerable    | azul           | Vulnerable normal              |
| 0x03-0x04   | counterVuln   | azul           | Vulnerable durante contra      |
| 0x05-0x06   | vulnerable    | azul           | Vulnerable variante            |
| 0x07        | vulnerable    | azul           |                                |
| 0x08-0x0D   | vulnerable    | azul           | Extensiones de vulnerabilidad  |
| 0x0F-0x17   | projVuln      | verde          | Vulnerable a proyectiles       |
| 0x18-0x1A   | projVuln      | verde          |                                |
| 0x1C-0x1E   | guard         | cian           | Estado de guardia              |
| 0x20-0x5F   | attack        | rojo           | Hitbox de ataque               |
| 0x60        | attack        | rojo           | Ataque especial                |
| 0x61-0x66   | vulnerable    | azul           | Vulnerable durante ataque      |
| 0x6E-0x7F   | attack        | rojo           | Ataques extendidos             |
| 0x80-0x83   | clash         | negro          | Detección de clash             |
| 0xC7-0xD3   | vulnerable    | azul           | Vulnerables adicionales        |

## Tipos de Hitbox por Personaje (del NDJSON)

### Ash Crimson (char_id: 0x00)
- **attack**: 0x20, 0x21, 0x25, 0x2E, 0x2F, 0x30, 0x32, 0x35, 0x56, 0x58, 0x6F, 0x70
- **vulnerable**: 0x01, 0x02, 0x05
- **counterVuln**: 0x03, 0x04, 0x06
- **collision**: 0x00, 0x01, 0x02
- **projVuln**: 0x17
- **throw**: 0x01, 0x02, 0x05

### Oswald (char_id: 0x01)
- **attack**: 0x20, 0x21, 0x2F, 0x31, 0x32, 0x3B, 0x72, 0x73, 0x74, 0x77, 0x7A
- **vulnerable**: 0x01, 0x02, 0x05
- **counterVuln**: 0x03, 0x04, 0x06
- **collision**: 0x00, 0x01, 0x02

### Shen Woo (char_id: 0x02)
- **attack**: 0x20, 0x21, 0x24, 0x48, 0x5E, 0x6E, 0x6F, 0x70
- **vulnerable**: 0x01, 0x02, 0x05, 0x0A, 0x0B, 0x0C, 0x0D
- **counterVuln**: 0x03, 0x04, 0x06
- **collision**: 0x00, 0x01, 0x02
- **throw**: 0x02

## Configuraciones de Slots Observadas

En el NDJSON se observaron **91 combinaciones únicas** de (personaje, tipo, box_id, slot, slot_name).

**Patrones clave:**
- `attackBox` (slot 0) siempre usa box_ids en rango 0x20+ (tipo "attack")
- `vulnBox1` (slot 1) puede ser "vulnerable", "counterVuln" o "attack" (ej: Ash 0x58, Oswald 0x74)
- `vulnBox2` (slot 2) y `vulnBox3` (slot 3) son vulnerables o counterVuln
- `grabBox` (slot 4) siempre es tipo "throw"
- `collisionBox` (slot 6) siempre tiene box_id 0x00-0x02

## Mapeo para Visualización Sprite + Hitbox

### Sistema de Coordenadas

El sistema de coordenadas del juego:
- **Origen del jugador** = posición de los pies (suelo)
- **Eje Y**: positivo hacia arriba (en coordenadas de mundo)
- **Facing**: -1 (izquierda) o +1 (derecha)

Para superponer hitboxes sobre un sprite renderizado:

```
sprite_origin_x = sprite_width / 2       (centro horizontal)
sprite_origin_y = sprite_height           (borde inferior = pies)

Para cada hitbox en la cabecera del frame:
  box_center_x = sprite_origin_x + x_center * 2 * facing
  box_center_y = sprite_origin_y - y_center * 2
  box_width    = collision_half_w * 2
  box_height   = collision_half_h * 2
  
  rect_left    = box_center_x - collision_half_w
  rect_top     = box_center_y - collision_half_h
```

### Colores de Visualización

Siguiendo la convención del visor Lua:

| Tipo         | Borde      | Relleno          | RGB Borde      |
|--------------|------------|------------------|----------------|
| vulnerable   | Azul       | Azul semi-trans  | #4444FF        |
| counterVuln  | Azul       | Azul semi-trans  | #4444FF        |
| attack       | Rojo       | Rojo semi-trans  | #FF4444        |
| collision    | Blanco     | Blanco semi-trans| #FFFFFF        |
| throw        | Magenta    | Magenta semi-trans| #FF44FF       |
| guard        | Cian       | Cian semi-trans  | #44FFFF        |
| projVuln     | Verde      | Verde semi-trans | #44FF44        |
| clash        | Negro      | Negro semi-trans | #222222        |
| dummy        | Invisible  | Invisible        | transparent    |

## Rutina real encontrada en el ejecutable Atomiswave (2026-08-27)

Usando Ghidra + un read watchpoint en vivo (mismo método que confirmó el
loader LZSS en `docs/research/rom/pk-lz-pal.md`) se ubicó el código SH-4
real que lee estos campos, arrancando de un hecho concreto: el offset
`+0x314` documentado para el struct de jugador **PS2** (PCSX2,
`docs/architecture/runtime/player-memory-map.md`) también aplica al build
Atomiswave — confirmado leyendo en vivo la memoria de Ash
(`playerBase=0x8C196D3C`, savestate slot 2) y encontrando
`position.y=94` exacto en el slot 2 (vulnBox2), igual al ejemplo ya
documentado. Coincide además con que `facing`/`actionID`/`animDataPtr`
ya estaban confirmados en los mismos offsets (`+0x8C`/`+0xEC`/`+0x200`)
en sesiones anteriores — los structs de las dos plataformas están muy
cerca de ser idénticos.

Se armó un read watchpoint sobre el byte "misterioso" (offset +6 del
sub-struct de 10 bytes, el que este doc ya venía llamando `visual_param`)
de un hitbox activo real, y disparó de inmediato. La rutina que lo lee
(`FUN_8C0B28DC`) resultó ser una función de **detección de colisión entre
dos hitboxes** (recibe dos índices de slot, uno para cada lado):

1. Resuelve el puntero a cada hitbox (`base + slot*10` — confirma que
   el stride de 10 bytes por slot también es correcto en Atomiswave).
2. Lee el **byte en offset +4** del primer hitbox (no +7 como asumía el
   layout basado en PS2) y lo usa como índice en una tabla de 256 bytes
   en `0x8C0B2954` → obtiene un valor "categoría".
3. Llama a `FUN_8C0B299C(categoria, box_id_crudo, visual_param)`, que a
   su vez usa `categoria×4` para indexar una **tabla de punteros a
   función** en `0x8C0B29E4` y salta al handler específico de ese tipo
   de caja, pasándole **`visual_param` como primer argumento**.

**Esto explica por qué `visual_param` parecía inconsistente** (63 fijo
en vulnerables idle, pero 63/112/48/34 variable en ataques): no es un
campo con un significado único — es un **parámetro que cada handler de
tipo de caja interpreta a su manera**. El significado real depende del
handler al que se despache, no es una propiedad "plana" del hitbox.

**Sin cerrar todavía**: el intento de leer entradas específicas de la
tabla de categorías (`0x8C0B2954[box_id]`) y de la tabla de punteros a
función (`0x8C0B29E4[categoria]`) para `box_id=0/1/2` dio resultados que
no parecen punteros válidos (direcciones impares o fuera de rango de
RAM) — la indexación exacta de esas dos tablas (¿stride distinto?
¿offset adicional? ¿la "categoría" no es un índice directo?) queda
pendiente de resolver con más lecturas en vivo, idealmente probando con
varios `box_id` conocidos a la vez y comparando contra los handlers reales
via `get_function_by_address` en Ghidra en vez de asumir la aritmética.

**Corrección de layout confirmada por código, no por inferencia**: el
byte que el motor de colisión realmente usa como `box_id` está en el
**offset +4** del sub-struct de 10 bytes, no en el +7 que sugería la
tabla del PS2. Vale la pena revisar si esto también afecta la fila
`box_id` de la tabla al inicio de este documento.

## Campo `visual_param` (byte 0) — Investigación Pendiente

El byte 0 de cada hitbox de 6 bytes tiene un comportamiento particular:
- Para hitboxes vulnerables en idle: siempre **63** (0x3F)
- Para hitboxes de ataque: varía (63, 112, 48, 34, etc.)
- Hipótesis: podría representar el **rango visual** o **alcance efectivo** del
  movimiento, o algún parámetro de la máquina de estados

**No se usa para colisiones.** Los valores reales de colisión están en bytes 4-5.
Se necesita más investigación para determinar su función exacta.

## Limitaciones Conocidas

1. **Solo 2 hitboxes por frame en UNI**: El header almacena solo 2 hitboxes de
   6 bytes, pero el runtime tiene 7 slots. Los hitboxes de los otros slots
   probablemente provienen de otras secciones (ej: sección 2, 4, 18) o se
   heredan del estado de animación anterior.

2. **Collision box separado**: El collision box (slot 6) no aparece en el header
   del frame. Probablemente está en la sección 2 "Hitbox Parameters".

3. **Posición X parcialmente confirmada**: El byte 3 (x_center) como posición
   horizontal funciona para varios casos pero no se pudo verificar
   exhaustivamente con el NDJSON disponible.

## Origen de los `boxID` de ataque ausentes en el visor (2026-08-27)

Se rastreó una escritura real del `boxID` runtime con un write-watchpoint
sobre `player+0x318` (slot 0). El stop ocurrió en `PC=0x8C0830A4`, con:

```asm
0x8C083086  bsr  0x8C082310
0x8C08309E  mov.l @(36,r15),r0
0x8C0830A0  shlr8 r0
0x8C0830A2  and  #127,r0
0x8C0830A4  mov.b r0,@(4,r2)
```

La subrutina `0x8C082310` consume una palabra de 16 bits desde un cursor:

```asm
mov.l @r0,r3       ; r0 apunta al cursor
add  #2,r3
mov.l r3,@r0       ; avanza el cursor
mov.w @r3,r0       ; devuelve la palabra empaquetada
```

En la captura, `r0=0x21` justo antes de la escritura y `r2=0x8C197050`,
que es el comienzo del slot 0. Esto confirma que `0x21` no lo está
inyectando Flycast ni el visor: el juego lo extrae de un registro empaquetado
y lo materializa en la estructura runtime.

El stream apuntado por el cursor estaba en `0x8CDA5FF8`. Su secuencia aparece
literalmente en `0030_000D.UNI`, sección 10, offset de archivo `0x6298`
(frame-table relativo `0x33F8`, dentro del registro de frame 93):

```text
0E 22 3F 01 20 2A 0E 16 04 00 00 00 07 08 00 00
02 0E 00 00 93 03 73 00 82 00 00 00 3F 01 20 29 ...
```

Por tanto, la explicación actual es **datos válidos del UNI en un bloque de
frames/colisión que el parser del webapp no decodifica**, no un parche
adicional de runtime. El parser sí encuentra los registros de vulnerabilidad
de seis bytes, pero todavía no sigue este stream variable de palabras ni
extrae el campo `(word >> 8) & 0x7F` como caja de ataque.

La captura del escritor cayó en act 95 (far C) por la geometría del state,
pero el mecanismo observado es el mismo que produce el `0x21` de act 94/97.
Queda como siguiente verificación correlacionar el cursor exacto de act 94 y
act 97 con sus registros de Section 10; no hay evidencia aquí de un parche
externo.

### Correlación exacta de act 94 y act 97

El bloque `extra` que el parser actual conserva pero descarta contiene las
cajas de ataque. Las dos cajas faltantes fueron localizadas así:

| Act | Anim | Offset UNI | Bytes | Runtime observado |
|-----|------|------------|-------|-------------------|
| 94 C | 92, registro fid 123 | `0x61E8` | `0C 21 21 12 0C 16` | `boxID=21`, `relY=66`, half `22×12` |
| 97 D | 98, registro fid 104 con `xflags=8000` | `0x6676` | `52 21 1B 03 18 10` | `boxID=21`, `relX=6`, `relY=54`, half `16×24` |

La forma de seis bytes de estos subregistros es, para estos casos:

```text
[x, boxID, y, flags, halfHeight, halfWidth]
```

El runtime convierte `y` a coordenadas de pantalla multiplicándolo por dos y
aplica el offset del sprite para `x`. En act 97: `0x1B*2=54`,
`0x18=24`, `0x10=16`, y `0x52 - 0x4C = 6`; coincide byte por byte con la
lectura runtime. En act 94: `0x21*2=66`, `0x0C=12`, `0x16=22`, también
coincide; la parte X requiere considerar el offset/facing de ese frame.

Conclusión: el dato no sólo está en el UNI, sino en el `extra` variable de
los registros de Section 10. El webapp lo muestra como “sin caja” porque su
parser sólo materializa los hitboxes del `hitbox_mask` principal y descarta
estos subregistros extendidos.

### Inventario preliminar de bloques extendidos

El fenómeno es general, no exclusivo de act 94/97 ni de Gato:

| UNI | Animaciones | Registros | Registros con `xflags & 0x8000` | Bytes en esos extras |
|-----|-------------|-----------|----------------------------------|----------------------|
| Gato `0030_000D` | 512 | 3100 | 291 | 2738 |
| Ash `0004_0000` | 504 | 3325 | 282 | 2404 |
| Oswald `0006_0001` | 560 | 4222 | 360 | 3454 |

El parser actualmente retiene más spans entre registros: en Gato son 1511
spans y aproximadamente 17 KB. No todos son hitboxes; aparecen longitudes de
2, 4, 6, 8, 10, 12 y 16 bytes, además de bloques largos. Los valores bajos de
`xflags` parecen seleccionar familias distintas de payload, por lo que no es
correcto tratar todo `extra` como una lista homogénea de cajas.

La familia que ya correlacionamos con cajas de ataque contiene registros de
seis bytes cuyo segundo byte es un `boxID` de ataque (`0x20+`). Ejemplos
confirmados en Gato son `0x61E8` y `0x6676`; en Oswald también aparecen
patrones equivalentes. Otros candidatos deben validarse contra runtime antes
de agregarlos al visor, porque el mismo patrón de bytes puede aparecer dentro
de payloads de efectos, offsets o datos de sprites.

### Inventario global y separación de familias

La sonda `scripts/inventory_uni_extras.py` recorrió los 41 UNI extraídos que
contienen Section 10 (incluyendo archivos especiales con tablas reducidas):

- 20.696 animaciones y 133.813 registros de frame.
- 64.946 registros tienen algún span posterior al registro, con 654.332 bytes
  acumulados.
- Las longitudes más comunes son 4 bytes (41.865 casos), 2 bytes (5.019),
  6 bytes (3.728), 8 bytes (3.425) y 12 bytes (3.373).
- Los `xflags` más frecuentes son `0x0077`, `0x8000`, `0x8064`, `0x0020`,
  `0x0055`, `0x8011` y `0x0070`.

La distribución indica que `extra` no es un único formato. La hipótesis de
trabajo queda así:

| Familia | Evidencia | Estado |
|---------|-----------|--------|
| Subbloques de colisión | Registros concretos `0x8001` con subregistro de 6 bytes y `boxID` runtime `0x21` | Confirmada sólo para Gato 94/97; no generalizar a todo `0x8000` |
| Payload corto de motor | 2–4 bytes, muy repetido entre personajes (`0x77`, `0x20`, `0x55`, `0x70`) | No decodificado; probablemente offsets/flags/comandos |
| Payload extendido de efectos | 8–16 bytes y bloques largos, especialmente en supers/Germinal | No decodificado |
| Datos de animación compleja | secuencias de 28–112+ bytes con varios mini-registros | No decodificado |

Los candidatos de 6 bytes sólo serán promovidos a hitboxes cuando estén
alineados con el subbloque correcto y su geometría coincida con runtime. Esto
evita interpretar accidentalmente bytes como `00 20 00 3F 01 32` como una
caja de `2×100` cuando en realidad son un marcador seguido de otro payload.

### Captura runtime adicional: escritor de `boxID`

Con una sola instancia limpia de `flycast-gdb`, usando `kofxi_4.state` y Gato
activo en P1, el probe de escritura sobre `P1+0x318` se detuvo en:

```text
PC = 0x8C0830A4
r0 = 0x21
r2 = 0x8C197050 (= P1 + 0x314)
r5 = 0x8CDA2BE0 (base runtime de Section 10)
```

El PC corresponde a `mov.b r0,@(4,r2)`. Después de retirar el watchpoint y
ejecutar sólo esa instrucción, el slot quedó como
`00 00 00 00 21 00 00 00 00 00`, confirmando que el byte `0x21` fue escrito en
`P1+0x318`. Esto confirma nuevamente que el valor de ataque es consumido por
el lector runtime de Section 10 y no agregado por el visor.

El disparo fue producido por el botón C en la sesión actual; el estado
observado reportó `action=95`, por lo que esta captura no debe etiquetarse como
act 94 sin una correlación adicional entre la acción de runtime y Section 4.
El intento equivalente con D no disparó dentro de tres segundos y queda como
`sin captura`, no como evidencia de ausencia de caja.

### Correlación pointblank confirmada

Se repitió la prueba con las posiciones escritas en los campos correctos
`player+0x000` (`posX`), usando P1=820 y P2=835. Con la misma instancia limpia
de Flycast, C produjo:

```text
action=94  fid=124  mask=0x0E
PC=0x8C0830A4  r0=0x21  r2=P1+0x314
```

Después de retirar el watchpoint y ejecutar una sola instrucción, el slot 0
quedó en `00 00 00 00 21 00 0D 22 0E FF`, por lo que act 94 sí materializa
`boxID=0x21` desde el flujo runtime. El probe de D corregido a `BTN_EAST`
(HK) produjo igualmente:

```text
action=97  fid=148  mask=0x0C
PC=0x8C0830A4  r0=0x21  r2=P1+0x314
```

Y el slot quedó en `24 00 42 00 21 40 0C 16 0C FF`. Esto cierra la
correlación dinámica de los dos casos sospechosos: las cajas rojas no son un
parche externo del webapp; están en el payload extendido que consume el motor.
### Act 97: segundo subregistro no materializado como caja

La captura posterior de act 97 volcó los siete slots completos después del
watchpoint en `PC=0x8C0830A4`. El `boxID=0x21` apareció sólo en slot 0; los
slots 1, 4 y 5 estaban en cero, y los slots 2/3 contenían las vulnerables
normales (`boxID=0x01/0x02`). El segundo subregistro del mismo `extra`
(`12 21 30 fe 24 14`, offset relativo `0x66`, absoluto `0x66C0`) no produjo
una escritura de `boxID` observable en esa ejecución. Queda clasificado como
`candidate`, no como hitbox, hasta localizar su consumidor.

### Rectángulos anómalos en Gato 198, Ash 208 y Shen 217

La inspección por acción de Section 4/10 mostró que estos casos no son, por
ahora, cajas rojas ausentes del UNI. Hay registros canónicos con tamaños
inusuales:

| personaje/acción | registro | caja canónica | extra |
|---|---|---|---|
| Gato 198 | `anim147/seq1/fid7` | `s1`, `box_id=0`, `120×208` | `xflags=0`, 14 B |
| Ash 208 (Germinal) | `anim185/seq43/fid623` | `s1`, `box_id=0`, `121×112`; `s2`, `box_id=1`, `63×29` | `xflags=0x03CC`, 12 B |
| Shen 217 | `anim169/seq16/fid314` | `s2`, `box_id=0`, `127×115` | `xflags=0x03A7`, 10 B |

Los tamaños y `box_id=0` pueden explicar el rectángulo largo o la desaparición
aparente del sprite en el visor. El extra se conserva y se muestra aparte,
pero no se promueve a una caja hasta observar una escritura causal en runtime.
La captura anterior de Shen confirmó que su record `0x03A7` se lee y que el
runtime observa `half_w=128`; todavía no demuestra que ese extra genere la
geometría.
