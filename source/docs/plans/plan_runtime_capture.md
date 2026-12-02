# Plan: Captura de RAM Runtime para Mapear Animaciones Reales

## Objetivo

Capturar datos de **animaciones en ejecución** mientras el juego corre en un emulador, para
mapear qué frames de Section 10 usa cada acción real del personaje. Esto nos daría las 100-200
animaciones que el usuario espera ver.

## Qué ya Tenemos

### 1. Player Struct (PS2 Memory Map)
Del análisis `docs/architecture/runtime/player-memory-map.md`:

```python
# Campos relevantes para animaciones (offsets del player struct):
player+0x0EC: actionID         # u8: ID de movimiento actual (19 únicos observados)
player+0x0EE: prevActionID     # u8: Movimiento anterior
player+0x0F2: actionSignal     # s16: Señal de cancel/interrupción
player+0x204: actionCategory   # u8: Categoría de estado → mapea a state_type del UNI
player+0x2A4: animFrameIndex   # u8: Índice del frame actual en Section 10
player+0x2A5: animPlayFlag     # u8: Flag de playback
player+0x2A8: spriteOffsetX    # s16: Offset X del sprite (siempre negativo)
player+0x2AA: spriteOffsetY    # s16: Offset Y del sprite
player+0x2AE: superStateFlag   # u8: Flag de super attack (16 durante supers)
player+0x2B2: animPropertyA    # u8: Posiblemente sprite width/height
player+0x2B3: animPropertyB    # u8: Posiblemente sprite width/height
player+0x2B4: animPhaseToggle   # u8: Toggle de fase de animación
```

### 2. UNI Loading en RAM (Atomiswave)
De `docs/architecture/runtime/uni-ram.md`:
- Sections 1-20 se cargan **verbatim (1:1)** en RAM
- Section 10 (frame table) está en RAM en dirección conocida
- `animDataPtr` (player+0x200) apunta a Section 19

### 3. Memory Captures Existentes
Tenemos `framecap_20260408_201428` con 4800 frames de datos.

## Estado Actual de los Datos de Captura

### Lo que NO tenemos ❌
- **Los archivos NDJSON raw** (`kof_xi_memlog_*.ndjson`) NO están en el repo
- **Framecap files** (`framecap_*`) NO existen en el repo
- Solo tenemos los **análisis markdown** de capturas que se hicieron externamente

### Lo que SÍ tenemos ✅
- `docs/research/runtime/memlog-analysis.md` - Análisis de 2 captures (v1: 1148 frames, v2: 1546 frames)
- `docs/architecture/runtime/player-memory-map.md` - Mapa completo del player struct (60+ campos)
- `rom_samples/kof_xi_hitboxes_20260330_204609.ndjson` - Capture de hitboxes (11MB) pero NO de animación

### Implicación
**Necesitamos hacer capturas nuevas** desde cero. No tenemos los datos raw para re-analizar.

---

## Qué Necesitamos Hacer

### Fase 1: Preparación del Entorno (1-2 horas)

#### 1.1 Configurar PCSX2 con Memory Logging

```bash
# PCSX2 ya está configurado para KOF XI
# Necesitamos habilitar:
# 1. Memory logging en el rango del player struct
# 2. Frame-by-frame capture de campos relevantes
# 3. Trigger en cambio de actionID
```

**Archivos relevantes:**
- PCSX2 config: buscar `inis` o `config` del juego
- Memory dump tools: `pcsx2/cheats` o `pcsx2/memory`
- Logger: `pcsx2/logs/`

#### 1.2 Script de Extracción de Datos Runtime

Crear un script Python que:
1. Lea el memory capture existente (`framecap_20260408_201428`)
2. Extraiga por cada frame:
   - `actionID` (player+0x0EC)
   - `animFrameIndex` (player+0x2A4)
   - `actionCategory` (player+0x204)
   - `spriteOffsetX/Y` (player+0x2A8/0x2AA)
   - Timestamp del frame
3. Correlacione con Section 10 para obtener frame data real

### Fase 2: Análisis del Memory Capture Existente (2-3 horas)

#### 2.1 Localizar el Memory Capture

Buscar el archivo `framecap_20260408_201428`:
```bash
# Posibles ubicaciones:
docs/research/runtime/
work_kofnw/
work_ngbc/
```

#### 2.2 Parsear el Formato de Capture

Necesitamos entender el formato del framecap:
- ¿Es un dump binario raw de memoria?
- ¿Es un log estructurado de cambios?
- ¿Qué rango de memoria captura?

