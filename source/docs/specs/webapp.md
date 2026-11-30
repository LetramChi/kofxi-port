# Especificación de la webapp de investigación

[Mapa general](README.md) · [Recursos/UNI](recursos-uni.md) · [Recetas](../../webapp/README.md)

Contrato formal en revisión: [research-webapp](../../openspec/changes/adopt-repository-specifications/specs/research-webapp/spec.md).

Evolución propuesta, no implementada: [atlas de combate](../../openspec/changes/build-kofxi-combat-atlas/proposal.md),
con [comparativa frente a MvC1](../reports/comparativa-atlas-mvc1-kofxi-2026-11-02.md).

## Producto y arquitectura existente

Visor y laboratorio para consultar personajes, animaciones, acciones, sprites,
cajas y evidencia de investigación. Incluye un playground geométrico; no es el
motor de combate ni el port de KOF XI.

```text
UNI/PAL locales → parser src/ → ETL → SQLite (data/kofxi.db)
                                      ├→ repositories → services → FastAPI
                                      └→ export_static → JSON + atlas + HTML
                                                         ↑
                      páginas HTML/JS ← ds.js (API o STATIC_MODE)
```

Python >=3.11, FastAPI, SQLAlchemy 2, Pydantic 2, Pillow y Uvicorn según
[pyproject.toml](../../webapp/pyproject.toml); pytest/httpx para desarrollo.
`config.py` agrega `src/` a `sys.path`: el parser no es un paquete independiente.
No se han observado autenticación, cuentas, tenants ni endpoints de edición
de recursos en los routers inspeccionados.

**Versiones discrepantes:** `kofxi_web.__version__` es `0.4.0` y alimenta la
API/export; `pyproject.toml` declara `0.1.0`. Esta documentación describe ambas
sin modificar packaging. No usar la antigua cifra `0.2.0` como versión servida.

## Modelo de datos

Fuente de columnas, claves y restricciones:
[models.py](../../webapp/kofxi_web/db/models.py). Hay 12 tablas:

| Tabla | Identidad y responsabilidad |
|---|---|
| `characters` | ID del personaje, nombre, índices ROM y blobs completos UNI/PAL |
| `uni_sections` | Clave personaje+sección, offset y tamaño |
| `animations` | Identidad interna y pareja única personaje+animID; offset, tamaño, frames y ticks |
| `frames` | Pareja única animación+secuencia; duración, flags, máscaras, offsets, sprite, extras y `attack_active` |
| `hitboxes` | Frame, slot, tipo, geometría cruda y `damage_record` opcional |
| `actions` | Pareja única personaje+actionID; Sec4, clase de contexto y parámetros de combate |
| `action_categories` | Acción+secuencia, categoría y etiqueta |
| `action_animations` | Acción+secuencia enlazada a animación |
| `sprites` | Pareja personaje+TD+paleta única; dimensiones y PNG BLOB |
| `move_names` | Personaje+acción; nombre/input/notas curados |
| `stages` | Nombre, baseline y PNG |
| `sim_scenarios` | Nombre, stage opcional, JSON de estado y fecha |

La existencia de `stages`/`sim_scenarios` no implica una API CRUD para ellos.
La DB contiene datos derivados, **pero también admite datos curados** en
`move_names`: borrarla no garantiza reconstruir estos últimos desde UNI.

El ETL conserva el UNI original y metadatos de extras. `db/session.py` contiene
adaptaciones aditivas del esquema; no hay que deducir un sistema general de
migraciones versionadas. [views.sql](../../webapp/kofxi_web/db/views.sql)
define `v_frame_attack`, `v_frame_timing`, `v_action_framedata` y
`v_hitbox_world`; el servicio de frame data consulta estas vistas.

`param_record` deriva de la caja de ataque; `sec17_record` conserva por separado
la aproximación por acción. `base_damage`/`hitstun` expuestos no equivalen a la
resolución completa de daño, escalado y stun de cualquier combate.

## Contrato HTTP actual

Fuentes: [routes.py](../../webapp/kofxi_web/api/routes.py),
[main.py](../../webapp/kofxi_web/api/main.py) y
[DTOs](../../webapp/kofxi_web/schemas/__init__.py). Los IDs de ruta son enteros.

