# Auditoría OpenSpec y archivo de material histórico — 2026-11-02

> **Corte previo a la adopción.** El diagnóstico siguiente conserva el resultado
> real de aquella revisión. Tras autorización posterior se inicializó OpenSpec;
> el [informe de adopción](adopcion-openspec-2026-11-02.md) registra el nuevo
> estado y su validación, sin alterar el fallo histórico documentado aquí.

## Resultado

**La documentación de `docs/specs/` no es una implementación OpenSpec ni ha
superado su validación.** Es documentación Markdown propia con trazabilidad.
El commit base `5250ef8` la titula «specs de openspec», pero ese título no cambia
el formato ni crea la raíz necesaria. El índice anterior ya indicaba expresamente
que no se había inicializado OpenSpec; esta revisión confirma la limitación.

## Receta y resultados observados

Árbol limpio al comenzar. Se consultaron la CLI local y sus plantillas, sin
instalar herramientas, inicializar configuración ni modificar código activo.

| Comprobación | Resultado |
|---|---|
| `git ls-files 'openspec/**'` | Ningún archivo versionado |
| `openspec list --specs` | Exit 1: `No OpenSpec root found from the current directory` |
| `openspec validate --all --strict --no-interactive --json` | Exit 1, error `no_openspec_root` |
| `openspec templates --schema spec-driven --json` | Plantillas de `proposal`, `specs`, `design`, `tasks` del paquete instalado |
| Lectura de plantilla `spec.md` | Delta con `Purpose`, `ADDED Requirements`, `### Requirement:`, `#### Scenario:`, `WHEN` y `THEN` |

### Brechas

1. No hay raíz/configuración OpenSpec ni capacidades reconocibles por la CLI.
2. Las tablas `REQ-*` son útiles para trazabilidad, pero no sustituyen bloques
   formales de requisitos y escenarios. La CLI no ha llegado a validarlas:
   se detiene antes por falta de raíz.
3. No hay un cambio con propuesta, diseño y tareas conforme al esquema elegido.
   Estos artefactos corresponden al flujo de cambios; no es obligatorio inventar
   cambios históricos para cada característica existente.
4. No hay validación OpenSpec satisfactoria ni aceptación humana registrada de
   una futura migración de los contratos.

## Migración propuesta, pendiente de autorización

La solicitud actual autoriza revisar cumplimiento y mover material histórico;
no se ha interpretado como permiso para inicializar integraciones/configuración
de OpenSpec ni convertir descripciones actuales en requisitos aprobados.

Una migración documental posterior puede:

1. Inicializar OpenSpec con las integraciones que se acuerden y consultar las
   instrucciones del esquema seleccionado, sin instalar/actualizar dependencias.
2. Crear un cambio de adopción documental con capacidades `rom-resources`,
   `uni-format`, `research-webapp`, `manual-decompilation` y `dream-recomp-runtime`.
3. Transformar los contratos `REQ-*` en requisitos con escenarios observables,
   manteniendo sus IDs y evidencia. Separar comportamiento actual, aspiraciones
   y bloqueos; no convertir un resultado histórico en prueba recién ejecutada.
4. Mantener `docs/specs/` como documentación explicativa y navegación, enlazada
   a las capacidades OpenSpec, sin duplicar una segunda hoja de ruta.
5. Validar el cambio estrictamente, revisar semántica y solicitar aceptación
   antes de sincronizar/archivar las especificaciones base. La autoridad del
   maestro sobre prioridades y del manifiesto sobre cifras se conserva.

`openspec/changes/<cambio>/…` y `openspec/specs/<capacidad>/spec.md` son rutas
del flujo habitual, **no carpetas creadas por esta revisión**. La estructura
definitiva debe salir de las instrucciones de la CLI al adoptar el esquema.

## Archivo realizado

Los seis archivos trasladados y sus razones están en
[docs/archive/README.md](../archive/README.md) y
[scripts/experiments/archive/README.md](../../scripts/experiments/archive/README.md).
Se actualizaron referencias entrantes, enlaces relativos e índices. No se
eliminó evidencia ni se movieron consumidores activos o escenarios de runtime.

La copia `.bak` y el snapshot JSON se conservaron byte a byte. Los Markdown
conservan sus resultados; las modificaciones son rutas y avisos de ubicación.
El maestro mantiene R01–R05 y todos los estados por función.

## Verificación de la reorganización

Controles ejecutados:

- **SUPERADO:** 258 enlaces locales de Markdown afectados resuelven a destinos
  existentes; cero enlaces Markdown a las seis ubicaciones retiradas en el árbol
  revisado. Se comprueban rutas, no anchors ni URLs externas.
- **SUPERADO:** JSON y `.bak` idénticos a `git show HEAD:<ruta-anterior>`.
  SHA-256 del JSON: `3876f09c9444835e3532114f6a961ed4405b65f249ed8bbd85919362e7b6bba6`;
  del `.bak`: `0319dcc438f19b5bd1e350f3b414275ffe1d0a4c055b74aba26c6232e29554af`.
- **SUPERADO:** `git diff --check`, sin errores de whitespace.

Las menciones de rutas antiguas en la tabla de traslados y notas de procedencia
se conservan deliberadamente. No se ejecutan pruebas funcionales: no cambia el código activo. La validación
OpenSpec queda **FALLIDA por ausencia de raíz**, no confundida con los controles
documentales del archivo.
