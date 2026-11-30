# Corte de desarrollo y ruta de cierre del plan maestro (10-nov-2026)

**Corte:** HEAD `daf2bdf`, sin Mac ni referencia externa. Este documento cierra
la sesión de desarrollo: no se inicia trabajo nuevo; se fija qué está hecho,
qué falta, en qué orden y cómo reanudar sin ambigüedad.

## 1. Veredicto

- **Ninguna fase R01–R05 está cerrada.**
- **H1 (port funcional):** el juego corre headless y macOS ya midió 59,94 fps,
  pero faltan replay Mac, aceptación runtime, R04 independiente, R05 Windows y
  sesión completa F7.
- **H2 (código recuperado):** 349/3801 cuerpos C, 298 comparadas, 47 integradas
  y 22 aceptadas. No es un porcentaje de juego; es inventario.
- El cuello de botella es **R01**, no un fallo del runtime.

## 2. Lo cerrado en esta sesión

| Área | Estado | Evidencia |
|---|---|---|
| EC94 | **12/12 handlers con C y verificador**; 527 casos | `r01-ec94-bcde`, `r01-ec94-remaining`, `r01-ec94-pair` |
| Callees `0C3B34`/EC94 | **77 casos**, 10 compuestos, 2 excluidos | `r01-callees-compose-2026-11-10` |
| `0A2060` natural | **12/12 sin IRQ y 12/12 con IRQ** | `r01-0a2060-natural-2026-11-10` |
| Caller A029 | **670 muestras EQUAL**; variante dispatcher 189/90 | `r01-a029-context-headless-2026-11-10` |
| R02 natural | 233/234/235 PASS; airthrow normal **178** | `r02-gate-233`, `r02-airthrow-normal` |
| R03 | Natural 0–7; 8/9/A/B/E/F despachados forzados | `r03-slot8-runtime`, `r03-forced-9bf` |
| F0 | 5 cortes aplicados en manifiesto/reachability | `f0-triage-2026-11-10` |
| F1 | Etiquetas F1 canónicas y analógicos ocultos | patches `0069`, `0070` |

Los PASS dirigidos **no** son aceptación runtime.

## 3. Lo que falta, en orden de dependencia

### A. Headless, sin Mac

1. **R03 overrides C** (siguiente cambio de código más rentable).
   - Existe un WIP no verificado: `recomp/devices/r03-overrides-wip-2026-11-10.patch`
     (adaptadores 8/9/A/B/F, wrapper E, registros y verificadores). Aplicarlo
     sólo en una rama de trabajo, revisarlo y compilar; no está aceptado.
   - Faltan cinco adaptadores, wrapper `_logged` de E y seis registros por
     dirección. 8 tiene lector `0x8C08E75E`; 9/A/B usan `0x8C084142`; **E/F no
     tienen lector identificado**.
   - PASS: override entra (`kofxi C override entered`), no sólo el handler
     guest; los seis slots siguen siendo forzados.

2. **R02 adaptador IRQ/FPSCR/reanudación**.
   - `uni_manual.cpp:1806-1833` no hace poll de entrada, ignora `calls->poll` y
     no propaga `pr`.
   - Implementar el helper en `uni_sec4_abi.h` con frame exacto: A031 `-20`,
     A03A `-24`; pre-cobrar 15/21 ciclos; poll de entrada y de `0x8C096792`;
     `NonLocalReturn` si `pr` cambia.
   - Comparar `r0,r15,pr,sr,fpscr,fpul,mach,macl,gbr,vbr,cycles,spc,ssr,sgr` +
     RAM + accesos, no el `Ctx` completo.
   - Bloqueo conocido: la referencia `devinterp` no hace poll en la entrada de
     callees; o se registra una referencia nativa de `0x8C096792`, o se limita
     el PASS a IRQ de entrada. Detalle:
     `r02-adapter-irq-gap-2026-11-10.md`.

