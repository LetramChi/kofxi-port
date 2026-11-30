# A029 — Auditoría final de investigación de los cinco puentes

Fecha: 2026-10-25. Corte auditado: `8a4db27` (más este informe y su enlace).
Objetivo: **terminar la investigación de contratos, efectos, dependencias y
composición de los cinco puentes pendientes**, no terminar R01 ni retirar un
puente sin recuperación/diferencial/integración verificados.

## Conclusiones por puente

| Puente | Resultado de investigación | Evidencia | Pendiente de implementación/aceptación |
|---|---|---|---|
| `082616` | Actor+268 es estado inline; cuerpos de registros recuperados componibles con SP/frame vivo. La API semántica no proporciona ese contexto. | [Contrato](a029-082616-composition-contract-2026-10-25.md), [0829AC C](a029-0829ac-recovery-2026-10-25.md); commit `5b477e9` | Caller/adaptador de registros; parser `082D78` y demás callees originales explícitos; gate activo natural, IRQ/resume y runtime no aceptados. |
| `0844FC` | Backups antes/después de movimiento, gate92400 y latches; cierre `084142 -> 0840FA` con fijo y estado FPU. No retorno cero garantizado. | [Contrato](a029-0844fc-contract-2026-10-25.md); `e4749e4` | Recuperar cuerpos con FPU/frame; PR=1 sigue sin validar, no corregir comparación emitida por intuición; aceptación runtime/natural pendiente. |
| `08258C` | Consume cola global stride8 con contador byte releído y limpiado; ignora retorno del despachador. | [Contrato](a029-08258c-contract-2026-10-25.md); `69e2165` | `0A2060` conserva cierre grande y transformación indirecta con puntero a frame; eventos soportados/exitosos no cubiertos por las pruebas de rechazo. |
| `076808` | Coordinador de seis llamadas ordenadas, transferencia/clamp de recursos, cámara, timers no-cero y dos tablas indirectas originales. | [Contrato](a029-076808-contract-2026-10-25.md); `64e6083` | Recuperar cierre y contexto guest; ampliar lados, población/clamps y gates de cámara antes de aceptar implementación general. |
| `078F80` | Selector unsigned, tabla relativa13, write de celda y timer/reset diferido; dos leafs sin FPU. | [Contrato](a029-078f80-contract-2026-10-25.md); `8a4db27` | Recuperar cuerpos y comparar registros/frame/ciclos; mantener secuencia temporal, sin adelantar reset. |

**Los cinco siguen siendo bridges semánticos.** Investigar un contrato o ejecutar
instrucciones originales no los retira. Los únicos cuerpos C recuperados de
este conjunto siguen siendo los aislados previamente registrados de la cadena
`082616/082664/0829AC`; los nuevos estudios de los otros cuatro no elevan estados.

## Auditoría requisito → artefacto

| Criterio de la meta | Comprobación concreta |
|---|---|
| Contrato de entrada/salida de cada puente | Los cinco informes describen ABI, retorno, SP/PR y caller A029. Fuentes emitidas de los cinco y callees locales inspeccionadas. |
| Efectos y dependencias | Cada informe separa writes del puente, efectos de callees y cierre que queda original; tabla de conclusiones anterior. `0A2060` no se llama leaf ni se declara recuperado. |
| Requisitos de composición | Frames relativos a SP de A029 y límites de API semántica documentados; prueba de SP negativo en `082616`; FPU de `0844FC/0A2060` no se omite. |
| Comprobaciones dirigidas viables | Build de los cinco ejecutables y repetición completa de recetas con salidas reales, listado siguiente. |
| Límites sin rebajar filtros | Estudios nuevos dicen `recovered_C=0`, `natural_acceptance=0`, `full_equivalence_claimed=0`. No cambian comparadores, exclusiones ni dispatcher de producción. |
| Informe consolidado enlazado | Este archivo enlazado desde el plan maestro, que sigue siendo hoja rectora. Los cinco informes individuales también existen y tienen enlace maestro comprobado. |
| Inventario por función | Auditoría genera exactamente cinco bridges. Regenerar resumen del manifiesto no produce diff: sin estados nuevos de C/runtime que actualizar. |
| Commits locales, sin push | Lotes `5b477e9/e4749e4/69e2165/64e6083/8a4db27`, más commit de este cierre. No se ejecutó push. |

