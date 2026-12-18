# Investigación Pendiente — KOF XI Atomiswave Modding

> Backlog temático, no hoja de ruta vigente. La fuente de verdad a seguir y
> actualizar es el [plan maestro](plan-maestro-decomp-port.md). Contrastar estos
> pendientes históricos con su estado y evidencia antes de reabrir trabajo.

> Documento que consolida lo que falta por descubrir sobre la estructura del juego,
> generado a partir del análisis de las capturas PS2 y el estado actual de las
> herramientas. Ver también `docs/research/runtime/animation-system-findings.md` para los
> hallazgos ya confirmados.

---

## 10. Latencia de input del port Dreamcast — pendiente

El usuario reporta bastante más input lag en el port de Dreamcast que en
Atomiswave directo. Antes de proponer parches, medir fin-a-fin en Dreamcast y AW
reales, con una cadena de display controlada; no usar recomp, JIT, traducción ni
emulación para la cifra de aceptación. Separar adquisición Maple, consumo por
el juego, actualización, render y presentación. Plan especializado:
[estudio de input lag Dreamcast](plan-input-lag-dreamcast.md).

---

## 1. Contador de Frames — Bug Corregido

**Problema resuelto:** El visor mostraba ~27,552 frames para Ash en lugar de los
156 reales. La causa era un bug en `pal_uni_parser.py` (línea `num_frames = s10.size // 4`)
que dividía el tamaño total de la Sección 10 entre 4, en lugar de leer la cantidad
real de entradas en la tabla de offsets.

**Fix aplicado:** La Sección 10 comienza con una tabla de offsets u32. El primer
valor de esta tabla es el offset al primer frame, que dividido entre 4 da el número
de entradas en la tabla. La corrección usa esta misma lógica que ya usaba
`parse_frame_table()`, haciéndolos consistentes.

---

## 2. Sistema de Animaciones — Información Faltante

### 2.1 Semántica de la Sección 3 (Secuencias de Animación)

La Sección 3 tiene **26 registros** con datos heterogéneos. Se puede ver que el
registro 12 (1,028 bytes) contiene lo que parece ser una tabla de lookup con offsets
a los demás registros, seguida de entradas de 20 bytes que podrían definir
parámetros de animación (velocidad, interpolación, repetición, etc.).

**Estructura tentativa del registro 12:**
```
+00     u16[]   Offsets dentro de Sección 3 (0x009A, 0x04B2, ...)
                Coinciden con los offsets de inicio de los demás registros.
+XX     [20B][] Entradas de datos de animación de 20 bytes:
                [0]  u8   state_type?
                [1]  u8   flags?
                [2]  u8   grid_w_hitbox?
                [3]  u8   grid_h_hitbox?
                [4]  u8   ?
                [5]  u8   ?
                ...
```

**Datos de los registros pequeños:** Los registros 0-11 (6-96 bytes) contienen
parámetros compactos que podrían codificar: resistencia a knockback, daño, velocidad,
ángulo de golpe, propiedades de guardia, etc.

**Pendiente:** Necesita correlación con el memory logger del PS2. Se sugiere agregar
al logger la lectura de `team+actionDataPtr` para rastrear qué tabla de datos se
activa por acción.

### 2.2 Sección 17 — Timing de Animación

La Sección 17 (2,656 bytes) contiene una estructura con:
- Offsets: `0x0008, 0x051E, 0x052C, 0x0A42, 0x0010, 0x0293` (6 entradas de u16)
- Seguido de muchos `0xFFFF` (terminadores) y bloques de ceros

**Hipótesis:** Esta sección puede contener tablas de timing por modo de juego o por
variante de animación (por ejemplo, tiempos de cancelación, ventanas de ataque).

**Pendiente:** Necesita análisis comparativo entre personajes para ver si los offsets
son relativos o absolutos, y qué datos están en cada bloque.

### 2.3 Sección 18 — Datos Extendidos (12,288 bytes)

