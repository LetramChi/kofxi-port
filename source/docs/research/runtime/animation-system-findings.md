# Hallazgos: Sistema de Animación de KOF XI — Correlación PS2 ↔ UNI

> Documento consolidado de la investigación de correlación cruzada entre los datos
> de runtime PS2 (capturados via memory logger PCSX2) y la estructura del archivo
> UNI del Atomiswave. Generado a partir del análisis de las capturas en
> `docs/research/runtime/`.

---

## 1. Resumen de Fuentes de Datos

| Fuente | Descripción | Ubicación |
|--------|-------------|-----------|
| **Memlog v1** | 1,148 frames, 3 regiones, ~17.7s | `docs/research/runtime/memlog-analysis.md` |
| **Memlog v2** | 1,546 frames, 6 regiones, ~23.9s | `docs/research/runtime/memlog-analysis.md` |
| **Hitbox NDJSON** | 6,007 frames (Ash/Shen Woo/Oswald) | `rom_samples/kof_xi_hitboxes_*.ndjson` |
| **Memory Map** | Player struct completo | `docs/architecture/runtime/player-memory-map.md` |
| **UNI Files** | 40 personajes, 23,623 sprites | `rom_samples/personajes/` |
| **Lua Scripts** | Hitbox viewer + boxtypes | `lua/game/pcsx2/kof_xi/` |

---

## 2. Descubrimientos Principales

### 2.1 El Byte 0 del Frame Header es Duración (no "tipo")

**Hallazgo:** El byte 0 de la cabecera de frame de la Sección 10 del UNI codifica
la **duración en ticks del juego** (~60fps), no un tipo de frame como se suponía
inicialmente. El campo fue renombrado de `frame_type` a `duration` en el parser.

**Evidencia:** En el runtime PS2, el campo `animFrameIndex` (`player+0x2A4h`)
incrementa cada ~5 game frames (variable). Los valores del byte 0 del UNI son
consistentes con duraciones de frame observadas en la captura.

**Impacto en el visor:** El viewer web ahora muestra la duración prominentemente
como badge verde en cada frame card.

### 2.2 El Byte 2 es Categoría de Estado (actionCategory del PS2)

**Hallazgo:** El byte 2 de la cabecera de frame (`state_type`) mapea directamente
al campo PS2 `actionCategory` ubicado en `player+0x204h`. Este campo tiene un
mapeo limpio desde los Action IDs del PS2 hacia categorías de animación:

| state_type (UNI byte 2) | Action IDs (PS2 +0ECh) | Categoría |
|--------------------------|------------------------|-----------|
| 0 | 0 | Idle (posición neutral) |
| 1 | 1 | Caminar atrás |
| 2 | 2 | Caminar adelante |
| 3 | 5 | En el aire (saltando) |
| 4 | 4 | Agacharse / startup de salto |
| 5 | 6 | Aterrizaje |
| 13 | 160 | Super ataque |
| 32 | 8 | Startup de ataque (suelo) |
| 33 | 11 | Ataque activo / mid-combo |
| 35 | 23 | Recovery de ataque |
| 53 | 89, 92, 95 | Special moves A/C, EX startup |
| 57 | 194 | Cinemática / tag super |
| 73 | 90, 96 | Special B, super activo |
| 75 | 93, 99 | Special D, special multi-fase |
| 120 | 194 | Tag super |
| 122 | 95, 96, 98 | EX/super (fases múltiples) |
| 255 | 98 | Multi-fase (último segmento) |

**Impacto en el visor:** El viewer web ahora muestra la categoría de estado con
etiquetas humanas y código de colores:
- 🟢 Verde: movimiento básico (0-5)
- 🔴 Rojo: fases de ataque (32-35)
- 🟣 Morado: special moves (53, 73, 75)
- 🟠 Naranja: supers (13, 122+)
- 🩷 Rosa: cinemáticas (57, 120)

### 2.3 Corrección del Layout de Hitbox (6 bytes)

**Hallazgo:** La correlación cruzada con 6,007 frames de runtime PS2 reveló que
el layout original de los hitboxes en el UNI estaba **incorrectamente documentado**.
Los campos fueron corregidos:

