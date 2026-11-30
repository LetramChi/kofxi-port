# Plan de Refactor: Web App por Capas + "El juego en SQL"

> Estado actual: `src/uni_editor.py` es un monolito de ~1500 líneas sobre
> `http.server` (stdlib) con 20+ endpoints en un solo `do_GET`/`do_POST`,
> que **re-parsea el `.UNI` en cada request** y mantiene un `char_cache` en
> memoria. Funciona, pero no escala a "todos los ataques de todos los
> personajes" ni a simulaciones, y mezcla extracción de datos con la web.
>
> Este documento es el plan de refactor pedido. **No se implementa nada aún**:
> primero acordamos arquitectura, stack y esquema SQL.

> **Decisiones confirmadas (junio 2026):**
> - **Stack**: FastAPI + SQLAlchemy 2.0 + pydantic v2 + pytest (solo en `webapp/`;
>   `src/` queda stdlib-only).
> - **Fuente del ETL**: `fs_extracted/` (40 personajes completos).
> - **Sprites**: pre-horneados a PNG BLOB (prioridad: respuesta más rápida).
> - **Estado**: plan aprobado para revisión; la implementación arranca cuando
>   se dé luz verde a la Fase 0.

---

## 1. Objetivos

1. **Separar** la "extracción de datos" (ROM/UNI core, ya en `src/`) de la
   **aplicación web** (nueva carpeta), con capas limpias: dominio, persistencia
   (SQL), servicios, controladores (API) y vistas (frontend).
2. **Pre-computar todo a SQL**: un ETL parsea los 40 `.UNI` una vez y vuelca a
   SQLite *todas* las animaciones, frames, hitboxes, acciones y sprites. La web
   solo hace `SELECT` → respuestas en milisegundos (hoy re-parsea ~1.8 MB/req).
3. **"El juego en SQL"**: toda la lógica de frame data de ataques (startup /
   active / recovery, propiedades de cajas) expresada como **vistas SQL**, no
   como código imperativo disperso.
4. **Motor de colisión de cajas** puro y testeable, con **simulaciones** de
   interacciones (¿el golpe de A toca a B?) dentro de la suite de tests.
5. **Mundo 2D ("playground")**: posicionar con el mouse instancias de animación
   (los `act 103/104/105…`) sobre una **línea base** y un **PNG de stage** de
   fondo, ver hitboxes y colisiones en vivo.
6. **Guardar el `.UNI` en la DB** (como BLOB) para operar sobre él y versionar
   modificaciones sin depender de los archivos sueltos.
7. **Backend con tests** (unit + integración + simulación + paridad con runtime).

---

## 2. Decisiones tecnológicas

| Capa | Recomendado | Por qué | Alternativa "sin deps" |
|------|-------------|---------|------------------------|
| HTTP/API | **FastAPI + uvicorn** | routers por recurso, validación pydantic, OpenAPI/Swagger gratis, async | `http.server` (actual) |
| ORM / SQL | **SQLAlchemy 2.0 (modelos declarativos)** + vistas SQL crudas | modelos "increíblemente buenos" tipados; Core para queries finas | `sqlite3` stdlib + SQL a mano |
| DB | **SQLite** | embebida, archivo único, BLOBs nativos, perfecta para datos read-mostly pre-computados | (igual) |
| Validación/DTO | **pydantic v2** | (incluido con FastAPI) | dataclasses + json |
| Tests | **pytest** | fixtures, parametrize, cobertura | unittest stdlib |
| Imágenes | **Pillow** (ya se usa) | render de sprites a PNG | — |
| Frontend | **Vanilla JS + Canvas** (mantener) | el viewer v2 ya funciona; cero build-step | (igual) |

**Principio de aislamiento**: `src/` (extracción ROM/UNI) **se mantiene
stdlib-only** (no rompemos el pipeline de modding ni `make repack`). Las
dependencias nuevas viven **solo en la web app**. La web app *importa* `src/`
como librería de parsing, nunca al revés.

