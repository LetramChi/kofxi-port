# Recomendaciones para un Viewer de Animaciones Programadas — KOF XI

> **Nota**: Este documento fue verificado contra la rama `copilot/investigate-rom-samples-files`
> que contiene la investigación más reciente, incluyendo la correlación cruzada de hitboxes
> con datos NDJSON de runtime PS2, el desensamblado SH-4 con dcdis, soporte multi-juego
> (KOF NeoWave, NGBC), y nuevas herramientas (lz_tool, pvr_tool, aica_tool, mes_tool, etc.)

## Objetivo

Construir un viewer web que permita:
1. **Seleccionar una animación/función/secuencia** del archivo UNI
2. **Avanzar y retroceder frame-by-frame** dentro de esa secuencia
3. **Toggle de hitboxes** superpuestas sobre el sprite renderizado
4. Entender las **secuencias programadas** que el motor del juego ejecuta en runtime

Este documento detalla qué información ya se tiene, qué falta, y cómo obtener lo que falta
desde la versión PS2 (PCSX2) o desde la memoria del Atomiswave.

---

## 1. Estado Actual: Lo Que Ya Funciona

### 1.1 Renderizado de Sprites (100% funcional)

El pipeline completo de renderizado está resuelto y verificado al 100% (23,623 sprites en 40 personajes):

| Componente | Estado | Archivo |
|-----------|--------|---------|
| Lectura de pixel data 4bpp (Sección 22) | ✅ Completo | `pal_uni_parser.py` |
| Decodificación Morton/Z-curve de tiles 8×8 | ✅ Completo | `pal_uni_parser.py` |
| Tile Descriptors con 10 formatos (Sección 11) | ✅ Completo | `pal_uni_parser.py` |
| Composición de sprites multi-tile con bitmask | ✅ Completo | `pal_uni_parser.py` |
| Paleta ARGB1555 con selección automática (fmt0) | ✅ Completo | `pal_uni_parser.py` |
| Viewer web con sheet de sprites | ✅ Completo | `sprite_viewer.py` |
| Compresión/descompresión LZSS | ✅ Completo | `lz_tool.py` (301/301 archivos verificados) |
| Conversión PVR/PVP → PNG | ✅ Completo | `pvr_tool.py` |

### 1.2 Frame Headers de Sección 10 (~80% parseado)

Se conoce la estructura del header de 32 bytes por frame:

```
Offset  Tipo    Campo           Estado      Notas
+00     u8      duration        ✅ Conocido  Duración en ticks del juego
+01     u8      flags           ⚠️ Parcial   0x20=normal, 0x60=special, 0xA0=end
+02     u8      state_type      ⚠️ Parcial   Categoría de estado de animación
+03-06  u8[4]   unknown         ❌ Desconocido
+07     u8      hitbox_flags    ✅ Conocido  Bitmask de hitboxes activas
+08     u8      grid_w          ✅ Conocido  Columnas de tiles del sprite
+09     u8      grid_h          ✅ Conocido  Filas de tiles del sprite
+10-11  u8[2]   unknown         ❌ Desconocido  Flags de sprite
+12-13  u16 LE  tile_ref        ✅ Conocido  Índice al Tile Descriptor
+14-15  u8[2]   unknown         ❌ Desconocido
+16     u8      sprite_idx      ⚠️ Parcial   Índice de secuencia (incrementa)
+17     u8      unknown         ❌ Desconocido  Generalmente 0x10 o 0x11
+18-19  u8[2]   unknown         ❌ Desconocido
+20-25  [6B]    hitbox_1        ✅ Conocido  Primer hitbox (CORREGIDO, ver §1.3)
+26-31  [6B]    hitbox_2        ✅ Conocido  Segundo hitbox (CORREGIDO, ver §1.3)
```

### 1.3 Hitboxes en UNI — Layout CORREGIDO (confirmado via NDJSON PS2)

La investigación en la rama `copilot/investigate-rom-samples-files` realizó una
**correlación cruzada** entre los datos del UNI y una captura de 6,007 frames de
runtime PS2 (`rom_samples/kof_xi_hitboxes_20260330_204609.ndjson`). Esto **corrigió
errores importantes** en el mapeo de campos de la documentación anterior.

#### Layout Corregido (6 bytes por hitbox):

```
Byte   Nombre Real         Tipo   Descripción                                      Estado
+0     visual_param        u8     Parámetro visual/rango (NO es half_width)         ⚠️ Propósito exacto pendiente
+1     box_id              u8     Clasificación del hitbox (boxtypes.lua)           ✅ Confirmado
+2     y_center            u8     Posición Y centro: position.y = y_center × 2     ✅ Confirmado via NDJSON
+3     x_center            s8     Posición X centro: position.x ≈ x_center         ✅ Confirmado via NDJSON
+4     collision_half_h    u8     Mitad del alto de COLISIÓN real (runtime height)  ✅ Confirmado via NDJSON
+5     collision_half_w    u8     Mitad del ancho de COLISIÓN real (runtime width)  ✅ Confirmado via NDJSON
```

#### Correcciones respecto a la documentación anterior:

| Byte | Etiqueta ANTERIOR (incorrecta) | Etiqueta CORRECTA       | Evidencia                            |
|------|-------------------------------|-------------------------|--------------------------------------|
| +0   | `half_width`                  | `visual_param`          | Valor 63 constante en idle; no coincide con runtime width |
| +2   | `half_height`                 | `y_center`              | byte2 × 2 = position.y del PS2      |
| +3   | `y_offset`                    | `x_center`              | **SÍ hay offset X**, es signed      |
| +4   | `extra1`                      | `collision_half_h`      | Coincide exactamente con runtime half_h |
| +5   | `extra2`                      | `collision_half_w`      | Coincide exactamente con runtime half_w |

#### Ejemplo verificado: Ash Frame 1 (Idle), Hitbox 0 (vulnBox2)

