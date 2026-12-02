# Análisis Crítico del Sistema de Animaciones - Hallazgos Abril 2026

> **⚠️ DOCUMENTO OBSOLETO (Junio 2026):** Las conclusiones principales de este
> documento son incorrectas: el "fix" de la tabla de offsets (byte 4) estaba
> equivocado, las animaciones SÍ existen como entidades discretas (~500-600
> por personaje), y la Sección 10 sí contiene todas las animaciones de combate.
> Ver el modelo verificado (138/142 episodios runtime) en
> **[formato_UNI_animaciones.md](formato_UNI_animaciones.md)**.

## Problema Reportado

El usuario espera ver **100-200 animaciones por personaje**, pero el visor actual muestra solo ~12-15 grupos.

## Hallazgos Clave

### 1. Bug en `parse_frame_table()` - Offset Table Mal Interpretada

**Problema:** El código actual lee la tabla de offsets desde byte 0, pero el **primer u32 en byte 0 es un puntero al inicio de datos** (0x400), no un offset de frame.

```
Section 10 layout correcto:
  Byte 0-3:   offset al inicio de datos de frames (0x00000400)
  Byte 4-N:   tabla de offsets u32 (N entradas)
  Byte 0x400+: datos reales de frames

Código actual (WRONG):
  frame[0] lee byte 0 → offset 0x400 → ¡PADDING, no es frame!
  frame[1] lee byte 4 → offset 0x1004 → primer frame REAL
```

**Impacto:** Frame 0 se parsea como un frame gigante (3076 bytes, dur=182) que en realidad es padding corrupto. Todos los índices de frames están desfasados.

**Fix necesario:** La tabla de offsets empieza en byte 4, no en byte 0. El primer u32 indica dónde empiezan los datos de frames.

### 2. State Types Incorrectos (solo 0, 1, 2)

Aún corrigiendo el offset table, los state_types observados son:
- st=0: 184 frames (¿idle/movimiento básico?)
- st=1: 15 frames
- st=2: 49 frames

**Esto NO coincide con el sistema PS2** donde deberíamos ver:
- st=0: Idle
- st=1-5: Walk/Jump/Crouch
- st=32-35: Attacks
- st=53-75: Specials
- st=122+: Supers

**Hipótesis:** Section 10 solo contiene frames para animaciones básicas del personaje (idle, walk, jump). Las animaciones de combate están en otra parte o se construyen dinámicamente.

### 3. Section 3: Solo 12 Secuencias

Section 3 contiene solo 12 secuencias de animación:
- Seq 0: 1152 refs pero solo 38 frames únicos (¿contenedor principal?)
- Seq 1-11: 4-96 refs cada una

Esto NO son 100-200 animaciones. Section 3 parece ser un **índice de alto nivel**, no la definición completa de animaciones.

### 4. Section 4: 213 Move Definitions - ¡Aquí están las animaciones reales!

Section 4 tiene 213 "move definitions". Cada una contiene offsets u16 que probablemente:
- Apuntan a rangos de frames en Section 10
- O definen parámetros de animación (velocidad, cancel windows, etc.)

**Estructura observada:**
```
Move 0: count=2, offsets=[0x000E, 0x001A, 0x0026, 0x0038, 0x004A]
Move 1: count=86, offsets=[0x0062, 0x006E, 0x007A, 0x0086, 0x00A6]
...
```

Los offsets NO coinciden con Section 10 directamente. Podrían ser:
- Offsets dentro de Section 4 misma
- Índices a una tabla de animaciones
- Parámetros de moves que referencian animaciones indirectamente

### 5. End Frame Flag (0x80) NO es Confiable

Solo 14 de 248 frames tienen el flag 0x80. La agrupación heurística por end-flag produce 15 grupos, pero muchos son inconsistentes:
- A14: frames 139-255 (117 frames) - ¡demasiado largo para una sola animación!
- Algunos grupos tienen solo 2-3 frames

**Conclusión:** El flag 0x80 probablemente indica "fin de secuencia mayor" o "loop point", no fin de animación individual.

### 6. Frame 0 es Padding/Corrupto

