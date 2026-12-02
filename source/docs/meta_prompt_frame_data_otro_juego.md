# De KOF XI a otro juego: descripción del sistema y meta-prompt

Este documento tiene dos partes:

1. **Descripción abstracta** de lo que construimos para KOF XI (visor de
   animaciones + playground 2D), separando lo que es *esencial* del método de
   lo que es *accidental* (que tuvimos acceso directo a la ROM/memoria).
2. Un **meta-prompt** listo para copiar/pegar que define el mismo tipo de
   investigación para otro juego donde la evidencia primaria serán **fotos /
   capturas**, no extracción de datos.

---

## Parte 1 — Qué es realmente este sistema

### 1.1 La idea central: "el juego en SQL"

Todo el proyecto se reduce a una tesis: *el comportamiento observable de un
personaje de juego de pelea es una base de datos relacional*. Si logras poblar
ese esquema —da igual si los datos vienen de parsear un `.UNI` o de contar
frames en fotos— obtienes gratis el visor, el frame data y el simulador de
colisiones.

El esquema canónico (12 tablas en SQLite, normalizado) es:

```
Character (1) ──< Action (1) ──< ActionAnimation >── (1) Animation
                     │                                    │
                     └──< ActionCategory                  └──< Frame ──< Hitbox
Character (1) ──< Sprite (PNG blob)
Character (1) ──< MoveName   ← tabla CURADA a mano, el ETL no la toca
```

Con las entidades definidas así:

| Entidad | Qué es | Campos clave |
|---|---|---|
| **Character** | Un personaje jugable | id, nombre, blobs fuente |
| **Action** | Un "move" lógico (5A, QCF+P, idle…) | action_id, tipo, categorías, lista ordenada de animaciones |
| **Animation** | Secuencia reproducible de frames | anim_id, n_frames, total_ticks |
| **Frame** | Una pose con duración | seq, duración en **ticks**, sprite que muestra, máscara de cajas activas |
| **Hitbox** | Caja AABB anclada al origen del personaje | slot, tipo (attack/vulnerable/throw/collision/…), centro (x,y), half_w, half_h |
| **MoveName** | Capa humana curada sobre las acciones | nombre, notación de input, notas |

### 1.2 Decisiones de diseño que valen para cualquier juego

Estas son las decisiones que hicieron el sistema útil y que hay que replicar:

1. **Unidad de tiempo canónica: el tick** (1/60 s en KOF XI). Toda duración se
   guarda en ticks, nunca en milisegundos ni "frames de video". La conversión a
   ms es cosmética y ocurre solo en el frontend.
2. **Unidad espacial canónica** con factor de conversión explícito (en KOF XI:
   `world = raw × 2`, materializado en la vista `v_hitbox_world`). Las cajas se
   guardan en coordenadas *relativas al origen del personaje* (pivote en los
   pies), con el facing como signo aplicado en render, no en los datos.
3. **El frame data es DERIVADO, nunca ingresado a mano.** startup / active /
   recovery / total son vistas SQL (`v_frame_attack → v_frame_timing →
   v_action_framedata`): un frame es "activo" si tiene caja de ataque, startup
   es la suma de duraciones antes de la primera caja de ataque, recovery
   después de la última. Si corriges una caja, el frame data se corrige solo.
4. **Semántica de slots + herencia ("sticky boxes")**: el runtime de KOF XI
   tiene 7 slots de caja por personaje; un frame puede *definir* una caja en un
   slot o *heredar* la del frame anterior (máscaras `hitbox_mask` /
   `hitbox_active`). El visor distingue definidas (línea sólida) de heredadas
   (punteada). Muchos juegos tienen un mecanismo análogo; hay que descubrirlo o
   descartarlo explícitamente.
5. **Separación dato-extraído vs dato-curado**: `move_names` es la única tabla
   que se escribe a mano y el ETL jamás la pisa. Todo lo demás es 100 %
   regenerable desde la fuente (la DB ni siquiera se versiona en git).
6. **Colisión como función pura**: AABB attack-box vs hurt-box, separada de la
   carga de datos, para testearla herméticamente (`services/simulation.py`).

### 1.3 Aplicación A — Visor de animaciones (`anims.html`)

Una sola página (canvas 2D, sin frameworks) contra la API REST:

- **Sidebar** con dos pestañas: *Acciones* (moves lógicos, con nombre curado,
  input y frame data `S:x A:y R:z (T)`) y *Animaciones* (crudas, con
  `used_by` inverso). Filtro de texto.
- **Canvas** que dibuja: sprite del frame actual (pre-renderizado a PNG,
  servido por la API), cajas por slot con color por tipo, ejes origen/suelo,
  mirror, zoom.
- **Timeline** horizontal: un chip por frame, ancho proporcional a la
  duración, coloreado por fase (startup gris / activo rojo / gap ámbar /
  recovery azul). Click para saltar a un frame.