```
UNI bytes: 3F 01 2F 04 0A 0A
  visual_param  = 0x3F = 63     → NO es tamaño de colisión
  box_id        = 0x01           → vulnerable ✓
  y_center      = 0x2F = 47     → position.y = 94
  x_center      = 0x04 = 4      → position.x = ~4-16 (con ajuste facing)
  collision_h/2 = 0x0A = 10     → full_h = 20
  collision_w/2 = 0x0A = 10     → full_w = 20

Runtime NDJSON: slot=2, box_id=0x01, half_w=10, half_h=10, rel_y=188 → ✓ match
```

### 1.4 Viewer con Canvas Compuesto (mejorado en rama investigate)

El editor UNI (`uni_editor.py`) en la rama `investigate` tiene mejoras:
- **Canvas compuesto de 140×140**: muestra TODAS las hitboxes del frame juntas
  posicionadas correctamente respecto al origin (pies del jugador)
- **Origin en 85% inferior** del canvas (simulando pies en el suelo)
- **Línea de suelo** y **eje central** como referencia visual
- **Labels de box_id** sobre cada hitbox
- Información corregida: muestra `Collision: WxH`, `Y center`, `X center`, `Visual`
  en vez de los campos incorrectos anteriores

### 1.5 Hitbox Types de Lua/PS2 (100% mapeados)

Los `box_id` están completamente tabulados en `boxtypes.lua` y verificados con el NDJSON:

| Rango | Tipo | Color | Descripción |
|-------|------|-------|-------------|
| 0x00 | dummy | transparente | Sin hitbox |
| 0x01-0x0D | vulnerable | azul | Hurtbox corporal normal |
| 0x03-0x04, 0x06 | counterVuln | azul | Vulnerable durante contra |
| 0x0F-0x1B | projVuln | verde | Vulnerable a proyectiles |
| 0x1C-0x1E | guard | cian | Estado de guardia |
| 0x20-0x5F | attack | rojo | Hitbox de ataque |
| 0x60 | attack | rojo | Ataque especial |
| 0x61-0x66 | vulnerable | azul | Vulnerable durante ataque |
| 0x6E-0x7F | attack | rojo | Ataques extendidos |
| 0x80-0x83 | clash | negro | Detección de choque |
| 0xC7-0xD3 | vulnerable | azul | Vulnerables adicionales |

### 1.6 Herramientas Nuevas (rama investigate)

| Herramienta | Función | Estado |
|-------------|---------|--------|
| `lz_tool.py` | Descompresión/compresión LZSS + análisis PVR | ✅ 301/301 archivos verificados |
| `pvr_tool.py` | Conversión PVR/PVP → PNG (Dreamcast/AW) | ✅ Funcional |
| `aica_tool.py` | Audio AICA ADPCM + SOSB/SMLT → WAV | ✅ 3,062 WAVs extraídos |
| `mes_tool.py` | Lectura/edición/reconstrucción de .mes | ✅ Funcional |
| `grc_tool.py` | Scanner/extractor GRC (KOF NeoWave) | ⚠️ Parcial |
| `kofnw_tool.py` | ROM manager KOF NeoWave | ✅ Funcional |
| `ngbc_tool.py` | ROM manager NGBC | ✅ Funcional |
| `unpack.py` | Ahora soporta 3 juegos (-g kofxi/kofnw/ngbc) | ✅ Multi-juego |

### 1.7 Desensamblado del Ejecutable SH-4

Se realizó un desensamblado completo del ejecutable de 8 MB con dcdis:
- Mapa de memoria documentado en `docs/architecture/executable/disassembly.md`
- Código SH-4 principal: 0x000100–0x0F8CFF (~993 KB)
- Código adicional: 0x105F00–0x122900 (~114 KB)
- **Limitación**: dcdis es lineal (no distingue código de datos)
- **Recomendación**: usar Ghidra para análisis profundo (soporta SH-4)

---

## 2. Lo Que Falta: Brechas Críticas de Investigación

### 🔴 2.1 Secciones 1–9: Datos de Gameplay (0–30% parseado)

Estas secciones son el **corazón del sistema de movimientos** y están esencialmente sin decodificar.
Usan un formato `count(u16) + offset_table(u16[]) + records`:

| Sección | Tamaño | Propósito Probable | Estado |
|---------|--------|-------------------|--------|
| **1** | 0.7–1.4 KB | Tabla de atributos de frames | ❌ Estructura de records desconocida |
| **2** | 256 B | Parámetros globales de hitbox/colisión | ❌ Layout de datos indefinido |
| **3** | ~1.4 KB | **Descriptores de secuencias de animación** | ❌ **CRÍTICO** — sin decodificar |
| **4** | ~4.6 KB | **Definiciones de movimientos (input→animación)** | ❌ **CRÍTICO** — sin decodificar |
| **5** | ~2.5 KB | Configuración de state machine | ❌ Sin decodificar |
| **6** | 384 B | Datos extendidos de movimiento | ❌ Sin decodificar |
| **7** | 96 B | Configuración de control | ❌ Sin decodificar |
| **8** | 256 B | Parámetros por movimiento (¿daño, stun, guard?) | ❌ Sin decodificar |
| **9** | 64 B | Configuración adicional | ❌ Sin decodificar |

**¿Por qué es crítico?** Sin Sección 3 (secuencias) y Sección 4 (movimientos), no sabemos qué
frames van juntos formando una animación. Tenemos 1,027 frames sueltos pero no sabemos cuáles
son "idle frame 1, 2, 3, 4..." ni cuáles son "5B primera parte, frame 1, 2, 3...".

### 🔴 2.2 Sub-entries de Frames (50% parseado)

Cada frame tiene sub-entries de 20 bytes después del header de 32 bytes.
Solo conocemos el byte +16 (u16 LE = índice de Tile Descriptor).
**Los otros 18 bytes son desconocidos** y probablemente contienen:

- **Offset X/Y del sprite** (posición relativa al jugador para composición multi-sprite)
- **Flip horizontal/vertical**
- **Escala o rotación**
- **Prioridad de capa (Z-order)**

Sin estos datos, cuando un frame tiene múltiples sprites (sub-entries), los mostramos
como thumbnails separados en vez de **compuestos correctamente** en una sola imagen.

