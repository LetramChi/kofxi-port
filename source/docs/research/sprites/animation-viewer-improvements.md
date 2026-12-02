# Mejoras al Viewer de Animaciones — KOF XI UNI Editor

> **Basado en**: `docs/architecture/runtime/uni-ram.md` — Análisis de memoria RAM de Atomiswave emulado.
> Todos los formatos y offsets fueron verificados contra el hardware real (SH-4 / Atomiswave).

---

## Resumen

Se implementó un sistema completo de visualización y reproducción de secuencias de animación
en el editor web UNI, basado en los hallazgos del análisis de RAM del emulador Atomiswave.
Las mejoras cubren: parser de Sección 3 (secuencias de animación), parser de Sección 19
(configuración de animaciones), mejora de la tabla de frames (Sección 10), y un reproductor
de animaciones interactivo en el frontend.

---

## 1. Nuevos Parsers en `pal_uni_parser.py`

### 1.1 Parser de Sección 3 — Secuencias de Animación

La Sección 3 era previamente **UNKNOWN (CRITICAL)**. Gracias al análisis de RAM se descubrió
su formato:

```
+0x00: Tabla de offsets u16 LE, terminada por 0xFFFF
  Cada offset apunta al inicio de una secuencia dentro de los datos de la sección.
+offsets[i]: Secuencia de bytes (frame indices)
  Cada byte es un índice directo a la tabla de frames (Sección 10).
```

**Implementación**: `parse_animation_sequences(section3_data)`
- Lee la tabla de offsets u16 hasta encontrar `0xFFFF` como terminador
- Extrae las secuencias de bytes entre cada par de offsets consecutivos
- Retorna lista de `AnimSequence` con: `index`, `offset`, `size`, `frame_indices`, `raw_data`

**Hallazgo clave**: El campo `animFrameIndex` (+0x2A4) en el struct del player es un `u8`
que indexa directamente la tabla de offsets de Sección 10, confirmando que cada byte de
Sección 3 es un índice de frame válido (0-255).

### 1.2 Parser de Sección 19 — Configuración de Animaciones

Formato descubierto del dump RAM:

```
+0x00: u16 offset_base (offset al inicio de la tabla de datos)
+0x02: u16 data_size (tamaño total)
+0x04: 0xFF padding (12 bytes)
+offset_base: Tabla de bytes con entradas pareadas
```

**Implementación**: `parse_animation_config(section19_data)`
- Retorna `AnimConfig` con: `offset_base`, `data_size`, `entries`, `raw_data`

### 1.3 Mejora de `parse_frame_table()` — Frames Alias

**Problema**: La implementación original descartaba entradas de Sección 10 donde el offset
era igual al offset siguiente (entradas "alias" que apuntan a los mismos datos).
Para Ash Crimson: solo se parseaban 156 de 256 entradas.

**Solución**: Se implementó resolución de offsets duplicados:
- Para entradas con `off >= next_off`, se busca el siguiente offset diferente hacia adelante
- Si los datos existen en esa dirección, se parsean normalmente
- Si la entrada es verdaderamente vacía, se crea un stub con `size=0`

**Resultado**: 248 de 256 entradas parseadas (solo 8 verdaderamente inválidas con offset
fuera de rango).

### 1.4 Nuevos campos en `FrameEntry`

Basado en el análisis de los headers de 32 bytes de cada frame:

| Campo | Byte | Descripción |
|-------|------|-------------|
| `duration` | 0 | Duración en ticks del motor (~16.67ms cada tick a 60fps) |
| `state_type` | 2 | Tipo de estado de animación |

---

## 2. Nuevos Endpoints API en `uni_editor.py`

### 2.1 `GET /api/animations?char=XXXX`

Retorna todas las secuencias de animación parseadas de Sección 3.

**Respuesta**:
```json
{
  "animations": [
    {
      "index": 0,
      "offset": 26,
      "size": 1152,
      "num_frames": 1152,
      "resolved_frames": 1152,
      "total_duration": 57600,
      "frames": [...],
      "raw_hex": "01 00 05 04 ..."
    }
  ],
  "total": 12
}
```

