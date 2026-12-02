# Resumen generado del inventario KOF XI

Fuente: [`function_manifest.json`](function_manifest.json). Una fila del manifiesto representa una dirección original única; los aliases no aumentan el conteo.

Funciones en el export Ghidra versionado: **3735**.
Funciones detectadas por análisis headless fresco: **3381**, cuerpos sumados: **541,689 bytes**.
El análisis fresco no volvió a detectar **354** límites del export versionado; el manifiesto agrega además **66** direcciones rastreadas desde C o tablas runtime fuera del export Ghidra.
La reconciliación midió **211** límites anotados sin instrucción automática y desensambló **116** inicios respaldados por ASM versionado. Clasificaciones: `{'decoded_annotated_start': 116, 'restored_annotation_start': 224, 'decoded_unbacked_annotation_start': 7, 'split_overmerged_boundary': 7}`.
Se separaron **9** funciones de dos cuerpos headless sobreextendidos. Se decodificaron **7** inicios anotados que carecían de ASM versionado. También se midieron **2** inicios C rastreados fuera de ambos exports Ghidra; pueden tener una medición runtime posterior como procedencia preferida.
Tamaños disponibles por procedencia: **3360** del análisis automático, **211** de límites anotados restaurados, **116** de inicios ASM decodificados, **0** de inicios C decodificados, **7** inicios anotados decodificados sin ASM versionado, **9** cuerpos reconstruidos tras separar funciones sobreextendidas, **0** del export ASM versionado, **29** entradas de tabla runtime medidas independientemente, **69** límites de la tabla de funciones del recompilador confirmados con `rts`+delay y **0** desconocidos.
Unión del proyecto base medida por Ghidra: **3737** funciones, **592,829 bytes únicos**, solapamiento **0 bytes**.
La unión conjunta con las mediciones independientes de entradas runtime sigue pendiente; no se suman sus bytes como si ya se hubiera comprobado ausencia de solapamiento global.

Cobertura estática de llamadas: **10281** instrucciones de llamada en **3791** cuerpos; **0** referencias directas sin cuerpo de destino (**0 direcciones únicas**) y **8192** sitios sin destino estático (llamadas calculadas o referencias no resueltas).
Aviso declarado: el manifiesto tiene **3801** direcciones, pero las tablas derivadas de llamadas/alcanzabilidad siguen calculadas sobre **3791**. Motivo: Ghidra producers (ExportCallSiteInventory.java, AnalyzeReachability.java) have not been re-run since the manifest grew to 3801 addresses; the generator also aborts on 13 multi-address runtime evidence reports without an explicit address-to-counter map. Ver [`derived_tables_staleness.json`](derived_tables_staleness.json).
Alcanzabilidad estática calculada en 3791 cuerpos desde `0x8c010000`: **1** función alcanzada por llamadas directas; **3207** potencialmente vivas al añadir entradas referenciadas como datos (**83.5 % de los bytes**). **584** funciones / **16.5 % de los bytes** no aparecen en ese cierre; son candidatas de revisión, no funciones probadamente muertas.
La cobertura estática no resuelve destinos indirectos de tablas/callbacks ni demuestra que sean inalcanzables.

| Estado | Evidencia positiva | Explícitamente no | Sin determinar |
|---|---:|---:|---:|
| En el export Ghidra versionado | 3735 | 66 | 0 |
| Redetectadas automáticamente por headless | 3381 | 420 | 0 |
| Límite anotado restaurado en headless | 224 | 3577 | 0 |
| Inicio ASM versionado decodificado en headless | 116 | 3685 | 0 |
| Inicio anotado sin ASM decodificado | 7 | 3775 | 19 |
| Límite recuperado al separar cuerpo sobreextendido | 9 | 3773 | 19 |
| Inicio C rastreado decodificado en headless | 2 | 3799 | 0 |
| C escrito | 380 | 38 | 3383 |
| Revisadas contra ASM | 0 | 0 | 3801 |
| Comparadas | 303 | 12 | 3486 |
| Integradas en runtime | 48 | 0 | 3753 |
| Aceptadas por escenario | 22 | 0 | 3779 |
| Entradas de tabla runtime decodificadas en proyecto independiente | 29 | 3772 | 0 |

`Explícitamente no` solo se usa cuando el inventario fuente declara una etapa previa (`analyzed`/`lifted`) o no reconoce el límite de función. `Sin determinar` significa que la fuente no aporta evidencia para decidir.

## Funciones por módulo

| Módulo | Direcciones |
|---|---:|
| cart_io | 8 |
| dbgmenu | 2 |
| gfx | 53 |
| libc | 14 |
| registry | 3 |
| sin asignar | 3652 |
| startup | 11 |
| timer | 3 |
| uni | 55 |