El "frame 0" apunta a offset 0x400 que contiene `B6 7D 00 00` repetido. Esto es u16 0x7DB6 = 32182 repetido - **no es un frame válido**. Los frames reales empiezan en offset 0x1004.

## Arquitectura Correcta del Sistema (Hipótesis Refinada)

Basado en RAM analysis y datos PS2:

```
Section 3: Animation Sequence Index (~12 entries)
  → Define secuencias de alto nivel (idle loop, walk cycle, etc.)
  → Cada secuencia referencia frames en Section 10

Section 4: Move Definitions (213 entries)
  → Define moves/acciones del personaje
  → Cada move referencia animaciones y define parámetros (daño, cancel windows)

Section 10: Frame Pool (256 offsets, ~167 frames únicos)
  → Pool de frames reutilizados por múltiples animaciones
  → NO es una secuencia lineal 0..N
  → Frames tienen duration, state_type, hitboxes, sprite refs

Section 19: Animation Config
  → Apuntado por animDataPtr en el player struct
  → Config de playback (velocidad, transiciones)

Section 17: Animation Timing (1344 bytes)
  → Probablemente timing/cancel windows por animación

Section 18: Extended Frame Data (12352 bytes)
  → Datos extendidos de frames (¿posición sprite, flip, scale?)
```

## Lo que el Engine Realmente Hace (según RAM Analysis)

1. **`animFrameIndex` (player+0x2A4)**: Índice u8 que cicla por frames de una animación activa
2. **`actionID` (player+0x0EC)**: ID de movimiento actual (19 acciones observadas para Ash)
3. **`actionCategory` (player+0x204)**: Mapea actionID → state_type
4. El engine usa `actionID` para determinar qué rango de frames usar en Section 10
5. Lee frame data de Section 10 via: `Sec10_offset_table[animFrameIndex * 4]`
6. Avanza frame cada N ticks según `duration` field del frame header

**Clave:** Las animaciones NO están definidas como grupos en el archivo UNI. El engine las construye dinámicamente según el `actionID` actual. Los 1027 frames de Section 10 son un **pool compartido** que se reusa por múltiples moves.

## Fixes Necesarios

### Crítico (rompe la funcionalidad actual):
1. **Fix parse_frame_table():** Offset table empieza en byte 4, no byte 0
2. **Eliminar frame 0 corrupto:** No crear FrameEntry para offset 0x400 (padding)
3. **Replicar frame count correcto:** Iori tiene ~167 frames únicos, no 1027

### Mejoras de animación:
4. **Parsear Section 4 correctamente:** Entender cómo los 213 moves definen animaciones
5. **Correlacionar Section 3 + Section 4:** Cómo las 12 secuencias se mapean a 213 moves
6. **Mejorar agrupación de animaciones:** NO usar solo end-flag; usar Section 3/4 como guía
7. **Multi-sprite composition:** Resolver 18 bytes desconocidos de sub-entries para posicionar sprites correctamente

## Actualización Abril 10 2026: Fix de parse_frame_table()

### Bug Fix Implementado
- **Offset table starts at byte 4**, not byte 0
- Byte 0 is a u32 pointer to frame data region (0x400)
- Frame 0 ahora apunta a datos reales (dur=6, flags=0x20), no a padding
- Iori: 248 frames parseados, 161 offsets únicos (muchos aliases)

### State Types Confirmados en Múltiples Personajes

| Character | Total Frames | Unique | st=0 | st=1 | st=2 | Other |
|-----------|-------------|--------|------|------|------|-------|
| 0x0000    | 248         | 155    | 180  | 21   | 46   | 128:1 |
| 0x0001    | 233         | 196    | 165  | 12   | 47   | 16:9  |
| 0x0002    | 240         | 146    | 182  | 12   | 46   | -     |
| 0x0003    | 239         | 148    | 176  | 16   | 46   | 3:1   |
| 0x0004    | 251         | 156    | 189  | 10   | 51   | 3:1   |
| 0x001F    | 248         | 161    | 184  | 15   | 49   | -     |

**Conclusión crítica:** Section 10 solo contiene frames de animaciones básicas (~70% st=0/idle). Las animaciones de combate (attacks, specials, supers) NO residen en Section 10 directamente.