> ✅ **Confirmado**: FastAPI + SQLAlchemy. (Se descartó mantener todo stdlib.)

---

## 3. Estructura de carpetas propuesta

```
kofxi_aw_modding/
├── src/                       # SIN CAMBIOS de fondo — "extracción de datos"
│   ├── pal_uni_parser.py      #   (parsers, crypto, lz, g1rom…) = la lib core
│   ├── aw_crypto.py
│   └── …
│
├── webapp/                    # NUEVA — toda la app web, por capas
│   ├── pyproject.toml         # deps de la webapp (fastapi, sqlalchemy, pytest…)
│   ├── README.md
│   ├── kofxi_web/
│   │   ├── config.py          # settings: rutas, DB url, baseline, etc.
│   │   │
│   │   ├── domain/            # ENTIDADES de dominio puras (dataclasses)
│   │   │   ├── character.py   #   Character, Palette
│   │   │   ├── animation.py   #   Animation, Frame
│   │   │   ├── hitbox.py      #   Hitbox, BoxType, Rect (world coords)
│   │   │   └── action.py      #   Action, MoveScript, Category
│   │   │
│   │   ├── db/                # PERSISTENCIA (SQL)
│   │   │   ├── models.py      #   modelos SQLAlchemy (= tablas)
│   │   │   ├── session.py     #   engine + session factory
│   │   │   ├── schema.sql     #   DDL de referencia (documentado)
│   │   │   └── views.sql      #   VISTAS SQL = "el juego en SQL"
│   │   │
│   │   ├── etl/               # EXTRACCIÓN → DB (usa src/ como lib)
│   │   │   ├── build_db.py    #   CLI: parsea UNIs/PALs → SQLite  (offline)
│   │   │   ├── extractors.py  #   adapta pal_uni_parser → domain
│   │   │   └── sprite_baker.py#   pre-renderiza PNG de sprites → BLOB
│   │   │
│   │   ├── repositories/      # ACCESO A DATOS (queries, sin lógica de negocio)
│   │   │   ├── character_repo.py
│   │   │   ├── animation_repo.py
│   │   │   └── action_repo.py
│   │   │
│   │   ├── services/          # LÓGICA DE NEGOCIO (pura, testeable)
│   │   │   ├── frame_data.py  #   startup/active/recovery (lee vistas SQL)
│   │   │   ├── collision.py   #   motor AABB de cajas
│   │   │   └── simulation.py  #   mundo 2D: instancias + interacciones
│   │   │
│   │   ├── schemas/           # DTOs pydantic (contrato de la API)
│   │   │
│   │   ├── api/               # CONTROLADORES (FastAPI routers)
│   │   │   ├── characters.py
│   │   │   ├── animations.py
│   │   │   ├── sprites.py
│   │   │   ├── simulation.py
│   │   │   └── editor.py      #   edición de bytes/hitbox sobre el UNI
│   │   │
│   │   └── main.py            # app factory (monta routers + estáticos)
│   │
│   ├── static/                # VISTAS (frontend)
│   │   ├── anims.html         #   viewer v2 (migrado desde editor_static/)
│   │   ├── playground.html    #   NUEVO mundo 2D
│   │   ├── js/  css/
│   │   └── stages/            #   PNGs de fondo de stage
│   │
│   └── tests/
│       ├── conftest.py        #   DB de prueba en memoria + fixtures
│       ├── test_collision.py  #   AABB unit
│       ├── test_frame_data.py #   startup/active/recovery vs casos conocidos
│       ├── test_simulation.py #   escenarios de hit/no-hit
│       ├── test_etl.py        #   ETL puebla la DB correctamente
│       └── test_api.py        #   endpoints (TestClient)
│
├── data/
│   └── kofxi.db               # SQLite generado por el ETL (artefacto)
│
└── docs/
    └── plan_refactor_webapp.md  # este documento
```

`src/uni_editor.py` se mantiene **operativo como legacy** hasta que la nueva
app alcance paridad; entonces se deprecia (ver §11, Fase 6).

---

