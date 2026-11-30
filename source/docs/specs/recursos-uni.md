# Especificación del frente de recursos y UNI

[Mapa general](README.md) · [Webapp consumidora](webapp.md)

Contratos formales en revisión: [recursos ROM](../../openspec/changes/adopt-repository-specifications/specs/rom-resources/spec.md)
y [formato UNI](../../openspec/changes/adopt-repository-specifications/specs/uni-format/spec.md).

## Alcance y flujo

Usuarios: quien modifica recursos, quien investiga formatos y quien contrasta
datos con el ejecutable. La entrada son ROMs locales o recursos ya extraídos;
las salidas son recursos editables, ROMs reempaquetadas, imágenes, mapas y evidencia.
KOF XI es el foco; las herramientas también contienen soporte para NeoWave y NGBC.

```text
src/main.py / src/unpack.py
  → configuración por juego + aw_crypto.py
  → decrypted/*.dec → g1rom_fs.py → fs_extracted/ + manifiesto
  → parsers/editores → repack → encrypt → ZIP

UNI + PAL → pal_uni_parser.py → sprites / animaciones / cajas / extras
  ├→ uni_editor.py y sprite_viewer.py (servidores propios)
  ├→ scripts de auditoría y sidecars de investigación
  └→ webapp/etl → SQLite → consultas y visor
```

Los servidores antiguos de `src/` y la aplicación FastAPI de `webapp/` son
entradas distintas. No asumir que comparten rutas HTTP ni que el visor SQL
incluye la escritura de UNI del editor.

## Herramientas y contratos

| ID | Capacidad y escenario observable | Implementación / control existente |
|---|---|---|
| REQ-UNI-01 | Descifrar/cifrar una ROM con su clave y dirección; un round-trip sin modificación debe conservar los bytes | [aw_crypto.py](../../src/aw_crypto.py), [CLI](../../src/main.py), `cmd_test`; claves KOF XI `D3`, NeoWave `99`, NGBC `A0` |
| REQ-UNI-02 | Extraer el filesystem manteniendo identidad/orden de entradas y reempaquetar respetando alineaciones, huecos y manifiesto | [g1rom_fs.py](../../src/g1rom_fs.py), [unpack.py](../../src/unpack.py), [formato G1ROM](../architecture/formats/g1rom-filesystem.md), [roundtrip_test.py](../../scripts/roundtrip_test.py) |
| REQ-UNI-03 | Leer el directorio UNI con IDs, offsets y tamaños; una sección ausente no se inventa | [parser](../../src/pal_uni_parser.py), [audit_uni_structure.py](../../scripts/audit_uni_structure.py), [test_audit_uni_structure.py](../../scripts/test_audit_uni_structure.py) |
| REQ-UNI-04 | Decodificar animaciones conservando duración, slots, flags, offsets y bytes extra; no aplicar el antiguo header fijo de 32 bytes | [test_pal_uni_parser_sec10.py](../../scripts/test_pal_uni_parser_sec10.py), [segmentación corregida](../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md) |
| REQ-UNI-05 | Relacionar acción→script→animación y rutas auxiliares con procedencia; una coincidencia de opcode no demuestra ejecución | [audit_sec5_sec19.py](../../scripts/audit_sec5_sec19.py), [map_uni_auxiliary_routes.py](../../scripts/map_uni_auxiliary_routes.py), [uni_sec2_routes.py](../../src/uni_sec2_routes.py) |
| REQ-UNI-06 | Renderizar sprites con su paleta y geometría; conservar la distinción entre máscara de cajas definidas y activas | [PAL](../architecture/formats/pal.md), [parser](../../src/pal_uni_parser.py), [linaje de cajas](../../scripts/report_sec10_hitbox_lineage.py), [test_ash_sprite_render.py](../../scripts/test_ash_sprite_render.py) |
| REQ-UNI-07 | Editar recursos mediante sus herramientas específicas y comprobar el resultado por round-trip/formato; editar un recurso no acepta su comportamiento runtime | [uni_editor.py](../../src/uni_editor.py), [mes_tool.py](../../src/mes_tool.py), [exe_editor.py](../../src/exe_editor.py), [guía del ejecutable](../guides/exe-editor.md) |
| REQ-UNI-08 | Conservar payloads y campos aún desconocidos al estudiar otros contenedores | [kofxi_formats.py](../../src/kofxi_formats.py), [resource tool](../../scripts/kofxi_resource_tool.py), [test_resource_formats.py](../../tests/test_resource_formats.py), [audit_resource_roundtrips.py](../../scripts/audit_resource_roundtrips.py) |

Implementación y controles localizados por inspección; no se ha ejecutado aquí
un round-trip de ROM ni una reconstrucción del corpus.

## UNI: modelo que se debe usar

El directorio contiene entradas empaquetadas con ID en el byte alto y offset
en los 24 bits bajos. Las variantes deben leerse desde sus entradas reales,
no desde un layout fijo asumido para todos los personajes.

El [censo estructural](../research/animation/uni-structure-corpus.md) informa
43 UNI, con 40 entradas de configuración y tres variantes sin ellas. Sec21
no aparece en ese corpus. La corrección del 19-oct informa 23858 animaciones
y 174015 registros; son cifras del corpus publicado, no de una ejecución nueva.