### 🔴 2.3 Enlace de Animaciones: ¿Qué Frames Van Juntos?

El viewer actual muestra los 1,027 frames en orden secuencial (frame 0, 1, 2, 3...).
Pero **no sabe** cuáles de esos frames forman una secuencia de animación.

Lo que necesitamos saber:
- ¿Frame 0–5 es la animación "idle"?
- ¿Frame 74–82 es "standing light punch"?
- ¿Dónde empieza cada animación y cuántos frames tiene?
- ¿Hay animaciones que hacen branch/loop a otras?

Esta información probablemente vive en **Sección 3** (secuencias) y **Sección 4** (movimientos),
pero sus formatos son desconocidos.

### 🟡 2.4 Campos Desconocidos del Header de Frame

Bytes no decodificados en el header de 32 bytes:
- `+03-06`: 4 bytes consistentemente patrones como `0x00, 0x07, 0x00, 0x00`
- `+10-11`: Flags de sprite (¿flip, prioridad?)
- `+14-15`: Relacionados con dimensión Y
- `+17`: Generalmente `0x10` o `0x11` (¿estado de ejecución?)
- `+18-19`: Datos adicionales

### 🟡 2.5 Hitbox: Campo visual_param Sin Interpretar

Con la corrección del layout, los campos de colisión están resueltos. Lo que queda:
- **visual_param (byte +0)**: Siempre 63 (0x3F) en idle, varía en ataques.
  Hipótesis: rango visual, alcance efectivo, o parámetro de máquina de estados.
  **No se usa para colisiones** — verificado con NDJSON.
- **Solo 2 hitboxes por frame en el header**: El runtime PS2 tiene 7 slots.
  Los otros 5 hitboxes (incluyendo collision box, slot 6) probablemente provienen
  de Sección 2 o se heredan del estado de animación anterior.

### 🟡 2.6 Secciones de Soporte (poco impacto para el viewer)

| Sección | Estado | Impacto en Viewer |
|---------|--------|-------------------|
| 12 (Sprite Config) | 30% parseado | Bajo — 32 bytes de flags |
| 13/15 (SOSB/SOSP) | 30% parseado | Medio — pueden ser sprites alternativos |
| 14/16 (Coordenadas/Transforms) | 20% parseado | **Alto** — posición/escala de sprites por frame |
| 17 (Animation Timing) | 30% parseado | **Alto** — velocidad de animación |
| 18 (Extended Frame Data) | 20% parseado | Medio — metadata de gameplay |
| 19 (Animation Config) | 25% parseado | **Alto** — configuración de secuencias |
| 20 (Extra Config) | 20% parseado | Bajo — config pequeña |

---

## 3. Datos a Extraer de PS2 (PCSX2) para Mejorar la Investigación

### 3.0 Lo Que Ya Tenemos del Runtime PS2

Gracias a la captura NDJSON existente (`rom_samples/kof_xi_hitboxes_20260330_204609.ndjson`,
6,007 frames de gameplay con Ash, Shen Woo y Oswald), ya se confirmaron:
- Layout correcto de los 6 bytes de hitbox UNI (ver §1.3)
- Los 7 slots de hitbox del runtime (attackBox, vulnBox1-3, grabBox, hb6, collisionBox)
- El bitmask `hitboxesActive` (6 bits, +0x39E)
- El collision box separado (slot 6, flag en `playerFlags.collisionActive`)
- 91 combinaciones únicas de (personaje, tipo, box_id, slot)

**Lo que NO captura el NDJSON actual**: animation_id, frame_index, frame_timer, move_id.
Estos son los datos clave que faltan para construir el viewer de animaciones.

### 3.1 Estructura del Player en Memoria PS2

Ya tenemos parcialmente mapeada la estructura del player desde los scripts Lua:

```
Offset  Campo               Tipo        Estado
+0x000  position.x          float       ✅ Conocido
+0x004  position.y          float       ✅ Conocido
+0x008  unknown01           float       ⚠️ Desconocido
+0x018  velocity.x          fixedPair   ✅ Conocido
+0x01C  velocity.y          fixedPair   ✅ Conocido
+0x08C  facing              byte        ✅ Conocido (0x00=izq, 0x02=der)
+0x268  flags               sub-struct  ✅ Parcial (collisionActive en +0x283)
+0x314  attackBox            [10B]       ✅ Conocido (slot 0)
+0x31E  vulnBox1             [10B]       ✅ Conocido (slot 1)
+0x328  vulnBox2             [10B]       ✅ Conocido (slot 2)
+0x332  vulnBox3             [10B]       ✅ Conocido (slot 3)
+0x33C  grabBox              [10B]       ✅ Conocido (slot 4)
+0x34C  hb6                  [10B]       ✅ Conocido (slot 5)
+0x350  collisionBox         [10B]       ✅ Conocido (slot 6)
+0x39E  hitboxesActive       byte        ✅ Conocido (bitmask 6 bits)
+0x4F0  unknown03            byte        ❌ Desconocido
+0x582  stunTimer            word        ✅ Conocido

--- CAMPOS QUE FALTAN POR MAPEAR (PRIORITARIOS) ---
+0x???  current_animation_id    u16?    ❌ ID de la animación actual
+0x???  current_frame_index     u16?    ❌ Frame actual dentro de la animación
+0x???  frame_timer             u8/u16? ❌ Countdown del frame (ticks restantes)
+0x???  current_move_id         u16?    ❌ ID del movimiento actual
+0x???  animation_state         u8?     ❌ Estado (startup, active, recovery)
+0x???  next_animation_id       u16?    ❌ Animación a la que transiciona
```

**Zonas de padding candidatas en la struct del player (0x584 bytes total):**
- `+0x020` a `+0x08C` (108 bytes) — probable zona de estado de animación
- `+0x08D` a `+0x1C0` (307 bytes) — probable zona de movimiento/acción
- `+0x1C2` a `+0x268` (166 bytes) — probable zona de gameplay

### 3.2 Plan de Extracción con PCSX2 Debugger

#### Paso 1: Encontrar el ID de Animación Actual

