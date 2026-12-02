# Registro de decisiones: validación y recuperación

Actualizado: 2026-10-18. Vinculado al [plan operativo](plan-validacion-original-y-recuperacion.md).
Este registro recoge decisiones de trabajo de esta sesión; no elimina requisitos
del plan maestro ni supone instrucciones enviadas a la máquina remota.

| ID | Decisión | Estado | Motivo | Cuándo revisarla |
|---|---|---|---|---|
| D-01 | Mantener código fiel y mantenible como destino; seleccionar un recorrido pequeño como siguiente entrega | Adoptada para este estudio | Permite transformar análisis en sustituciones comprobadas | Si el usuario redefine el producto o alcance |
| D-02 | Priorizar CAB/CBA con ABC/ACB como controles | Adoptada | Fallo acotado y evidencia previa de selección completa | Si la reproducción actual no confirma el síntoma |
| D-03 | No cambiar la lógica de readiness antes de medir sus condiciones | Adoptada | Un timeout no identifica la causa | Después de observar actor esperado, acción y contador estable |
| D-04 | Usar ROM original ejecutada en emulador como referencia independiente | Adoptada | Comparar variantes del mismo recomp no descarta errores compartidos | Si hay acceso a hardware o discrepancias entre emuladores |
| D-05 | Separar equivalencia lógica de equivalencia temporal/CPU | Adoptada | Los informes existentes tienen contratos distintos | Al definir aceptación de cada módulo |
| D-06 | Conservar consolas y demás plataformas como alcance pendiente, fuera del hito inmediato | Secuenciación propuesta | Evitar que la validación de selección dependa de cinco backends | Cuando desktop y núcleo tengan aceptación suficiente |
| D-07 | Coordinar por entregables y revisión, sin presumir el estado de la máquina headless | Adoptada | No se inspeccionó ese trabajo | Al recibir su checkpoint y tareas activas |
| D-08 | Mantener f4680 separado de ORD-01 | Adoptada | La comparación previa no controla todas las variables de entorno | Cuando un experimento controlado vincule ambas causas |

## Preguntas abiertas

- ¿Qué commit y tareas exactas está ejecutando la máquina headless?
- ¿Qué emulador instrumentado está disponible en la máquina con display y puede
  exportar inputs, RAM y escena de forma sincronizada?
- ¿CAB/CBA fallan en el juego o en las condiciones usadas para declararlo listo?
- ¿Qué lógica recuperada está realmente activada en cada build de aceptación?

Estas preguntas no impiden preparar instrumentos y recetas; sí impiden declarar
equivalencia o asignar trabajo remoto como si ya hubiera sido coordinado.

## Plantilla para una nueva decisión o revisión

```markdown
### D-XX — Título
Fecha:
Estado: propuesta / adoptada / reemplazada por D-YY
Problema:
Evidencia (commit, informe, captura):
Alternativas consideradas:
Decisión y alcance:
Consecuencias y límites:
Criterio de revisión:
```

No borrar una decisión reemplazada: enlazar su sucesora y explicar qué evidencia
cambió. Distinguir elección de ingeniería, hipótesis y hecho medido.
