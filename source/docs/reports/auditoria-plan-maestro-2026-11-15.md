# Auditoría del plan maestro (15-nov-2026)

Auditoría del [plan maestro](../plans/plan-maestro-decomp-port.md) reestructurado el 13-nov, contrastado con el overlay, los artefactos, los tests y el historial de git. **Artefactos:** solo receta; no se generó ningún artefacto nuevo. No se ejecutó ningún build ni replay del runtime.

## Receta y resultados

| Comprobación | Comando o fuente | Resultado |
|---|---|---|
| Tiers de C1 | conteo sobre `docs/decomp/kofxi/function_status.json` | 349 cuerpos con C: 179 T1, 110 T2, 60 T3; 7 `meets_tier: true`; 8 filas excluidas (R03); `accepted: true` en 0 filas. Coincide con el paquete C1 |
| Tests de sesión de P1 | `python3 -m unittest` de `tests/test_arcade_session.py`, `scripts/test_recomp_arcade_capture.py` y `scripts/test_check_arcade_expected.py` | OK (pytest no está instalado en esta máquina) |
| Gate de replay acotado | `scripts/check_arcade_expected.py --expected artifacts/arcade-runs/mac-p1-v2-20261114T221149/expected.json --run artifacts/arcade-runs/linux-p1-replay-docker-fixed-runner-20261115T155154` | PASS: 19.010 frames, 27 transiciones, 31 checkpoints, 3 anclas observadas y 4 no observadas |
| Gate completo | lo mismo con `--require-complete-anchors` | FAIL en `credit_accepted`: el esquema de eventos no tiene campo de crédito |
| Reparto del esfuerzo | `git log --since=2026-11-13`, 217 commits clasificados por palabras clave del asunto | ~154 C1, 15 P1, 14 P2, 13 host/build, 9 input lag Dreamcast, 3 C0, 1 C3, 1 revancha, 7 otros (aproximado) |

## Hallazgos y acciones aplicadas

1. **El esfuerzo se concentra fuera del camino crítico** (C1 frente a P1/P2). Es una observación; no se modificó el plan.
2. **Había un segundo frente lateral sin registrar** (input lag de Dreamcast junto al menú de revancha). Se aplicó el cambio: el input lag pasa a ser el frente lateral actual y el menú de revancha queda en pausa, porque sigue bloqueado localmente para M-GUI. El cambio está registrado en el changelog.
3. **El §4 estaba desactualizado:** la fila de sesiones seguía diciendo que en Linux la sesión se quedaba en `scene=0`. Se corrigió con enlaces al informe del replay corregido.
4. **Había párrafos fechados en el plan maestro (§2) y en P2**, en contra de la regla del §6. Se sustituyeron por reglas sin fecha con enlaces a los informes. Se eliminó del paquete P2 la lectura de `df` sobre `/var/lib/docker` como si fuera solo de Docker.
5. **Ruido en el changelog:** 150 líneas incrementales «C1 address-level tiers (14-nov)» se movieron verbatim a [`changelog-c1-tiers-2026-11-14.md`](../archive/changelog-c1-tiers-2026-11-14.md) y se dejó una línea puntero. Se comprobó que todos los enlaces del archivo resuelven.
6. **Informe huérfano** `docs/research/runtime/c1-tier-uni-leaves-2026-11-14.md`: no estaba en git ni enlazado, y lo sustituye `c1-tier-uni-callers-2026-11-14.md`, que es el que cita el overlay para las mismas 11 direcciones con el mismo resultado. Se marcó como borrador sustituido; no se borró.
7. **Al gate completo de P1 le falta un evento de crédito.** Se añadió al paquete P1 y a la acción siguiente del plan maestro como requisito previo a la nueva captura en Mac.
8. **El resumen generado no muestra los tiers**, y la fila «Aceptadas por escenario» no corresponde al campo `accepted` del overlay. Se registró como hueco de la tarea 1 de C0; queda pendiente el cambio de código.

## Límites

- No se volvió a ejecutar ningún replay, build ni verificador. Los PASS citados son de regresión acotada (mismo runtime) y no son resultados independientes.
- La clasificación de commits es heurística, a partir del texto del asunto.
- Las cifras de disco y de host no se volvieron a medir; consultar los informes fechados.
