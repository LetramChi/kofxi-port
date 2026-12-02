# Análisis de Archivos UNI — Datos de Personaje (Sprites + Atributos)

> **Lectura actual (2026-11-02): documento mixto de investigación histórica.**
> Conserva tablas refutadas, especialmente el antiguo registro Sec10 de 32 bytes.
> Para implementar o entender el contrato actual, empezar por
> [la especificación UNI](../../specs/recursos-uni.md) y
> [el modelo de animaciones corregido](uni-animations.md). Las tablas antiguas
> siguientes se preservan como historia, no como contrato alternativo.

> **Estado del corpus (21-09-2026):** se auditaron 43 `.UNI` extraídos, con
> directorios válidos en los 43 casos. El inventario completo por ID, tamaño,
> variante y nivel de lectura está en
> [`uni-structure-corpus.md`](../../research/animation/uni-structure-corpus.md).
> Este documento describe los formatos reconocidos y conserva las hipótesis
> abiertas con su nivel de evidencia.

> **⚠️ CORRECCIÓN IMPORTANTE (Junio 2026):** El modelo de la Sección 10
> descrito en este documento ("tabla de 1027 frames", header de 32 bytes con
> 2 hitboxes fijos, sub-entradas como capas de sprite) fue **refutado** por
> verificación end-to-end contra runtime. La Sección 10 es una **tabla de
> ~500-600 ANIMACIONES por personaje** (registros de 20 bytes por frame con
> bloque de hitboxes variable). Ver el modelo verificado en
> **[uni-animations.md](uni-animations.md)**. Las secciones
> de sprites (11/13/15/22), paletas y hitbox layout de 6 bytes siguen vigentes.

