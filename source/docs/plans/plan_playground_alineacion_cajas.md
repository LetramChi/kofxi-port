# Revisión: desalineación sprites ↔ hitboxes en el Playground 2D

> **Estado: ✅ IMPLEMENTADO** (§4 completo + test de regresión + primer ítem
> del backlog §5: badge/filtro 🌀 de proyectiles y `projAttack` en las
> colisiones del playground). Vistas re-aplicadas a `data/kofxi.db`.

**Veredicto: no estás hablando weás.** El bug es real, está localizado, y es
barato de arreglar (~6 líneas de código + 2 tests). Las cajas del playground se
dibujan —y colisionan— al **doble de su tamaño real** en ambos ejes. Los
sprites están bien; lo que sobra es caja.

---

## 1. El síntoma y la causa en una línea

El proyecto arrastra la convención «world units = raw × 2» y la aplicó a
**todo**: centros y half-extents. La evidencia muestra que el ×2 aplica solo a
los **centros**; los half-extents del `.UNI` ya están en píxeles de sprite.

Convención empíricamente correcta (en px de sprite, que es el espacio en que
dibujan ambas páginas):

```
centro_px      = (x_center, y_center) × 2      ← ×2 SÍ
half_extent_px = (half_w, half_h)     × 1      ← ×2 NO
ancho_total_px = half_w × 2
```

## 2. Dónde está cada convención hoy (por eso el visor se ve bien y el playground no)

| Lugar | Centro | Tamaño total dibujado | ¿Correcto? |
|---|---|---|---|
| `anims.html` `drawHB()` (línea ~259) | `x_center*2*zoom` | `half_w*2*zoom` | ✅ referencia |
| `playground.html` `entityBoxes()` (línea ~184) | `x_center*2*z` | `hw*2` con `hw = half_w*2*z` → **`half_w*4*z`** | ❌ doble |
| `services/collision.py` `hitbox_to_world()` (línea 37) | `x_center*2` | `Rect(hw=half_w*2)` como half-extent → total `half_w*4` | ❌ doble |
| `db/views.sql` `v_hitbox_world` (línea 50) | `×2` ✓ | `world_hw = half_w*2` documentado como half-width world | ❌ engañoso |

El visor y el playground dibujan el sprite idéntico (`naturalWidth × zoom`) y
los centros idénticos; **solo difieren en el tamaño de caja, factor exacto 2**.
Como el playground además detecta HIT con esos mismos rects inflados
(`detectHits()` usa `entityBoxes()`), los golpes conectan a ~el doble de rango
del real. El endpoint `POST /api/sim/hits` (backend) tiene el mismo defecto,
aunque el playground actual no lo consume (colisiona en JS).

## 3. Evidencia empírica (verificado contra `data/kofxi.db`)

**a) La caja de cuerpo del idle de Ash calza exacto solo con la convención del
visor.** Sprite del idle: 80×112 px. Caja `vulnerable` slot 3:
centro=(0,23), half=(20,46).

| | Convención visor | Convención playground |
|---|---|---|
| Caja resultante | 40×92 px, base en el suelo (y: 0→92) | 80×184 px (y: **−46**→138) |
| Interpretación | cuerpo de pies a cuello, dentro del sprite de 112 px ✅ | caja del ancho del sprite entero que se hunde 46 px bajo tierra ❌ |

La caja slot 2 (cabeza): centro y=47→94 px, half=10 → franja 84–104 px de un
sprite de 112: la cabeza, exacto. Con el ×2 sería una caja de 40 px que
desborda el sprite.

**b) Estadística global sobre las 27 839 cajas `vulnerable` de la DB** — borde
inferior que queda >4 px bajo el suelo:

| Convención | Cajas bajo tierra | % |
|---|---|---|
| visor (`half×1`) | 423 | **1.5 %** (derribos/agarres, esperable) |
| playground (`half×2`) | 14 371 | **51.6 %** (físicamente absurdo) |

