# Auditoría de distancia al plan maestro (10-nov-2026)

**Corte:** HEAD `a4b86ab` (antes de `d6a0bd9`). Auditoría de solo lectura sobre
plan, manifiesto, índice e informes fechados. Entorno: headless/recomp; Mac,
Flycast/Dojo y hardware Windows no disponibles.

## Veredicto

- **Ninguna fase R01–R05 está cerrada.**
- **H1 (port funcional):** cerca en lo jugable, bloqueado en la aceptación. El
  runtime ejecuta el juego con el ROM original y macOS mide 59,94 fps; faltan
  replay Mac con overrides, aceptación natural de R01, referencia independiente
  R04, R05 Windows y sesión completa F7.
- **H2 (código recuperado):** lejos. 342/3801 cuerpos con C, 291 comparadas,
  36 integradas y 22 aceptadas por escenario. No es un porcentaje de juego.

## R01 (lote principal)

| Criterio | Estado | Qué falta | Entorno |
|---|---|---|---|
| 5 puentes `082616/0844FC/08258C/076808/078F80` | abierto | diferencial/composición o exclusión justificada | headless |
| Núcleo + callees/EC94 | parcial | EC94 B/C/D/E (`5238/53E0/4F9C/59E0/4D9C`); `092C28/086F54` sin C; fixture natural e IRQ real de callees; reanudación | headless / Mac |
| Replay completo con overrides | no ejecutado | guía Mac `f76979d9…`, hash EQUAL, `scene!=0`, entries>0 | Mac |
| Escenario natural de los 4 callsites con overrides | no ejecutado | misma sesión Mac con contadores >0 | Mac |
| Manifiesto/regresión | parcial | `call_site_inventory`/`reachability` stale 3791; reconstruir Ghidra | infra externa |

PASS dirigidos existentes (EC94 277, IRQ callees 37/37, `0C6338` natural/IRQ,
`0A2060` 189/189, etc.) no sustituyen los criterios 3/4.

## R02 / R03 / F4

- **R02:** ruta natural 233/234/235 PASS con `j.63214,63214+E`, P1 en el aire,
  pasos de 2F y medidor ≥224; A031 entries=28. No hay hash de estado en esa
  corrida natural (solo acciones); faltan control airthrow normal `C/D`,
  A03A natural, IRQ/FPSCR, registros volátiles y partida. El forwarder está en
  C, pero su aceptación sigue siendo forzada.
- **R03:** selector corregido: ningún nibble natural >7; `0x8064` despacha 6/4;
  runtime natural 0–6. 8/A/E solo se forzaron y ejecutan el handler **guest**
  (no hay override C); 9/B/F ni se despacharon. Faltan semántica/consumidores
  (E/F sin lector) y partida.
- **F4:** 26 celdas dirigidas (8 personajes) más esquina, saltos, OTG y
  judgement; no hay matriz de 40, input fino, throws/airthrows, hitstop,
  guard cancel, rolls, IA/RNG ni ~22 jugables.

## R04 / R05 / F7–F9

- **R04:** preparación. El hash cubre RAM/VRAM/`Ctx`/ARAM; no flash/BIOS/RTC,
  dispositivos ni audio; no hay referencia independiente alineada. EQ-01 tiene
  lado recomp y comparador de dominio, pero falta la corrida original con los
  mismos inputs y contraste por frame/tarea.
- **R05:** bloqueado. Sin host Windows/Wine/VM; baseline heredada 0,70–0,75× con
  ventana y 1,07× headless, con plazos incumplidos. No es aceptación.
- **F7:** parcial (macOS, Linux y Windows smoke). Falta el mismo corpus y una
  sesión completa por plataforma/arquitectura, mando físico, audio juzgado,
  escritura de flash y comparación por frame.
- **F8:** bloqueado externamente (sin toolchain/hardware/backend de consola).
- **F9:** parcial. Hay parches, `romset`/`verify-rom` y reproducción desde cero;
  faltan paquete autónomo, instalación limpia, plataformas soportadas y
  inventario de licencias/avisos (GPLv2 del runtime, MIT/BSD/LZMA de terceros,
  datos del juego no distribuibles).

## Próximos lotes

**Headless, por valor:**
1. EC94 B/C/D/E; `4D9C` incluye IRQ interno.
2. Componer los callees de `0C3B34` que ya tienen C y decidir `092C28/086F54`.
3. R02: medir airthrow normal `C/D` y añadir IRQ/volátiles.
4. R03: forzar 9/B/F y localizar consumidores de E/F.
5. F0: triar 1.204 size mismatches y over-merges.
6. R01.1: diferenciales de los cinco puentes.

**Externo, por dependencia:**
- Mac: replay completo con overrides y fixture natural de `0C3B34`.
- Dojo/Flycast instrumentado: referencia independiente R04.
- Windows: build con renderer y aceptación R05.
- Hardware/sesión: F7 completa; F8/F9 después.

## Actualización posterior (segundo corte)

- **EC94:** los 12 handlers tienen C y verificador (277 + 250 casos).
- **Callees `0C3B34`:** 77 casos, 10 compuestos y 2 excluidos.
- **`0A2060`:** fixture natural 12/12 sin IRQ y 12/12 con IRQ.
- **R02:** airthrow normal 178; hueco IRQ del adaptador documentado.
- **R03:** slots 8/9/A/B/E/F despachados forzados; overrides C pendientes.
- **F0:** cinco cortes aplicados en manifiesto/reachability.
- **E2:** PASS dirigido (`cell_0cf610=96`, `coordinator_078f80=219`); `079130` sigue original, sin aceptación runtime.


- **EC94 B/C/D/E:** `5238/53E0/4F9C/59E0/4D9C` recuperados y verificados
  (250 casos, 2250 guards, IRQ interna de `4D9C`). Los 12 EC94 tienen C;
  siguen sin ejecución natural. Corte de esta auditoría: `a4b86ab`.

## Correcciones documentales aplicadas

- Plan: estado de R03 (ningún nibble natural >7; 8–F forzados), IRQ de callees
  (sintético PASS, falta fixture natural), criterio 2 con `092C28/086F54`.
- Plan/nota de audio: bloqueo de callsites resource-table marcado como superado.
- Plan: cifras del generador marcadas como corte pre-lote (hoy 342/291).
- Inventario: 3791 marcado como pre-lote (actual 3801).
- `r01-dispatch-tables`: 12 filas EC94 ya en el manifiesto.
- `r01-c3b34-callees`: `0939B0`/`BF808` sí tienen adaptador/override.

## Evidencia de la auditoría

- Plan: `docs/plans/plan-maestro-decomp-port.md`.
- Resumen/manifiesto: `docs/decomp/kofxi/function_manifest_summary.md`.
- R01: `r01-ec94-remaining`, `r01-0c3b34-irq-callees`, `r01-0c6338-irq`,
  `r01-0a2060-*`, `r01-transitive-closure`.
- R02/R03/F4: `r02-gate-233`, `r03-slot8-runtime`, `r03-extras-consumers`,
  `f4-corner`, `f4-cycle-bisect`.
- R04/R05/F7: `state-hash-r04`, `r05-windows-not-measurable`, `f7-macos-*`,
  `f7-linux-headless-soak`, `eq01-*`, `f7-f9-scope`.
