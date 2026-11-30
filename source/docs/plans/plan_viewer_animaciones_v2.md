# Plan: Viewer de Animaciones v2 y siguientes pasos

> Estado: el modelo de animación está verificado 142/142 contra runtime
> (`docs/architecture/formats/uni-animations.md`) y existe una página de revisión
> funcionando en `/anims`. Este documento explica cómo probarla y el plan
> de avance por fases si la validación visual no arroja errores.

## Cómo probar la interfaz

```bash
# Con los 3 personajes de muestra (Ash, Oswald, Shen Woo):
python src/uni_editor.py rom_samples

# Con los 40 personajes (requiere haber corrido `make unpack`):
python src/uni_editor.py fs_extracted
```

Luego abrir **http://127.0.0.1:8272/anims** en el navegador.

> La ruta `/` sigue sirviendo el editor clásico (sprites, hex editor, etc.).
> La página nueva `/anims` usa solo los endpoints v2.

### Controles

| Control | Función |
|---------|---------|
| Pestaña **Acciones** | Lista por actionID con etiqueta de categoría (idle, walk, special B…), entrada de Sec4 y animIDs que reproduce |
| Pestaña **Animaciones** | Las ~500 animaciones crudas de la Sección 10 |
| Click en ítem | Carga y muestra la animación (si la acción tiene varias fases, las concatena) |
| ▶ Play / Espacio | Reproducir respetando `duration` de cada frame (60 ticks/s) |
| ← / → o ⏮ ⏭ | Frame anterior / siguiente |
| Timeline | Click para saltar a un frame; borde rojo = frame con hitbox de ataque |
| Hitboxes | Overlay con colores: rojo=attack, azul=vulnerable, verde=projVuln, cian=guard |
| Origen/suelo | Cruz del origen del personaje (los pies) |
| Paleta / Zoom | Cambio de paleta del PAL y escala de render |

### Endpoints v2 (para scripts propios)

- `GET /api/v2/animations?char=0001` — lista de animaciones + acciones con
  su mapeo Sec5→Sec4→animIDs y categorías de Sec19.
- `GET /api/v2/anim_frames?char=0001&anim=85&pal=0` — frames de una
  animación: duración, flags, frame_id, sprite (PNG base64), hitboxes
  (semántica corregida), velocidad, extra hex.

## Qué validar (checklist de revisión visual)

1. **Idle/caminatas** (acts 0-2) de Ash/Oswald/Shen: ciclo fluido, sprites
   correctos, hitboxes azules estables sobre el cuerpo.
2. **Ataques normales** (acts ~8-49): el hitbox rojo debe aparecer SOLO en
   los frames activos y en la zona del golpe (puño/pie).
3. **Specials/supers** (acts 90+): fases encadenadas en orden correcto.
4. **Duraciones**: el playback a 1× debe verse a velocidad de juego.
5. Cambiar de personaje y paleta no debe romper nada.

Validación automática ya hecha: los **40 personajes jugables** parsean
limpio (~500 anims / ~3000-4200 frames cada uno); 2 UNIs de sistema sin
Sección 10 fallan de forma esperada.

## Limitaciones conocidas (no son bugs del modelo)

- **Anclaje del sprite aproximado**: se dibuja con los pies en el origen.
  El juego usa offsets por frame (`spriteOffsetX/Y` del runtime) cuya fuente
  en el archivo aún no se localiza (candidatos: Sec18 sub-tabla 1, Sec14/16).
  Por eso algunos sprites pueden verse 1-10 px desplazados respecto a
  las hitboxes.
- **~0.7% de frame_ids** exceden el número de TileDescriptors (efectos /
  proyectiles); esos frames se muestran sin sprite.
- **Registros compactos de 8 bytes** (frames solo-sprite, p. ej. flip) aún
  no se renderizan como frames (quedan en `extra`).

## Feedback de la 1ª prueba (usuario, junio 2026) y estado

