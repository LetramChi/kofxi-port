# Adopción documental de OpenSpec — 2026-11-02

## Autorización y alcance

El usuario autorizó inicializar OpenSpec y migrar los contratos a su estructura
formal después de la [auditoría inicial](openspec-y-archivo-2026-11-02.md).
Se conservaron los cambios de archivo histórico pendientes de commit. No se
modifican código activo, recursos, APIs, dependencias, inventario ni prioridades.

## Artefactos

- [Configuración](../../openspec/config.yaml): esquema `spec-driven`, español,
  autoridad del maestro/manifiesto y distinción de evidencia/aceptación.
- [Propuesta](../../openspec/changes/adopt-repository-specifications/proposal.md).
- [Diseño y trazabilidad](../../openspec/changes/adopt-repository-specifications/design.md).
- [Tareas](../../openspec/changes/adopt-repository-specifications/tasks.md).
- Cinco deltas bajo `openspec/changes/adopt-repository-specifications/specs/`:
  `rom-resources`, `uni-format`, `research-webapp`, `manual-decompilation`,
  `dream-recomp-runtime`.
- [Índice OpenSpec](../../openspec/README.md) y navegación de README/docs actualizada.

## Receta ejecutada

```sh
openspec init --tools none --language es --no-animation --no-copilot-cloud
openspec new change adopt-repository-specifications
openspec list --specs
openspec instructions proposal --change adopt-repository-specifications --json
openspec instructions specs --change adopt-repository-specifications --json
openspec instructions design --change adopt-repository-specifications --json
openspec instructions tasks --change adopt-repository-specifications --json
openspec validate --all --strict --no-interactive --json
```

La opción de Copilot fue ignorada por la CLI porque no se seleccionó esa
integración. La inicialización creó la estructura/configuración local; no
instaló herramientas ni generó integraciones de agentes.

## Verificación

Resultados finales de controles ejecutados:

| Control | Resultado |
|---|---|
| `openspec validate --all --strict --no-interactive --json` | **SUPERADO:** un cambio válido, cero issues y cero fallos; cero specs base porque no se ha sincronizado |
| `openspec status --change adopt-repository-specifications --json` | **SUPERADO:** proposal/specs/design/tasks `done`, planificación completa; no equivale a aceptación humana |
| Cobertura de IDs con extracción de encabezados | **SUPERADO:** conjunto exacto de 32 IDs, sin duplicados ni omisiones |
| Escenarios | **SUPERADO:** 60 bloques `#### Scenario:` con WHEN/THEN, al menos uno por requisito |
| Enlaces Markdown de archivos afectados, incluidos los traslados previos | **SUPERADO:** 382 destinos locales existentes; no se validan anchors ni URLs externas |
| `git diff --check` | **SUPERADO:** sin errores de whitespace |

Recuento por capacidad: recursos ROM 4 requisitos/7 escenarios; UNI 4/9;
webapp 7/17; decompilación propia 8/12; runtime 9/15. La revisión de enlaces
encontró una referencia preexistente a `roundtrip_test.md` en el README raíz;
se corrigió a `docs/reports/roundtrip.md` y se repitió el control con éxito.

Las pruebas funcionales, builds, replays y round-trips de ROM quedan **NO
EJECUTADOS** en este lote. Los escenarios son contratos verificables, no una
declaración de que cada uno haya sido ejecutado aquí. REQ-REC-07/08/09 conservan
puertas abiertas, al igual que R01 y H1/H2.

## Estado de revisión

El cambio está preparado para revisión humana. La autorización de migración
no se interpreta como aceptación anticipada de su contenido final. No se ha
sincronizado ni archivado; `openspec/specs/` sigue sin capacidades base aceptadas.
La validación estructural es satisfactoria, pero la aceptación semántica está
pendiente. No se han realizado commits ni publicaciones.