**Script propuesto:**
```python
#!/usr/bin/env python3
"""Parse memory capture to extract animation runtime data."""

def parse_framecap(capture_path):
    """
    Expected output:
    List of {
        'frame': int,
        'actionID': int,
        'animFrameIndex': int,
        'actionCategory': int,
        'spriteOffsetX': int,
        'spriteOffsetY': int,
        'hitboxesActive': int,
    }
    """
    # TODO: Determinar formato del archivo
    # Opciones:
    # 1. Binary memory dump → buscar offsets conocidos
    # 2. Text log con deltas → parsear línea por línea
    # 3. Structured JSON/CSV → leer directamente
    pass

def correlate_with_section10(runtime_frames, section10_data):
    """
    For each runtime frame, fetch the actual frame data from Section 10.
    Build a mapping: actionID → list of frame indices used.
    """
    # runtime_frames: output de parse_framecap()
    # section10_data: bytes del Section 10 del UNI
    #
    # Output:
    # {
    #     actionID: {
    #         'frame_indices': [0, 1, 2, ...],
    #         'duration_total': int,
    #         'state_types': set(),
    #         'hitbox_flags': set(),
    #     }
    # }
    pass
```

### Fase 3: Captura Nueva (si el existente es insuficiente) (4-6 horas)

Si el memory capture existente no cubre suficientes animaciones:

#### 3.1 Configurar PCSX2 para Logging

```
PCSX2 Settings:
1. Enable "Enable Cheats" (para acceso a memoria)
2. Enable logging en Tools → Memory
3. Configurar memory watch en:
   - Player struct base address
   - Rango: +0x000 a +0x400 (cubrir todos los campos)
4. Frame advance mode (para control preciso)
```

#### 3.2 Protocolo de Captura Sistemática

Para **cada personaje** (empezar con Ash o Iori):

| Acción | Input | Duración esperada | actionIDs esperados |
|--------|-------|-------------------|---------------------|
| Idle | Ninguno | 2-3 segundos | 0 |
| Walk Forward | ← o → | 1-2 segundos | 1, 2 |
| Jump | ↑ | 1-2 segundos | 3, 4, 5 |
| Crouch | ↓ | 1 segundo | 4 |
| Punch Ligero | □ | 1 segundo | 8, 11, 23 |
| Kick Ligero | × | 1 segundo | 8, 11, 23 |
| Punch Fuerte | △ | 1-2 segundos | 32-35 |
| Kick Fuerte | ○ | 1-2 segundos | 32-35 |
| Special A | ↓↘→ + P | 2-3 segundos | 53, 73, 75 |
| Special B | →↓↘ + K | 2-3 segundos | 53, 73, 75 |
| Super | ↓↘→↓↘→ + P | 3-5 segundos | 122, 13 |
| Throw | ←/→ + □+△ | 1 segundo | ? |
| Guard (standing) | ← cuando atacan | 1-2 segundos | ? |
| Guard (crouching) | ↓ cuando atacan | 1-2 segundos | ? |
| Hit stun | Cuando te golpean | 0.5-2 segundos | ? |
| Knockdown | Golpe fuerte | 2-3 segundos | ? |
| Victory pose | Fin de round | 3-5 segundos | ? |
| Taunt | Start + □ | 2-3 segundos | ? |

**Total estimado:** ~20 acciones × 2-3 segundos × 60fps = ~2400-3600 frames por personaje

#### 3.3 Script de Captura Automática (Opcional)

Si PCSX2 soporta scripting (Lua/Python):
```lua
-- PCSX2 Lua script para captura automática
local player_base = 0x...  -- Base address del player struct
local capture_file = io.open("anim_capture.txt", "w")

function frame_advance()
    local actionID = memory.readbyte(player_base + 0x0EC)
    local animFrame = memory.readbyte(player_base + 0x2A4)
    local actionCat = memory.readbyte(player_base + 0x204)
    
    capture_file:write(string.format("%d,%d,%d,%d\n", 
        emu.getFrameCount(), actionID, animFrame, actionCat))
    
    if emu.getFrameCount() % 60 == 0 then
        -- Log cada segundo
        print(string.format("Frame %d: actionID=%d animFrame=%d",
            emu.getFrameCount(), actionID, animFrame))
    end
end

emu.registerFrameAdvance(frame_advance)
```

### Fase 4: Procesamiento y Correlación (2-3 horas)

#### 4.1 Construir el Mapeo ActionID → Frames