| Método/ruta | Entrada / salida y errores explícitos |
|---|---|
| `GET /health` | `{"status":"ok"}`; no consulta ni certifica integridad de la DB |
| `GET /api/version` | `{"version":"0.4.0"}` en el código inspeccionado |
| `GET /api/characters` | Lista de IDs, nombres y recuentos de animaciones/acciones/sprites disponibles; no garantiza 40 si la DB es parcial |
| `GET /api/characters/{cid}/animations` | `anim_id`, `n_frames`, `total_ticks`, `used_by`; 404 de personaje |
| `GET /api/characters/{cid}/animations/{anim_id}/frames` | Secuencia, duración, flags, máscaras, offsets, extras y cajas; 404 de personaje/animación |
| `GET /api/characters/{cid}/actions` | Acción, tipo/slot/Sec4, animaciones, categorías, nombres, tiempos y parámetros; 404 de personaje |
| `GET /api/characters/{cid}/framedata` | `attacks_only` booleano, defecto `false`; tiempos derivados y nombres; 404 de personaje |
| `GET /api/characters/{cid}/research` | Mapa de investigación y `structure.section_inventory`; 404 de personaje |
| `GET /api/sprites/{cid}/{td}?pal=0` | PNG con caché pública de 86400 s; 404 si no existe |
| `POST /api/sim/hits` | Instancias y baseline → lista de pares de cajas solapadas y áreas |

Ejemplo del contrato de simulación (no ejecución en este corte):

```json
{"instances":[{"char_id":0,"anim_id":0,"frame_seq":0,"x":0,"facing":1},
              {"char_id":1,"anim_id":0,"frame_seq":0,"x":40,"facing":-1}],
 "baseline":672}
```

Los eventos incluyen índices `attacker`/`defender` de la lista, IDs de caja,
área y rectángulos. El DTO no admite altura `y` por instancia; el arrastre
vertical del frontend no amplía por sí solo este contrato backend. No se
observan validadores propios que restrinjan `facing` a ±1 ni guards de existencia
equivalentes a `_require_char` en `/sim/hits`; no prometer esos errores.

## Interfaces y export

| Interfaz | Contrato |
|---|---|
| `/` con FastAPI | Landing estática de `webapp/static/index.html` |
| `anims.html` | Selección de personaje/animación, sprites, cajas, frame data y extras |
| `playground.html` | Arrastre X/Y, reproducción y superposición geométrica de cajas |
| `research.html` | Parámetros conocidos/pendientes, filtros, estructura por sección y evidencia JSON |
| Export estático | `index.html` es una copia del visor de animaciones; no la landing de FastAPI |

[export_static.py](../../webapp/kofxi_web/etl/export_static.py) genera
`data/characters.json`, `data/{cid}/{actions,animations,frames,research}.json`,
atlas PNG/JSON por paleta y `version.json`. Inyecta `STATIC_MODE` y versión;
[ds.js](../../webapp/static/ds.js) selecciona la fuente de datos.
Los presupuestos del export son 19000 archivos y 24 MiB por archivo;
`wrangler.jsonc` configura el despliegue de assets. Exportar no publica:
la publicación es una operación aparte de Make/Wrangler.

## Requisitos y escenarios trazables

| ID | Escenario / resultado esperado del contrato | Fuente de comprobación |
|---|---|---|
| REQ-WEB-01 | Importar un UNI conserva su blob y relaciones consultables | `etl/extractors.py`, `tests/test_etl.py`, `tests/test_models.py` dentro de `webapp/` |
| REQ-WEB-02 | Pedir personaje/animación inexistente devuelve 404 en las rutas que lo validan | `api/routes.py`, `tests/test_api.py` |
| REQ-WEB-03 | Cajas efectivas y ticks alimentan tiempos derivados; no presentarlos como una triada runtime | `db/views.sql`, `services/frame_data.py`, `tests/test_frame_data.py` |
| REQ-WEB-04 | Cajas ofensivas/vulnerables solapadas producen eventos geométricos; separación no produce hit | `services/collision.py`, `services/simulation.py`, `tests/test_collision.py`, `tests/test_simulation.py` |
| REQ-WEB-05 | El export conserva los campos de frames/extras y produce JSON/atlas consumibles sin API | `etl/export_static.py`, `tests/test_export_static.py` |
| REQ-WEB-06 | La investigación muestra presencia, offsets, tamaño, hash y confianza; una ausencia no se oculta | `services/research.py`, `services/uni_structure.py`, `tests/test_api.py` |
| REQ-WEB-07 | La versión pública procede de `__version__`; el export añade identidad de build | `api/main.py`, `etl/export_static.py` |

Son contratos inspeccionados y pruebas localizadas, **no una ejecución nueva**.
Para verificar: desde `webapp/`, `python -m pytest`; para instalar, construir la
DB, servir o exportar, seguir su README. No ejecutar el ETL contra una base
curada como si fuera una comprobación de solo lectura.

## Límites y dirección

El playground no implementa daño, hitstop, física completa ni objetos de
proyectil. El backend selecciona tipos de caja ofensiva/vulnerable y calcula
AABB; no demuestra reglas de prioridad, invulnerabilidad o neutralización.
El mapa de conocimiento describe integración en la herramienta, no ignorancia
global del proyecto. Las mejoras deben partir de consumidores/evidencia y
mantener esa distinción, conforme al frente UNI del maestro.