La Sección 18 comienza con:
```
10 00 FF FF FF FF FF FF FF FF FF FF FF FF FF FF
0C 00 4C 0B 7C 0B FC 0B FE 23 F8 2B 2C 48 A0 F0
```

El patrón `FF FF FF FF...` (12 bytes de 0xFF) sugiere una tabla de índices nulos
o un terminador. Los valores que siguen (`4C 0B`, `7C 0B`...) podrían ser offsets
a sub-tablas. Esta sección **no ha sido analizada en profundidad**.

### 2.4 Mapeo Animation ID ↔ Action ID del PS2

El sistema de animaciones del PS2 usa un `actionID` numérico para seleccionar qué
animación reproducir. No se ha establecido aún el mapeo exacto:

```
¿Qué campo del UNI define qué animation ID es este?
¿La Sección 3, registro X, entrada Y define el link a action ID Z?
```

**Para descubrirlo:** En el memory logger, agregar la lectura de `animationID` o
`currentAnimation` del player struct, y observar qué valores cambian junto con
`actionID`.

---

## 3. Bytes Desconocidos del Frame Header

El header de 32 bytes de cada frame en la Sección 10 tiene varios bytes sin identificar:

```
Byte  Campo Actual        Hipótesis Pendiente
+03   unknown_03 (≈0x00)  Podría ser priority o interrupt level
+04   unknown_04 (≈0x07)  Posiblemente cancel_window_flags
+05   unknown_05 (≈0x00)  ?
+06   unknown_06 (≈0x00)  ?
+10   sprite_flags0       Relación con render layers o blend mode
+11   sprite_flags1       ?
+14   unknown_14          Posiblemente dimensión Y de collision push
+15   unknown_15 (≈0x00)  ?
+18   unknown_18          ?
+19   unknown_19          ?
```

**Byte 0 (duration):** El valor `duration` tiene casos extremos: frame 0 tiene
duración 50 (puede ser un frame especial de "setup" que no se anima). Hay que
verificar si el motor PS2 trata especialmente el primer frame de cada animación.

**Byte 2 (state_type = 128 = 0x80):** Este valor no está documentado en el mapeo
PS2. Los frames con `state_type=128` aparecen mezclados en animaciones complejas
(ej: Animación 9 del personaje 0000). **Hipótesis:** Podría ser un estado de
"proyectil" o "spawn de entidad". Necesita correlación con el logger PS2.

---

## 4. Sub-entradas de Frame (20 bytes)

El formato de los 16 bytes de `sprite_params` en cada sub-entrada de frame no está
completamente mapeado:

```
Offset  Tipo    Campo            Estado
+00     ?       x_offset?        ❌ Sin identificar
+02     ?       y_offset?        ❌ Sin identificar
+04     ?       scale/flip?      ❌ Sin identificar
+08     ?       blend/layer?     ❌ Sin identificar
+12     ?       priority?        ❌ Sin identificar
+16     u16 LE  td_index         ✅ Identificado (índice al TD)
+18     u8[2]   extra            ❌ Sin identificar
```

**Para descubrirlo:** Comparar dos frames que muestren el mismo sprite en posiciones
diferentes, y observar cuál de los 16 bytes cambia entre ellos.

---

## 5. Campo `visual_param` (Byte 0 del Hitbox)

El primer byte de cada definición de hitbox (anteriormente llamado `half_width`)
fue renombrado a `visual_param` porque **no** coincide con las dimensiones de
colisión del runtime PS2. Sin embargo, su función exacta es desconocida.

**Observaciones:**
- Valor constante `0x3F = 63` en estados idle para Ash
- No coincide con `collision_half_w` del runtime
- Podría controlar: radio de render, distancia de "proximidad" para trigger de efectos,
  rango de búsqueda de objetivo para IA, o simplemente un parámetro visual sin
  impacto en física

**Para descubrirlo:** Modificar el byte y observar el comportamiento en el emulador.
Buscar el campo en el struct PS2 del jugador, en el rango +0x314+N para cada slot
de hitbox.

---

## 6. Frame Timer — Campo No Encontrado