## 4. Las capas en detalle

### 4.1 Domain (dataclasses puras, sin SQL ni HTTP)
Espejo en código de lo verificado en `formato_UNI_animaciones.md`:
`Character`, `Animation(records=[Frame])`, `Frame`, `Hitbox`,
`Action(categories, anim_ids, sec4_entry, …)`. Reusan los dataclasses que ya
existen en `pal_uni_parser.py` (`Animation`, `AnimFrameRecord`, `HitboxRect`),
re-exportados sin acoplar la web a la firma del parser.

### 4.2 ETL (offline, corre una vez)
`build_db.py`:
1. Recorre `fs_extracted/` (o `rom_samples/`), empareja PAL+UNI.
2. Por personaje: parsea con `src/pal_uni_parser` → dominio.
3. Inserta `characters`, `animations`, `frames`, `hitboxes`, `actions`,
   `action_categories`, `action_animations`, `palettes`, `uni_sections`.
4. **Pre-renderiza** cada sprite (TileDescriptor) a PNG y lo guarda en
   `sprites.png_blob` (una vez por paleta-base; otras paletas on-the-fly).
5. Guarda el **`.UNI` completo como BLOB** en `characters.uni_blob`.
6. Idempotente y reproducible: `python -m kofxi_web.etl.build_db --src fs_extracted --db data/kofxi.db`.

### 4.3 Repositories (data access)
Funciones finas que devuelven dominio/DTOs a partir de la DB. Nada de lógica.
P.ej. `animation_repo.get_animation(char_id, anim_id)`,
`action_repo.list_actions(char_id)`.

### 4.4 Services (lógica)
- `frame_data.py`: lee las **vistas SQL** (§6) y arma el frame data de un move.
- `collision.py`: AABB puro (§7).
- `simulation.py`: estado del mundo 2D + detección de interacciones (§7-8).

### 4.5 API (controllers)
Routers FastAPI, uno por recurso. Cada endpoint: valida (pydantic) → llama
service/repo → devuelve DTO. Reemplaza el `if/elif` gigante actual.

### 4.6 Views (frontend)
`anims.html` migrado tal cual (ya funciona) + `playground.html` (§8). Sprites
servidos desde la DB: `GET /api/sprites/{char}/{td}?pal=0` → `image/png` desde
BLOB (o data-URL embebido para lotes).

---

## 5. Esquema SQL (DDL de referencia)

Diseño normalizado (3NF) pensado para consultas rápidas e índices claros.