> **Corrección (19 octubre 2026):** en el modelo vigente de Sec10 los campos
> `+12` y `+14` del registro **no** son un índice de Tile Descriptor ni una
> «dimensión Y»: son los offsets de dibujo x/y, enteros de 10 bits con signo
> (`valor & 0x3FF`, bit `0x200` = negativo) que el runtime escribe en
> `slot+0x0C`/`slot+0x0E` (`uni.c:3943-3955`). Tampoco son válidas las filas
> `+12-13`, `+14`, `+15` y `+16-17` de la tabla de abajo (aquélla describe el
> modelo refutado de header de 32 bytes): en el registro real `+16` lleva 10
> bits de `frame_id`, 2 de flags y 4 de índice de descriptor. Ver
> [uni-animations.md](uni-animations.md) §2.1 y
> [`../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](../../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).

> **Actualización (Abril 2026):** Este documento ha sido enriquecido con datos de
> correlación cruzada del runtime PS2, obtenidos mediante el memory logger mejorado
> (v2) de PCSX2. Los hallazgos incluyen la identificación del sistema de Action IDs,
> los rangos de frames de animación por acción, el mapeo state_type→actionCategory,
> flags de estado, offsets de sprites, y propiedades de animación. Ver también:
> - `docs/research/runtime/memlog-analysis.md` — Análisis detallado del memlog
> - `docs/architecture/runtime/player-memory-map.md` — Mapa de memoria del player struct
> - `docs/research/runtime/animation-system-findings.md` — Resumen consolidado de hallazgos

## Resumen

Los archivos `.UNI` son el **formato principal de datos de personaje** de KOF XI.
Contienen todo lo necesario para definir un personaje jugable: sprites gráficos,
tablas de animación, definiciones de movimientos, datos de hitbox/colisiones,
comandos de input, y más. Son archivos binarios con una estructura de secciones
bien definida.

## Archivos Analizados

La muestra inicial de tres personajes que sigue ya no representa la totalidad
del estudio. Se conserva como ejemplo legible; las cifras del corpus completo
son las del informe reproducible enlazado arriba.

| Archivo | Tamaño | Índice ROM | Personaje |
|---------|--------|------------|-----------|
| `0004_0000.UNI` | 1,899,298 bytes (~1.81 MB) | 4 | Personaje 0 |
| `0006_0001.UNI` | 1,863,330 bytes (~1.78 MB) | 6 | Personaje 1 |
| `0008_0002.UNI` | 1,531,426 bytes (~1.46 MB) | 8 | Personaje 2 |

## Estructura General

### Cabecera (Header) — Offset 0x00 a 0x5F

```
Offset  Tipo    Contenido
0x00    u32     Número de entradas en la tabla de secciones (22 = 0x16)
0x04    u32     Offset al bloque de configuración del engine (96 = 0x60)
0x08    u32[]   Tabla de secciones: 21 entradas empaquetadas
0x5C    u32     Terminador: 0xFFFFFFFF
```

Cada entrada de la tabla de secciones es un **u32 empaquetado**:

```
bits 31-24:  section_id   (identificador de sección, 1-22)
bits 23-0:   offset       (offset absoluto dentro del archivo)
```

IDs de sección presentes: 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
16, 17, 18, 19, 20, 22. (Nota: el ID 21 no está presente.)

### Bloque de Configuración — Offset 0x60 a ~0x1F4

```
Offset  Tamaño  Contenido
0x60    16      Sub-header (valor u16 + padding 0xFFFFFFFF)
0x70    4       Configuración de tabla de input
0x74    80      Tabla de combinaciones de input (idéntica en los 3 archivos)
0xC4    ~304    Máquina de estados / definiciones de comandos por personaje
```

## Tabla de Combinaciones de Input (0x74–0xC3)

Esta sección de 80 bytes es **idéntica en los tres archivos**. Codifica las 80
combinaciones posibles de:

- **4 direcciones**: Arriba (U), Abajo (D), Izquierda (L), Derecha (R) — bits 0–3
- **4 botones**: A, B, C, D — bits 4–7

Es una tabla de lookup que el motor del juego usa para convertir el estado del
controlador en un índice canónico para la máquina de estados del personaje.

## Mapa de Secciones

| Sección | Rango de Tamaño | Contenido |
|---------|-----------------|-----------|
| **1** | 0.7–1.4 KB | Tabla de atributos de frame (lookups indexados) |
| **2** | 256 bytes | Bloque de parámetros de hitbox/colisión |
| **3** | ~1.4 KB | Descriptores de secuencias de animación |
| **4** | ~4.6 KB | Definiciones de movimientos/comandos |
| **5** | ~2.5 KB | Sub-header + padding |
| **6** | 384 bytes | Datos adicionales de movimientos |
| **7** | 96 bytes | Configuración corta |
| **8** | 256 bytes | Parámetros de movimientos |
| **9** | 64 bytes | Configuración corta |
| **10** | **101–125 KB** | **Tabla de offsets de frames de animación** |
| **11** | **128–154 KB** | **Tabla de metadatos de tiles de sprites** |
| **12** | 32 bytes | Header de configuración de sprites (flags de paleta/formato) |
| **13** | **130.496–381.792 bytes** | **Contenedor de sprites SOSB #1** |
| **14** | 352–384 bytes | Tabla de coordenadas/transformaciones de sprites |
| **15** | **11.744–228.544 bytes** | **Contenedor de sprites SOSB #2** |
| **16** | 96–224 bytes | Tabla de coordenadas/transformaciones #2 |
| **17** | 1.3–2.6 KB | Datos de timing de animación |
| **18** | ~12 KB | Datos extendidos de movimientos/frames |
| **19** | 1.2–2.4 KB | Configuraciones adicionales de animación |
| **20** | 32–192 bytes | Bloque de configuración pequeño |
| **22** | **12.194–1.293.474 bytes** | **Payload de sprites; semántica pendiente por variante** |

## Secciones Clave en Detalle

### Sección 10 — Tabla de Animaciones y Frames

- El primer u32 define la capacidad de la tabla de offsets; no se debe fijar en
  1027 para todas las variantes. En el corpus, Sec10 mide 4.704–128.192 bytes.
- Cada offset relativo apunta a un registro de animación o a su cadena de
  frames; el parser valida orden y límites antes de exponerlo.
- El espaciado entre entradas varía de 20 a 3076 bytes (frames de longitud variable)
- Los datos apuntados contienen: `duration, flags, state_type, hitbox_bitmask,
  grid_size, tile_ref, sprite_idx, hitbox_definitions, sub-entries_de_sprites`

#### Cabecera de Frame (32 bytes)

Cada frame comienza con una cabecera de 32 bytes. Los campos han sido correlacionados
con la estructura de runtime PS2 gracias a las capturas del memory logger
(`docs/research/runtime/`):

```
Offset  Tipo    Campo                Descripción
+00     u8      duration             Duración del frame en ticks del juego (~60fps).
                                     Correlaciona con PS2 animFrameIndex (+2A4h): el
                                     sistema de animación avanza ~1 frame de animación
                                     cada ~5 ticks de juego (variable por acción).
+01     u8      flags                Flags de frame:
                                       bit 5 (0x20) = frame normal
                                       bit 6 (0x40) = frame especial
                                       bit 7 (0x80) = fin de secuencia
                                     Combinaciones: 0x20=normal, 0x60=especial, 0xA0=fin
+02     u8      state_type           Categoría de estado de animación. Mapea directamente
                                     al campo PS2 actionCategory (+204h):
                                       0-5   = movimiento básico (idle, caminar, saltar)
                                       13    = super ataque
                                       32-35 = fases de ataque (startup/active/recovery)
                                       53    = special A/C
                                       57    = cinemática
                                       73    = special B
                                       75    = special D
                                       120   = tag super
                                       122   = EX/super
                                       255   = multi-fase
+03     u8      unknown_03           Generalmente 0x00
+04     u8      unknown_04           Generalmente 0x07
+05     u8      unknown_05           Generalmente 0x00
+06     u8      unknown_06           Generalmente 0x00
+07     u8      hitbox_flags         Bitmask de hitboxes activas. Coincide exactamente
                                     con PS2 hitboxesActive (+39Eh).
+08     u8      grid_w               Columnas de la grilla de sprites (tile units)
+09     u8      grid_h               Filas de la grilla de sprites (tile units)
+10-11  u8[2]   sprite_flags         Flags relacionados con sprites
+12-13  u16 LE  tile_ref             Referencia a tile descriptor (Sección 11). Enlaza
                                     este frame con sus datos gráficos.
+14     u8      unknown_14           Puede codificar dimensión Y
+15     u8      unknown_15           Generalmente 0x00
+16     u8      sprite_idx           Índice de secuencia de sprite. Incrementa por cada
                                     frame dentro de una acción. Correlaciona con PS2
                                     animFrameIndex (+2A4h): el runtime usa este índice
                                     para avanzar la animación.
+17     u8      sprite_bank          Generalmente 0x10 o 0x11. Puede relacionarse con
                                     el selector de banco de animación (cf. PS2
                                     charBankSelector +226h).
+18-19  u8[2]   unknown_18_19        Datos adicionales
+20-25  [6B]    hitbox_1             Definición del hitbox primario (ver formato abajo)
+26-31  [6B]    hitbox_2             Definición del hitbox secundario (ver formato abajo)
```

#### Datos posteriores al header

Los bytes posteriores al header no se deben llamar automáticamente “capas de
sprite”. El parser conserva su longitud y el payload crudo; algunas familias se
correlacionan con descriptores de Sec11, pero la segmentación completa sigue
siendo una hipótesis:

```
Offset  Tipo    Campo                Descripción
+00-15  [16B]   sprite_params        Parámetros de posición y transformación del tile
+16-17  u16 LE  td_index             Índice del Tile Descriptor (Sección 11)
+18-19  u8[2]   extra                Datos adicionales
```

#### Formato de Hitbox (6 bytes cada uno) — CORREGIDO via PS2 Runtime

Los bytes 20-31 de la cabecera contienen **dos definiciones de hitbox de 6 bytes**.
El layout fue **corregido** mediante correlación cruzada con la estructura de hitbox
del runtime PS2 (captura NDJSON de 6,007 frames + memlog de 1,546 frames):

```
Offset  Tipo    Campo              Descripción
+0      u8      visual_param       Parámetro visual/rango (NO es collision half_width).
                                   Valor constante 63 en idle; no coincide con runtime
                                   width. Posiblemente define alcance visual o rango de
                                   renderizado.
+1      u8      box_id             Tipo de hitbox (ver tabla de tipos). Confirmado
                                   idéntico al box_id del struct PS2.
+2      u8      y_center           Posición Y del centro: position.y = y_center × 2.
                                   Confirmado via NDJSON PS2.
+3      s8      x_center           Offset X del centro (con signo). Confirmado via
                                   NDJSON PS2. El runtime aplica facing: centerX =
                                   playerX + (x_center * 2 * facing).
+4      u8      collision_half_h   Mitad del alto de COLISIÓN real. Confirmado
                                   exactamente con runtime PS2 (height = value × 2).
+5      u8      collision_half_w   Mitad del ancho de COLISIÓN real. Confirmado
                                   exactamente con runtime PS2 (width = value × 2).
```

**Nota sobre nombres legacy:** Por compatibilidad retroactiva, el parser preserva
los nombres originales como aliases: `half_width`→`visual_param`, `half_height`→`y_center`,
`y_offset`→`x_center`, `extra1`→`collision_half_h`, `extra2`→`collision_half_w`.

En el runtime PS2, estos se cargan en un struct de 10 bytes por hitbox en el offset
+0x314 del struct del jugador, con 7 slots de hitbox y un bitmask `hitboxesActive`
en +0x39Eh.

#### Tipos de Hitbox (box_id)

Los valores de `box_id` corresponden a la tabla de tipos definida en
`lua/game/pcsx2/kof_xi/boxtypes.lua`:

| Rango         | Tipo            | Descripción                        |
|---------------|-----------------|-------------------------------------|
| 0x00          | `dummy`         | Hitbox inactivo/placeholder         |
| 0x01-0x02     | `vulnerable`    | Hitbox vulnerable normal            |
| 0x03-0x04     | `counterVuln`   | Vulnerable durante contraataque     |
| 0x05-0x0D     | `vulnerable`    | Variantes de hitbox vulnerable      |
| 0x0F-0x1B     | `projVuln`      | Vulnerable a proyectiles            |
| 0x1C-0x1E     | `guard`         | Estado de guardia/bloqueo           |
| 0x20-0x5F     | `attack`        | Hitbox de ataque (e.g. 0x27=golpe)  |
| 0x60          | `attack`        | Ataque especial                     |
| 0x61-0x66     | `vulnerable`    | Variantes vulnerables extendidas    |
| 0x6E-0x7F     | `attack`        | Ataques extendidos                  |
| 0x80-0x83     | `clash`         | Detección de clash                  |

#### Correlación con PS2 Runtime — Action IDs y Rangos de Frames

Gracias al memory logger mejorado (v2, 1546 frames capturados), se descubrió que
el campo `actionID` del PS2 (`player+0x0ECh`) usa rangos específicos de frames de
animación. Cada `state_type` (byte 2 del header UNI) mapea a una o más action IDs:

| Action ID | state_type | Rango de Frames | Acción | Loop? |
|-----------|-----------|-----------------|--------|-------|
| 0         | 0         | 0–9             | Idle (standing neutral) | Sí |
| 1         | 1         | 10–21           | Caminar atrás | Sí |
| 2         | 2         | 22–29           | Caminar adelante | Sí |
| 4         | 4         | 58–60           | Agacharse / startup de salto | No |
| 5         | 3         | 64–69           | En el aire (saltando) | Parcial |
| 6         | 5         | 61              | Aterrizaje (1 frame) | No |
| 8         | 32        | 30–31           | Startup de ataque (suelo) | No |
| 11        | 33        | 32–39           | Ataque activo / mid-combo | Sí |
| 23        | 35        | 30–31           | Recovery de ataque | No |
| 89        | 53        | 180–187         | Special move A | — |
| 90        | 73        | 196–200         | Special move B | — |
| 92        | 53        | 145–153         | Special move C | — |
| 93        | 75        | 219–223         | Special move D | — |
| 95        | 53/122    | 231–238         | EX/super startup | — |
| 96        | 73/122    | 0–255           | Super activo (rango completo) | — |
| 160       | 13/122    | 28–37           | Super ataque | — |
| 194       | 57/120    | 30–195          | Cinemática / tag super | — |

#### Señales de Transición de Acción (PS2 Runtime)

El campo `actionSignal` (`player+0x0F2h`, s16 LE) vale `0xFFFF` (−1) normalmente
y cambia a un valor diferente por exactamente **1 frame** en transiciones:
- **Valor 5** → durante action 4 (crouch/jump startup)
- **Valor 0** → durante actions 23, 89, 92, 95, 98 (recovery / specials)

Esto indica una señal de **cancel/interrupt** del motor de animación.

#### Propiedades de Animación (PS2 Runtime)

Los campos `animPropertyA` (+2B2h) y `animPropertyB` (+2B3h) varían por acción y
por frame de animación, con valores en el rango 6-19:

| Acción | animPropertyA | animPropertyB | Interpretación |
|--------|--------------|--------------|----------------|
| 0 (idle) | 8, 10 | 14, 15 | Ancho/alto de sprite en tile units |
| 5 (salto) | 10, 11 | 9 | Sprite más ancho, menos alto |
| 11 (ataque) | 6, 8 | 9, 11, 16, 18 | Varía según fase del ataque |
| 160 (super) | 8-14 | 13 | Ancho variable, alto constante |

#### Ejemplo: Frame de Ataque (frame 74, personaje 0)

```
Header completo: [dur=X, flags=0x20, state_type=33, ...]
Hitbox 1: visual_param=63 box_id=0x27(attack) y_center=28 x_center=+15
          collision_half_h=? collision_half_w=?  → zona de golpe
Hitbox 2: visual_param=63 box_id=0x05(vulner) y_center=36 x_center=+5
          collision_half_h=? collision_half_w=?  → cuerpo vulnerable
```

#### Ejemplo: Frame Idle (frame 1, personaje 0)

```
Header: [dur=5, flags=0x20, state_type=0, ...]
Hitbox 1: visual_param=63 box_id=0x01(vulner) y_center=47 x_center=+4
          collision_half_h=10 collision_half_w=10 → rect 20×20 px
Hitbox 2: visual_param=63 box_id=0x02(vulner) y_center=23 x_center=+0
          collision_half_h=? collision_half_w=?  → piernas
```

#### Verificación: Ash Frame 1 (Idle), Hitbox 0 (vulnBox2)

```
UNI bytes: 3F 01 2F 04 0A 0A
  visual_param  = 0x3F = 63     → NO es tamaño de colisión
  box_id        = 0x01           → vulnerable ✓
  y_center      = 0x2F = 47     → position.y = 94
  x_center      = 0x04 = 4      → position.x ≈ 4-16 (con ajuste facing)
  collision_h/2 = 0x0A = 10     → full_h = 20
  collision_w/2 = 0x0A = 10     → full_w = 20
```

#### Correlación con el Emulador PS2 (Lua)

La implementación del visor de hitboxes en `lua/game/pcsx2/kof_xi/` lee los
hitboxes desde la RAM del PS2 en runtime. La función `deriveBoxPosition()`
transforma las coordenadas:

```lua
centerX = playerX + (hitbox.position.x * 2 * facing)  -- facing: -1 o +1
centerY = playerY - (hitbox.position.y * 2)            -- Y positivo = arriba
width   = hitbox.width * 2
height  = hitbox.height * 2
```

Los campos `collision_half_w` y `collision_half_h` del UNI corresponden directamente
a `hitbox.width` y `hitbox.height` del struct PS2 (ambos se multiplican por 2
para obtener las dimensiones efectivas). El campo `visual_param` (anteriormente
llamado `half_width`) **no** corresponde a ninguna dimensión de colisión del runtime.

### Sección 11 — Descriptores de Tiles de Sprites

- Comienza con un contador (ej: 893), seguido de una tabla de offsets
- Cada entrada describe el layout de un tile de sprite:
  - Posición fuente en los datos de píxeles
  - Posición destino en pantalla
  - Dimensiones
  - Flags de flip/rotación

### Secciones 13 y 15 — Contenedores SOSB/SOSP

Estas secciones usan un formato de contenedor propio:

#### SOSB (SOS Block)

```
Offset  Tipo    Contenido
0x00    char[4] Magic: "SOSB"
0x04    u32     Versión (siempre 2)
0x08    u32     Tamaño total del payload
0x0C    u32     Número de entradas
0x10    u32[]   Tabla de offsets (count × u32, relativos al inicio del SOSB)
```

Cada entrada apunta a un sub-bloque **SOSP**.

#### SOSP (SOS Page)

```
Offset  Tipo    Contenido
0x00    char[4] Magic: "SOSP"
0x04    u16     Índice de página
0x06    u16     Tamaño de datos
0x08    u32     Tamaño/offset adicional
0x0C    varies  Flags/dimensiones
...     char[4] Terminador: "ENDP" (al final de cada descriptor de 64 bytes)
```

El contenedor SOSB #1 (sección 13) contiene 29–32 páginas SOSP, y el #2
(sección 15) contiene 8–22 páginas.

### Sección 22 — Datos de Píxeles de Sprites (4bpp)

Esta es la sección más grande, ocupando **60–70% del tamaño total del archivo**.

- Formato: **4 bits por píxel (4bpp) indexado**
- Cada nibble (0–15) mapea a un color de la sub-paleta activa del archivo PAL
- El nibble 0 es el más frecuente (~30–40% de todos los nibbles) = píxel transparente
- No hay tamaño de tile fijo; los sprites son rectángulos de tamaño variable
- Los metadatos de layout están en la sección 11

```
Ejemplo de datos 4bpp:
Byte 0x5A = nibbles [5, A] = píxel_0 usa color 5, píxel_1 usa color 10
```

## Comparación entre Archivos

### Datos Idénticos (compartidos por los 3 personajes)

- **Bytes 0x70–0xC3** (tabla de input): 100% idénticos — es parte del motor del juego
- **Estructura de secciones**: el orden de offsets es válido por archivo, pero la
  presencia varía. Sec10–12 y Sec22 aparecen en los 43; Sec21 no aparece.
  Tres variantes omiten la entrada de configuración.

### Datos Casi Idénticos

- **Bytes 0xC4–0x1FF** (máquina de estados): 96.3% idénticos — las diferencias
  corresponden a las listas de movimientos específicas de cada personaje

### Datos Variables

- Los tamaños de secciones varían proporcionalmente a la complejidad visual
  del personaje (más sprites = archivo más grande)
- El personaje 2 es el más pequeño (~1.46 MB vs ~1.81 MB del personaje 0)

## Diagrama de la Estructura

```
┌─────────────────────────────────────────────────┐
│ HEADER (0x00-0x5F)                              │
│  ├── count = 22                                 │
│  ├── config_offset = 0x60                       │
│  ├── section_table[21] (id|offset empaquetados) │
│  └── terminador 0xFFFFFFFF                      │
├─────────────────────────────────────────────────┤
│ CONFIG (0x60-~0x1F4)                            │
│  ├── sub-header                                 │
│  ├── input table config                         │
│  ├── input combination lookup (80 bytes)        │
│  └── state machine / commands (~304 bytes)      │
├─────────────────────────────────────────────────┤
│ SECCIÓN 1-9: Datos de gameplay                  │
│  ├── Atributos de frames                        │
│  ├── Parámetros de hitbox/colisión              │
│  ├── Secuencias de animación                    │
│  ├── Definiciones de movimientos                │
│  └── Configuraciones varias                     │
├─────────────────────────────────────────────────┤
│ SECCIÓN 10: Tabla de offsets de animación        │
│  └── capacidad variable + offsets a animaciones │
├─────────────────────────────────────────────────┤
│ SECCIÓN 11: Metadatos de tiles de sprites       │
│  ├── count                                      │
│  ├── offset table                               │
│  └── descriptores de tiles (pos, dims, flags)   │
├─────────────────────────────────────────────────┤
│ SECCIÓN 12: Config de sprites                   │
├─────────────────────────────────────────────────┤
│ SECCIÓN 13: Contenedor SOSB #1                  │
│  ├── "SOSB" header                              │
│  └── 29-32 × "SOSP" páginas (con "ENDP")       │
├─────────────────────────────────────────────────┤
│ SECCIÓN 14: Coordenadas/transformaciones        │
├─────────────────────────────────────────────────┤
│ SECCIÓN 15: Contenedor SOSB #2                  │
│  └── 8-22 × "SOSP" páginas                     │
├─────────────────────────────────────────────────┤
│ SECCIÓN 16-20: Datos adicionales                │
│  ├── Timing de animación                        │
│  ├── Datos extendidos de movimientos            │
│  └── Configuraciones adicionales                │
├─────────────────────────────────────────────────┤
│ SECCIÓN 22: DATOS DE PÍXELES 4BPP              │
│  └── ~60-70% del archivo total                  │
│     Sprites indexados de 4 bits por píxel       │
└─────────────────────────────────────────────────┘
```

## Ubicación en el Repositorio

Los archivos UNI de ejemplo se encuentran en:

```
rom_samples/personajes/
├── 0004_0000.UNI   (Personaje 0, ~1.81 MB)
├── 0006_0001.UNI   (Personaje 1, ~1.78 MB)
└── 0008_0002.UNI   (Personaje 2, ~1.46 MB)
```