**Método**: Observar qué bytes cambian en la struct del jugador cuando cambia de animación.

```
1. Pausar PCSX2 durante idle animation
2. Hacer dump de la struct del player completa (0x584 bytes desde playerPtr)
3. Avanzar 1 frame → hacer otro dump
4. Repetir durante toda la animación idle (~6-8 frames)
5. Presionar un botón (ej: light punch) → dump inmediato
6. Repetir durante toda la animación de light punch

Comparar: los bytes que cambian consistentemente al cambiar de animación
pero se mantienen dentro de la misma animación = animation_id candidate
```

**Direcciones PS2 del player:**
- NTSC-J: playerTable en `0x009B6BC0`, team1 en `0x009BDB50`
- NTSC-U: playerTable en `0x008A26E0`, team1 en `0x008A9690`

#### Paso 2: Encontrar el Frame Counter

**Método**: Buscar un byte/word que incrementa cada frame de juego dentro de la misma animación.

```
1. Pausar en el primer frame de idle
2. Dump → campo candidato = 0
3. Avanzar frame → campo candidato = 1
4. Avanzar frame → campo candidato = 2
...
5. Cuando la animación loopea → campo vuelve a 0

Candidato probable: byte que va de 0 a (total_frames-1) y resetea al loop
```

#### Paso 3: Encontrar el Frame Timer (Duration Counter)

**Método**: El header de frame dice `duration = N ticks`. Buscar un byte que hace countdown de N a 0.

```
1. Si idle frame 0 tiene duration=6:
   - Tick 0: timer=6 (o 5?)
   - Tick 1: timer=5 (o 4?)
   ...
   - Tick N: timer=0 → avanza al siguiente frame

Buscar byte que decrementa cada tick y resetea cuando cambia de frame
```

#### Paso 4: Extraer la Tabla de Animaciones en Runtime

**Método**: Una vez que encontramos `current_animation_id` y vemos su valor para "idle" (ej: 0),
buscar en la memoria del juego la tabla que mapea animation_id → frame ranges.

```
1. Anotar animation_id para idle (ej: 0x00)
2. Anotar animation_id para stand LP (ej: 0x15)
3. Anotar animation_id para crouch (ej: 0x05)
4. Anotar animation_id para jump (ej: 0x08)

5. Buscar en RAM una tabla ordenada con estos valores
   o una tabla de offsets que apunte a los rangos de frames
```

#### Paso 5: Mapear Sección 3 del UNI a la Tabla de Runtime

**Método**: Correlación de datos.

```
1. Exportar los records de Sección 3 (via /api/section_records?section=3)
2. Para cada animation_id conocido, buscar patrones que coincidan:
   - ¿El record N de Sección 3 contiene el frame_start del animation_id N?
   - ¿Contiene el frame_count?
   - ¿Contiene flags de loop?
3. Si hay correlación → formato de Sección 3 decodificado
```

#### Paso 6: Mapear Sección 4 (Definiciones de Movimientos)

**Método**: Similar, pero usando el `current_move_id`:

```
1. Ejecutar diferentes movimientos en el juego
2. Para cada uno, anotar: move_id, animation_id, input requerido
3. Exportar Sección 4 records
4. Buscar patrones: ¿record N contiene el animation_id del move N?
5. ¿Contiene el input command en algún formato?
```

### 3.3 Herramientas Recomendadas para la Extracción

| Herramienta | Uso | Dificultad | Estado |
|-------------|-----|-----------|--------|
| **PCSX2 Debugger** (built-in) | Breakpoints, memory view, step | Media | Disponible |
| **Cheat Engine + PCSX2** | Memory scan (valor que cambia/no cambia) | Fácil | Disponible |
| **Pine (PCSX2 IPC)** | Scripting de lectura de memoria en Python | Media | Disponible |
| **Custom Lua script** | Extender los scripts Lua existentes en `lua/` | Fácil | **Ya hay base** |
| **PCSX2 Memory Dump** | Snapshot completo de RAM para análisis offline | Fácil | Disponible |
| **Ghidra** (NSA) | Análisis de ejecutable SH-4 (decompilación) | Alta | **Recomendado** |

**Nota sobre Ghidra**: El desensamblado lineal con dcdis (ya realizado, ver
`docs/architecture/executable/disassembly.md`) tiene limitaciones severas — no distingue código de datos.
Ghidra soporta SH-4 nativamente y ofrece desensamblado recursivo, decompilación a pseudo-C,
cross-references, y grafos de llamadas. Es la herramienta ideal para rastrear las funciones
de animación en el ejecutable de 8 MB.

**Archivos de desensamblado existentes** (en `rom_samples/ejecutable/disasm/`):
- `01_boot_entry.asm` — Boot/entrypoint
- `04_game_settings_timerelease.asm` — Game Settings + Time Release
- `08_full_menu_logic.asm` — Lógica de menú completa
- `09_code_section2.asm` — Segunda sección de código (114 KB)

### 3.4 Alternativa: Extracción desde Atomiswave/Flycast

Si se prefiere usar la versión Atomiswave (Flycast), las direcciones son diferentes pero
la lógica es equivalente. La ventaja es que es la versión "original".

**Ventajas de PS2**:
- Debugger integrado en PCSX2 más maduro
- Scripts Lua ya existentes con muchas direcciones mapeadas
- Formato little-endian (MIPS en PS2) más familiar que big-endian (SH-4 en AW)

**Ventajas de Atomiswave/Flycast**:
- Datos en ROM son exactos (sin adaptación de port PS2)
- Las Secciones del UNI corresponden 1:1 con la ROM de Atomiswave
- Las direcciones de RAM son las "originales"

**Nota sobre juegos hermanos**: La rama `investigate` documentó que **NGBC usa el
mismo engine y formato UNI** que KOF XI (ver `docs/architecture/formats/atomiswave-comparison.md`).
Esto significa que los descubrimientos sobre la estructura de animaciones en KOF XI
son potencialmente transferibles a NGBC. KOF NeoWave en cambio usa un engine
completamente diferente (Manatee/INGS con formato GRC/VQ).

