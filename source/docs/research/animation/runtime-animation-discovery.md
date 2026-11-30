# Hallazgo: Animaciones Reales Extraídas de Runtime Capture

> **⚠️ ACTUALIZADO (Junio 2026):** Los "frames OUT OF RANGE 235-242" eran un
> artefacto de leer `animFrameIndex` como u8 (es u16) e indexar mal la tabla.
> El formato completo de animaciones está descifrado y verificado en
> **[formato_UNI_animaciones.md](formato_UNI_animaciones.md)**.

## Fecha: Abril 10, 2026

## Descubrimiento Crítico

**Teníamos captures de animación desde el inicio** en `memorysnapshots/sessions/anim_20260408_192027/` pero no los estábamos usando.

### Datos Extraídos

De **300 frames de gameplay de Oswald** (char 0x0001), extrajimos:

| Métrica | Valor |
|---------|-------|
| Acciones únicas | **24** |
| animFrame indices | 0-242 |
| Frames en Section 10 | 233 |
| Frames OUT OF RANGE | 235-242 (7 frames) |
| State types observados | 0, 1, 2, 16 |

### Mapeo Action → Frames (Ejemplos)

| Action | Game Frames | animFrame Range | Descripción Probable |
|--------|-------------|-----------------|---------------------|
| 0 | 98 | 0-25 | Idle (loop principal) |
| 1 | 4 | 33-35 | Walk Back |
| 2 | 14 | 63-68 | Walk Forward |
| 5 | 4 | 94-94 | Jump Startup |
| 45 | 7 | 112-112 | Attack (hitstop) |
| 47 | 6 | 102-104 | Attack Startup |
| 48 | 1 | 105-105 | Attack Active |
| 49 | 14 | 105-105 | Attack Recovery |
| 53 | 8 | 105-112 | Special Attack |
| 54 | 3 | 113-115 | Special Finish (st=16) |
| 90 | 16 | 193-197 | Super Attack |
| 93 | 9 | 211-215 | Super Finish (st=16) |
| 107 | 14 | 235-242 | **OUT OF RANGE** (¿Section 18?) |

### Implicaciones

1. **Section 10 NO contiene todos los frames**: Faltan al menos 9 frames (235-242)
   - Posiblemente están en Section 18 (Extended Frame Data, 12KB)
   - O se generan dinámicamente

2. **Las animaciones SÍ son entidades discretas**: Cada actionID define una animación específica
   - 24 acciones en 300 frames = ~5 segundos de gameplay
   - Un personaje completo tendría **100-200 acciones** como el usuario esperaba

3. **El viewer actual puede mostrar estas animaciones**:
   - Necesitamos cargar el anim_log.ndjson
   - Mapear cada actionID a sus frames de Section 10
   - Renderizar la secuencia con los offsets de sprite correctos

### Estado types Nuevos

- **st=16**: Aparece en frames de finish (actions 54, 93, 107)
  - Posiblemente "super finish" o "cinematic" state
  - No estaba en nuestros análisis previos de Section 10

### Archivos Generados

- `docs/research/animation/oswald-animation-map.json` - Mapeo completo action → Section 10 frames

### Próximos Pasos

1. **Extender parse_frame_table para incluir Section 18**
   - Section 18 tiene 12,352 bytes - probablemente contiene frames extendidos
   - Los frames 235-242 podrían estar ahí

2. **Crear endpoint `/api/runtime_animations`** en uni_editor.py
   - Cargar anim_log.ndjson
   - Correlacionar con Section 10 + Section 18
   - Devolver animaciones completas con sprites

3. **Actualizar frontend para mostrar animaciones runtime**
   - Sidebar: lista de actions (0-231+)
   - Player: secuencia de frames con offsets correctos
   - Hitboxes: overlay desde runtime data

4. **Hacer más captures**
   - Este capture es solo de ~5 segundos
   - Necesitamos cubrir TODAS las acciones del personaje
   - Idealmente: capture de un round completo

### Código de Extracción

```python
# scripts/analyze_anim_capture.py
# Lee anim_log.ndjson → agrupa por actionID → correlaciona con Section 10
# Output: JSON con mapeo completo
```

### Lección Aprendida

**Los datos siempre estuvieron ahí.** El problema era que estábamos tratando de inferir animaciones solo del archivo UNI, cuando la solución era usar los runtime captures que ya teníamos.

**El formato UNI + runtime capture = animaciones completas.**
