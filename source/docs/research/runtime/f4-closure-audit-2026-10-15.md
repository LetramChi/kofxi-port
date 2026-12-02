# Auditoría de cierre de F4 - 15 de octubre de 2026

Auditoría pedida al agente `plan-advisor` sobre el estado de F4 tras el commit `1d5cac4` (lote de
equipos: Quick Shift y Saving Shift), **completada aquí** con lo medido después en
`51b4173` (tamaños de tabla del selector y coste de los cambios), `ee232ce` y `fc9d90a` (banderas del
resultado y la tabla que decide su condición) y `5a0522d` (sondeo del productor de entrada del lado
CPU).

## Veredicto

**F4 sigue incompleta.** Lo que rige su cierre son los **siete lotes del plan maestro**
(`docs/plans/plan-maestro-decomp-port.md:227-240,475-476`), no la aceptación de sus pilotos ni la
ejecución sin intérprete. Ninguno de los siete lotes completos está cerrado.

Límite transversal de **todo** lo que sigue: las corridas son el conductor de versus o replays de
arcade con el arranque por defecto; **no acreditan equivalencia C-vs-SH-4 de contexto CPU, de RAM
global, de interrupciones ni de ciclos**. Cada documento de evidencia lo declara en su sección de
límites.

## Estado por lote

| lote / ítem | fuente | estado | evidencia | qué falta |
|---|---|---|---|---|
| Quick Shift y Saving Shift: alcanzar y comparar las dos mecánicas | M:233; `f4-mechanic-matrix-spec.toml:331-345,512-526` | **casos medidos** | `f4-quick-saving-shift-2026-10-15.{md,json}`; `f4-teams-shift-corpus-2026-10-15.json` | nada para esos dos casos |
| Equipos completo: líder, orden, cambios y situaciones límite | M:233 | **no cerrado** | reglas de orden/líder y relevo (`f4-teams-rules-2026-10-11.md`), shifts (`f4-quick-saving-shift-2026-10-15.md`), **coste exacto** (−112 / −224 / 0) y su **límite** medido almacén por almacén (§5.ter: el cobro cae en el frame del cobro, no en el de la pulsación; 223 en el cobro no cobra, 224 sí) | generalización justificada de lo medido a otras clases de situaciones límite (la ventana de confirmación de otros ataques, el gasto por golpe, el relevo por KO) |
| Rama arcade de derrota: observar KO propio, tiempo y diferenciarlos | `2026-10-13-estado-y-punto-de-reinicio.md:47,53-62` | **recorrido observable + causa atribuida** | `f4-arcade-defeat-branch-2026-10-15.{md,json}` (§7.bis, §7.quater y §8.2) | etiqueta visual de cada pantalla; nada más en el camino observable (el lector del word de ronda quedó **atribuido y validado**: lecturas de 16 bits en `+8`/`+10` de `r3` desde `0x8C07719x`-`0x8C0773Cx`, §8.2) |
| IA y partida: victoria, derrota y progresión reproducibles | M:235,445-469 | **no cerrado** | router atribuido y banderas con escritor identificado (`f4-arcade-defeat-branch-2026-10-15.md:216-247,268-330`) | semántica causal completa, nombres de pantalla, repetición en otros combates y progresión arcade con seed fijado |
| Decisiones de CPU: localizar la función que las sintetiza | M:235 | **no cerrado** | primer sondeo (`f4-ai-match-plan-2026-10-11.md:§2.2`): el `+0x498` del CPU activo sólo recibe la marca compartida `\|0x80` de `0x8C079226` | **la función decisora sigue sin atribuir**; siguiente paso: misma corrida con el `+0x498` de los dos lados |
| Selector de acción: los otros tamaños de tabla | M:237-240 | **ejercitado sólo el 6** | `f4-selector-table-sizes-2026-10-15.{md,json}`: 226 selecciones del tamaño 6 (los seis índices) en la celda aceptada; 0 del 8 en 12 escenarios | activación **natural** del gate `0x20000` de la tabla de 8 (hoy sólo cobertura forzada del verificador) y la equivalencia temporal/contexto CPU del selector |
| Reloj real y fin por tiempo | M:235; `2026-10-13-...:47` | **observación y celda de timeout** | `f4-mechanic-matrix-spec.toml:461-475`; `f6-nointerp-matrix.json` | no falta localizar el reloj; sigue pendiente el cierre conjunto de resultado/progresión |

## Herramientas nuevas que quedan en el repo

- `scripts/calibrate_versus_buttons.py` — calibra los nombres de botón contra el juego.
- `scripts/sweep_versus_action_frame.py` — barre el frame de una pulsación sin repetir guiones a mano.
- `KOFXI_UNI_WATCH_WORDS` (`recomp/devices/uni_probe.cpp`) — registra cada escritura que cambia una
  palabra vigilada, con PC, valor viejo y valor nuevo; preservada por el runner de arcade.
  **Regla de uso aprendida**: acotar la ventana por frame contra `actors[]`, porque vigilar por
  dirección no atribuye una estructura.

## Pendientes de esta auditoría

- Los siete lotes de F4 (tabla de arriba); el veredicto no cambia por los commits del 15 de octubre.
- La auditoría no re-ejecutó builds ni comparadores: los `PASS` citados son resultados registrados.