## Verificación final repetida

Desde entorno VS se compilaron en un solo build:

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_082616 kofxi_study_uni_a029_0844fc kofxi_study_uni_a029_08258c kofxi_study_uni_a029_076808 kofxi_study_uni_a029_078f80 kofxi_devices_tests kofxi_resume_tests --parallel 8
```

Las invocaciones de los informes individuales se repitieron usando el mismo
snapshot `artifacts/a029-082616-entry-20261025.ram`. Salidas finales separadas
de los históricos bajo `artifacts/a029-bridges-final-*-20261025.txt`:

| Archivo (parte `*`) | Resultado auditado |
|---|---|
| `0829ac` | 348 casos / 2088 controles negativos; C candidato usado348 veces, nueve sitios, Ctx/ciclos/RAM16MiB/trazas completos contra emitido, instrucciones CPU/RAM con normalización RTS explícita. |
| `frame` | SP correcto coincide C/emitido en Ctx/RAM; omitir32 bytes cambia166 bytes, cero fuera de ventana de pila, cero bytes excluidos. No se declara equivalencia del SP erróneo. |
| `0844fc` | 1280 casos enteros,64 leaf,16 FPU PR=0 y1 RAM histórica con CPU sintética; 1280 retornos no cero. |
| `08258c` | 48 casos,2092 llamadas reales y20 intervenciones explícitas del contador; sin afirmar rutas exitosas del despachador. |
| `076808` | 1536 casos,768 transferencias y1536 llamadas indirectas originales. |
| `078f80` | 219 casos,159 writes por leaf y38 resets originales, con secuencia temporal3. |
| `build` | Build de todos los targets anterior, sin errores. |

Los estudios de los cuatro últimos puentes son aserciones de contrato sobre
instrucciones originales, **no** diferenciales C completos ni sumables al
contador de funciones recuperadas/aceptadas. Sus footprints vigilados no son
una prueba de todas las rutas ni RAM excluida de un comparador existente.

Regresiones finales:

```text
python -m unittest discover -s tests -p 'test_a029*.py'
ctest --test-dir build/recomp-win-window -R '^kofxi\.(devices|resume)$' --output-on-failure
python scripts/kofxi/render_function_manifest_summary.py
python scripts/kofxi/inventory_a029_dependencies.py --generated-source build/recomp-win-window/games/kofxi/gen/kofxi.cpp --out artifacts/a029-bridges-final-inventory-20261025.json
git diff --check
```

Resultados: Python13/13; CTest2/2; resumen de3754 direcciones regenerado sin diff;
inventario enumera exactamente `076808,078F80,08258C,082616,0844FC`; diff check
limpio. El árbol estaba limpio antes de añadir este informe/enlace.

Identidad de insumos revalidada por SHA-256:

- Emitido `build/recomp-win-window/games/kofxi/gen/kofxi.cpp`:
  `acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5`.
- RAM histórica:
  `a9ef445c7a1900cba292a5738ccc6c4395843594ac5807235b791c78c3eb5f04`.

## Cierre y alcance que permanece abierto

La investigación de los cinco contratos y su viabilidad de composición está
terminada dentro de los criterios anteriores. No hay impedimento externo que
obligue a detenerla; los límites están identificados, no ocultados como PASS.

No se afirma que todo el código transitivo esté decompilado, que PR=1 esté
resuelto, que exista captura natural de gate activo de `082616`, ni equivalencia
independiente/hardware, IRQ/resume o aceptación runtime del A029 completo.
Implementar caller/adaptador de registros y frame para `082616` sigue siendo el
siguiente requisito de integración de R01; los otros contratos ofrecen una base
para lotes posteriores, no una hoja de ruta paralela. **R01 permanece abierto y
siguen cinco bridges.** La meta de investigación no se convierte en meta de port
global ni se sustituye por una retirada no demostrada.