A pesar de capturar 1,546 frames del runtime PS2, **no se encontró un contador que
incremente por 1 cada frame** en las 6 regiones monitoreadas.

**Regiones monitoreadas:**
- `player+0x000h..+0x10Ch` (player_core_1)
- `player+0x10Ch..+0x18Ch` (anim_block_4, ≡ zona muerta, 0 cambios)
- `player+0x18Dh..+0x1C1h` (anim_block_5, ≡ Gap B2, NO incluido en capture)
- `player+0x1C2h..+0x2BAh` (anim_block_6)
- `team+0x000h..+0x13Fh` (team_core)
- `team+0x140h..+0x1FFh` (playerExtra)

**Candidato principal:** El **Gap B2** (`+0x18Dh..+0x1C1h`, 53 bytes) no fue
incluido en la captura v2. Este rango es el primer candidato para el frame timer.

**Sugerencia para capture v3:**
```lua
memlog.regions = {
    -- Reemplazar anim_block_4 (zona muerta) por Gap B2:
    {name="gap_b2", base=playerBase+0x18D, size=53},
    -- Mantener los demás bloques:
    {name="player_core_1", base=playerBase, size=0x10D},
    {name="anim_block_5",  base=playerBase+0x1C2, size=0xF9},
    {name="team_core",     base=teamBase,  size=0x140},
}
```

---

## 7. Buffer de Input — No Localizado

El `team_block` (`team+0x040h..+0x0BFh`) mostró solo 2 bytes cambiando en 1,546
frames, lo que indica que **no es** donde reside el buffer de input del juego.

**Hipótesis de ubicación:**
1. **playerExtra** (`team+0x150h`) — no capturado con suficiente detalle
2. **Array global de input** — separado del player/team struct, en zona fija de RAM
3. **Memoria mapeada del IOP** — el subsistema de input del Atomiswave puede estar
   en un espacio de memoria separado, no accesible desde el player struct

**Para localizarlo:** Usar un breakpoint de escritura en el emulador sobre la
dirección de RAM donde se escriben los botones presionados durante un match.

---

## 8. Secciones UNI 4, 5, 6, 7, 8, 9 — Sin Correlación PS2

Las secciones de datos de gameplay del UNI contienen:
- **Sección 4:** 213 definiciones de movimientos (comandos + parámetros)
- **Sección 5:** Tablas de inputs
- **Sección 6:** 13 entradas de datos extendidos de movimientos
- **Sección 7:** Tablas adicionales
- **Sección 8:** 9 conjuntos de parámetros de movimiento
- **Sección 9:** Datos de configuración adicional

Ninguna de estas secciones ha sido correlacionada con campos del runtime PS2.
**Para hacerlo:** Necesita leer con el memory logger los punteros `actionDataPtr`
y `moveDataPtr` del player struct durante la ejecución de movimientos específicos.

---

## 9. Próximos Pasos Recomendados (Prioridad)

| Prioridad | Tarea | Herramienta |
|-----------|-------|-------------|
| 🔴 Alta | Capture v3: agregar Gap B2 (+18Dh, 53 bytes) | memory logger Lua |
| 🔴 Alta | Identificar `visual_param` (byte 0 del hitbox) | Hex patch + emulador |
| 🟡 Media | Decode sub-entries de frame (16 bytes position data) | Análisis comparativo |
| 🟡 Media | Correlacionar Sección 3 con action IDs del PS2 | memory logger + análisis |
| 🟡 Media | Mapear `state_type=128` a categoría PS2 | memory logger |
| 🟢 Baja | Analizar Sección 18 (12KB, estructura desconocida) | Análisis estático |
| 🟢 Baja | Localizar buffer de input en RAM del PS2 | Breakpoint de escritura |

## Servicios nativos con el SDK de Atomiswave (2026-12-18)

Propuesto: [plan](plan-servicios-nativos-sdk.md). Reemplazar cartucho, monedas, respaldo y (si conviene) controles
por servicios nativos con el codigo del SDK. Paquetes S0 a S5. Pendiente de pasar a frente lateral.