- **Panel de frame info** en monoespaciada: ids, duración en ticks y ms,
  flags, máscaras de slots, cajas definidas vs heredadas, y el frame data
  recalculado en cliente (`startup: 4F · activos: 2,[3],2F · recovery: 12F` —
  con gaps entre golpes multi-hit).
- Reproducción a velocidad 0.25×–2×, loop, navegación con teclado.

### 1.4 Aplicación B — Playground 2D (`playground.html`)

El "mundo": N entidades, cada una = (personaje, acción, frame actual,
posición X/Y, facing).

- **Arrastre 2D**: agarras al personaje por los pies; X = distancia, Y =
  altura (para simular saltos/anti-aéreos; línea punteada `↑N` cuando está
  elevado).
- **Selector de acción por entidad** (los ~500 moves), play global o
  individual, avance frame a frame, reset.
- **Colisión en vivo**: en cada repintado se cruzan las attack-box de cada
  entidad contra las hurt-box de las demás; el HUD muestra `● HIT ×N P1→P2` y
  las cajas conectadas se resaltan. Es la validación visual de que los datos
  son correctos: si elevas al atacante y el golpe deja de conectar donde
  esperas, las cajas están bien.
- Fondo de stage (PNG local), línea base y zoom ajustables.

### 1.5 Qué cambia cuando NO hay acceso a memoria/ROM

Lo único que muere es el **ETL** (la flecha `ROM → parser → DB`). Todo lo
demás —esquema, vistas, API, visor, playground— sobrevive intacto si se
reemplaza el extractor por un **protocolo de captura + digitalización**:

| Con ROM (KOF XI) | Con fotos (otro juego) |
|---|---|
| Parser de `.UNI` emite frames exactos | Conteo de frames con captura a 60 fps / frame-advance |
| Cajas leídas de la sección de hitboxes | Cajas **estimadas** trazándolas sobre las fotos, o leídas de un hitbox-viewer si existe |
| Sprites extraídos con paleta | Recortes de las fotos (o sprite rips de la comunidad) |
| Verdad exacta | Verdad con **incertidumbre** → el esquema gana columnas de procedencia y confianza |

La adición clave al esquema: **cada dato medido lleva procedencia**
(`source`: foto X / video Y / frame-advance / wiki / inferido) **y confianza**
(exacto / ±1 frame / estimado visual). Sin eso, seis meses después no sabes
qué números son sólidos.

---

## Parte 2 — El meta-prompt

Copia el bloque siguiente, rellena las `{{VARIABLES}}` de la sección 0 con lo
que sepas (deja `?` en lo que no), y dáselo a un LLM con capacidad de análisis
de imágenes y de generación de código. Está diseñado para que la primera
respuesta sea un *plan de investigación y un esquema*, no código a ciegas.

````markdown
# Prompt: sistema de frame data por observación para {{JUEGO}}

## Rol

Eres un ingeniero de ingeniería inversa *observacional* de juegos de pelea.
Vas a ayudarme a construir, para **{{JUEGO}}**, el mismo tipo de sistema que
ya construí para KOF XI: una base de datos relacional del comportamiento de
los personajes ("el juego en SQL"), un visor de animaciones web y un
playground 2D con colisión de cajas. La diferencia crítica: **no tengo acceso
a la ROM ni a la memoria**. Mi evidencia primaria serán fotos y capturas
({{TIPOS_DE_EVIDENCIA: p.ej. fotos de pantalla, video 60fps, frame-advance de
training mode, overlay de hitboxes del juego/emulador, wikis de la
comunidad}}).

## 0. Ficha del juego (relleno yo; pregunta lo que falte)

- Juego / plataforma / año: {{...}}
- ¿Corre a 60 fps? ¿El "frame" de la comunidad = 1/60 s?: {{...}}
- ¿2D sprites o 3D? ¿Las cajas son AABB 2D razonables?: {{...}}
- ¿Training mode con frame-advance / hitbox display / frame data display?: {{...}}
- ¿Emulable? ¿El emulador permite pausa+avance o grabación sin pérdida?: {{...}}
- ¿Existe frame data comunitario (wiki/Dustloop-like) para validar?: {{...}}
- Nº de personajes y tamaño de moveset típico: {{...}}
- Mi objetivo final: {{p.ej. balance mod, wiki, entrenamiento, curiosidad}}

## 1. Tu primera entrega: plan + esquema (NO código todavía)

1. **Auditoría de evidencia**: para cada tipo de evidencia que tengo, dime qué
   campos del modelo puede poblar y con qué precisión (exacto / ±1 frame /
   estimación visual). Señala el eslabón más débil.