```sql
-- Personajes (uno por char_index) + el UNI crudo embebido
CREATE TABLE characters (
    id            INTEGER PRIMARY KEY,         -- char_index (0x00..0x27)
    name          TEXT    NOT NULL,
    rom_pal_index INTEGER,
    rom_uni_index INTEGER,
    uni_size      INTEGER NOT NULL,
    uni_blob      BLOB    NOT NULL,            -- .UNI desencriptado COMPLETO
    pal_blob      BLOB,                        -- .PAL crudo
    num_palettes  INTEGER NOT NULL DEFAULT 0,
    built_at      TEXT    NOT NULL DEFAULT (datetime('now'))
);

-- Cache de las 22 secciones (offset/size) para inspección y edición
CREATE TABLE uni_sections (
    character_id INTEGER NOT NULL REFERENCES characters(id),
    section_id   INTEGER NOT NULL,             -- 1..22
    offset       INTEGER NOT NULL,
    size         INTEGER NOT NULL,
    PRIMARY KEY (character_id, section_id)
);

-- Animaciones (Sección 10: tabla[anim_id+1])
CREATE TABLE animations (
    id           INTEGER PRIMARY KEY,
    character_id INTEGER NOT NULL REFERENCES characters(id),
    anim_id      INTEGER NOT NULL,             -- 0..1023
    file_offset  INTEGER NOT NULL,
    size         INTEGER NOT NULL,
    n_frames     INTEGER NOT NULL,
    total_ticks  INTEGER NOT NULL,
    UNIQUE (character_id, anim_id)
);

-- Frames (registros de 20 bytes dentro de una animación)
CREATE TABLE frames (
    id            INTEGER PRIMARY KEY,
    animation_id  INTEGER NOT NULL REFERENCES animations(id),
    seq           INTEGER NOT NULL,            -- orden en la animación
    frame_id      INTEGER NOT NULL,            -- global, = índice de sprite (TD)
    duration      INTEGER NOT NULL,            -- ticks
    flags         INTEGER NOT NULL,
    is_last       INTEGER NOT NULL,            -- 0/1
    state         INTEGER NOT NULL,
    hitbox_mask   INTEGER NOT NULL,
    hitbox_active INTEGER NOT NULL,
    tile_ref      INTEGER NOT NULL,
    xflags        INTEGER NOT NULL,
    velocity      INTEGER,                     -- s16 si xflags&0x20, si no NULL
    sprite_td     INTEGER NOT NULL,            -- = frame_id (índice TD)
    extra_hex     TEXT,                        -- payload sin decodificar
    UNIQUE (animation_id, seq)
);
CREATE INDEX ix_frames_anim ON frames(animation_id, seq);

-- Hitboxes (0..N por frame, según hitbox_mask)
CREATE TABLE hitboxes (
    id           INTEGER PRIMARY KEY,
    frame_id_fk  INTEGER NOT NULL REFERENCES frames(id),
    slot         INTEGER NOT NULL,             -- orden dentro del registro
    box_id       INTEGER NOT NULL,
    box_type     TEXT    NOT NULL,             -- attack/vulnerable/projVuln/…
    x_center     INTEGER NOT NULL,             -- crudo (×2 = world)
    y_center     INTEGER NOT NULL,
    half_w       INTEGER NOT NULL,             -- crudo (×2 = world)
    half_h       INTEGER NOT NULL,
    visual_param INTEGER NOT NULL
);
CREATE INDEX ix_hitboxes_frame ON hitboxes(frame_id_fk);
CREATE INDEX ix_hitboxes_type  ON hitboxes(box_type);

-- Acciones (Sec5 dispatch + Sec4 entry + Sec19 categorías)
CREATE TABLE actions (
    id           INTEGER PRIMARY KEY,
    character_id INTEGER NOT NULL REFERENCES characters(id),
    action_id    INTEGER NOT NULL,
    type         INTEGER NOT NULL,             -- 0 nula / 1 normal / 2 sistema / 4
    slot         INTEGER NOT NULL,
    sec4_entry   INTEGER NOT NULL,
    UNIQUE (character_id, action_id)
);

CREATE TABLE action_categories (             -- Sec19, ordenadas por fase
    action_pk    INTEGER NOT NULL REFERENCES actions(id),
    seq          INTEGER NOT NULL,
    category     INTEGER NOT NULL,
    label        TEXT,
    PRIMARY KEY (action_pk, seq)
);

CREATE TABLE action_animations (             -- N:M acción → animación (Sec4 0xA001)
    action_pk    INTEGER NOT NULL REFERENCES actions(id),
    animation_id INTEGER NOT NULL REFERENCES animations(id),
    seq          INTEGER NOT NULL,
    PRIMARY KEY (action_pk, seq)
);

-- Sprites pre-renderizados (PNG en BLOB) — clave para la velocidad
CREATE TABLE sprites (
    id            INTEGER PRIMARY KEY,
    character_id  INTEGER NOT NULL REFERENCES characters(id),
    td_index      INTEGER NOT NULL,
    palette_index INTEGER NOT NULL DEFAULT 0,
    width         INTEGER NOT NULL,
    height        INTEGER NOT NULL,
    png_blob      BLOB    NOT NULL,
    UNIQUE (character_id, td_index, palette_index)
);

-- Nombres/inputs de moves: tabla CURADA, separada del ETL (no se sobreescribe)
CREATE TABLE move_names (
    character_id   INTEGER NOT NULL REFERENCES characters(id),
    action_id      INTEGER NOT NULL,
    name           TEXT,
    input_notation TEXT,                        -- "236236P", "j.B", …
    notes          TEXT,
    PRIMARY KEY (character_id, action_id)
);

-- Stages para el playground 2D
CREATE TABLE stages (
    id        INTEGER PRIMARY KEY,
    name      TEXT NOT NULL,
    baseline  INTEGER NOT NULL,                 -- y del suelo en el PNG
    png_blob  BLOB NOT NULL
);

-- Escenarios guardados del mundo 2D (instancias posicionadas)
CREATE TABLE sim_scenarios (
    id         INTEGER PRIMARY KEY,
    name       TEXT NOT NULL,
    stage_id   INTEGER REFERENCES stages(id),
    state_json TEXT NOT NULL,                   -- instancias: char/action/frame/x/y/facing
    created_at TEXT NOT NULL DEFAULT (datetime('now'))
);
```

