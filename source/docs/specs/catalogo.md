# Catálogo del repositorio y de sus fuentes

[Mapa general](README.md). Corte: 2026-11-02. Este catálogo cubre las familias
del árbol versionado; los contratos por función, campo o experimento permanecen
en sus fuentes enlazadas. Un directorio de experimentos no es un producto nuevo.

## Árbol por responsabilidad

| Ruta | Corriente / contenido | Entrada documental o contrato |
|---|---|---|
| [openspec/](../../openspec/README.md) | Contratos formales y flujo de cambios `spec-driven` | Adopción inicial en revisión; cinco capacidades y 32 requisitos |
| [src/](../../src/) | Recursos: CLI, cifrado, filesystem, parsers, editores y visores propios | [Recursos/UNI](recursos-uni.md), README raíz |
| [src/editor_static/](../../src/editor_static/) | Frontend del editor UNI | `src/uni_editor.py`; distinto de FastAPI |
| [src/static/](../../src/static/) | Frontend del visor original | `src/sprite_viewer.py` |
| [webapp/](../../webapp/) | ETL, SQLite, API, servicios y frontend de investigación | [Webapp](webapp.md) |
| [decomp/kofxi/](../../decomp/kofxi/) | C mantenido del ejecutable y tests host | [Decompilación propia](decompilacion-propia.md) |
| [decomp/bios/](../../decomp/bios/) | C/ASM, headers y fixtures de arranque BIOS | [Documentación BIOS](../decomp/bios/README.md) |
| [decomp/hal/](../../decomp/hal/) | Memoria/MMIO/estado SH-4 y backends stub/host/SDL2 | README de HAL y especificación propia |
| [recomp/](../../recomp/) | Integración runtime, parches, dispositivos, escenarios y comparadores | [DreamRecomp](dream-recomp.md) |
| [third_party/](../../third_party/) | Submódulo externo fijado de DreamRecomp | `.gitmodules`, no confundir con código propio |
| [scripts/](../../scripts/) | Investigación, captura, análisis, pruebas y automatización | [Índice de recetas](../../scripts/README.md), clasificación inferior |
| [tools/flycast/](../../tools/flycast/) | Parches/herramientas para la referencia y captura Flycast | [README](../../tools/flycast/README.md) |
| [dcdis-0.4a/](../../dcdis-0.4a/) | Desensamblador auxiliar existente | [README original](../../dcdis-0.4a/README); no fuente exclusiva de límites de función |
| [lua/](../../lua/) | Instrumentación y visores/capturas, incluida investigación PS2 | [Guía de captura](../guides/runtime-capture-inputs.md) y planes runtime |
| [rom_samples/](../../rom_samples/) | Muestras locales del frente de recursos | Identificar qué muestra usa cada prueba; no asumir corpus completo |
| [tests/](../../tests/) | Regresiones de formatos, inventario A029, composición e identidad de replay | Fuentes de pruebas; no sustituye `webapp/tests`, `scripts/test_*` ni CTest |
| [Makefile](../../Makefile) | Orquestación ROM, web/export y recompilación | `make help`, `make recomp-help`; algunos targets escriben o limpian |
| [wrangler.jsonc](../../wrangler.jsonc) | Publicación del export estático | [Plan de export](../plans/plan_visor_estatico_cloudflare.md) |
| `JUGAR-*.cmd`, `iniciar-investigacion.cmd` | Entradas operativas Windows | Runtime/launchers existentes, no rutas de desarrollo separadas |
| [WATCHDOG.md](../../WATCHDOG.md) | Operación/seguimiento de pruebas | Leer como procedimiento específico y contrastar estado con maestro |
| `faq_kofxi_ps2.txt`, `kofxi_ash_faq.txt` | Material auxiliar de investigación | No reemplaza contratos AW ni evidencia medida |
| [docs/archive/](../archive/README.md) | Cortes antiguos, handoff y prompt UNI histórico | Apartados de planes vigentes; evidencia conservada |
| [scripts/experiments/archive/](../../scripts/experiments/archive/README.md) | Copia histórica `uni_editor.py.bak` | No es la implementación canónica del editor |
| `.claude/`, `.omp/`, `.qwen/`, `AGENTS.md` | Configuración/instrucciones de trabajo | No forman parte del juego ni de la web |