| Byte | Nombre ANTERIOR | Nombre CORRECTO | Evidencia |
|------|----------------|-----------------|-----------|
| +0 | `half_width` | `visual_param` | Valor 63 constante en idle; no coincide con runtime width |
| +2 | `half_height` | `y_center` | byte2 × 2 = position.y del runtime PS2 |
| +3 | `y_offset` | `x_center` | Es offset X con signo, no Y |
| +4 | `extra1` | `collision_half_h` | Coincide exactamente con runtime half_height |
| +5 | `extra2` | `collision_half_w` | Coincide exactamente con runtime half_width |

**Impacto:** El parser (`pal_uni_parser.py`) ahora expone propiedades semánticas
correctas mientras preserva los nombres legacy como aliases para compatibilidad.

### 2.4 Rangos de Frames de Animación por Acción

**Hallazgo:** Cada Action ID del PS2 usa un rango específico y fijo de índices
del `animFrameIndex` (+2A4h). Esto permite mapear los frames del UNI a acciones
concretas del juego:

| Action ID | Rango de Frames | Descripción | Loop? |
|-----------|----------------|-------------|-------|
| 0 (idle) | 0–9 | Posición neutral | Sí (ciclos) |
| 1 (walk back) | 10–21 | Caminar atrás | Sí |
| 2 (walk fwd) | 22–29 | Caminar adelante | Sí |
| 4 (crouch/jump) | 58–60 | Agacharse/saltar | No |
| 5 (jumping) | 64–69 | En el aire | Parcial |
| 6 (landing) | 61 | Aterrizaje | No |
| 8 (atk startup) | 30–31 | Inicio de ataque | No |
| 11 (atk active) | 32–39 | Ataque activo | Sí |
| 23 (atk recovery) | 30–31 | Recovery | No |
| 89 (special A) | 180–187 | Special move A | — |
| 90 (special B) | 196–200 | Special move B | — |
| 92 (special C) | 145–153 | Special move C | — |
| 93 (special D) | 219–223 | Special move D | — |
| 95 (super start) | 231–238 | EX/super inicio | — |
| 96 (super active) | 0–255 | Super activo (rango completo) | — |
| 160 (super atk) | 28–37 | Super ataque | — |
| 194 (cinematic) | 30–195 | Cinemática | — |

### 2.5 Sprite/Hitbox Offsets del Runtime

**Hallazgo:** Los campos `spriteOffsetX` (+2A8h) y `spriteOffsetY` (+2AAh) son
offsets de dibujo de sprite que cambian por frame de animación:

- **X offset:** rango −101 a −9. Cambia por tick de animación.
- **Y offset:** rango −158 a −51. Cambia principalmente en transiciones de acción.

Los valores son siempre negativos, indicando que el origen del sprite está
arriba-izquierda respecto a la posición del jugador. Estos NO coinciden
directamente con posiciones de hitbox.

### 2.6 Flags de Estado del Runtime

| Offset PS2 | Campo | Valores | Significado |
|-----------|-------|---------|-------------|
| +2AEh | `superStateFlag` | 0, 16 | 16 durante super attack (action 160) |
| +2B0h | `hitContactFlag` | 0, 1 | Toggle en contacto (actions 11, 194) |
| +2B4h | `animPhaseToggle` | 0, 1 | Flip en límites de fase de animación |
| +2A5h | `animPlayFlag` | 0, 1 | Activo durante ciertas secuencias |
| +030h | `battleState` | 1, 2 | 2=acción activa, 1=idle/recovery |
| +034h | `battleStateAux` | 0, 0xDAAA | Co-toggle con battleState |

### 2.7 Señal de Transición de Acción

El campo `actionSignal` (+0F2h, s16 LE) normalmente vale −1 (0xFFFF) y
flashea a un valor diferente por exactamente **1 frame** en ciertas transiciones:

- **Valor 5** → durante action 4 (crouch/jump startup)
- **Valor 0** → durante actions 23, 89, 92, 95, 98 (recovery/specials)

Esto funciona como señal de **cancel/interrupt** del motor de animación.

---

## 3. Mejoras Realizadas al Visor Web

### 3.1 Frame Viewer (Pestaña "Frames")

