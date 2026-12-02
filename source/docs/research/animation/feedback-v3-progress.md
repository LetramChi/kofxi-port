# Avance — Feedback v3 (Ash Animation Viewer)

**Fecha:** 10 Junio 2026
**Origen:** `docs/research/animation/feedback-v3.md` — revisión frame-by-frame de Ash Crimson

## Resumen de cambios

Se implementaron 3 correcciones estructurales + 3 mejoras de visualización/debug para el visor
de animaciones (`/anims`), basadas en el feedback y el layout de 7 slots de hitbox del runtime
PS2 (`lua/game/pcsx2/kof_xi/types.lua`).

---

## 1. BOXTYPES expandida a 256 entradas (match con Lua runtime)

**Archivo:** `src/pal_uni_parser.py:331-365`

La tabla original tenía ~136 entradas (truncada en 0x87). Se expandió a los 256 valores
completos que usa el juego, copiados de `lua/game/pcsx2/kof_xi/boxtypes.lua`. Rangos nuevos:

| Rango box_id | Tipo        | Color visor |
|-------------|-------------|-------------|
| 0xC0-0xC6   | dummy       | invisible   |
| 0xC7-0xC9   | vulnerable  | azul        |
| 0xCA-0xCB   | dummy       | invisible   |
| 0xCC-0xCF   | vulnerable  | azul        |
| 0xD0-0xD3   | vulnerable  | azul        |
| 0xD4-0xD6   | dummy       | invisible   |
| 0xD7        | vulnerable  | azul        |
| 0xD8,0xDB-0xDC | vulnerable | azul        |
| 0xD9-0xDA,0xDD-0xFF | dummy | invisible |

*(El resto de la tabla 0x88-0xBF era dummy y sigue igual.)*

---

## 2. Asignación de SLOT a cada hitbox (semántica del runtime PS2)

**Archivos:** `src/pal_uni_parser.py`, `src/uni_editor.py`

**Hallazgo clave:** El tipo semántico de cada caja NO depende solo del `box_id`, sino del
**slot** (posición 0-6) donde se aloja en el array de `hitbox` del player struct de PS2.

| Slot | Offset runtime | Rol semántico | Color visor |
|------|---------------|---------------|-------------|
| 0    | +314h         | **attack** (caja de ataque) | Rojo `#e05555` |
| 1    | +31Eh         | **vulnerable 1** (hurtbox) | Azul `#5588e0` |
| 2    | +328h         | **vulnerable 2** (hurtbox) | Azul `#5588e0` |
| 3    | +332h         | **vulnerable 3** (hurtbox) | Azul `#5588e0` |
| 4    | +33Ch         | **throw** (caja de agarre) | Magenta `#d055d0` |
| 5    | +34Ch         | **unused** (sin uso conocido) | Gris `#4a4a4a` |
| 6    | +350h         | **collision** (pushbox / caja de posición) | Verde-amarillo `#8ac040` |

Nota: Slot 6 (collision) tiene su propio flag `collisionActive` separado de `hitboxesActive`
en el runtime. En los datos UNI aparece en el `hitbox_mask` como un slot más.

**Implementación:**
- `HitboxRect` ahora tiene campo `slot: int = -1`
- `parse_animation_table()` itera los bits de `hitbox_mask` para asignar el slot correcto
- API `/api/v2/anim_frames` expone `slot` y `slot_type` en cada hitbox

---

## 3. Herencia de cajas por SLOT (corrige el modelo "sticky" anterior)

**Archivo:** `src/editor_static/anims.html:157-194`

### Problema anterior
```javascript
// ❌ Modelo viejo: si un frame define CUALQUIER caja, reemplaza TODAS las heredadas
let carry = [];
for (const f of frames) {
    if (f.hitboxes.length) { carry = f.hitboxes; }   // reemplazo total
    else { f._inherited = carry; }                    // herencia total
}
```

Esto causaba que frames que debían **agregar una caja de ataque manteniendo las vulnerables**
perdieran las vulnerables heredadas (reportado en acts 90, 91, 92, 98, 99, 184, 200).

### Modelo nuevo (slot-based)
```javascript
// ✅ Cada slot se hereda independientemente según hitbox_active y hitbox_mask
const slotBoxes = new Array(7).fill(null);  // estado sticky por slot
for (const f of frames) {
    for (let s = 0; s < 7; s++) {
        if (defined & (1 << s)) {
            // Slot REDEFINIDO: nueva data del registro → sobrescribe el slot
            slotBoxes[s] = defBySlot[s];
            f._effective.push({...defBySlot[s], _inherited: false});
        } else if (active & (1 << s) && slotBoxes[s]) {
            // Slot HEREDADO: el runtime conserva el valor anterior
            f._effective.push({...slotBoxes[s], _inherited: true});
        }
    }
}
```

**Semántica de los campos del registro UNI:**
- `hitbox_mask` (byte +8): bitmask de slots con **datos nuevos** en este registro
- `hitbox_active` (byte +9): bitmask de slots **activos** en este frame (= `hitboxesActive` del runtime)

Ejemplo concreto (act 90 crouch A):
- Frame 196: define slots 1 y 2 (vulnerables) → `mask=0x06, active=0x06`
- Frame 197: define slot 0 (ataque) → `mask=0x01, active=0x07`
  → Slots 1 y 2 se heredan del frame 196 (active pero no definidos)
  → Slot 0 es nuevo (definido en este frame)
