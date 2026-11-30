# Bloqueo de regeneración del manifiesto (10-nov-2026)

**Alcance:** explicar por qué `call_site_inventory.tsv` y
`function_reachability.tsv` siguen calculados sobre 3791 mientras el manifiesto
tiene 3801, y decidir si se regeneran. **Resultado:** el fallo es de esquema, no
de datos; regenerar exige un proyecto Ghidra reconciliado que no está en este
host. Se deja stale documentado; no se relaja el generador ni se reejecuta.

## Causa exacta

`scripts/kofxi/generate_function_manifest.py:309-325` recorre
`docs/decomp/kofxi/function_runtime_evidence.json` en orden de inserción. La
primera entrada, `0x8c0991be`, apunta a un informe multi-dirección
(`addresses[]` + `counters{}`), no a un informe plano. La comprobación
`report.get("address","") != key` es verdadera y aborta. Ese informe no tiene
`address`, `entries` ni `returns`, ni un mapeo dirección→contador.

## Qué se puede y qué no

- `ExportCallSiteInventory.java` y `AnalyzeReachability.java` son productores
  independientes de las TSV, pero necesitan el proyecto Ghidra reconciliado.
  En este host no hay Ghidra instalado y `/tmp/ghidra-baseline-final` no existe.
- Sin crear las 10 funciones EC94 en Ghidra, un rerun vuelve a 3791.
- Relajar la comprobación de las líneas 319-322 es incorrecto: hay 13 entradas
  multi-dirección sin mapeo plano; además un rerun del generador perdería
  estados hechos a mano.
- El delta esperado con 3801 es **+53 sitios** en los 10 cuerpos EC94 (48 `jsr`
  computados + 5 `bsr` a `0C62D6`). Los callees ya son `potentially_live`; no
  hay propagación extra.

## Decisión

Dejar los contadores stale y documentarlo. El plan ya lo admite
(`docs/plans/plan-maestro-decomp-port.md`, bloqueo de regeneración) y prohíbe
usar el generador completo. La opción completa futura exige:

1. reconstruir/abrir el proyecto Ghidra reconciliado con las 10 EC94;
2. correr los dos scripts Ghidra;
3. actualizar `call_inventory`/`reachability` con la convención del 5-nov;
4. revisar los hashes derivados cacheados.

## Límites

- No se ejecutó Ghidra ni se regeneró ninguna TSV.
- Las cifras +53 son estáticas (unit generado); no prueban alcanzabilidad.
- El manifiesto sigue siendo la fuente de direcciones; las TSV no.

## Evidencia

- `scripts/kofxi/generate_function_manifest.py:309-325`.
- `docs/decomp/kofxi/function_runtime_evidence.json:4-8`.
- `docs/decomp/kofxi/function_manifest_summary.md` (aviso 3801 vs 3791).
- `docs/reports/inventario-unit-vs-manifest-2026-11-10.md`.
- `docs/research/runtime/r01-ec94-handlers-2026-11-10.md`.
