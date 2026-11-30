# Estado completo del plan — 10 de octubre de 2026

Checkpoint de código y evidencia: `72b786b`. Este documento consolida el estado
registrado; no representa una nueva ejecución de todos los comparadores.
El [plan maestro](../plans/plan-maestro-decomp-port.md) mantiene los contratos de aceptación.
El [inventario exhaustivo JSON](estado-plan-2026-10-10.json) conserva cada tarea,
su texto, estado y línea de origen. Los conteos son tareas, no porcentajes de
código recuperado ni de gameplay terminado.

## Todas las fases

| Fase | Estado registrado | Cerradas / pendientes | Alcance y siguiente trabajo |
|---|---|---|---|
| F0 Inventario | Checklist cerrado | 8 / 0 | Manifiesto, procedencia, hashes, corpus y preparación reproducible. Mantener actualizado al añadir funciones. |
| F1 Laboratorio | Checklist cerrado | 9 / 0 | Fixtures aislados, accesos ordenados, límites, comparadores y controles negativos. Aplicar sus contratos a cada nuevo lote. |
| F2 Scripts y animación | Primera cadena cerrada | 8 / 0 | Cadena piloto, intérprete Sec4 e inventario de 157 destinos. Los demás handlers siguen como dependencias explícitas de F4; esto no cierra todos los scripts. |
| F3 Acción completa | Piloto cerrado | 3 / 0 | Ash B contra Oswald, selección cercana/lejana y hit/block/whiff: campos de jugadores coinciden durante 180 frames por escenario. No acredita equivalencia global de CPU, ciclos o RAM. |
| F4 Gameplay completo | En curso, incompleto | 7 / 9 | Pilotos de proyectiles, agarre y supercancel aceptados en su alcance. Falta generalizar los siete lotes detallados abajo e integrar el C con garantías temporales. |
| F5 Juego y servicios | Abierto | 0 / 8 | Coordinación, ciclo completo de partida, HUD, gráficos, audio, controles, persistencia e interfaces. El recomp jugable con audio y dos jugadores es infraestructura útil, no aceptación de esta fase. |
| F6 Retirar fallback | Abierto | 0 / 8 | Grafo completo, clasificación de dependencias, corpus extendido, exclusiones del emisor, ejecución sin intérprete y retirada del C++ generado como dependencia del código mantenible. |
| F7 Escritorio | Abierto | 0 / 7 | Matriz de plataformas, builds reproducibles, comparaciones entre arquitecturas y medición de frecuencia, rendimiento y latencia. |
| F8 Switch / PS4 | Abierto | 0 / 7 | Toolchains y dispositivos, núcleo mínimo, presupuestos, adaptadores y aceptación en cada consola. |
| F9 Entrega | Abierto | 0 / 6 | Empaquetado, licencias, instalación, aceptación publicada, regresiones y diagnóstico reproducible. |

Evidencia de F3: [informe de cierre](../research/runtime/f3-closure-2026-10-10.md).
Los requisitos completos de F0–F9 permanecen en el plan maestro y en el JSON.

## F4: condiciones necesarias para terminar

| Lote | Evidencia disponible | Falta para aceptar el lote |
|---|---|---|
| Movimiento y estados | Seis controles Ash/Iori de salto/contacto | Caminar, agacharse, aterrizar, orientación y transiciones con C y comparación por frame; ambas posiciones y límites. |
| Input de combate | Ash B; comandos Ash/Iori/Shen reproducidos | Buffers, prioridades, ventanas y restricciones; aceptación y rechazo en el mismo instante lógico, incluyendo contexto CPU. |
| Contacto | Hit/block/whiff, choque de proyectiles, Ash 189, Shen 206→207, controles aéreos | Más receptores, esquinas, vulnerabilidad, agarres y excepciones de roster; explicar los frames observados de Sans Culottes después de impacto. |
| Combos y recursos | Shen 207→216, P1/P2 y dos rivales; límites 111/112/113 y desglose de daño | Gates y coste exacto de supercancel, otros cancels, barras, hitstop/hitstun, escalados y redondeos, con controles que separen causas. |
| Equipos | Preparación de selección y orden por driver | C recuperado y equivalencia de líder, cambios y Quick Shift; estados y recursos en condiciones normales y límite. |
| Personajes | Censo de 43 UNI y pilotos | Matriz personaje × mecánica × condición; justificar clases compartidas y verificar cada excepción, scripts y callbacks necesarios. |
| IA y partida | Tus capturas Arcade y replays reproducibles | CPU, temporizador, derrota, victoria y progresión con C recuperado y secuencias equivalentes. |

Pendientes transversales: Sec4 y callbacks por lote; corpus F3 como regresión
por integración; ambos jugadores, orientaciones, suelo/aire y esquinas;
contrastar intención PS2 con contrato SH-4; activar C por módulos aceptados y
medir cuánto depende todavía del código traducido.