`roms/`, `decrypted/`, `fs_extracted/`, `data/`, `dist/`, `build/`, `artifacts/`,
exports Ghidra y saves pueden ser externos, ignorados o no estar presentes.
No prometer reproducción completa a partir de Git sin los recursos requeridos.

## Código de recursos: inventario funcional

| Familia | Archivos de `src/` |
|---|---|
| Entrada y pipeline | `main.py`, `unpack.py` |
| Juego/cifrado | `aw_crypto.py`, `kofxi_tool.py`, `kofnw_tool.py`, `ngbc_tool.py` |
| Filesystem | `g1rom_fs.py` |
| UNI/PAL | `pal_uni_parser.py`, `uni_sec2_routes.py`, `uni_editor.py`, `sprite_viewer.py` |
| Compresión/textos/ejecutable | `lz_tool.py`, `mes_tool.py`, `exe_editor.py` |
| Contenedores adicionales | `kofxi_formats.py` |
| NeoWave/gráficos/audio | `pvr_tool.py`, `grc_tool.py`, `aica_tool.py`, `kofnw_msg_tool.py` |
| UI y dependencias | `editor_static/`, `static/`, `requirements.txt` |

## Investigación: cómo encontrar cada cosa

| Familia | Ubicación / significado |
|---|---|
| Formatos estables | [docs/architecture/formats/](../architecture/formats/): G1ROM, cifrado/comparación AW, LZSS/LZ-PVP, PAL, UNI y animaciones |
| Ejecutable | [docs/architecture/executable/](../architecture/executable/): análisis, boot y desensamblado |
| Memoria runtime | [docs/architecture/runtime/](../architecture/runtime/): player, globals y UNI RAM; conservar la distinción AW/PS2 |
| Animaciones/estructura | [docs/research/animation/](../research/animation/): corpus, secciones, rutas, sprites, extras y correcciones de segmentación |
| Runtime | [docs/research/runtime/](../research/runtime/): contratos y replays A029, Sec10, combate, capturas, CPU, rendimiento y evidencia JSON/NDJSON |
| Mapas por UNI | [docs/research/uni-mapped/README.md](../research/uni-mapped/README.md): sidecars de procedencia y clasificación por archivo |
| Gráficos e imágenes | [research/sprites/](../research/sprites/), [research/images/](../research/images/): estudios visuales y soportes de evidencia |
| ROM y otros juegos | [research/rom/](../research/rom/), [research/kofnw/](../research/kofnw/): extracción y formatos específicos |
| Estudios transversales | [research/](../research/): spike DreamRecomp, PS2, gráficos, audio y decisiones fechadas |
| Análisis por función | [docs/decomp/kofxi/](../decomp/kofxi/), [docs/decomp/bios/](../decomp/bios/): módulos, trackers, símbolos y tipos |
| Operación runtime | [docs/recomp/](../recomp/), [docs/guides/](../guides/): escenarios offline, uso y captura |
| Resultados consolidados | [docs/reports/](../reports/): cortes e informes, no otra hoja de ruta |

En el corte base hay 1023 archivos versionados bajo `docs/research/`, de los
cuales 817 están en `runtime/`; incluyen datos e imágenes, no solo Markdown.
Por eso el estado debe leerse desde las especificaciones/maestro, y los detalles
desde el informe de la familia concreta, no en orden alfabético de todos los logs.

### Secciones UNI y familias de scripts

Los siguientes nombres son familias existentes en `scripts/`; los sufijos
numerados suelen ser experimentos sucesivos, no versiones activas de un producto.