| Mejora | Descripción |
|--------|-------------|
| **Badge de duración** | Cada frame muestra prominentemente su duración en game ticks |
| **Categoría de estado PS2** | Color-coded label del state_type con nombre humano |
| **Descripción de flags** | Decodificación: NORMAL, SPECIAL, END |
| **Campos del header** | Panel de desglose mostrando dur, fl, st, hb, tRef, sIdx, bank, subs |
| **Sprite sequence index** | Badge mostrando el índice de secuencia (byte 16) |
| **End-frame highlighting** | Frames de fin de secuencia resaltados con borde rojo |
| **Go-to-frame** | Input en la sidebar para saltar a un frame específico |
| **Leyenda de estados** | Panel en la sidebar explicando el código de colores |

### 3.2 Backend (Parser + API)

| Mejora | Descripción |
|--------|-------------|
| **FrameEntry extendido** | Nuevos campos: state_type, sprite_idx, sprite_bank, tile_ref, num_sub_entries |
| **Propiedades calculadas** | duration, is_end_frame, is_special, flags_desc |
| **API /api/frames** | Respuesta enriquecida con todos los nuevos campos |
| **Documentación FrameEntry** | Docstring completo con correlación PS2 |

---

## 4. Mejoras a la Documentación UNI

### analisis_UNI.md — Cambios principales:

1. **Cabecera de frame actualizada:** Todos los 32 bytes documentados con sus nombres
   corregidos y correlación PS2.
2. **Layout de hitbox CORREGIDO:** visual_param, y_center, x_center, collision_half_h,
   collision_half_w con evidencia del runtime.
3. **Sub-entradas documentadas:** Formato de 20 bytes por sub-entrada.
4. **Tabla de Action IDs completa:** 18 action IDs observados con sus rangos de frames.
5. **Señales de transición:** Documentación del actionSignal.
6. **Propiedades de animación:** animPropertyA/B con valores por acción.
7. **Tipos de hitbox ampliados:** Tabla completa incluyendo 0x00 (dummy) y rangos extendidos.
8. **Header de documento:** Referencia cruzada a los docs de análisis PS2.

---

## 5. Lo Que Falta por Descubrir

### 5.1 Frame Timer

No se encontró un contador que incremente cada frame en ninguna de las 6 regiones
capturadas. El candidato principal está en el **Gap B2** (+18Dh–+1C1h, 53 bytes).

### 5.2 Input Buffer

El `team_block` (team +040h–+0BFh) resultó casi completamente estático (solo 2 bytes
cambiaron una vez en 1546 frames). El buffer de input probablemente reside en:
1. El struct `playerExtra` (team +150h)
2. Un array global de input separado del player/team struct
3. Memoria mapeada del IOP

### 5.3 Zona Muerta (anim_block_4)

Los 128 bytes en +10Dh–+18Ch son **completamente estáticos** — 0 bytes cambiaron
en 1546 frames. Probablemente contienen constantes por personaje (tablas de datos
de movimientos, valores de daño, etc.) cargados una vez al inicializar el personaje.

### 5.4 Bytes Desconocidos del Frame Header

Los bytes +03 a +06 y +10-11, +14-15, +18-19 del header de frame de la Sección 10
del UNI permanecen sin identificar. Podrían codificar:
- Velocidades/momentum del movimiento
- Parámetros de sonido
- Flags de invulnerabilidad
- Datos de cámara

### 5.5 Secciones UNI 3, 4, 17, 18, 19

Las secciones de secuencias de animación (3), definiciones de movimientos (4),
timing de animación (17), datos extendidos (18) y configuraciones (19) necesitan
correlación cruzada con los Action IDs del PS2 para entender cómo el motor
encadena frames en secuencias completas de animación.

---

## 6. Próximos Pasos Recomendados

1. **Captura v3 del logger:** Reemplazar `anim_block_4` (zona muerta) con **Gap B2**
   (+18Dh, 53 bytes) — máxima prioridad para encontrar el frame timer.
2. **Test de animación controlada:** Ejecutar movimientos aislados con pausas para
   construir un mapeo completo Action ID → nombre de movimiento.
3. **Captura de dos jugadores:** Configurar `memlogger.targetPlayer = 2` para
   comparar estructuras.
4. **Captura variada larga:** Bloqueo, recibir golpes, agarres, transiciones de
   ronda para descubrir campos de estado defensivo.
5. **Scan con Cheat Engine:** Buscar en la RAM de PCSX2 un u8 o u16 que incremente
   por 1 cada frame para localizar definitivamente el frame timer.
6. **Correlacionar Sección 4 del UNI** con Action IDs para construir un mapa
   completo movimiento→secuencia_de_frames.
