# Fuente de verdad y continuidad del trabajo

Para la investigación, decompilación y port de KOF XI, leer primero
[`docs/plans/plan-maestro-decomp-port.md`](docs/plans/plan-maestro-decomp-port.md).
Es la fuente rectora de estado vigente, alcance, prioridades, lotes y aceptación.
Seguir su orden; si aparece una dependencia que lo cambia, registrar allí el
motivo y la evidencia. No elegir tareas usando el «siguiente paso» de un histórico.

Al cerrar un lote, descubrir un bloqueo o cambiar prioridades, actualizar el
plan maestro y enlazar el informe fechado con receta, resultados y límites.
Actualizar también el inventario cuando cambien estados por función. Los planes
especializados detallan el trabajo; no mantienen una hoja de ruta rival.
Los roles de solo lectura reportan la actualización necesaria, sin editar.

Las cifras por función proceden del manifiesto y su resumen generado; los
informes y artefactos sustentan las afirmaciones. Un PASS dirigido no demuestra
aceptación runtime, equivalencia independiente ni cierre global de una fase.
Conservar los históricos como tales, sin sobrescribir su evidencia.

Aplicar las reglas técnicas de `decomp/CONVENTIONS.md` al tocar decompilación y
las de `recomp/README.md` para integrar el runtime. Este archivo no autoriza
agentes, cambios de alcance ni commits automáticos.