**Sobre el `.UNI` en la DB**: se guarda como **BLOB**, *no* base64. SQLite
maneja BLOBs nativamente; base64 inflaría ~33 % sin beneficio. ~1.8 MB × 40 =
~72 MB de UNIs + sprites PNG; totalmente razonable para SQLite. Esto habilita
operar sobre el UNI (editor de bytes/hitbox) y, más adelante, una tabla de
`patches`/`mods` para versionar modificaciones y re-empaquetar al ROM.

---

## 6. "El juego en SQL": vistas de frame data

La lógica de ataques se expresa como **vistas**, no como bucles Python. Ejemplo
del cálculo clásico **startup / active / recovery** por animación:

```sql
-- ¿qué frames tienen una caja de ataque?
CREATE VIEW v_frame_attack AS
SELECT f.id, f.animation_id, f.seq, f.duration,
       MAX(CASE WHEN h.box_type = 'attack' THEN 1 ELSE 0 END) AS has_attack
FROM frames f
LEFT JOIN hitboxes h ON h.frame_id_fk = f.id
GROUP BY f.id;

-- startup/active/recovery/total por animación
CREATE VIEW v_frame_timing AS
WITH bounds AS (
  SELECT animation_id,
         SUM(duration)                                   AS total,
         SUM(CASE WHEN has_attack THEN duration END)     AS active,
         MIN(CASE WHEN has_attack THEN seq END)          AS first_atk_seq,
         MAX(CASE WHEN has_attack THEN seq END)          AS last_atk_seq
  FROM v_frame_attack GROUP BY animation_id
)
SELECT b.animation_id, b.total, COALESCE(b.active, 0) AS active,
  COALESCE((SELECT SUM(duration) FROM v_frame_attack fa
            WHERE fa.animation_id = b.animation_id
              AND fa.seq < b.first_atk_seq), 0) AS startup,
  COALESCE((SELECT SUM(duration) FROM v_frame_attack fa
            WHERE fa.animation_id = b.animation_id
              AND fa.seq > b.last_atk_seq), 0)  AS recovery
FROM bounds b;

-- Frame data a nivel de ACCIÓN (juntando sus animaciones)
CREATE VIEW v_action_framedata AS
SELECT a.character_id, a.action_id,
       SUM(t.startup)  AS startup,
       SUM(t.active)   AS active,
       SUM(t.recovery) AS recovery,
       SUM(t.total)    AS total
FROM actions a
JOIN action_animations aa ON aa.action_pk = a.id
JOIN v_frame_timing t      ON t.animation_id = aa.animation_id
GROUP BY a.id;

-- Hitboxes ya transformadas a "world units" (×2) para render/colisión
CREATE VIEW v_hitbox_world AS
SELECT h.*, x_center*2 AS world_cx, y_center*2 AS world_cy,
       half_w*2 AS world_hw, half_h*2 AS world_hh
FROM hitboxes h;
```

Así, "los frame data de todos los ataques de todos los personajes" salen de un
único `SELECT * FROM v_action_framedata`. Estas vistas se versionan en
`db/views.sql` y se testean contra casos conocidos (p.ej. el `⚔ Nt` que ya
calculamos en el viewer, y los runtime captures).