```python
# Pseudocódigo del procesamiento:

# 1. Leer capture
runtime_data = parse_framecap("anim_capture.txt")

# 2. Group by actionID
from collections import defaultdict
action_groups = defaultdict(list)
for frame in runtime_data:
    action_groups[frame['actionID']].append(frame['animFrameIndex'])

# 3. For each actionID, get the sequence of unique frame indices
#    (eliminating duplicates from looping)
action_animations = {}
for actionID, frames in action_groups.items():
    # Find contiguous sequences (each loop is a repetition)
    sequences = split_into_sequences(frames)
    action_animations[actionID] = {
        'sequences': sequences,
        'unique_frames': sorted(set(frames)),
        'loop_count': len(sequences),
    }

# 4. Correlate with Section 10 frame data
for actionID, anim in action_animations.items():
    for frame_idx in anim['unique_frames']:
        frame_data = parse_single_frame(section10, frame_idx)
        # Now we have the FULL frame data for this action!
        print(f"Action {actionID}: frame {frame_idx}")
        print(f"  duration={frame_data.duration}")
        print(f"  state_type={frame_data.state_type}")
        print(f"  hitboxes={frame_data.hitboxes}")
```

#### 4.2 Integrar con el Viewer

Modificar `uni_editor.py` para:
1. Cargar el mapeo ActionID → frames (desde JSON generado)
2. Mostrar cada actionID como una "animación" separada
3. Al seleccionar una acción, mostrar sus frames en secuencia

**API nueva propuesta:**
```python
# Endpoint nuevo:
# GET /api/runtime_animations?char=001F
# Returns:
{
    "character": "0x001F",
    "total_actions": 19,
    "actions": [
        {
            "actionID": 0,
            "label": "Idle",
            "category": 0,
            "frame_indices": [0, 7, 12, 19, 23],
            "frame_count": 5,
            "loops_observed": 12,
            "avg_duration_per_frame": {...},
        },
        {
            "actionID": 8,
            "label": "Attack Startup",
            "category": 32,
            "frame_indices": [42, 43, 44, 45, 46],
            ...
        },
    ]
}
```

### Fase 5: Validación (1-2 horas)

1. **Verificar consistencia:** ¿El mismo actionID produce la misma secuencia de frames?
2. **Verificar completitud:** ¿Cubrimos todas las acciones del personaje?
3. **Verificar sprites:** ¿Los sprites renderizados coinciden con lo esperado para cada acción?
4. **Comparar con PS2 analysis:** ¿Los actionIDs y categories coinciden con `kof_xi_memlog_analysis.md`?

## Riesgos y Mitigaciones

| Riesgo | Impacto | Mitigación |
|--------|---------|------------|
| Memory capture existente es insuficiente | Alto | Hacer captura nueva sistemática |
| Formato del capture es desconocido | Medio | Analizar con hexdump, buscar patrones |
| PCSX2 no soporta scripting fácil | Bajo | Usar memory watch manual + grabación |
| Los offsets del player struct varían entre personajes | Medio | Verificar con cada personaje |
| Atomiswave ≠ PS2 en estructura de datos | Alto | Usar captures de Atomiswave si existen |

## Timeline Estimado

| Fase | Tiempo | Resultado |
|------|--------|-----------|
| 1. Preparación | 1-2h | Scripts listos, entorno configurado |
| 2. Análisis capture existente | 2-3h | Mapeo parcial o confirmación de insuficiencia |
| 3. Captura nueva (si necesario) | 4-6h | Datos completos de 1-2 personajes |
| 4. Procesamiento | 2-3h | JSON con mapeo actionID → frames |
| 5. Integración viewer | 2-3h | Viewer muestra animaciones reales |
| 6. Validación | 1-2h | Confirmación de precisión |

**Total: 12-19 horas de trabajo**

## Próximos Pasos Inmediatos

1. **Buscar el memory capture existente:**
   ```bash
   find . -name "framecap_*" -o -name "*memlog*" -o -name "*memory*"
   ```

2. **Inspeccionar su formato:**
   ```bash
   file framecap_20260408_201428
   hexdump -C framecap_20260408_201428 | head -50
   ```

3. **Si es usable:** escribir el parser y extraer datos
4. **Si no es usable:** configurar PCSX2 para nueva captura

## Archivos de Referencia

- `docs/architecture/runtime/uni-ram.md` → Mapeo UNI → RAM
- `docs/architecture/runtime/player-memory-map.md` → Player struct
- `docs/research/runtime/memlog-analysis.md` → Memlog captures
- `docs/research/runtime/animation-system-findings.md` → Action IDs y state types