| # | Observación del usuario | Estado |
|---|--------------------------|--------|
| 1 | Sprite miraba a la izquierda pero hitboxes a la derecha; pedir toggle "mirror" | ✅ **Hecho.** Sprite volteado por defecto para coincidir con las hitboxes (ambos miran a la derecha); toggle **Mirror** voltea sprite + cajas juntos. |
| 2 | Etiquetas de ataques poco informativas; querer nombres/inputs de cada move | ✅ **Parcial.** Tabla `ACTION_LABELS` con nombres conocidos (empezando por Ash: j.B, supers 236236P/K/E…). Se muestran en la lista + nº de "ticks activos" (⚔) que distingue variantes (small jump = 4t). La decodificación automática de inputs queda en Fase 5b. |
| 3 | Toggle visual de las hitboxes "heredadas" (sticky) | ✅ **Hecho.** Toggle **Heredadas**: en frames sin cajas propias dibuja las del frame anterior con línea **punteada** + símbolo ↺. |
| 4 | `duration N ticks` = el frame permanece más tiempo; querer algo gráfico | ✅ **Hecho.** Timeline con **ancho ∝ duración** y badge `Nt` por celda; frameinfo: "dur N ticks (~ms · permanece N frames de juego)". |

### Datos de moves aportados por el usuario (Ash, char 0x00)

Cargados en `ACTION_LABELS` — sirven de semilla; ampliar con más observación:

| act | Move | Nota |
|-----|------|------|
| 103 | j.B (up jump / salto neutral) | |
| 104 | j.B (jump / salto adelante) | |
| 105 | j.B (variante) | variación por confirmar |
| 129 | j.B (small jump) | **4 ticks activos** lo distingue del normal |
| 206 | Super 236236P (A/C) | |
| 207 | Super 236236K (B/D) | |
| 208 | Germinal 236236E | durante Sans-Culottes (otro super) |

> Observación clave del usuario: **el nº de frames activos distingue variantes**
> del mismo golpe (p.ej. small jump). Por eso ahora se muestra `⚔ Nt` por acción.

## Plan de avance por fases

### Fase 1 — Validación visual (AHORA)
Recorrer el checklist de arriba con 3-5 personajes. Si algo se ve mal,
anotar (char, act/anim, frame) — con eso se puede reproducir en script.

### Fase 2 — Posicionamiento exacto de sprites (investigación corta)
Localizar la fuente de `spriteOffsetX/Y` (+0x2A8/+0x2AA runtime):
correlacionar los valores del framecap por (char, frame_id) contra
Sec18 sub-tabla 1 (registros de 6 bytes, ej. `2C 5A A0 E6 00 00`) y
Sec14/16. Con esto el render queda pixel-perfect.
*Herramienta:* extender `scripts/extract_runtime_maps.py` para volcar
(frame_id → spriteOffsetX/Y) y hacer hunt como con la tabla de Sec5.

### Fase 3 — Integración al editor principal
- Reemplazar en `app.js` las pestañas "Animations"/"Runtime Anims"/"Frames"
  (modelo viejo, refutado) por la vista v2.
- Borrar/deprecar endpoints viejos (`/api/animations`, `/api/frames`,
  `/api/runtime_animations`) y `group_frames_into_animations`.
- Mover el HTML de `/anims` a la pestaña principal.

### Fase 4 — Registros compactos y multi-sprite
Decodificar formalmente los registros de 8 bytes (tile|0x400 + frame_id)
y renderizarlos como frames (incluye variantes flip). Investigar frames
con múltiples sprites (proyectiles en pantalla).

### Fase 5 — Datos de combate (el objetivo del estudio de ataques)
- Calcular por acción: **startup / active / recovery** (sumando duraciones
  hasta/durante/después de frames con hitbox tipo attack) y mostrarlo en
  la lista de acciones.
- Correlacionar Sec8 ("move parameters") con daño/stun por acción.
- Export JSON/CSV de frame data por personaje (estilo dustloop).

### Fase 6 — Export y herramientas
- Export GIF/APNG de una animación, spritesheet por animación.
- Diff de hitboxes entre personajes / entre versiones modificadas
  (el editor ya soporta editar bytes: ahora se puede editar un hitbox
  de un frame específico de una animación concreta).

### Fase 7 — Extensión a NGBC
NGBC usa el mismo engine/formato UNI (ver `comparacion_formatos_aw.md`):
correr el parser batch sobre `work_ngbc/fs_extracted` y habilitar el
viewer para ese juego.

### Pendientes de formato (paralelo, baja prioridad)
- Semántica de `+12` ("tile_ref" — NO es TD), `+14`, byte `state`, flags2/3.
- Sec18 sub-tablas 1-5 y contenido de los cues (¿SFX/voz?).
- Secciones 1, 3, 17.
- Sentido del signo de la velocidad de movimiento vs facing.