---

## 7. Motor de colisión + simulaciones (tests)

`services/collision.py` — AABB puro, sin estado, 100 % testeable:

```python
def to_world(hb, entity_x, baseline_y, facing):
    cx = entity_x + facing * hb.x_center * 2
    cy = baseline_y - hb.y_center * 2
    return Rect(cx, cy, hb.half_w * 2, hb.half_h * 2)   # centro + half-extents

def overlap(a: Rect, b: Rect) -> bool:
    return (abs(a.cx - b.cx) <= a.hw + b.hw and
            abs(a.cy - b.cy) <= a.hh + b.hh)
```

`services/simulation.py` — estado del mundo 2D:

```python
@dataclass
class Instance:
    char_id: int; action_id: int; frame_seq: int
    x: int; facing: int                      # baseline compartido por el stage

def detect_hits(world: list[Instance], db) -> list[HitEvent]:
    # para cada par (atacante, defensor): ¿alguna attack-box de A toca
    #  alguna hurt/vuln-box de B? → HitEvent(attacker, defender, boxes)
```

**Simulaciones en los tests** (`tests/test_simulation.py`):
- Escenario fijo: Ash `act 104 (j.B)` sobre Oswald `act 0 (idle)` a distancia
  X → en el frame activo debe haber `HitEvent`; a distancia X+grande → no.
- Parametrizado por (distancia, frame) → tabla de hit/no-hit esperado.
- Regresión: serializar resultados y comparar (golden file).
- Paridad: reusar `scripts/verify_full_chain.py` como test de que la DB
  reproduce los frames del runtime (142/142).

---

## 8. Mundo 2D ("playground")

`static/playground.html` (canvas) + `api/simulation.py`:

- **Fondo**: PNG de stage desde `stages` (o subido temporal); **línea base**
  (suelo) configurable = `baseline`.
- **Instancias arrastrables**: cada una es `(char, action/anim, x, facing)`.
  Se eligen de un panel (incluye los `act 103/104/105…`), se sueltan en el
  plano y se mueven con el mouse a lo largo de la línea base.
- **Playback** por instancia (reusa el motor del viewer v2: duración, sprites,
  hitboxes, facing/mirror ya resueltos).
- **Colisiones en vivo**: resaltar cuando una attack-box toca una hurt-box
  (cálculo client-side con datos pre-cargados; validado server-side por los
  mismos tests del §7).
- **Guardar/cargar** escenarios en `sim_scenarios`.

Flujo de datos: el playground pide **un solo bundle** por personaje
(`GET /api/characters/{id}/bundle` → todas sus animaciones+frames+hitboxes +
URLs de sprites), cacheado; el arrastre y la colisión son instantáneos.

---

## 9. Rendimiento (pre-cómputo)

- Hoy: cada request re-parsea ~1.8 MB de UNI + re-renderiza sprites.
- Meta: el ETL corre **una vez** (offline) → la web solo hace `SELECT`.
- Sprites pre-horneados en `sprites.png_blob` (paleta 0); otras paletas se
  generan on-demand y se cachean. Respuestas típicas < 5 ms.
- SQLite con índices (§5) y `PRAGMA` de solo-lectura/`mmap` en producción.

---

## 10. Plan de tests

| Archivo | Cubre |
|---------|-------|
| `test_collision.py` | `to_world`, `overlap` (casos límite, facing, tocar-borde) |
| `test_frame_data.py` | vistas SQL: startup/active/recovery vs casos conocidos |
| `test_etl.py` | el ETL puebla N personajes; conteos de anims/frames/hitboxes; UNI BLOB round-trips byte a byte |
| `test_simulation.py` | escenarios hit/no-hit parametrizados + golden files |
| `test_api.py` | endpoints con `TestClient` (status, contrato DTO) |
| `test_parity.py` | la DB reproduce los frames del framecap (reusa verify_full_chain) |

