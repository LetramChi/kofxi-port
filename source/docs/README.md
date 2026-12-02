# Mapa de la documentación

Hay cientos de documentos. Para orientarse casi nunca hace falta leer más de tres. Esta página dice cuáles.

## Si es tu primera vez

1. **[Plan maestro](plans/plan-maestro-decomp-port.md), secciones 1 a 3:** qué se construye, en qué orden y en qué estado está cada paquete. Son unos diez minutos.
2. **[Lista de la semana](plans/semana-2026-11-16.md):** lo único que se está ejecutando ahora.
3. **La ficha del paquete que te interese,** en [`plans/packages/`](plans/packages/). Cada una tiene objetivo, tareas y «hecho cuando».

Todo lo demás es detalle o evidencia: se consulta cuando hace falta, no se lee de corrido.

## Por intención

| Quiero… | Documento |
|---|---|
| Ver el estado y las prioridades | [Plan maestro](plans/plan-maestro-decomp-port.md) |
| Ver qué pasó cada día | [Changelog del plan](plans/CHANGELOG.md): una línea por resultado, con enlace al informe |
| Proponer o aparcar una idea | [Backlog](plans/backlog.md) |
| Compilar, jugar o grabar sesiones | [`recomp/README.md`](../recomp/README.md) y [guías](guides/) |
| Comprobar mi ROM | [Checksums de la ROM](rom-checksums.md) |
| Modificar archivos de la ROM | [Herramientas ROM](tools/rom-tools.md) y el [editor del ejecutable](guides/exe-editor.md) |
| Decompilar o revisar C recuperado | [`decomp/README.md`](decomp/README.md), [convenciones](../decomp/CONVENTIONS.md) y [resumen del inventario](decomp/kofxi/function_manifest_summary.md) |
| Entender el formato UNI (animaciones y sprites) | [Descripción estable](architecture/formats/uni.md) y [estado del corpus](research/animation/uni-structure-corpus.md) |
| Seguir el camino de sprites de Ash | [Auditoría de referencias](research/animation/uni-sprite-references.md), [campos SOSP](research/animation/uni-sosp-headers.md) y [plan de secciones abiertas](plans/plan-uni-secciones-abiertas.md) |
| Comparar con la versión de PS2 | [Plan PS2](plans/plan-port-ps2-uni.md) y [handoff PS2](research/2026-09-28-handoff-ps2.md) |
| Ver contratos formales y fronteras entre líneas de trabajo | [Especificaciones](specs/README.md), [catálogo](specs/catalogo.md) y [OpenSpec](../openspec/README.md) (corte del 2-nov; el estado vigente está en el plan maestro) |
| Buscar algo antiguo | [Archivo](archive/README.md) |

## Cómo está organizado

| Carpeta | Contiene | ¿Vigente? |
|---|---|---|
| `plans/` | Plan maestro, lista de la semana, changelog, backlog, fichas de paquete y planes especializados | El plan maestro y la lista de la semana, sí. Los planes especializados aportan detalle y no fijan el orden |
| `reports/` | Informes consolidados y auditorías | Cada uno vale para su fecha |
| `research/` | Investigaciones y resultados experimentales; `research/runtime/` tiene unos 590 informes | Evidencia fechada; no se reescribe |
| `architecture/` | Formatos y conocimiento técnico estable | Sí; es la referencia estable |
| `decomp/` | Inventario de funciones y notas de decompilación | El resumen generado y el overlay de estado, sí |
| `guides/` | Procedimientos reproducibles | Revisar la fecha de cada uno |
| `tools/` | Manuales de herramientas | Sí |
| `specs/` | Mapa de líneas de trabajo y contratos | Corte del 2-nov |
| `archive/` | Planes y cortes antiguos | No; solo es histórico |

## Cómo encontrar un informe en `research/runtime/`

Todavía no tiene índice (está previsto para la semana siguiente). Mientras tanto, el prefijo del nombre indica a qué paquete pertenece:

| Prefijo | Paquete o tema | Estado |
|---|---|---|
| `p1-`, `arcade-session-` | P1, sesiones herméticas | Activo |
| `p2-`, `eq01-`, `flycast-` | P2, referencia independiente | Activo |
| `c0-`, `inventario-` | C0, inventario | Bloqueado |
| `c1-tier-` | C1, tiers de aceptación (unos 170 informes, uno por grupo de direcciones) | Cerrado |
| `a029-`, `r01-` | C2, lote A029 | En espera de P1 |
| `r02-`, `r03-`, `c3-` | C3 | Activo |
| `f3-`, `f4-`, `f7-` | Fases del plan anterior | Histórico |
| `ash-` | Investigación de Ash (contactos y lectores UNI) | Evidencia de referencia |
| `dreamcast-` | Input lag del port de Dreamcast (frente lateral) | Activo |
| `rematch-` | Menú de revancha (frente lateral) | En pausa |

Atajo: el [changelog](plans/CHANGELOG.md) enlaza el informe de cada resultado, así que buscar allí suele ser más rápido que listar la carpeta.

## Cómo leer un informe

- **La fecha está en el nombre.** Un informe describe lo que era cierto ese día. Si dos informes se contradicen, vale el más reciente y lo que diga el plan maestro.
- **«Artifacts kept» o «recipe only»** indica si los datos se guardaron o si solo queda la receta para regenerarlos.
- **Hay tres tipos de resultado:** *dirigido* (casos sintéticos), *regresión* (mismo runtime, replay de una sesión) e *independiente* (contra una referencia externa). Solo el último respalda una afirmación de fidelidad.
- **Un PASS describe un alcance acotado.** Por sí solo no cierra un paquete; un paquete cierra cuando se cumple su lista «hecho cuando».