### 2.2 `GET /api/animation_frames?char=XXXX&anim=N&pal=N`

Retorna los frames completos de una secuencia específica, con sprites renderizados
y deduplicados en un `sprite_cache`.

**Optimización clave**: Los sprites se renderizan una sola vez por `td_index` único y se
envían en un `sprite_cache` separado, evitando renderizar el mismo sprite múltiples veces
(Seq 0 de Ash tiene 1152 frame refs pero solo ~20 sprites únicos).

**Respuesta**:
```json
{
  "animation": 1,
  "frames": [
    {
      "frame_index": 100,
      "valid": true,
      "duration": 5,
      "flags": 32,
      "state_type": 0,
      "hitboxes": [...],
      "td_indices": [257, 258, 259],
      "header_hex": "05 20 00 ..."
    }
  ],
  "sprite_cache": {
    "257": {"td_index": 257, "wu": 8, "hu": 12, "image": "base64..."},
    ...
  }
}
```

### 2.3 `GET /api/anim_config?char=XXXX`

Retorna la configuración de animación parseada de Sección 19.

---

## 3. Frontend — Reproductor de Animaciones

### 3.1 Nueva pestaña "Animations"

Se agregó una pestaña entre "Sprites" y "Frames" que presenta:

- **Sidebar**: Lista de secuencias con conteo de frames y duración total en ms
- **Área principal**: Reproductor de animación completo

### 3.2 Reproductor interactivo

Componentes:
- **Stage de sprites**: Renderiza los sprites del frame actual usando el `sprite_cache`
- **Overlay de hitboxes**: Canvas superpuesto mostrando hitboxes composite (con código de colores por tipo)
- **Controles de reproducción**: Play/Pause, Step Fwd/Back, First/Last, selector de velocidad (0.25x a 4x)
- **Timeline**: Barra proporcional donde cada celda = 1 frame, ancho proporcional a duración
  - Muestra duración en ticks
  - Indicadores de hitboxes activos (puntos)
  - Click para saltar a frame específico
  - Truncada a 200 frames para secuencias muy largas
- **Info panel**: Badges de duración, flags, state_type, hitbox_flags, conteo de sprites

### 3.3 Motor de reproducción

```javascript
const ENGINE_TICK_MS = 16.67; // 1 tick ≈ 16.67ms (60fps)
// Delay por frame = duration × ENGINE_TICK_MS / speed
```

La velocidad real de reproducción respeta la duración de cada frame individual
(campo byte 0 del header), no un framerate fijo.

### 3.4 Caché de sprites del lado cliente

Variable `animSpriteCache` almacena el `sprite_cache` del servidor, evitando re-descargas
al navegar entre frames de la misma secuencia. Se limpia al cambiar de personaje.

---

## 4. Correcciones menores

- **`/api/anim_config`**: Corregido bug donde no se usaba `get_character()` para el fallback
  del archivo UNI, causando 404 en primera carga
- **Vista de Frames**: Reemplazado tipo de frame hardcodeado por badge de duración
  `⏱ N ticks` con conversión a ms, y display de `state_type`

---

## 5. Datos de ejemplo — Ash Crimson (char 0x0000)

| Métrica | Valor |
|---------|-------|
| Secuencias (Sec 3) | 12 |
| Frames totales (Sec 10) | 248 parseados / 256 entradas |
| Seq 0 (master) | 1152 frame refs, ~20 sprites únicos |
| Seq 1 | 24 frames |
| Sprites únicos (Seq 1) | 19 |

---

## 6. Archivos modificados

| Archivo | Cambios |
|---------|---------|
| `src/pal_uni_parser.py` | +AnimSequence, +AnimConfig, +parse_animation_sequences(), +parse_animation_config(), fix parse_frame_table aliases, +duration/state_type en FrameEntry |
| `src/uni_editor.py` | +3 endpoints API, fix /api/anim_config, imports actualizados |
| `src/editor_static/app.js` | +~250 líneas: animación player, timeline, sprite cache, controles |
| `src/editor_static/style.css` | +~170 líneas: estilos del reproductor |
| `src/editor_static/index.html` | +botón tab "Animations" |