Fixture central: una DB SQLite **en memoria** poblada por el ETL con 2-3
personajes de `rom_samples/` → tests rápidos y herméticos.

---

## 11. Migración por fases (incremental, sin romper lo actual)

| Fase | Entregable | Riesgo |
|------|-----------|--------|
| **0** ✅ | Scaffold `webapp/` + `pyproject.toml` + esqueleto de capas | hecho |
| **1** ✅ | Esquema SQL (12 modelos SQLAlchemy) + vistas (`views.sql`) + `build_db.py` ETL → **`data/kofxi.db` poblada con 40 personajes** (20.688 anims, 133.731 frames, 49.066 hitboxes, 20.454 sprites, 149 MB) + **11 tests verdes** | hecho |
| **2** ✅ | `collision` (AABB) + `frame_data` (vistas SQL) + `simulation` (mundo 2D) services + tests | hecho |
| **3** ✅ | API FastAPI (characters/animations/frames/actions/framedata/**sprites BLOB**/**sim/hits**) + `test_api`. Verificada en vivo: 40 chars, sprite PNG desde BLOB, rango de golpe del j.B de Ash vía API. **30 tests verdes** | hecho |
| **4** ✅ | `anims.html` migrado a `webapp/static` sobre la API SQL (sprites desde BLOB, hitboxes por slot, frame data). Verificado en navegador | hecho |
| **6** ✅ | `playground.html` (mundo 2D): instancias **arrastrables en X e Y** (eje Y = altura sobre la línea base, para simular saltos/aéreos; línea punteada de altura y botón «al suelo»), playback, **colisión de cajas en vivo** (HIT P1→P2 con sprite/cajas desplazándose juntos en Y), stage PNG cargable. En el camino se corrigió un bug: el slot de hitbox debía derivarse del `hitbox_mask` (slot runtime real), no índice secuencial — con test que lo cubre | hecho |
| **7** | Editor (bytes/hitbox) sobre el UNI BLOB + tabla `patches`; deprecar `src/uni_editor.py` | medio |
| **8** | Export de frame data (JSON/CSV estilo dustloop) y, opcional, NGBC (mismo engine) | bajo |

Durante 0-6, `src/uni_editor.py` sigue corriendo intacto. Solo se deprecia en
Fase 7, cuando la nueva app tenga paridad probada.

---

## 12. Riesgos y mitigaciones

- **Doble fuente de verdad** (UNI vs DB): la DB es 100 % derivada; el ETL es
  reproducible y `test_etl` verifica el round-trip del BLOB → la verdad sigue
  siendo el `.UNI`.
- **Dependencias nuevas**: aisladas en `webapp/pyproject.toml`; `src/` intacto.
- **Tamaño de la DB** (~70-150 MB con sprites): aceptable; opción de separar
  sprites a una DB satélite si molesta en git (o `.gitignore` + regenerar).
- **Alcance grande**: por eso es incremental; cada fase deja algo funcionando.

---

## 13. Decisiones (resueltas)

1. **Stack** → ✅ FastAPI + SQLAlchemy.
2. **Fuente del ETL** → ✅ `fs_extracted/` (40 personajes). *Pre-requisito:*
   tener `fs_extracted/` poblado (`make unpack`) — ya verificado: 43 `.UNI`
   presentes (40 jugables + archivos de sistema).
3. **Sprites en la DB** → ✅ pre-hornear PNG a BLOB (paleta 0; otras on-demand
   cacheadas).
4. **Arranque** → ⏸ Solo el plan por ahora. La implementación (Fase 0: scaffold
   `webapp/` + `pyproject.toml` + esquema SQL + `build_db.py`) queda en espera de
   luz verde.

### Nota de arranque (cuando se apruebe la Fase 0)

`webapp/pyproject.toml` con: `fastapi`, `uvicorn[standard]`, `sqlalchemy>=2.0`,
`pydantic>=2`, `pillow`, `pytest`, `httpx` (TestClient). Primer comando del ETL:
`python -m kofxi_web.etl.build_db --src fs_extracted --db data/kofxi.db`.