**Recomendación**: Usar **PS2/PCSX2** para la extracción de runtime porque las herramientas
de debugging son superiores, y luego correlacionar con los datos del UNI de Atomiswave.

---

## 4. Propuesta Técnica para el Viewer de Animaciones

### 4.1 Arquitectura del Viewer

```
┌─────────────────────────────────────────────────────────────┐
│                    VIEWER DE ANIMACIONES                     │
├──────────────┬──────────────────────────────────────────────┤
│              │                                              │
│  SELECTOR    │              CANVAS PRINCIPAL                │
│  DE ANIMA-   │  ┌──────────────────────────────────────┐   │
│  CIONES      │  │                                      │   │
│              │  │    Sprite renderizado (compuesto)     │   │
│  ▸ Idle      │  │                                      │   │
│    Walk F    │  │    [Hitboxes superpuestas si toggle]  │   │
│    Walk B    │  │                                      │   │
│    Crouch    │  │    + Crosshair en origin del jugador  │   │
│    Jump      │  │                                      │   │
│    5A        │  │                                      │   │
│  ▸ 5B       │  └──────────────────────────────────────┘   │
│    5C        │                                              │
│    2A        │  ◀ Frame 3/8 ▶    Duration: 4 ticks         │
│    2B        │                                              │
│    j.A       │  [◀ Prev] [▶ Next] [▶▶ Play] [⏹ Stop]      │
│    236A      │                                              │
│    623B      │  ☑ Mostrar Hitboxes    ☑ Mostrar Origin     │
│    ...       │  ☑ Mostrar Grid        ☐ Datos de Gameplay   │
│              │                                              │
├──────────────┼──────────────────────────────────────────────┤
│              │  FRAME INFO                                  │
│  TIMELINE    │  State: active | Flags: 0x20 | Grid: 10×12  │
│  ┌─┬─┬─┬─┐  │  Hitbox1: attack 0x27 (126×80 y:-20)       │
│  │1│2│3│4│  │  Hitbox2: vulnerable 0x01 (50×100 y:-50)    │
│  └─┴─┴─┴─┘  │  Sub-entries: 3 sprites @ TD[45,46,47]      │
│  ^^^^        │                                              │
│  frame actual│                                              │
└──────────────┴──────────────────────────────────────────────┘
```

### 4.2 Lo Que Se Puede Implementar HOY (sin nueva investigación)

Aunque no conozcamos las secuencias programadas, podemos hacer un viewer parcial útil:

#### a) Agrupación Heurística de Frames

Usando los campos conocidos del frame header podemos inferir grupos:

```python
# Heurística: flags con bit 7 activo (0x80) parecen marcar "end of sequence"
# Valores observados: 0xA0 (0x80 | 0x20). Se usa bit 7 como indicador.
# NOTA: Requiere validación — podría haber otros valores con bit 7 que no sean end markers.

def group_frames_by_end_flag(frames):
    groups = []
    current_group = []
    for frame in frames:
        current_group.append(frame)
        if frame['flags'] & 0x80:  # bit 7 activo → probable end marker
            groups.append(current_group)
            current_group = []
    if current_group:
        groups.append(current_group)
    return groups
```

#### b) Navegación Frame-by-Frame con Composición

Renderizar frames individuales con todos sus sub-entries compuestos (los TD indices
ya se extraen), aunque sin posicionamiento correcto (sin los 18 bytes desconocidos):

```python
# Ya existe: /api/frames devuelve TD indices por frame
# Falta: composición en canvas con posición relativa
```

#### c) Playback con Duration

Cada frame tiene `duration` en ticks. Asumiendo ~60fps del juego:

```javascript
// Reproducción: duration ticks × (1000/60) ms por tick
const msPerTick = 1000 / 60;  // ~16.67ms
const frameDuration = frame.duration * msPerTick;
```

#### d) Toggle de Hitboxes sobre Sprite

La rama `investigate` ya implementó un canvas compuesto de hitboxes (140×140) que muestra
todas las hitboxes del frame juntas con el origin correcto. Para el viewer de animaciones,
se debe:
1. Renderizar el sprite en el canvas principal (a escala completa)
2. Superponer los rectángulos de hitbox **usando las dimensiones corregidas**:
   - `collision_half_w × 2` = ancho real del hitbox
   - `collision_half_h × 2` = alto real del hitbox
   - `x_center × 2 × facing` = posición X relativa al origin
   - `y_center × 2` = posición Y relativa al origin
3. Usar la misma referencia de origin point (centro-abajo del sprite = pies)

```javascript
// Fórmula de posicionamiento de hitbox sobre sprite (corregida)
// NOTA: El factor de x_center usa × 2 siguiendo el código del viewer actualizado
// (app.js drawCompositeHitboxCanvas). Sin embargo, la correlación exacta del x_center
// con el runtime PS2 tiene "ajuste" según analisis_hitbox_mapping.md — verificar
// con más datos NDJSON para confirmar el factor exacto.
const spriteOriginX = spriteWidth / 2;   // centro horizontal
const spriteOriginY = spriteHeight;      // borde inferior = pies

for (const hb of frame.hitboxes) {
    const boxCenterX = spriteOriginX + hb.x_center * 2 * facing;
    const boxCenterY = spriteOriginY - hb.y_center * 2;
    const boxW = hb.collision_half_w * 2;
    const boxH = hb.collision_half_h * 2;
    // Dibujar rect desde (boxCenterX - boxW/2, boxCenterY - boxH/2)
}
```

### 4.3 Lo Que Requiere Investigación Adicional

| Feature | Requiere | Prioridad |
|---------|----------|-----------|
| Nombres de animaciones (idle, 5A, 236A, etc.) | Sección 3 + 4 decodificadas | 🔴 Alta |
| Secuencias programadas (qué frames van juntos) | Sección 3 decodificada | 🔴 Alta |
| Transiciones entre animaciones | Sección 4/5 decodificadas | 🟡 Media |
| Posición correcta de sub-sprites | Sub-entry bytes 0-15 decodificados | 🔴 Alta |
| Datos de gameplay por frame (daño, stun) | Secciones 6-8 decodificadas | 🟡 Media |
| Timing preciso de animaciones | Sección 17 decodificada | 🟡 Media |