- Frame 198: sin definir → `mask=0x00, active=0x01`
  → Solo slot 0 activo (heredado del frame 197)

---

## 4. Colores por slot en el visor

**Archivo:** `src/editor_static/anims.html:100-102`

Se agregaron:
- `SLOT_COLORS[7]`: color primario por posición de slot
- `SLOT_LABELS[7]`: etiqueta corta (`atk`, `vul`, `throw`, `col`)
- `HB_COLORS` expandido con `collision`, `throw`, `unused`

La función `drawHB()` ahora usa el color del slot como primario, y muestra la etiqueta
combinada: `atk/0x23`, `vul/0x01`, `throw/0x5F`, `col/0x00`, etc.

---

## 5. Startup / Activos / Recovery en el timeline

**Archivo:** `src/editor_static/anims.html:187-224`

Se agregó análisis automático de fases basado en el slot 0 (attack):
- **startup**: frames antes del primer ataque activo
- **activos**: frames con caja de ataque definida (slot 0 no heredado)
- **gap**: pausas entre sets de frames activos (se muestran entre `[]`)
- **recovery**: frames después del último ataque activo

El timeline ahora colorea:
- `.stp` — gris (startup)
- `.hit` — rojo oscuro (frames activos)
- `.gap` — marrón (gaps entre activos)
- `.rec` — azul oscuro (recovery)

La info de fase se muestra en el panel `#frameinfo`:
```
startup: 4F · activos: 2,[1],1,[10],1F · recovery: 39F
```

---

## 6. Debug info mejorado por frame

**Archivo:** `src/editor_static/anims.html:317-337`

El panel `#frameinfo` ahora muestra para cada frame:

```
frame 5/22 · anim 203 · frame_id 265 · dur 2 ticks (~33 ms) · fase active
· flags 0x20 · facing → · slots mask=0x03 active=0x03 definidos={0,1}
· velocidad 708
—DEFINIDOS—
  [slot 0] attack 0x23 centro=(48,96) tam=64×32
  [slot 1] vulnerable 0x01 centro=(0,120) tam=24×48
—HEREDADOS—
  ⇢ [slot 6] collision 0x00 (heredado)

startup: 9F · activos: 2F · recovery: 18F
```

Campos nuevos:
- `mask=0xNN active=0xNN` — valores crudos de los bytes +8/+9 del registro
- `definidos={slots}` — qué slots traen datos nuevos este frame
- `heredados={slots}` — qué slots vienen del frame anterior
- `[slot N]` — prefijo en cada caja indicando su posición
- `⇢` — marcador visual de caja heredada
- `fase` — startup / active / gap / recovery
- Resumen startup/activos/recovery en ticks

---

## Problemas conocidos / Pendientes

1. **Alineación sprite↔cajas**: El sprite se dibuja con los pies en un origen fijo `(cv.width/2, cv.height-80)`.
   Falta incorporar el offset de posición del sprite (si existe en el tile descriptor o en
   la data del frame). El slot 6 (collision/pushbox) debería usarse como referencia de posición
   del personaje para alinear correctamente.

2. **Cajas de proyectil**: Los ataques tipo proyectil (`[4],6+C` act 189) definen cajas en
   entidades separadas (slots de proyectil en el team struct). Estas no están en los datos
   de frame del personaje y requerirían parsear los bloques `extra` del registro.

3. **Variantes de animación**: Muchos acts tienen versiones (neutral/left/right para jumps,
   normal/cancelled para command normals). Las diferencias entre variantes están en los
   frames que componen cada animación (duraciones, sprites, cajas). Para documentar esto
   sistemáticamente se necesitaría una herramienta de diff entre animaciones.
   **Actualización 2026-09-20:** disponible el diff offline por animID,
   `scripts/diff_uni_animations.py`; ver [uso y límites](offline-animation-diff.md).
   No resuelve todavía la relación entre variantes y sus actionIDs.

4. **Marcas de movimiento especial**: El campo `extra` en el registro (bloques tras los
   hitboxes) probablemente contiene flags de timing, spawns de proyectiles y triggers de
   efectos. Sin decodificar (ver `docs/architecture/formats/uni-animations.md` §2.3).

5. **Línea superior en throws**: Durante animaciones de throw (act 176, 192, 201) se
   observa una línea móvil en la parte superior. Podría ser un indicador de rango de
   agarre o un efecto visual. El slot 4 (throw) ahora se muestra en magenta para facilitar
   la identificación.

6. **Cálculo de daño**: La información de daño no está en los datos de animación. Debe
   estar en otra sección del UNI o en datos de balancing del ejecutable.

---

## Archivos modificados

| Archivo | Cambios |
|---------|---------|
| `src/pal_uni_parser.py` | BOXTYPES 256 entradas, `HitboxRect.slot`, `SLOT_TYPES`, `slot_type()`, `parse_animation_table` asigna slots |
| `src/uni_editor.py` | API incluye `slot` y `slot_type` en cada hitbox |
| `src/editor_static/anims.html` | Slot-based inheritance, colores por slot, fases startup/active/recovery, debug info expandido, CSS timeline |