| Tema | Puntos de búsqueda / controles |
|---|---|
| Corpus y secciones | `audit_uni_structure`, `audit_sec1_*`, `audit_sec2_corpus`, `audit_sec3_*`, `audit_sec4_*`, `audit_sec5_sec19`, `audit_sec17`, `audit_sec18*`, `audit_sec20` |
| Scripts y rutas | `disassemble_uni_scripts`, `map_uni_consumers`, `map_uni_auxiliary_routes`, `audit_runtime_action_sec4`, `uni_sec2_routes` en `src/` |
| Frames/extras/cajas | `resegment_sec10`, `analyze_sec10*`, `report_sec10_hitbox_lineage`, `inventory_uni_extras`, `describe_*`, `report_extra_*`, `audit_box_id_mask` |
| Sprites | `scripts/sprites/`, `audit_sprite_references`, `audit_sosp_headers`, `test_ash_sprite_render` |
| Mecánicas | `map_actionids_ash*`, `map_cancels_ash*`, `map_*shift*`, `map_throws*`, `measure_*`, `probe_*`, `run_frame_data_triad` |
| Captura y comparación | `capture_*`, `run_recomp_*`, `analyze_recomp_*`, `compare_*`, `verify_*`, `trace_*`, `study_*` |
| Recursos/audio | `kofxi_resource_tool`, `inventory_audio_resources`, `audit_resource_roundtrips`, `report_lz_*`, `report_dmx` |
| Ghidra/inventarios | `scripts/ghidra/`, `scripts/kofxi/`, `scripts/bios/`; aplicar sus contratos de export y manifiesto |
| PS2 y experimentos | `scripts/ps2/`, `scripts/experiments/`, Lua; segunda fuente o exploración, no aceptación AW automática |
| Pruebas Python | `scripts/test_*.py` acompañan analizadores; `tests/` y `webapp/tests/` tienen suites distintas |

El README de scripts conserva una clasificación objetivo (`analysis/`, `capture/`,
etc.) que no describe una migración ya completada: muchos scripts siguen en raíz.

## Planes: función documental de cada uno

Los planes activos/especializados están en [docs/plans/](../plans/); los cortes
históricos explícitos se trasladaron a [docs/archive/](../archive/README.md).
Esta tabla no cambia sus prioridades.

| Documento/familia | Uso actual |
|---|---|
| `plan-maestro-decomp-port.md` | Única hoja de ruta global del port y aceptación |
| `plan-cpu-fidelidad-fullspeed-windows.md` | Contratos de CPU, referencia y rendimiento |
| `plan-validacion-original-y-recuperacion.md`, `decisiones-validacion-original.md` | Validación y decisiones revisables |
| `plan-uni-secciones-abiertas.md`, `plan-uni-decomp-semantic.md` | Detalle de consumidores/formato y recuperación semántica |
| `plan_dream_recomp.md` | Diseño/spike y fases históricas de integración |
| `plan_port_multiplataforma.md`, `plan-eje-c-graficos.md` | Decisiones de plataforma/servicios; no viabilidad ya aceptada |
| `plan-port-ps2-uni.md` | Segunda fuente y alcance separado de contenido PS2 |
| `plan-decompilacion-main-loop-attract-arcade.md` | Investigación de flujo principal |
| `plan_refactor_webapp.md` | Diseño por capas; contrastar fases con implementación actual |
| `plan_viewer_animaciones_v2.md`, `plan_playground_alineacion_cajas.md` | Diseño/estudios específicos de UI y alineación |
| `plan_visor_estatico_cloudflare.md` | Export y despliegue estático |
| `plan_debugging_runtime.md`, `plan_runtime_capture.md`, `plan_estudio_flycast.md` | Procedimientos y estudios de captura/referencia |
| `plan_flag_lider_runtime.md` | Investigación de líder y estado runtime |
| `plan_experimentos_lzss_recursos.md`, `plan_ghidra_lzss.md` | Recursos/compresión y experimentos |
| `plan-continuacion-recomp-decomp-uni.md`, `backlog.md` | Contexto previo; contrastar cualquier pendiente con el maestro |
| `docs/archive/estado-plan-2026-10-10.*`, `docs/archive/plan-maestro-decomp-port-historico-2026-10-23.md` | Cortes históricos preservados fuera de planes activos |

## Documentos que requieren lectura con contexto

- `architecture/formats/uni.md` conserva modelos refutados: usar sus avisos,
  el contrato actual y `uni-animations.md`, no copiar sus antiguas tablas Sec10.
- `archive/COMO_RETOMAR.md`, `archive/prompt_uni.md` y los `progress.md` preservan sesiones y métodos;
  no son el próximo lote vigente.
- `plan_dream_recomp.md` contiene porcentajes/estimaciones del spike; usar el
  manifiesto y el maestro para el corte actual.
- Un nombre como `INFORME_FINAL` se refiere al dominio de ese informe, no a la
  terminación de todas las corrientes del repositorio.
- Los informes fechados y artefactos no se reescriben para aparentar una nueva
  validación. Correcciones actuales se documentan con evidencia y enlaces.