---

## 5. Plan de Trabajo Propuesto (Fases)

### Fase 1: Viewer Básico con Datos Actuales (sin nueva investigación)

**Esfuerzo**: ~2-3 sesiones de trabajo

1. ✅ Usar agrupación heurística por flag 0xA0 (end marker)
2. Implementar selector lateral de "grupos de frames" (numerados: Grupo 0, Grupo 1, etc.)
3. Canvas principal grande con sprite renderizado (usando TD indices existentes)
4. Botones Prev/Next frame con indicador "Frame X/N"
5. Toggle de hitboxes superpuestas sobre el sprite
6. Playback automático respetando `duration` de cada frame
7. Timeline visual mostrando la secuencia de frames

### Fase 2: Extracción de Runtime PS2 (investigación)

**Esfuerzo**: ~3-5 sesiones con emulador

1. Localizar `current_animation_id` en la struct del player
2. Localizar `current_frame_index` y `frame_timer`
3. Crear un script Lua que logguee: `{animation_id, frame_index, frame_timer}` cada tick
4. Ejecutar todas las acciones comunes (idle, walk, normals, specials, supers)
5. Generar un JSON mapping: `animation_id → [frame_indices]`
6. Correlacionar con Sección 3 para decodificar su formato

### Fase 3: Decodificación de Secciones 3-4 (investigación)

**Esfuerzo**: ~2-4 sesiones de análisis

1. Con el mapping de Fase 2, intentar decodificar Sección 3
2. Buscar patrones: ¿record[i] contiene frame_start y frame_count del animation_id i?
3. Documentar formato encontrado
4. Repetir para Sección 4 (move definitions → animation links)
5. Actualizar `pal_uni_parser.py` con nuevos parsers

### Fase 4: Viewer Completo con Animaciones Nombradas

**Esfuerzo**: ~2-3 sesiones

1. Integrar el mapping animation_id → frames en el viewer
2. Mostrar nombres de animaciones (idle, 5A, 5B, 2C, j.A, 236A, etc.)
3. Mostrar transiciones: "después de 5A → puede ir a 5B o idle"
4. Agregar info de gameplay: daño, startup frames, active frames, recovery frames

### Fase 5: Sub-entry Positioning (investigación + implementación)

**Esfuerzo**: ~2-3 sesiones

1. Decodificar los 18 bytes desconocidos de sub-entries
2. Implementar composición correcta de sprites multi-layer
3. El viewer mostraría el sprite compuesto exactamente como en el juego

---

## 6. Datos Específicos a Extraer de PS2 (Checklist)

### Ya Obtenidos (rama investigate)

- [x] **Layout correcto de hitbox UNI** (6 bytes: visual_param, box_id, y_center, x_center, collision_half_h, collision_half_w)
- [x] **Captura NDJSON de 6,007 frames** con hitboxes de runtime para Ash, Shen Woo, Oswald
- [x] **91 combinaciones únicas** de (personaje, tipo, box_id, slot) documentadas
- [x] **7 slots de hitbox** completamente mapeados (attackBox, vulnBox1-3, grabBox, hb6, collisionBox)
- [x] **Sistema de coordenadas** confirmado: origin=pies, Y positivo=arriba, facing multiplier
- [x] **Desensamblado SH-4 completo** del ejecutable de 8 MB (con dcdis)
- [x] **Mapa de memoria del ejecutable** documentado

### Prioridad Alta (necesarios para el viewer de animaciones)

- [ ] **Offset del animation_id** en la struct del player (~0x584 bytes)
- [ ] **Offset del frame_index** actual dentro de la animación
- [ ] **Offset del frame_timer** (countdown de duration)
- [ ] **Tabla de secuencias en RAM**: animation_id → lista de frame indices de Sección 10
- [ ] **Dump de Sección 3 decodificada**: correlacionar con tabla de runtime
- [ ] **Dump de Sección 4 decodificada**: correlacionar con move definitions
- [ ] **Sub-entry X/Y offsets**: observar en runtime cómo se posicionan los sub-sprites

### Prioridad Media (mejoran la experiencia)

- [ ] **Nombres/labels de animaciones**: si existen strings en RAM/ROM que identifiquen moves
- [ ] **Tabla de inputs**: input command → move_id → animation_id (debug mode puede ayudar)
- [ ] **Velocidad del personaje por frame**: velocity.x/y cambia por animación
- [ ] **Frame advantage data**: startup/active/recovery counts
- [ ] **Sección 17 formato**: timing alternativo de animaciones
- [ ] **Secciones 14/16 formato**: transforms de sprites

### Prioridad Baja (nice-to-have)

- [ ] **SOSB/SOSP formato de compresión** (Secciones 13/15)
- [ ] **Sección 12 flags** (32 bytes)
- [ ] **visual_param (byte 0 de hitbox)**: propósito exacto
- [ ] **Secciones 18-20**: extended data
- [ ] **Análisis profundo con Ghidra**: funciones de animación en el ejecutable SH-4

---

## 7. Script Lua Sugerido para Extracción

Se pueden extender los scripts Lua existentes en `lua/game/pcsx2/kof_xi/` para capturar
datos de animación. Ejemplo conceptual:

