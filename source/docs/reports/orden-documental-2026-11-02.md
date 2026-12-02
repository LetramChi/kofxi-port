# Consolidación documental del repositorio — 2026-11-02

## Alcance y receta

Petición: ordenar y documentar lo existente en UNI/webapp y en las dos vías
del ejecutable Atomiswave. Modo DOCUMENTAR; sin cambios de implementación,
dependencias, submódulos, recursos, estados por función ni publicación.

Base: `b58aaa27e9c75c19c75577c9bd1470e52f2d6659`; árbol inicialmente limpio.
Se leyó primero el maestro completo. Inventario mediante `git ls-files`,
lectura de README, fuentes de parser/herramientas, modelos/DTOs/rutas/servicios
web, documentación HAL, manifiesto y registro de overrides. La inspección de
fuentes y documentos seleccionados no es una revisión semántica de cada función
o de los 1023 artefactos de investigación.

Comprobaciones de identidad: `git rev-parse HEAD`,
`git ls-tree HEAD third_party/dream-recomp`, `openspec --version`.
OpenSpec 1.15.0 disponible; sin árbol `openspec/` ni inicialización realizada.

## Entregables y trazabilidad

| Tarea documental | Requisitos cubiertos | Entrega |
|---|---|---|
| TASK-DOC-01 | Mapa, autoridad y fronteras | [Índice de especificaciones](../specs/README.md) y [catálogo](../specs/catalogo.md) |
| TASK-DOC-02 | REQ-UNI-01…08 | [Recursos/UNI](../specs/recursos-uni.md), contratos y fuentes por sección/familia |
| TASK-DOC-03 | REQ-WEB-01…07 | [Webapp](../specs/webapp.md), tablas, rutas, DTOs, export y límites |
| TASK-DOC-04 | REQ-DEC-01…08 | [C propio](../specs/decompilacion-propia.md), HAL, BIOS, inventario y aceptación |
| TASK-DOC-05 | REQ-REC-01…09 | [DreamRecomp](../specs/dream-recomp.md), dispositivos, overrides, evidencia y operación |
| TASK-DOC-06 | Coherencia de entradas documentales | README raíz/docs/web/runtime, aviso UNI y enlace desde el maestro |

## Discrepancias encontradas y tratamiento

| Hallazgo | Evidencia | Tratamiento |
|---|---|---|
| README web decía 0.2.0 | `__init__.py` declara 0.4.0; API/export lo importan | README actualizado; packaging 0.1.0 queda documentado como discrepancia pendiente |
| Enlace web a plan movido | Ruta real `docs/plans/plan_refactor_webapp.md` | Enlace corregido |
| «31 tests verdes» sin ejecución actual | Suites actuales presentes, sin run de este corte | Convertido en referencia histórica, no promesa actual |
| README web describía capas como futuras | Repositorios/servicios/schemas/API implementados | Árbol documental actualizado |
| DB descrita como completamente regenerable | `MoveName` es curado y no sobrescrito por ETL | Distinguir extracción de curación; no recomendar perder esta última |
| API listaba siempre 40 personajes | La ruta consulta personajes de la DB | Documentado como corpus cargado, potencialmente parcial |
| Runtime negaba selección de dispatcher C | `uni_manual.cpp` registra `uni_a029_event_dispatch`; replay enlazado en maestro | Corregida la descripción de opt-in sin atribuir registro directo a `0A2060` |
| Estado compacto del maestro arrastraba cifras previas | Resumen generado: 329 C / 231 comparadas | Tabla actualizada desde fuente, conservando cortes históricos |
| UNI general conserva tablas refutadas | Avisos existentes y `uni-animations.md`/parser corregidos | Etiqueta visible de documento mixto y enlace al contrato actual; historia preservada |
| Altura en playground no equivale a DTO backend | `SimInstanceIn` solo tiene x/facing; baseline global | Diferencia documentada, sin ampliar API |
| Export `/` no equivale a landing API | `export_html` copia `anims.html` como `index.html` | Diferencia documentada |
| Regeneración global del inventario bloqueada | Maestro, condiciones del bloque | No ejecutada ni estados recalculados |

## Verificación y límites

- Identidad Git, gitlink, CLI y presencia de fuentes: **SUPERADO por inspección**.
- Enlaces locales: **SUPERADO**, 130 destinos en siete documentos nuevos y
  18 enlaces añadidos en documentos existentes, sin destinos ausentes. Comprobación
  por extracción de enlaces Markdown y resolución relativa mediante `pathlib`;
  no valida anchors ni URLs externas.
- Esquema/versiones: **SUPERADO por inspección automatizada**, 12 declaraciones
  `__tablename__` extraídas con AST; aplicación `0.4.0`, paquete `0.1.0`.
- `git diff --check`: **SUPERADO**, sin errores de whitespace.
- Pruebas Python/C/C++, corpus, ROM round-trip, web servida/export y replays:
  **NO EJECUTADOS**; el lote es documental.
- Inicialización/migración OpenSpec, builds, despliegues y commits: no forman
  parte de esta entrega.

La existencia de tests se documenta como estrategia de comprobación, no como
PASS. Los resultados funcionales citados conservan fecha/dominio del informe.
La aceptación humana de esta consolidación queda pendiente de revisión; no
autoriza por sí misma código ni cambia los hitos H1/H2.

## Estado operativo preservado

R01 sigue abierto y bloqueado para las cuatro guardas de recursos que requieren
una nueva fuente natural adecuada. EQ-01, calendario de polls, fullspeed,
cierre transitivo y aceptación por plataforma siguen pendientes. El manifiesto
no cambia. La inconsistencia de versión del paquete web queda localizada para
un cambio futuro expresamente autorizado.