2. **Esquema SQL** adaptado del canónico:
   `characters → actions → action_animations → animations → frames → hitboxes`
   más `move_names` (curada a mano, jamás sobreescrita por importadores).
   Añade obligatoriamente a cada tabla de *mediciones*:
   - `source_type` (photo | video | frame_advance | community | inferred)
   - `source_ref` (archivo/URL/timestamp)
   - `confidence` (exact | pm1 | estimate)
   Decide y documenta: unidad de tiempo canónica (ticks), unidad espacial
   canónica y su origen (propongo: pivote en los pies del personaje, X+ hacia
   donde mira; el facing se aplica en render, no en datos).
3. **Protocolo de captura**: un procedimiento paso a paso y repetible para
   convertir una sesión de fotos en filas de la DB. Debe incluir:
   - Setup fijo (posición de cámara/captura, personajes, stage neutro, zoom
     del juego fijo o medible con un objeto de referencia de tamaño conocido).
   - Convención de nombres de archivo que codifique personaje/move/frame
     (p.ej. `{{char}}_{{move}}_f{{n}}.jpg`).
   - Cómo contar duración de frames (frame-advance si existe; si no, video a
     60 fps y conteo; si solo fotos sueltas, qué se puede y qué NO se puede
     afirmar).
   - Cómo estimar cajas: si el juego/emulador tiene hitbox display, calcar;
     si no, protocolo de bracketing con spacing (el golpe conecta a distancia
     X, falla a distancia X+δ → el borde de la caja está entre medio) y cómo
     registrar ese intervalo.
   - Checklist por move (mínimo de evidencia antes de marcarlo "medido").
4. **Orden de ataque**: qué personaje/moves medir primero para validar el
   pipeline completo de punta a punta antes de escalar (en KOF XI: 1 personaje,
   3 moves, luego los 40).

## 2. Segunda entrega (cuando yo apruebe el plan): las herramientas

Genera, en este orden y como proyecto Python (FastAPI + SQLAlchemy + SQLite +
HTML/canvas sin frameworks, igual que mi versión de KOF XI):

1. **Esquema + vistas SQL** de frame data derivado (`v_frame_attack`,
   `v_frame_timing`, `v_action_framedata`): startup = suma de duraciones antes
   de la primera caja de ataque, active = suma de frames con caja de ataque
   (reportando gaps para multi-hits), recovery = después de la última. El
   frame data NUNCA se ingresa a mano.
2. **Herramienta de anotación** (esta reemplaza al ETL y es lo nuevo): página
   web donde cargo una foto, la calibro (marco el suelo y el pivote, fijo la
   escala con la referencia conocida), trazo cajas con el mouse etiquetando
   tipo (attack/vulnerable/throw/collision/…), asigno frame/duración, y se
   escribe a la DB con `source_ref` = la foto y `confidence` el que indique.
3. **Visor de animaciones**: sidebar acciones/animaciones con filtro y frame
   data `S/A/R`, canvas con la foto o recorte del frame + cajas superpuestas
   (sólida = medida, punteada = inferida/heredada), timeline coloreada por
   fase con ancho proporcional a duración, panel de detalle monoespaciado,
   playback 0.25×–2×. Las cajas `estimate` se dibujan con un halo de
   incertidumbre.
4. **Playground 2D**: N entidades arrastrables en X e Y (altura para
   aéreos/anti-aéreos), selector de move por entidad, colisión AABB en vivo
   attack-box vs hurt-box con HUD `● HIT P1→P2`, fondo de stage, línea base y
   zoom. La colisión debe ser una función pura con tests.
5. **Validación cruzada**: comando que compare mi frame data derivado contra
   el comunitario (si existe) y liste discrepancias con su `confidence`, para
   dirigir la siguiente sesión de fotos.

## 3. Reglas permanentes

- Ante ambigüedad de medición, registra el intervalo, no un número inventado.
- Nada de frame data manual: si un número parece mal, se corrige la caja o la
  duración medida, y las vistas lo propagan.
- La DB es desechable y regenerable desde las anotaciones + evidencia; las
  únicas tablas sagradas son las curadas a mano (`move_names`, anotaciones).
- Pregúntame antes de asumir mecánicas del motor (¿hay herencia de cajas
  entre frames? ¿proyectiles con entidad propia? ¿throws con reglas
  distintas?). En KOF XI la herencia por slots existía y era invisible hasta
  que la modelamos.
````

---

## Cómo usarlo

1. Rellena la **sección 0** con lo que sepas del juego nuevo; lo que no sepas
   déjalo en `?` — el prompt instruye al modelo a preguntarlo.
2. La primera iteración debe devolverte **plan + esquema + protocolo de
   captura**, no código. Revisa sobre todo el protocolo: es lo que vas a
   ejecutar tú con la cámara.
3. Cuando lleguen las primeras fotos, empieza por la **herramienta de
   anotación** (punto 2.2): es la pieza que no existe en la versión KOF XI y
   el cuello de botella de todo lo demás.
4. Valida el pipeline entero con 1 personaje × 3 moves antes de escalar.
