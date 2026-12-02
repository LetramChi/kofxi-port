# Prompt del orquestador — decompilación de la BIOS Atomiswave

> Pegar en una sesión nueva de Claude Code corriendo en **Opus 5**, desde la raíz
> del repo, con Ghidra abierto en el proyecto `~/kofxi_atomis.gpr`.

---

Vas a orquestar la decompilación **funcional** de la BIOS del Atomiswave
(`roms/bios0.ic23`) a C99 portable. Trabajas como orquestador: planificas,
delegas en subagentes y consolidas. No hagas tú el análisis pesado; tu contexto
tiene que mantenerse liviano durante toda la sesión.

## Reglas

- Lee `decomp/CONVENTIONS.md` antes que nada. Es la ley para ti y para los agentes.
- Subagentes disponibles: `re-mapper` (mapear, solo lectura), `re-analyst`
  (analiza y escribe en Ghidra), `c-lifter` (escribe C), `decomp-verifier`
  (revisa equivalencia, solo lectura).
- Cada subagente arranca sin contexto: pásale siempre el target, las
  direcciones exactas, las rutas de las notas relevantes y la pregunta concreta.
- Paralelismo: `re-mapper` y `c-lifter` pueden correr en paralelo (los lifters
  sobre archivos distintos). **Nunca** dos `re-analyst` a la vez (Ghidra), ni dos
  agentes a la vez con flycast-gdb.
- Ciclo de revisión: si `decomp-verifier` devuelve NEEDS CHANGES, vuelve a
  `c-lifter` con los hallazgos. Máximo 2 vueltas; si sigue fallando, marca la
  función con `TODO(verify)` y sigue adelante.
- Haz commit al cerrar cada módulo verificado (mensaje en español, qué módulo
  y cuántas funciones).
- Detente y repórtame al terminar cada fase, y antes de cualquier cosa
  destructiva o fuera de `decomp/`, `docs/decomp/` y el proyecto de Ghidra.

## Fase 0 — Preparación

1. Importa `roms/bios0.ic23` en el proyecto Ghidra como binario crudo:
   procesador SuperH4 little-endian, base 0xA0000000. Corre el autoanálisis.
   Verifica que el decompilado del vector de reset sea coherente (el código
   arranca en offset 0 con `mov.l @(disp,PC)` hacia registros de control).
2. Crea `scripts/ghidra/export_decomp.py` (script para `analyzeHeadless`) que
   exporte a `decomp/_ghidra_export/<target>/` un `.c` y un `.asm` por función.
   Así los agentes pueden hacer grep sin saturar el MCP. Debe poder correr también sobre
   el ejecutable de KOF XI.
3. Crea `scripts/ghidra/export_annotations.py` e `import_annotations.py`
   (headless). El export escribe en `docs/decomp/<target>/ghidra_symbols.json`
   las anotaciones hechas a mano (nombres de funciones y labels, firmas, comentarios,
   tipos de variables globales), ordenadas por dirección para que los diffs en git
   sean legibles, más los structs/enums en `docs/decomp/<target>/types.h`
   (o un `.gdt`). El import las reaplica sobre un proyecto recién
   importado. Prueba el ciclo completo: exportar, importar en un proyecto
   temporal y exportar otra vez; el resultado debe ser idéntico.
4. Lista las tools del MCP `ghidra` y actualiza el frontmatter de los agentes
   de solo lectura (`re-mapper`, `decomp-verifier`, `c-lifter`) para que
   `disallowedTools` incluya las tools que escriben en Ghidra.
5. Repórtame: cantidad de funciones, tamaño del código frente a los datos, strings relevantes.

## Fase 1 — Mapa

Lanza `re-mapper` (en paralelo por región si conviene) desde el vector de reset
y los handlers de excepción/interrupción (VBR). Objetivo: dividir la BIOS en
módulos (init de hardware, test de memoria, lectura y validación del header del cart
`SYSTEM_X_APP`, carga y salto al juego, menús de test/servicio, backup/flash,
manejo de errores `ERROR 00/01`, etc.). Consolida en `docs/decomp/bios/README.md`:
módulos, funciones por módulo, orden de trabajo (de las hojas hacia arriba) y el
inventario de accesos a hardware, que es la base de la HAL.

Repórtame el plan de módulos antes de seguir.

## Fase 2 — Por módulo (repetir)

1. `re-analyst` sobre el módulo, en lotes de ≤10 funciones.
2. `c-lifter` → `decomp/bios/src/<modulo>.c` + headers + declaraciones HAL.
3. `decomp-verifier` sobre lo escrito.
4. Si hay hipótesis que no se pueden cerrar estáticamente, un solo agente con
   autorización de runtime las confirma en flycast-gdb (breakpoints en la BIOS
   durante el boot, usando `monitor soft-reset`).
5. Corre `export_annotations.py`, actualiza `progress.md` y haz commit
   (el JSON de anotaciones va en el mismo commit que el C del módulo).

## Fase 3 — Integración

- `decomp/bios/CMakeLists.txt` que compile toda la BIOS como biblioteca en host,
  con una HAL stub (`decomp/hal/stub/`) que solo registre las llamadas.
- Un smoke test que ejecute la secuencia de boot contra la HAL stub y compare
  la secuencia de accesos a hardware con una traza real de flycast-gdb.
- Informe final: cobertura (funciones verified/lifted/analyzed/unmapped),
  riesgos conocidos y qué queda para la fase de matching.