3. **E2 `0CF610` en `078F80` — PASS dirigido**.
   - `cell_0cf610=96` y `coordinator_078f80=219`, `cell_c=1`,
     `original_callees=1` (`079130` sigue original); 4 escrituras y Ctx/RAM
     iguales. No hay aceptación runtime.
   - `HAL_MEM_TRACE` se compila en el target que compila `uni.c`; el stream
     observable de la celda son las escrituras (las lecturas fast no son
     observables). Detalle: `r01-078f80-e2-2026-11-10.md`.

4. **Composición de los cinco puentes R01**.
   - E1/E3 ya cubiertos. Faltan callees de `082616` (6), `076808` (6),
     `078F80` (`0CF610`, `079130`) y `08258C` (38 + tipo5), o exclusión
     justificada.
   - `092C28`/`086F54` no tienen C; decidir recuperación o exclusión.

5. **F0/F6**.
   - 5 cortes aplicados; siguen 5.700 unit/3.801 manifiesto/1.899 unit-only/
     1.204 mismatches.
   - `call_site_inventory`/`reachability` siguen en 3.791; regeneración
     bloqueada por el informe multi-dirección `0x8c0991be` y falta de Ghidra
     reconciliado.
   - No regenerar `kofxi.cpp` desde el unit hasta resolver over-merges.

6. **R03 semántica E/F**.
   - Sin lector no hay observable; no inventar consumidor. Mantener como límite
     documentado hasta encontrar una ruta o una captura natural.

### B. Externo, no hacer aquí

- **Mac:** replay completo con `uni_a029_context_regs` y variante
  `uni_a029_event_dispatch`/`uni_a029_0a2060_regs`; fixture natural de
  `0C3B34`; aceptación de los cuatro callsites.
- **Dojo/Flycast instrumentado:** referencia independiente R04/EQ-01.
- **Windows:** build con renderer, p50/p99, audio y fullspeed R05.
- **F7:** misma sesión/corpus por plataforma, mando físico, audio, flash.
- **F8/F9:** toolchain/hardware de consola y paquete/instalación/licencias.

## 4. Criterio de reanudación

Antes de escribir código nuevo:

```sh
git pull
make recomp-configure        # reaplica parches 0069/0070 y etiquetas F1
python3 scripts/kofxi/render_function_manifest_summary.py
```

Leer en este orden:

1. `docs/plans/plan-maestro-decomp-port.md` §2–§5.
2. `docs/reports/auditoria-distancia-plan-2026-11-10.md`.
3. `docs/research/runtime/r01-bridges-audit-2026-11-10.md`.
4. `r02-adapter-irq-gap-2026-11-10.md`, `r03-overrides-audit-2026-11-10.md`,
   `r01-e2-blocker-2026-11-10.md`.
5. `f0-triage-2026-11-10.md` y `r03-overrides-wip-2026-11-10.patch` (WIP).

## 5. Reglas para no repetir errores

- No declarar cerrada una fase por PASS dirigido, mismo-runtime o
  `KOFXI_STATE_HASH` sin referencia independiente.
- No cambiar `body_size_bytes` al entry siguiente; la convención validada es
  `rts`+delay (464/382/628/428/1.274).
- No ocultar diferencias de fetch/contexto en E2 con un comparador más laxo.
- No registrar overrides R03 sin verificar que entra el override, no sólo el
  handler guest.
- No usar `hal_mem` en cuerpos que el verificador compara por accesos
  ordenados sin un hook de memoria.
- Todo cambio de botones/escenarios usa `lp/hp/blowback/lk/hk/coin`; F1 muestra
  las funciones y oculta triggers/stick.

## 6. Estado de aceptación

- R01: **parcial**. Cuerpos y composiciones dirigidas; faltan puentes,
  natural de callees, replay Mac y aceptación.
- R02: **parcial**. Rutas naturales 233 y 178; adaptador IRQ y partida
  pendientes.
- R03: **dirigido**. Despacho forzado; overrides y semántica pendientes.
- R04: **preparación**. Hash ampliado; sin referencia independiente.
- R05: **bloqueado**. Sin host Windows.
- F4/F5/F6: **abiertos**; F7 parcial; F8/F9 bloqueados/parciales.