### Nueva Hipótesis: Section 10 es un Pool de Frames Base

El engine probablemente:
1. Carga Section 10 como un pool de ~150-200 frames base por personaje
2. Usa Section 3 (12 secuencias) para definir loops principales (idle, walk, jump)
3. Usa Section 4 (213 moves) para definir acciones de gameplay
4. Construye animaciones de combate combinando frames del pool + parámetros de Section 4
5. Section 17/18 podrían contener datos adicionales para animaciones de combate

### Implicación para el Viewer

**El viewer actual NO puede mostrar 100-200 animaciones porque NO existen como grupos discretos en el UNI file.** El juego las construye dinámicamente en runtime según:
- `actionID` actual del jugador
- Input del jugador (cancel chains, combo windows)
- Estado del combate (hit confirm, guard, counter)

Para mostrar "animaciones" en el viewer, necesitamos:
1. Parsear Section 4 correctamente para entender cómo se definen los moves
2. Extraer los rangos de frames que cada move usa de Section 10
3. Opcionalmente: analizar Section 3 + Section 19 para secuencias de playback

## Evidencia de Datos Reales

### Iori Yagami (001F):
- Section 10: 106,848 bytes, 256 offsets, ~167 frames únicos
- Section 3: 1,408 bytes, 12 secuencias
- Section 4: 4,640 bytes, 213 move definitions
- Section 19: 1,216 bytes (animDataPtr target)
- State types en frames: 0 (184), 1 (15), 2 (49) ← ¿solo básicos?

### Comparación con PS2 RAM capture:
- PS2: 19 actionIDs únicos observados
- PS2: actionCategory mapea a state_types {0, 1, 2, 3, 4, 5, 32, 33, 35, 53, 73, 75, 122, 13, 57, 120}
- **Discrepancia:** Section 10 solo tiene st={0, 1, 2}

**Conclusión:** O los frames de ataque/especiales están en otra parte, O los state_types están encoding diferente en Atomiswave vs PS2, O necesitamos cargar datos de otro character file.

## Conclusión Final: ¿Por qué no vemos 100-200 animaciones?

**Respuesta directa:** Las 100-200 "animaciones" que el usuario espera **NO existen como entidades separadas en el archivo UNI**. Lo que existe es:

1. **~150-250 frames base** en Section 10 (un pool compartido)
2. **~12 secuencias de alto nivel** en Section 3 (idle loop, walk cycle, etc.)
3. **~200 move definitions** en Section 4 (acciones de gameplay con parámetros)

El juego **construye animaciones dinámicamente** combinando:
- Frames del pool (Section 10)
- Secuencias de playback (Section 3)
- Parámetros de move (Section 4): daño, cancel windows, hitbox activation
- Estado runtime: input del jugador, hit confirmation, guard state

**El viewer puede mostrar como máximo:**
- ~12 animaciones de Section 3 (idle, walk, jump cycles)
- ~15 grupos heurísticos por end-flag (imperfecto)
- ~200 moves de Section 4 (pero NO son animaciones visuales directas)

**Para alcanzar 100-200 animaciones visibles** necesitaríamos:
- Reverse engineer Section 4 completamente para mapear cada move a rangos de frames
- O acceder a datos de RAM runtime (capturar mientras el juego corre)
- O encontrar una tabla de mapping que no hemos identificado aún

**Estado actual del fix:**
- ✅ Parse_frame_table() corregido (offset table starts at byte 4)
- ✅ Frame 0 ya no es padding corrupto
- ⚠️ State types limitados a {0, 1, 2} + occasional 3/16/128
- ⚠️ Solo ~12-15 animaciones identificables
- ❌ No hay mapping Section 4 → frames de Section 10

## Próximos Pasos de Investigación

1. **Comparar Section 10 entre múltiples personajes:** ¿Todos tienen solo st={0,1,2}?
2. **Analizar Section 18:** ¿Contiene datos de posición sprite para multi-layer?
3. **Parsear Section 4 en profundidad:** ¿Cómo los 213 moves referencian animaciones?
4. **Buscar tabla de state_type mapping:** ¿Hay una sección que mapee moves → state_types?
5. **Investigar Section 17:** ¿Timing/cancel windows por animación?