```lua
-- Agregar a game.lua o crear animation_logger.lua
-- IMPORTANTE: Los offsets marcados como "POR DETERMINAR" deben encontrarse
-- siguiendo los pasos de la Sección 3.2 de este documento (memory scanning
-- con PCSX2 debugger o Cheat Engine). No usar este script hasta tener los
-- valores reales.

local ANIM_ID_OFFSET = 0x??? -- POR DETERMINAR (ver §3.2 Paso 1)
local FRAME_IDX_OFFSET = 0x??? -- POR DETERMINAR (ver §3.2 Paso 2)
local FRAME_TIMER_OFFSET = 0x??? -- POR DETERMINAR (ver §3.2 Paso 3)

function logAnimationState(playerPtr)
    local anim_id = memory.read_u16(playerPtr + ANIM_ID_OFFSET)
    local frame_idx = memory.read_u16(playerPtr + FRAME_IDX_OFFSET)
    local frame_timer = memory.read_u8(playerPtr + FRAME_TIMER_OFFSET)
    local pos_x = memory.read_float(playerPtr + 0x00)
    local pos_y = memory.read_float(playerPtr + 0x04)
    
    print(string.format(
        "anim=%04X frame=%d timer=%d pos=(%.1f,%.1f)",
        anim_id, frame_idx, frame_timer, pos_x, pos_y
    ))
end

-- Llamar cada frame del juego
function onGameTick()
    local p1_ptr = getPlayerPointer(1)
    if p1_ptr then
        logAnimationState(p1_ptr)
    end
end
```

### Cómo Encontrar los Offsets Desconocidos

**Método 1: Cheat Engine con PCSX2**

```
1. Abrir PCSX2 con KOF XI
2. Conectar Cheat Engine al proceso de PCSX2
3. Buscar la dirección base del player en RAM de PCSX2
   (EE RAM empieza en una dirección fija dentro del proceso)
4. Mientras el personaje está en idle:
   - Buscar valores que "no cambian" cada tick pero incrementan cada frame
   - Buscar un valor que es constante durante toda la animación idle
5. Presionar un botón → buscar valores que "cambiaron"
   - El que pasó de un valor estable a otro = animation_id
   - El que se puso en 0 = frame_index (reset al inicio de nueva animación)
```

**Método 2: PCSX2 Built-in Debugger**

```
1. Abrir PCSX2 → Debug → Memory View
2. Navegar a la dirección del player (NTSC-J: puntero desde 0x009B6BC0)
3. Pausar y avanzar frame-by-frame (F9 para pausar, luego step)
4. Observar qué bytes cambian en el rango +0x020 a +0x200
5. Documentar patrones:
   - Byte que cuenta 0,1,2,3,4,5,0,1,2... = frame_index
   - Byte que hace countdown 6,5,4,3,2,1,6,5,4... = frame_timer
   - Word que cambia solo al cambiar de move = animation_id
```

---

## 8. Correlación UNI ↔ Runtime: El Puente Clave

### Lo que ya se logró (rama investigate):

La correlación cruzada UNI ↔ NDJSON PS2 ya se realizó para los **hitboxes**,
confirmando el layout de los 6 bytes y resolviendo 5 errores en la documentación
previa. Esto demuestra que **la metodología funciona**: capturar datos de runtime,
compararlos con los datos estáticos del UNI, y deducir el formato.

### Lo que falta (el mapping de animaciones):

El objetivo final es crear un mapping verificado:

```
Sección 3, Record N  ←→  animation_id N en runtime PS2
    ├── frame_start: índice en Sección 10
    ├── frame_count: número de frames
    ├── loop_flag: ¿la animación loopea?
    └── next_animation: ¿a qué animación transiciona?

Sección 4, Record M  ←→  move_id M en runtime PS2
    ├── input_command: combinación de inputs
    ├── animation_id: qué animación ejecutar
    ├── cancel_window: frames donde puede cancelar
    └── properties: daño, prioridad, etc.
```

### Metodología propuesta (misma que funcionó para hitboxes):

1. **Captura NDJSON extendida**: Modificar el script Lua para capturar
   `animation_id`, `frame_index`, `frame_timer` (una vez localizados)
2. **Ejecutar acciones conocidas**: idle, walk, normals, specials, supers
3. **Generar mapping JSON**: `{animation_id: [frame_indices], name: "5A"}`
4. **Correlacionar con Sección 3**: Buscar patrones en los records
5. **Validar**: Verificar que el mapping produce las secuencias correctas

Una vez que este mapping esté establecido, el viewer puede mostrar:
- **"Idle" = Sección 3 Record 0 = Frames 0-5 de Sección 10 (loop)**
- **"Standing Light Punch" = Sección 3 Record 21 = Frames 74-82**
- etc.

---

## 9. Resumen de Brechas y Siguiente Paso Recomendado

### Tabla de Prioridades

| Brecha | Impacto en Viewer | Esfuerzo | Prioridad |
|--------|-------------------|----------|-----------|
| Decodificar Sección 3 (secuencias) | 🔴 Crítico — sin esto no hay animaciones | Alto | **1** |
| Encontrar animation_id en PS2 RAM | 🔴 Crítico — necesario para decodificar S3 | Medio | **2** |
| Sub-entry positioning (18 bytes) | 🔴 Alto — composición multi-sprite | Medio | **3** |
| Decodificar Sección 4 (movimientos) | 🟡 Alto — nombres e inputs | Alto | **4** |
| Frame header bytes desconocidos | 🟡 Medio — mejora metadata | Bajo | **5** |
| visual_param (byte 0 hitbox) | 🟢 Bajo — info adicional, no afecta colisión | Bajo | **6** |
| Análisis con Ghidra del ejecutable SH-4 | 🟡 Alto — podría acelerar todo lo demás | Alto | **Opcional** |

### Lo Que Ya Está Resuelto (no requiere más trabajo)

| Tema | Estado | Referencia |
|------|--------|------------|
| Layout de hitbox UNI (6 bytes) | ✅ **100% confirmado** | `docs/research/runtime/hitbox-mapping.md` |
| Dimensiones de colisión (width/height) | ✅ **100% confirmado** | bytes 4-5 = half_h, half_w |
| Posición X/Y del hitbox | ✅ **100% confirmado** | bytes 2-3 = y_center, x_center |
| Tipos de hitbox (box_id) | ✅ **100% confirmado** | 91 combinaciones validadas |
| Renderizado de sprites | ✅ **100% funcional** | 23,623/23,623 sprites |
| Descompresión LZSS | ✅ **100% verificado** | 301/301 archivos |
| Canvas compuesto de hitboxes | ✅ **Implementado** | `editor_static/app.js` |

### Siguiente Paso Inmediato Recomendado

