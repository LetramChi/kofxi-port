# Archivo histórico

Estos documentos conservan cortes de estado y peticiones superadas. Para el
trabajo actual: [mapa del repositorio](../specs/README.md) y
[plan maestro](../plans/plan-maestro-decomp-port.md).

## Traslados del 2026-11-13

| Documento | Ruta anterior | Motivo |
|---|---|---|
| [Plan maestro histórico (13-nov)](plan-maestro-decomp-port-historico-2026-11-13.md) | `docs/plans/plan-maestro-decomp-port.md` | Sustituido por el maestro reestructurado en dos vías; conserva el preámbulo fechado, R01–R05, F0–F9 y el historial. Sus entradas fechadas están indexadas en [el changelog](../plans/CHANGELOG.md) |

## Traslados del 2026-11-05

| Documento | Ruta anterior | Motivo |
|---|---|---|
| [Cronología de R01](r01-cronologia-2026-11-05.md) | Sección R01 de `docs/plans/plan-maestro-decomp-port.md` | El plan vigente conserva el estado compacto y enlaza esta cronología; se traslada para cumplir la regla de no acumular «actualizaciones posteriores» y preservar la evidencia |

## Traslados del 2026-11-02

| Documento | Ruta anterior | Motivo |
|---|---|---|
| [Plan maestro histórico](plan-maestro-decomp-port-historico-2026-10-23.md) | `docs/plans/plan-maestro-decomp-port-historico-2026-10-23.md` | Sustituido explícitamente por el maestro vigente |
| [Estado del 10-oct](estado-plan-2026-10-10.md) y [datos JSON](estado-plan-2026-10-10.json) | `docs/plans/estado-plan-2026-10-10.{md,json}` | Snapshot de tareas de un checkpoint, no estado actual |
| [Cómo retomar](COMO_RETOMAR.md) | `docs/decomp/COMO_RETOMAR.md` | Handoff de septiembre ya marcado histórico |
| [Prompt UNI](prompt_uni.md) | `prompt_uni.md` | Petición antigua del visor, no contrato vigente |

El contenido histórico se conserva; solo se adaptan enlaces y notas de ubicación.
El JSON mantiene sus bytes y rutas de procedencia originales. La copia antigua
del editor se encuentra en [el archivo de experimentos](../../scripts/experiments/archive/README.md).

## Criterio de archivo

Archivar cuando el documento ya se declara histórico o hay evidencia de qué lo
sustituye. La antigüedad por sí sola no basta: informes, fixtures y experimentos
pueden seguir sustentando requisitos y pruebas. Antes de otro traslado, revisar
enlaces, consumidores programáticos, rutas de ejecución y datos relativos.

Registro de comprobación y límites:
[auditoría OpenSpec y archivo](../reports/openspec-y-archivo-2026-11-02.md).