| Sección | Lectura y relaciones documentadas | Qué no se debe inferir |
|---|---|---|
| Configuración / 0 | Entrada opcional, tablas y datos iniciales | Que los tres UNI sin ella estén corruptos |
| 1 | Subtablas/selectores y rutas de contexto investigadas | Semántica universal de cada campo |
| 2 | Tablas y bloques de payload, rutas y consumidores estudiados | Que sea una única tabla plana de hitboxes |
| 3 | Subtablas y secuencias, relaciones con Sec1/Sec2 | Que toda secuencia candidata se ejecute |
| 4 | Scripts `A0xx`, intérprete y hojas recuperadas en C | Que recuperar hojas cierre coordinadores y callees |
| 5 | Despacho principal acción→entrada Sec4 | Que todas las animaciones provengan de esa cadena |
| 6–9 | Rutas auxiliares Sec7→Sec6 y Sec9→Sec8; parsers/auditorías | Alcanzabilidad runtime de todas las entradas |
| 10 | Tabla de animaciones y registros de 20 bytes más cajas/extras variables | Header de 32 bytes, dos cajas fijas o extras tratados todos como sprites |
| 11–12 | Descriptores de tiles y bloque de configuración inventariado | Semántica completa del bloque 12 |
| 13–16 | Contenedores SOSB/SOSP y tablas asociadas; inventario de cabeceras | Composición gráfica general resuelta |
| 17 | Subtablas y relaciones de parámetros estudiadas | Sustituir el registro real de daño de la caja por una aproximación por acción |
| 18–19 | Subtablas, categorías y consumidores investigados | Etiquetar toda pista de Sec18 como voz/SFX sin correlación |
| 20 | Auditoría estructural y campos aún parciales | Un significado único de todos sus bytes |
| 21 | Ausente en el corpus citado | Inexistencia en cualquier edición o archivo futuro |
| 22 | Payload de sprites, con diversidad de variantes | Semántica completa por tener límites válidos |

Las auditorías por sección se localizan en el [catálogo](catalogo.md); esta tabla
separa estructura y comportamiento, y no reemplaza sus hallazgos detallados.

### Registro de animación y cajas

Fuente técnica: [uni-animations.md](../architecture/formats/uni-animations.md)
y el parser actual. El primer word de Sec10 indica capacidad; no fijar siempre
1024. Los offsets de animaciones son relativos a la sección.

- Base de registro: 20 bytes; duración `+0`, flags `+1`, máscara de slots
  definidos `+8`, máscara de activos `+9`.
- `+12/+14`: offsets de dibujo signed de 10 bits, no índice de tile.
- `+16`: 10 bits de `frame_id`, dos de flags y cuatro de descriptor.
- `+18`: `xflags`; los extras exigen la frontera del consumidor, no búsqueda
  heurística de una supuesta firma del siguiente frame.
- Cajas: seis bytes por slot definido. Distinguir coordenadas crudas y mundo,
  facing, cajas heredadas y cajas activas. El byte inicial de la caja ofensiva
  selecciona un registro de daño; los aliases históricos no prueban otra semántica.
- `velocity` es un nombre heredado: el parámetro del nibble 2 no es la velocidad
  del actor ni una magnitud automáticamente convertible a píxeles/tick.

## Recursos complementarios

| Familia | Implementación y documentación |
|---|---|
| LZSS, PVR/PVP, PAL/PK | [lz_tool.py](../../src/lz_tool.py), [LZSS](../architecture/formats/lzss.md), [LZ/PVP](../architecture/formats/lz-pvp.md) |
| MAZ, PVR y paletas, DMX/DMO | [kofxi_formats.py](../../src/kofxi_formats.py), [herramienta de recursos](../../scripts/kofxi_resource_tool.py) |
| Audio AICA/ADPCM, SOSB/SMLT | [aica_tool.py](../../src/aica_tool.py); extracción/conversión, distinta del mezclador runtime |
| Recursos NeoWave | [pvr_tool.py](../../src/pvr_tool.py), [grc_tool.py](../../src/grc_tool.py), [kofnw_msg_tool.py](../../src/kofnw_msg_tool.py) |
| ADX y atribución de voces | [inventario de audio](../../scripts/inventory_audio_resources.py), [estudio Iori](../research/audio-iori-adx-movement-correlation-2026-10-26.md): atribución clip→movimiento pendiente |

## Verificación y evolución

Las suites `scripts/test_*.py`, `tests/test_resource_formats.py` y los controles
de ETL de la web prueban dominios distintos. Conservar identidad del UNI, offsets,
hashes, parser y captura al promover una hipótesis. Los 142/142 episodios del
framecap histórico no son repetibles aquí sin recuperar ese artefacto.

El trabajo abierto se rige por el [plan UNI](../plans/plan-uni-secciones-abiertas.md)
subordinado al maestro: consumidores, ramas no vistas, composición y generalización.
El contrato de aceptación requiere estructura reproducible y evidencia del
consumidor para atribuir comportamiento; «se ve en la web» no basta.