El inventario histórico de Sec4 registra 14 hojas verificadas, A002/A003/A029
parciales y 140 destinos sin C. Los helpers recuperados después no se cuentan
como handlers cerrados automáticamente. Véase la
[auditoría acumulada](../research/runtime/f4-closure-audit-2026-10-10.md).

## Último avance: escenas, limpieza y solicitudes

Se recuperaron el dispatcher de escenas y dependencias de continuación,
reset de tareas, limpieza de objetos, cola, traslado, consumidor, envío y
confirmación. Hay comparaciones de retorno, accesos RAM ordenados y RAM completa
salvo pila privada en los dominios expresamente documentados.

- Selector/dispatcher: 11.264 casos de dependencias, 8.192 de composición y
  88 llamadas sobre 44 RAM originales.
- Cola y liberador: 1.200 casos dirigidos cada uno; copia20: 104.
- Traslado/copia14: 2.688 casos.
- Consumidor/envío: 44 RAM originales y 96 fixtures dirigidos.
- Confirmación: 42 RAM válidas y ocho counts; dos snapshots frame0 rechazados
  por precondición. No se cuentan como éxitos.

[Composición de envío](../research/runtime/f4-request-sender-composition-2026-10-10.md).
Persisten callees originales explícitos: `0A0648`, `021DFE`, `0336A8`,
`04BE14`, `01BB58`, `0320DC` y `058D0C`, según la ruta.
El C nuevo de esta cadena no está activado en boot; siguen abiertos ABI,
SR/IRQ, dominio ampliado y receptor. La observación RAM no sustituye esos contratos.

### Evidencia temporal ya obtenida

Replay de 7.400 frames de tu segunda captura: cero diferencias en los campos
comparados de inputs, pad1, escena, contador, fighters y actors.
La ventana 7300–7399 contiene 18 eventos de solicitudes y dos cadenas emparejadas:

| Opcode (decimal) | Encolado / paquete / envío | Confirmación | Contador |
|---|---|---|---|
| 34 | Frame 7351 | Frame 7352 | 826 |
| 18 | Frame 7360 | Frame 7360 | 827 |

Ambas usan el sistema `8C154260`, entrada exacta a `0556F0` y limpieza del count
de salida. Esto prueba el movimiento y la relación temporal de contadores en
esas rutas. No prueba ejecución del opcode por el receptor ni acknowledgement
individual. Opcode18 precede al dispatcher7384: no atribuirlo al callback7385.

Por separado se probó dispatcher7384 → registro de `0D1D60` → callback7385 →
setter de escena0308, con la misma tarea. Falta cerrar el resto del callback.

Fuentes: [resultado temporal JSON](../research/runtime/f4-request-transfer-temporal-2026-10-10.json),
[comparación del replay](../research/runtime/f4-request-transfer-replay-comparison-2026-10-10.json)
y [continuación de stage](../research/runtime/f4-scene-continuation-stage1-2026-10-10.md).

## Orden para continuar sin perder el alcance

1. Usar las RAM y trazas existentes para seguir `01BB58`/`0320DC`, estado
   `04BE14`, notificador `058D0C` y receptor; atribuir callers cuando sea necesario.
2. Completar `0D1D60` y limpieza `0A0648`; probar causalidad de progresión real.
3. Resolver ABI/SR/IRQ y activar cada módulo únicamente con su aceptación y
   regresiones. Registrar explícitamente dependencias originales restantes.
4. Retomar la matriz amplia de combate, equipos y roster. La cadena de solicitudes
   ayuda a progresión, pero por sí sola no cierra esos lotes.
5. Cerrar cada fila de F4 con evidencia del alcance completo; después avanzar a F5.

No hay evidencia para declarar F4 terminado hoy. Tampoco hace falta otra run
manual por ahora: conservar y explotar las capturas existentes primero.

## Almacenamiento y recuperación

Hay aproximadamente **6 GB libres** tras la limpieza. Se borraron 1.269 `.vram`
derivados de `artifacts/versus` y `artifacts/uni-decomp/ash-versus` (9,91 GiB
lógicos; no equivalen a espacio físico liberado). Se deduplicaron 704 archivos
idénticos mediante Btrfs, con comprobación de contenido; sus rutas y datos se
conservan y las escrituras posteriores son independientes por copy-on-write.

Se preservaron RAM, inputs, escenarios, informes y las capturas Arcade originales
`20261010T020041.480546Z` y `20261010T140935.195789Z`. No borrar `.gz` suponiendo
que existe copia sin comprimir. Los replays que necesiten los VRAM derivados
borrados deberán regenerarlos; las comparaciones RAM conservan sus fixtures.

Reproducción, límites y siguiente sesión:
[handoff](../research/2026-10-10-handoff-f4.md). Los recibos de limpieza de esta
sesión están en `/tmp/kofxi-vram-cleanup-2026-10-10.json`,
`/tmp/kofxi-identical-artifacts-2026-10-10.json` y
`/tmp/kofxi-dedup-result-2026-10-10.json`; `/tmp` no es archivo permanente.