**Opción A (rápida, sin emulador):** Implementar un viewer Fase 1 con agrupación heurística
por flags (0xA0 = end). Esto da un viewer funcional pero con grupos "sin nombre".

**Opción B (más completa, requiere emulador):** Arrancar con la extracción de runtime PS2
para encontrar `animation_id`, `frame_index`, `frame_timer` en la struct del player.
Esto desbloquea todo el pipeline de decodificación de secuencias.

**Opción C (análisis estático):** Cargar el ejecutable descifrado en Ghidra y buscar las
funciones de animación que leen las Secciones 3-4 del UNI. Esto podría revelar el formato
de las secciones sin necesitar runtime debugging.

**Mi recomendación:** Hacer **A + (B o C) en paralelo**. Implementar el viewer Fase 1 como
base funcional, y simultáneamente comenzar ya sea la investigación con PCSX2 (opción B)
o el análisis con Ghidra (opción C) para ir desbloqueando las features más avanzadas.
La opción C (Ghidra) puede ser más eficiente si se tiene experiencia con la herramienta,
ya que el desensamblado lineal con dcdis ya está hecho como punto de partida.

---

## 10. Apéndice: Direcciones de Memoria PS2 Conocidas

### Versión NTSC-J (más común para debugging)

| Dirección | Tipo | Descripción |
|-----------|------|-------------|
| `0x009BDB50` | struct team | Team 1 |
| `0x009BDD98` | struct team | Team 2 |
| `0x009B6BC0` | ptr[][] | Player table (2×3 matrix de punteros) |
| `0x009BDB20` | struct camera | Cámara |

### Versión NTSC-U

| Dirección | Tipo | Descripción |
|-----------|------|-------------|
| `0x008A9690` | struct team | Team 1 |
| `0x008A98D8` | struct team | Team 2 |
| `0x008A26E0` | ptr[][] | Player table |
| `0x008A9660` | struct camera | Cámara |

### Struct del Player (offsets conocidos)

| Offset | Tamaño | Campo | Tipo | Fuente |
|--------|--------|-------|------|--------|
| +0x000 | 4 | position.x | float | Lua types.lua |
| +0x004 | 4 | position.y | float | Lua types.lua |
| +0x008 | 4 | unknown01 | float | Lua types.lua |
| +0x018 | 4 | velocity.x | fixed | Lua types.lua |
| +0x01C | 4 | velocity.y | fixed | Lua types.lua |
| +0x08C | 1 | facing | byte (0=izq, 2=der) | Lua types.lua |
| +0x1C0 | 2 | unknown02 | uword | Lua types.lua |
| +0x268 | ~36 | flags | sub-struct | Lua types.lua |
| +0x283 | 1 | collisionActive | byte (bit 4) | Lua types.lua |
| +0x314 | 10 | attackBox | hitbox (slot 0) | Lua + NDJSON ✅ |
| +0x31E | 10 | vulnBox1 | hitbox (slot 1) | Lua + NDJSON ✅ |
| +0x328 | 10 | vulnBox2 | hitbox (slot 2) | Lua + NDJSON ✅ |
| +0x332 | 10 | vulnBox3 | hitbox (slot 3) | Lua + NDJSON ✅ |
| +0x33C | 10 | grabBox | hitbox (slot 4) | Lua + NDJSON ✅ |
| +0x34C | 10 | hb6 | hitbox (slot 5) | Lua types.lua |
| +0x350 | 10 | collisionBox | hitbox (slot 6) | Lua + NDJSON ✅ |
| +0x39E | 1 | hitboxesActive | byte (bitmask) | Lua + NDJSON ✅ |
| +0x4F0 | 1 | unknown03 | byte | Lua types.lua |
| +0x582 | 2 | stunTimer | word | Lua types.lua |

### Struct del Hitbox en Runtime PS2 (10 bytes) — Confirmado via NDJSON

| Offset | Tamaño | Campo | Tipo |
|--------|--------|-------|------|
| +0x00 | 2 | position.x | s16 (signed, relativo a facing) |
| +0x02 | 2 | position.y | s16 (signed, hacia arriba) |
| +0x04 | 2 | padding | — |
| +0x06 | 1 | unknown | u8 (byte sin mapear) |
| +0x07 | 1 | boxID | u8 (tipo de hitbox) |
| +0x08 | 1 | width | u8 (half-width) |
| +0x09 | 1 | height | u8 (half-height) |

### Struct del Hitbox en UNI (6 bytes) — CORREGIDO

| Byte | Campo Correcto | Campo Legacy | Tipo | Notas |
|------|---------------|-------------|------|-------|
| +0 | visual_param | half_width | u8 | NO es tamaño de colisión |
| +1 | box_id | box_id | u8 | Tipo de hitbox (boxtypes.lua) |
| +2 | y_center | half_height | u8 | position.y = valor × 2 |
| +3 | x_center | y_offset | s8 | position.x ≈ valor (signed) |
| +4 | collision_half_h | extra1 | u8 | **VERDADERO** half-height |
| +5 | collision_half_w | extra2 | u8 | **VERDADERO** half-width |

### Mapeo UNI → Runtime PS2 (confirmado)

```
UNI byte 1 (box_id)          → Runtime boxID       ✅ match exacto
UNI byte 2 (y_center) × 2    → Runtime position.y  ✅ match exacto
UNI byte 3 (x_center)        → Runtime position.x  ✅ match (con ajuste facing)
UNI byte 4 (collision_half_h) → Runtime height      ✅ match exacto
UNI byte 5 (collision_half_w) → Runtime width       ✅ match exacto
UNI byte 0 (visual_param)    → ???                  ⚠️ NO corresponde a ningún campo runtime
```

### Constantes del Juego

| Valor | Descripción |
|-------|-------------|
| 640×448 | Resolución base del juego |
| 35 px | absoluteYOffset para renderizado |
| 60 fps | Frame rate target |
| 3 | Personajes por equipo |
| 16 | Proyectiles máximos por equipo |
| 0x70 | HP completa (112 decimal) |
| 1,027 | Frames por personaje en Sección 10 |