**c) Cajas de colisión (slot 6, el "push box" ≈ ancho del cuerpo):** promedio
37 px de ancho con la convención del visor (plausible para KOF) vs 74 px con
la del playground (más ancho que el sprite de 80 px).

**d) Nota sobre el Lua del emulador** (`lua/game/pcsx2/kof_xi/`): pasa
`width*2` a un `addBox()` que lo trata como half-extent — o sea, la misma
inflación ×2 que el playground. Puede que el struct de memoria del port PS2
use otras unidades que el `.UNI`, o que el overlay comunitario también dibuje
grande; da igual: la evidencia interna (DB + sprites propios) es
autoconsistente y decisiva. Queda como curiosidad, no bloquea nada.

## 4. Plan de implementación

Orden propuesto (cada paso deja los tests verdes):

1. **`playground.html` — `entityBoxes()`** (el fix que ves en pantalla):
   ```js
   // antes:  hw: h.half_w*2*z,  hh: h.half_h*2*z
   // después: hw: h.half_w*z,   hh: h.half_h*z
   ```
   Un solo cambio arregla dibujo **y** colisión JS, porque `detectHits()` y
   `draw()` comparten esos rects. Centros no se tocan.

2. **`services/collision.py` — `hitbox_to_world()`**:
   ```python
   # antes:  return Rect(cx, cy, half_w * 2, half_h * 2)
   # después: return Rect(cx, cy, half_w, half_h)
   ```
   Actualizar el docstring del módulo: «×2 = world» aplica a centros, no a
   half-extents.

3. **`db/views.sql` — `v_hitbox_world`**: `world_hw = half_w`,
   `world_hh = half_h` (o eliminar esas dos columnas si se prefiere; hoy nadie
   las consume salvo un test). Re-aplicar vistas es idempotente, la DB no se
   regenera.

4. **Tests que codifican la convención errónea**:
   - `tests/test_collision.py:40` — `assert r.hw == 12` (espera `half*2`) →
     `r.hw == 6`.
   - `tests/test_frame_data.py:41-43` — asume `world_hw = half_w*2` → ajustar.
   - `test_simulation.py` usa `Rect` sintéticos ya en world units: no cambia.
   - **Añadir un test nuevo** que fije la convención con datos reales de
     regresión: la caja de cuerpo del idle no puede quedar bajo el suelo ni
     exceder el alto del sprite (es exactamente el test que destapó esto).

5. **`anims.html`**: sin cambios (es la referencia). Opcional: extraer la
   constante de escala a un comentario común en ambas páginas para que no
   vuelva a divergir.

### Verificación

- `python -m pytest` (31+1 tests).
- Lado a lado: misma acción/frame en visor y playground con el mismo zoom →
  las cajas deben verse idénticas respecto al sprite.
- Sanity de gameplay en el playground: dos personajes en idle, pegados, un
  st.A debe conectar solo a rango de brazo; hoy conecta desde media pantalla
  exagerada. Elevar al atacante ~40 px debe hacer whiffear un golpe bajo.

### Costo estimado

Bajo: 2 líneas JS + 1 línea Python + 2 líneas SQL + 3 tests tocados/nuevos.
Sin migración de DB (los datos crudos están bien; el error era solo de
transformación).

## 5. Backlog aparte — mejoras del visor (NO parte de este fix)

Anotado porque lo mencionaste; cada una es una tarea independiente:

- **Proyectiles**: el esquema ya distingue `projAttack`/`projVuln`
  (`simulation.py` los incluye en `ATTACK_TYPES`/`HURT_TYPES`), pero el visor
  no los destaca ni el playground los simula como entidad separada (un
  proyectil vive en su propia posición, no anclado al personaje). Primer paso
  barato: filtro/badge «tiene projAttack» en la lista de acciones para
  inventariar qué moves spawnean proyectil.
- Onion skin (frame anterior fantasma) en el visor.
- Export de una acción a GIF/strip PNG con cajas.
- Comparador A/B de dos acciones lado a lado (para benchmarks de personajes).
- Sombrear el rango efectivo máximo de un move (unión de attack boxes de
  todos los frames activos).
