# Histórico del plan maestro — corte previo a la reestructuración del 13-nov-2026

> **Documento histórico, no orden de trabajo vigente.** Conserva íntegro el plan
> maestro tal como estaba el 2026-11-13 (última actualización de contenido: 12/13-nov),
> con su preámbulo fechado, las secciones R01–R05 y F0–F9 y el historial.
> La fuente rectora es el [plan maestro vigente](../plans/plan-maestro-decomp-port.md);
> las referencias a «§2», «§3», «§5» o «Retomar R01» en informes anteriores al
> 2026-11-13 apuntan a este archivo. Sólo se adaptaron los enlaces a su nueva ubicación.

---

# Plan maestro: decompilación mantenible y port multiplataforma de KOF XI

**Documento rector del proyecto. Consolidado: 2026-10-26; actualizado: 2026-11-12.**

**Navegación consolidada, 2026-11-02:** [mapa y especificaciones del repositorio](../specs/README.md)
separa UNI/webapp, C propio y DreamRecomp. La [auditoría documental](../reports/orden-documental-2026-11-02.md)
registra fuentes, correcciones y límites. En ese corte no modificó R01–R05 ni
aceptó nuevas funciones; el manifiesto permaneció sin cambios. Las cifras de
entonces se contrastaron con su resumen generado, sin reejecutar pruebas.

**Adopción OpenSpec y archivo, 2026-11-02:** [OpenSpec](../../openspec/README.md)
contiene cinco capacidades y 32 requisitos en el cambio documental de adopción,
validado estrictamente y pendiente de aceptación humana/sincronización. La
[auditoría previa](../reports/openspec-y-archivo-2026-11-02.md) conserva el
diagnóstico anterior de falta de raíz; el [informe de adopción](../reports/adopcion-openspec-2026-11-02.md)
registra el nuevo resultado. Los cortes históricos y el handoff están en
[docs/archive/](../archive/README.md). En ese corte no cambió R01, prioridades
ni inventario.

**Plan de producto web, 2026-11-02:** a petición del usuario se documenta
[build-kofxi-combat-atlas](../../openspec/changes/build-kofxi-combat-atlas/proposal.md),
con [comparación de referencia y brechas](../reports/comparativa-atlas-mvc1-kofxi-2026-11-02.md).
Propone atlas informativo, evidencia y laboratorio por etapas; los quick wins
locales del 2026-11-02 (reloj visual, enlace del visor y controles del playground)
se registran en el [informe de implementación](../reports/quick-wins-webapp-2026-11-02.md).
No cambian R01–R05. El primer atlas puede usar datos existentes sin esperar H2;
las afirmaciones de ventaja/castigo y predicción exigen capturas/reglas verificadas.
Los bloqueos nuevos de CPU/runtime se registrarán aquí antes de repriorizar el port.

**macOS, 2026-11-05:** con Apple clang 21/arm64 se configuró y compiló
`kofxi_boot` sin renderer, pasan `kofxi.devices` y `kofxi.resume`, y dos corridas
headless (3651 y 1500 frames) terminan con 0 destinos sin traducir y 0 accesos
sin mapear. Se corrigió la aplicación de parches CRLF y se añadieron los presets
`darwin-arm64-clang-release` y `darwin-arm64-vulkan-release`. Con Vulkan/MoltenVK
la ventana y la presentación funcionan: 130 frames, screenshot 640×480 del aviso
de arranque y render offscreen con 80 texturas/0 fallos. El input scriptado
`--press` traduce Start/A en el `AwPad` y avanza warning → SEGA → SNK → título
con créditos, offscreen y en ventana. El teclado físico llega por SDL3 y el
`AwPad`: inserta moneda, consume el crédito con Start, atraviesa el tutorial,
elige equipo y llega al VS; el combate se verificó offscreen (`STAGE 04`, frame
9000). Sigue abierto mando físico, audio de dispositivo, un combate jugado de
principio a fin, sesión completa y comparación por frame. Rendimiento medido el
mismo día con el ROM original: 59,94 fps sostenidos con ventana durante 10 000
frames de combate (0,14 s de deriva en 167 s), 2,5× sin límite de presentación y
4,1× headless; el 1,0× con vsync es pacing, no fullspeed, y la medición no
cierra F7/R05. Se detectó y corrigió que el payload del runtime se había
regenerado desde un zip modificado que anula dos funciones; el decomp y el
manifiesto ya eran del ROM original. La
flash de 128 KB carga y falla cerrado ante un archivo inválido; su escritura
sigue sin ejercitarse. El menú de sistema (F2/P) elige modo
arcade/versus/training, escala, filtro, presentación, contador de FPS y salida,
con `settings.txt` persistente. Detalle:
[informe headless](../research/runtime/f7-macos-headless-2026-11-05.md),
[informe ventana](../research/runtime/f7-macos-window-2026-11-05.md),
[informe input](../research/runtime/f7-macos-input-2026-11-05.md),
[informe input físico](../research/runtime/f7-macos-physical-input-2026-11-05.md),
[informe de rendimiento](../research/runtime/f7-macos-performance-2026-11-05.md)
e [informe de flash](../research/runtime/f7-macos-flash-2026-11-05.md).

**Reconciliación de inventario, 2026-11-05:** el manifiesto pasa de 3754 a
**3791 direcciones** y de 3750 a **3791 tamaños conocidos** (0 desconocidos).
Se añadieron 37 entradas (25 del dispatcher `0C6338`, un destino directo y 11 de
la región `0C0D67xx`), se corrigieron 13 tamaños existentes del mismo bloque y
se resolvieron los cuatro tamaños pendientes. Llamadas y alcanzabilidad se
actualizaron: 10281 sitios, 3207 funciones potencialmente vivas y 584 candidatas. Detalle,
método y límites: [informe de reconciliación](../reports/reconciliacion-inventario-0c6338-2026-11-05.md).

**Linux headless y R01, 08-nov:** se preparó un set válido desde el `kofxi.zip`
local (mrom originales; `fmem1.dec` restaurado desde la muestra original del
repo, SHA-256 `6374d8cf…`), se inicializó el submódulo y se compiló
`kofxi_boot` con gcc 12.2 en Docker con el preset `linux-x86_64-release`, sin
Vulkan/SDL. Pasan `kofxi.devices` y `kofxi.resume`; una corrida headless de 600
frames termina con 0 destinos sin traducir y 0 accesos sin mapear (1,1× tiempo
real). En R01, 23 escenarios A029 con traza calls-only (164 512 frames,
868 946 llamadas) reproducen las dos fronteras ya conocidas
(`0A2424→0A377A` y `0A242E→0C6338`, 9+9 en cada uno de los dos saving-shift)
y mantienen en 0 los cuatro callsites pendientes
`0A23FE/0A24C8/0A24EE/0A24F8`. Es una repetición headless reproducible, **no**
una captura de estado post-retorno ni un desbloqueo de R01.
Detalle, receta y límites:
[informe Linux headless](../research/runtime/r01-linux-headless-2026-11-08.md).

**R01, guardas, 09-nov:** el análisis del código emitido separa las ramas de
`0A2060`. `0A2424/0A242E` exigen `SP+24 & 0x08000000` y
`u32[SP+132+1500] == 0`; `0A23FE` es la misma guarda con ese word distinto de
cero. `0A24C8/0A24EE/0A24F8` salen de `0A2464`, la rama sin `0x08000000`, y
dependen de `0x02000000`. La captura de frame 1040 tenía `SP+24=0x10000605`,
así que tomó `0A2464`. El corpus CPU-vs-CPU de 7 escenas (5 completas) no
reprodujo la ruta resource-table: solo llamó a `0A2060`. El saving-shift sí
reprodujo las dos fronteras conocidas (9+9) y la captura de retorno confirmó
`SP+24=0x08000109`, `SP+132=0x8C19711C` y `u32[SP+132+1500]=0`, por eso toma
`0A2424/0A242E`. Para `0A23FE` falta el mismo estado con `SP+1500 != 0`; para
`0A24C8/0A24EE/0A24F8`, el productor de `0x02000000`. El saving shift de
**hit** (`305→74→72`) sí entra a `0A2424/0A242E`; el de **block**
(`49→70→64`, AC en 2412/2415) no. El **guard cancel blowback** (`49→167`, E en
2412) sí entra, pero solo 1+1 en la rama conocida; los rolls (`49→61/62`) no.
Ninguno alcanza los cuatro sitios pendientes. El arcade built-in con flash
unlocked llega a pelea (~4901) pero solo hace 16 llamadas a `0A2060` y ninguna
a los pendientes; probablemente omite la selección manual del replay original.
La vía pendiente es la entrada/flash freeplay original o una sesión manual
([guía de captura](../guides/captura-arcade-r01-2026-11-09.md)). Detalle:
[informe de guardas](../research/runtime/r01-resource-guards-2026-11-09.md).
En ese corte no había todavía ruta nueva ni aceptación.

**R01, captura manual, 09-nov:** la grabación Arcade manual
`r01-manual-20261109-02` (24 000 frames, commit `2c447f1`) reproducida headless
con calls-only (455 058 llamadas, 3 976 entradas a `0A2060`, 0 destinos sin
traducir y 0 accesos sin mapear) reproduce los cuatro callsites pendientes:
`0A23FE→0C6338` 2 (frames 7939/7941), `0A24C8→0C6338` 10 (7699–7708),
`0A24EE→0A377A` 59 y `0A24F8→0C6338` 59 (10289–23612), además de los controles
`0A2424/0A242E` 67+67. En los retornos: `0A23FE` da `SP+24=0x48000109` con
`u32[SP+132+1500]=0x8C191A20 != 0`; `0A24C8` da `0x4200030F` (sin
`0x08000000`, con `0x02000000`) y `!= 0`; `0A24EE/0A24F8` dan `0x42000103`
con `= 0`. El ancla `0A2424/0A242E` en la misma sesión reprodujo `0x08000109`,
`SP+132=0x8C197594` y `SP+1500=0`, igual que el informe de guardas. Esto
sustituye el bloqueo de «estado no encontrado» por el trabajo de fixture y
contraste; **no cierra R01** ni retira puentes. Detalle y límites:
[informe de captura manual](../research/runtime/r01-arcade-manual-2026-11-09.md) y
[JSON de guardas](../research/runtime/r01-arcade-guards-2026-11-09.json).

**Replay Linux de la captura, 09-nov:** la copia versionada (solo `inputs.csv`
y `session.json`) ya deriva los flashes desde los defaults del repo, pero el
build Linux headless completa 24 000 frames en `scene 0` y no llama a
`0A2060/0A377A/0C6338`; la diferencia se atribuye al flujo de entrada o a estado
de `save/`/`settings.txt` no versionado. No invalida la captura macOS ni crea
fixtures. Detalle:
[informe de replay Linux](../research/runtime/r01-arcade-replay-linux-2026-11-09.md).
Para regenerar solo las guardas sin snapshots de 16 MiB existe
`scripts/capture_r01_guards.py`.

**R01 lateral `0A377A`/`0A3806`, 09-nov:** sin esperar la grabación se
verificaron y compusieron dos callees de la frontera conocida. `0A377A`
mantiene su C y ahora tiene oráculo de coste 24; `0A3806` pasa a `compared`
con coste 38 (contexto nulo)/40 y valor de ciclos comprobado, incluido el 24 de
la hoja. El adaptador ABI `call_parent_actor_context` se compara en 1536 casos
con Ctx/FPU/ciclos/16 MiB de RAM/accesos ordenados y se registra opt-in bajo
`KOFXI_C_CREATION_CHAIN`; sigue apagado por defecto. La activación runtime no
llegó a versus (boot timeout con la misma firma que el control), así que no hay
aceptación de escenario. La captura manual posterior ya reproduce los cuatro
callsites; falta convertirlos en fixture y contrastarlos. Detalle:
[informe lateral](../research/runtime/r01-lateral-0a377a-0a3806-2026-11-09.md).

**R01 lateral, getters de estado, 09-nov:** `0BC6D4`, `0BC714` y `0BC734`
(8 bytes cada uno) pasan a C como lecturas de una word en `0x8C35BD38/48/50`,
con contrato de coste 4 y lectura ordenada. Son destinos del dispatcher
llamados desde `0A19E0/0A1F0E/0A22AE/0A2E66`; el verificador cubre 15 casos y
no sustituye la aceptación de esos callers. Detalle:
[informe de getters](../research/runtime/r01-state-globals-0bc6d4-2026-11-09.md).

**R01 lateral, limpieza de objetos, 09-nov:** `0A082E` y `0A0906` pasan a
`compared` con 78 casos sintéticos que cubren sus dos modos y el barrido de
listas, usando los puentes reales `0A0648`/`0x8C01CFA8`/`0x8C0336A8`, accesos
ordenados y RAM completa salvo la pila privada. Es la rama de sistema nulo
(ruta de error): el camino de cola con éxito, la activación natural y R01
siguen abiertos. Detalle:
[informe de limpieza](../research/runtime/r01-object-cleanup-0a082e-2026-11-09.md).

**Reconciliación de comparadas, 09-nov:** 41 cuerpos ya ejecutados por
`kofxi_verify_uni_resolvers` —11 Sec10, 29 `uni_script_*` y
`uni_place_object_from_source`— estaban en C pero sin `compared` en el
manifiesto. Una traza opt-in de funciones ejecutadas
(`KOFXI_VERIFY_TRACE_FUNCTIONS`) confirmó sus casos y el comparador genérico
(retorno cuando está definido, accesos intercalados y ventana de actor/RAM).
No se marcan integradas ni aceptadas, y el comparador no cubre 16 MiB
completos, ciclos, IRQ ni partida. Detalle:
[informe de reconciliación](../research/runtime/r01-resolvers-reconcile-2026-11-09.md).

**MUGEN como checklist, 09-nov:** se resumieron tres ports MUGEN de Ash,
Shen y Oswald (`scripts/analyze_mugen_characters.py`). No son datos originales
ni se importan: sirven para enumerar categorías que conviene buscar en
Sec4/Sec5/Sec10/Sec18 (ventanas de entrada y prioridad, `guardflag`/`hitflag`/
hittime, constantes de movimiento, efectos, sonidos y cajas). El sidecar de Ash
solo tiene 2/642 filas con daño de golpe y 0 de blockstun/hitstun, así que la
lista es una hipótesis de trabajo, no una aceptación. Detalle:
[estudio cruzado](../research/uni-mugen-crosscheck-2026-11-09.md). El análisis
se amplió al LDM de Shen (`actionID 220`, raw 70 frames): el port no modela OTG
(`hitflag MAF/AP`, sin `D`) ni el buff/nerf, y el handler `A072` sigue sin C;
hace falta un trial controlado. Detalle:
[LDM de Shen](../research/runtime/shen-ldm-otg-2026-11-09.md). No cambia
R01–R05.

El mismo informe se amplió (09-nov) con Kim 22D (`194`), Whip 421P (`199`),
Silber 236236B/D (`204/205`), Duck 2C (`208/209`, candidato; `234` con la
misma huella que Malin) y Kensou LDM (`204`, OTG por proyectil creado). El
modelo vigente es **OTG = caja que llega al suelo ∧ permiso de golpear
caído**: la geometría es necesaria pero no suficiente (el 2B `93` tiene fondo
−4/−6 y no hace OTG), y el permiso no está en `flags2`/`hbf`/`xflags`/payload
E. Hallazgo lateral: el byte +0 de la caja (`visual_param`) es el **índice del
registro de ataque** en Sec3 (Ash 5B `visual_param=6` → `record_index=6` → byte
+3 = 7 = daño base), lo que enlaza Sec10 con la tabla de parámetros.

**Saltos medidos en runtime, 10-nov:** los cuatro tipos de salto de Ash
quedan separados por actionID (normal 11-13, hop 14-16, hyper hop 17-19,
super/high 20-22) con 4F de startup y aterrizajes 23/24/25. La física medida
da la misma gravedad para todos (≈1,2 u/F²) y sólo dos impulsos verticales:
normal/super 35F y 181 de altura; hop/hyper 24F y 84. La diferencia
normal↔super y hop↔hyper es horizontal (vx ≈6,15 → 9,89 y 6,13 → 9,23), no
vertical. Los ataques aéreos se mapean en cuatro bloques de 12:
normal 100-111, hop 112-123, hyper hop 124-135 (éstos con hurtbox
`counterVuln`, es decir counter-hit) y super/high 136-147. El E aéreo es la
excepción: normal y super comparten 161-163 y hop/hyper comparten 164-166
(medido en Ash); su bloque hop/hyper también es counter-hit. El grafo es
universal para los 40 personajes catalogados: los 43 sidecars se revisaron y
los 40 jugables tienen los estados 8-25, los 48 ataques 100-147 y los E
161-166 con la misma forma de script Sec4 y el mismo patrón de aterrizaje
`(23,24,25)` por N/F/B (el bloque D usa `(25,24,25)` en los 40); 112/124 y
164 son counterVuln en 40/40, y 100/136/161 son sólo vulnerable. El dispatch
runtime se confirmó con Oswald (mismos 100/112/124/136 y 161/164). Lo que no
es universal es altura/duración, animación, hitbox, timing, daño y stun, que
siguen siendo dato por personaje. En Sec4, el salto
usa `A001/A029/A02C` para subir y detectar el ápice con el campo de velocidad
vertical `+0x1C`, y `A01C` para fijar la acción de aterrizaje. `6,6` + `9`
sostenido da super jump (21); `6,6` + `9` tocado da hyper hop (18); un `8`
neutro durante el dash no salta hasta el recovery. Esto corrige además el
160 de altura que usaba `plan_debugging_runtime.md` §9.6: el TSV crudo del
22-ago tiene el pico en 180 y el high jump en 181, así que normal y high
jump miden prácticamente lo mismo. Las etiquetas universales se aplicaron al
editor UNI (`src/uni_editor.py`) y al ETL del webapp
(`webapp/kofxi_web/etl/extractors.py`): estados 8-25, los 48 ataques
100-147 y los E 161-166, con tests (`tests/test_uni_action_labels_jumps.py`,
`tests/test_webapp_jump_labels.py`, 8/8). Detalle:
[saltos, física y ataques](../research/runtime/jumps-physics-attacks-2026-11-10.md).
No cambia R01–R05.

**OTG de Shen 220 confirmado en runtime, 09-nov:** con el escenario
`shen-otg-charged-qcf.toml`, el LDM golpeó dos veces a P2 en la acción 351
(down) y en el suelo: frame 1941 (KO desde 11 de vida) y frame 2797
(−58, 93 → 35); en ambos P2 pasó de 351 a 371 (nuevo knockdown), no a 297
(levantarse). La condición B existe y el modelo A ∧ B queda validado para este
ataque. La corrida es manual e incompleta (se cerró en 2920/10800), así que no
es una aceptación global; no cambia R01–R05. Detalle:
[informe de confirmación](../research/runtime/shen-otg-confirmed-2026-11-09.md).

**R02, 08-nov:** el forwarder `0x8C096792` se resuelve en C en los handlers
A031/A03A mediante `uni_interp_resolve_slot`, con contabilidad de ciclos
exacta (A031 32 sin forwarder / 38 + forwarder; A03A 34 + forwarder; forwarder
49 en tabla y 60/62 en contexto). El verificador sintético cubre los caminos
nuevos, incluidos el modo sin forwarder y la fila de contexto nula:
`SEC4_A031` 1027 casos, `SEC4_A03A` 57, suite completa
`RESULT PASS comparisons=24451366`, y en cada caso el total de ciclos del C
coincide con el original. Dos escenarios headless que alcanzan A031 (acción 233
de Duck King) y A03A (acción 262 de Blue Mary) dan `EQUAL` en RAM, VRAM y `Ctx`
(670/669 muestras cada 10 vblanks, más 101 muestras por frame en la ventana
6230..6330 que cubre la acción y la entrada de los overrides) contra
`KOFXI_C_FUNCS=none`, con 0 destinos sin traducir y 0 accesos sin mapear. La **ruta natural a 233/234/235** ya pasa: `j.63214,63214+E` con ambos en el
aire, pasos de 2 frames y medidor DM/LDM ≥224, con A031 entries=28. El airthrow
normal ya se midió: **actionID 178**, 10 de daño y sin coste de medidor;
A031/A03A no intervienen. Siguen abiertos IRQ, registros volátiles y partida. R02 sigue abierto. Detalle:
[gate natural 233](../research/runtime/r02-gate-233-2026-11-10.md) y
[forwarder R02](../research/runtime/r02-forwarder-2026-11-08.md).

**R04, preparación, 08-nov:** se añadió `KOFXI_STATE_HASH` (FNV de RAM 16 MiB,
VRAM 8 MiB y `Ctx`) con muestreo configurable y ventana `FROM/TO` para obtener
una muestra por frame sin recorrer el arranque. Dos corridas del mismo binario y
escenario dan 112/112 muestras iguales con 0 destinos sin traducir y 0 accesos
sin mapear. Es repetibilidad del mismo runtime, no referencia independiente:
R04 sigue abierto y falta audio/dispositivos y la comparación con el original.
Detalle: [hash de estado](../research/runtime/state-hash-r04-2026-11-08.md).

**R03, dirigido, 08-nov:** los verificadores de extras `late_extras`
(8/9/A/B/C/D/F), `extra_relative` (6/helper), `extra_scaled_channel16` (5),
`extra_e` y `extra_entry_irq` terminaron con código 0 en Linux x86-64 gcc 12.2.
Cubren barridos u16, RAM/MMIO, `Ctx`, pila, polls y entregas IRQ/RTE del camino
E, con 16 MiB de RAM en los casos de registro. Son contratos dirigidos: no hay
activación runtime, partida ni referencia independiente, y no cierran R03.
La acción forzada 184 de Shen Woo sí ejecuta el opcode Sec4 `A009`
(`uni_script_a009`, `0x8C09811A`), que ya está en `default_boot`; no es el
extra UNI `0x8C083E0E`. La tabla de extras 8–F (base `0x8C12A7E0`, poblada en
runtime) se consume en el parser `0x8C082D78` de la cadena A029, pero su
selector **no** es `record+24`: son los nibbles alto/bajo de `state+16`, leídos
en `0x8C083402`/`0x8C08341E`. `record+24` selecciona la tabla Sec10
`0x8C12A850`. El parser se alcanza (1.805 llamadas en Oswald y 1.466 en el AI
match) y los handlers observados son 0–6/C/D. El selector ya está trazado: el
u16 `xflags` del registro Sec10 se escribe en `state+0x10` (`0x8C08304E`) y
sus nibbles alto/bajo `(x&0xF0)>>4`/`x&0x0F` indexan la tabla en ese orden. El
censo de los 43 sidecars (174.015 registros) **no tiene ningún nibble > 7**:
los slots 8–F no son alcanzables desde ningún UNI original. `0x8064` despacha
**6 y 4**, no 8; los «282 registros de Ash» eran el bucket de byte alto. El
backdash natural de Ash lee `0x8C12A7F8`/`0x8C12A7F0` (slots 6/4). Forzando el
u16 del stream en RAM (`0x8CD35490`) se observan 8 (`0x8C12A800`), A
(`0x8C12A808`) y E (`0x8C12A818`) con sus handlers; es despacho dirigido, no
alcance natural ni semántica. El slot 8 tiene lectores en `0x8C08E75E` y
`0x8C090758`; E/F no tienen lector identificado. 9/B/F ya se forzaron y
despacharon (handler guest); siguiente: overrides C y semántica.
consumidores, sin declararlos muertos. Detalle:
[selector y censo](../research/runtime/r03-extras-selector-2026-11-10.md),
[runtime de slots](../research/runtime/r03-slot8-runtime-2026-11-10.md) y
[consumidores](../research/runtime/r03-extras-consumers-2026-11-10.md),
[verificadores Linux](../research/runtime/r03-extra-verifiers-linux-2026-11-08.md).

Base de evidencia: commit `393cc75` del 23-oct, E/helper en `395c271` e inventario
A029 en `4f2a833`, más la recuperación aislada de `0x8C079230` del 24-oct.
El historial Git identifica la revisión de implementación y consolidación.
Los lotes posteriores (contratos, composiciones opt-in, búsquedas de rutas,
macOS y reconciliación de inventario) se sustentan en los informes fechados y en
la [cronología R01](../archive/r01-cronologia-2026-11-05.md). Las cifras describen
esa base; no significan que se hayan vuelto a ejecutar todas las pruebas del
proyecto.

## 1. Autoridad, alcance y uso

Este documento define **qué falta, en qué orden trabajar y cómo aceptar el
resultado**. Sustituye el orden de trabajo de los planes anteriores, no sus
contratos técnicos ni su evidencia. Es la hoja de ruta oficial, no una
secuencia inmutable: cualquier cambio de prioridad debe registrar motivo,
evidencia e impacto aquí antes de convertirse en el nuevo orden operativo.

**Mapa de lectura rápida:**

| Si buscas… | Lee… |
|---|---|
| Estado y prioridades | §2 y §3 |
| R01/A029 y sus puentes | §3, sección R01, y la [cronología](../archive/r01-cronologia-2026-11-05.md) |
| Inventario y cifras | [resumen](../decomp/kofxi/function_manifest_summary.md) y [reconciliación](../reports/reconciliacion-inventario-0c6338-2026-11-05.md) |
| Qué prueba cada informe | [índice de evidencia](../reports/indice-evidencia-2026-11-05.md) |
| Modos, precarga y ritmo | [plan de modos, precarga y rendimiento](../plans/plan-modos-precarga-rendimiento.md) |
| Portabilidad y builds | F7, [macOS headless](../research/runtime/f7-macos-headless-2026-11-05.md), [macOS ventana](../research/runtime/f7-macos-window-2026-11-05.md), [input](../research/runtime/f7-macos-input-2026-11-05.md), [input físico](../research/runtime/f7-macos-physical-input-2026-11-05.md), [rendimiento macOS](../research/runtime/f7-macos-performance-2026-11-05.md) y [menú de sistema](../research/runtime/f7-macos-system-menu-2026-11-05.md) |
| Cómo se acepta un lote | §5 |

Jerarquía documental:

| Documento | Responsabilidad |
|---|---|
| Este plan | Alcance, estado por fase, prioridades, dependencias y puertas de aceptación. |
| [Inventario generado](../decomp/kofxi/function_manifest_summary.md) y [manifiesto](../decomp/kofxi/function_manifest.json) | Direcciones únicas, procedencia y estados por función. No inferir integración a partir de C escrito. |
| [CPU y fullspeed Windows](../plans/plan-cpu-fidelidad-fullspeed-windows.md), [UNI](../plans/plan-uni-secciones-abiertas.md), [validación original](../plans/plan-validacion-original-y-recuperacion.md) | Recetas y detalle de ejecución de cada frente. Sus apartados históricos no cambian las prioridades de este plan. |
| `docs/architecture/` y [convenciones](../../decomp/CONVENTIONS.md) | Conocimiento técnico estable y reglas del código. |
| `docs/research/` y `docs/reports/` | Evidencia fechada, resultados, condiciones y limitaciones. |
| [Cronología R01](../archive/r01-cronologia-2026-11-05.md) | Detalle cronológico y evidencia de R01/A029; no fija prioridades ni aceptación. |
| [Índice de evidencia](../reports/indice-evidencia-2026-11-05.md) | Afirmación → fuente → tipo de prueba; no sustituye los informes. |
| [Plan maestro anterior](../archive/plan-maestro-decomp-port-historico-2026-10-23.md) y [corte del 10-oct](../archive/estado-plan-2026-10-10.md) | Historial y checklists detallados; no backlog vigente ni aceptación global actual. |

Estado contrastado el **2026-11-10** ([auditoría de distancia](../reports/auditoria-distancia-plan-2026-11-10.md)): se consolidó la cronología R01 en el
archivo, se actualizó Portabilidad/F7 con macOS headless, ventana, input físico,
rendimiento con y sin audio y carga de flash, y se corrigieron las cifras de
aceptaciones y tamaños. El 8-nov se añadieron la build Linux x86-64 headless
(600 frames y soak de 18030 a 1,03×), los menús extra/cheats opt-in, el
forwarder R02 en C y el hash de estado de preparación R04. El 9-nov se
identificaron las guardas de R01, se verificaron/composieron `0A377A` y
`0A3806`, y la captura manual de Arcade reprodujo los cuatro callsites
resource-table con sus guardas. El 10-nov se capturaron y validaron los cuatro
fixtures RAM+`Ctx` (4/4), el contraste natural de `0C6338` pasó 3/3, el caso
IRQ real pasó 6/6, el IRQ dual de `0A2060` pasó 2/2, su fixture natural
pasó 12/12 sin IRQ y 12/12 con IRQ, y `0A377A` pasó su diferencial instrucción
a instrucción; los 12 EC94 suman 527 casos.
Siguen abiertos el replay completo con overrides C, el fixture natural de los
callees de `0C3B34`, el fixture natural de esos callees y la aceptación runtime; `0C6200` y `0A2060` ya están recuperados y verificados como
overrides opt-in. Las demás cifras
y puertas describen la base identificada abajo y no implican re-ejecución
general del proyecto.

La edición objetivo inicial es **KOF XI Atomiswave con sus recursos existentes**.
PS2 es una segunda fuente: confirmar diferencias de versión antes de trasladar
tipos o comportamiento. Añadir contenido exclusivo de PS2 no es requisito del
primer port AW; requiere un alcance separado.

Destinos previstos: Windows, Linux y macOS primero; Switch y PS4 después de
comprobar toolchain, backend y equipo real. Una plataforma sin prueba de
viabilidad queda pendiente, no prometida por el hecho de compartir CPU.

### Dos hitos que no deben confundirse

| Hito | Requisitos |
|---|---|
| **H1 — Port estático funcional** | Juego completo en el alcance acordado, fidelidad y rendimiento aceptados por plataforma, sin fallback SH-4 en el corpus de aceptación. Puede conservar traducción automática. |
| **H2 — Código recuperado y mantenible** | Además de H1, la lógica necesaria está recuperada, documentada e integrada, sin depender de regenerarla desde el binario. Bibliotecas y servicios sustituidos tienen contratos y pruebas. |

No declarar «todo decompilado» por completar H1. Cada cuerpo del inventario debe
quedar clasificado: lógica recuperada, servicio/biblioteca sustituido y probado,
traducción pendiente o exclusión justificada. Código de debug, rutas de error u
otros cuerpos fuera del alcance no desaparecen del inventario: registrar la
razón y qué faltaría para recuperarlos. La ausencia en un replay no justifica
una exclusión. La meta completa exige también aceptación de cada destino
comprometido; los que carezcan de hardware siguen abiertos.

## 2. Estado vigente y límites

**Corte de pausa, 10-nov-2026:** el desarrollo se detiene con EC94 12/12,
callees compuestos 10/12, `0A2060` natural, R02 233/178 y F0 cinco cortes.
Ninguna fase R01–R05 está cerrada. Ruta ordenada, límites y reanudación:
[informe de corte](../reports/corte-desarrollo-plan-2026-11-10.md). El WIP de
R03 no está verificado: `r03-overrides-wip-2026-11-10.patch`.


**Lectura rápida (2026-11-10).** El lote principal sigue siendo **R01**. Los
cuatro callsites resource-table (`0A23FE/0A24C8/0A24EE/0A24F8`) ya tienen
**fixtures RAM+`Ctx` naturales capturados y validados 4/4** con el build macOS
`f76979d9…` (el `26b3ca…` original ya no está). El diferencial natural de
`0C6338` contra `uni_a029_0c6338_regs` pasó **3/3** (Ctx, RAM, 160 accesos
ordenados y llamadas) y el caso **IRQ real con `FPSCR=0x00040000` pasó 6/6**
(delta 0 en la entrada del dispatcher, delta 1 en el poll de `0C6200`), con
handler `RTE` y testigos `r8/FR2`. `0A377A` pasó el diferencial **instrucción a
instrucción** (Ctx, 16 MiB, 8 accesos ordenados y 24 ciclos). La auditoría de
cierre transitivo corrigió el grafo: `0C3B34` no llama a `0C6200`; el ciclo
vuelve por `0A2060`, y el volcado de tablas añadió **12 destinos EC94** al
verificador que no estaban en su conjunto inicial (sus 10 filas ya se añadieron
al manifiesto). Siguen abiertos el replay completo con overrides C, el fixture natural de los
callees de `0C3B34`, la regeneración de llamadas/alcanzabilidad, la aceptación
runtime y las ramas no cubiertas. En R02 se aplicó el opt-in estricto: A031/A03A ya no entran en
`default_boot` ni en `all`. Mientras tanto pueden prepararse **R04**
(EQ-01/calendario) y **R05** (perfil/rendimiento), además de pilotos F4/F5.
Ningún PASS dirigido, replay del mismo binario ni cuerpo C compilado cierra R01.

**Añadido 12-nov.** Estudio dirigido de close normals con estático UNI +
runtime headless ([informe](../research/runtime/close-normals-activation-pushback-2026-11-12.md)):
la activación correcta es `hitbox_active & 1`; Ash coincide en 88/91/94/97 y
Oswald en 88/91/97; empuje de ligeros +57 (golpe) y pesados +97/+127
(golpe/guardia). Censo estático de los 40 personajes en
`scripts/census_close_normal_activation.py`. La sonda de ejecución natural
EC94/`0C62D6`/`BF808` con Tizoc dio **0 entradas** en los siete overrides
([informe](../research/runtime/r01-ec94-natural-probe-2026-11-12.md)): negativo
acotado, **no** prueba de inalcanzabilidad ni avance de aceptación; R01 sigue
abierto.

**Atribución EC94 12-nov.** Se sustituyó la adivinación de motions por el
enlace estático `acción → anim (0xA001) → extra 0x4000 → selector` en
`scripts/attribute_ec94_selectors.py`, y se comprobó con peticiones de acción
dirigidas ([informe](../research/runtime/r01-ec94-attribution-2026-11-12.md)).
En Tizoc, 207→`4D9C` (selector 224), 208→`4F9C`+`5238` (226/228),
210→`4D9C` (225) y 212→`4F9C`+`5238` (227/229); en Kula, 203→`59E0` (224). Los
cinco casos vistos coinciden con el índice predicho y con el contrato de
llamadas (`4D9C` → `BF808`+`0C62D6`; `5238` → `0C62D6`). En la misma sesión,
tres peleas **CPU vs CPU** de 12 000 frames (más una de 3600) ejecutaron
`0C62D6` **280 veces de forma natural** y `BF808` 5 veces (el llamador es el
`0C3B34` guest), cerrando el «0 ejecuciones» de ese callee. Ningún handler
EC94 se alcanzó naturalmente: la IA no eligió 207–212, y un barrido de 25
intentos con pad (qcf/qcb/dp/hcf/hcb × LP/LK/HP/HK) tampoco los registró
(`0C62D6=8`, EC94=0). La petición `+0xF4` y la marca CPU son diagnósticos de
host; R01 sigue abierto y el replay completo en Mac sigue pendiente.

**Puerta de cambio de acción 12-nov.** Se refutó que `A022` codifique el
comando de 207/210: `00D0`/`00D4` son las acciones siguientes (208/212) y el
tercer operando es un umbral escalado. `A022` escribe
`+0x43C/+0x43E/+0x440` y enciende `+0x46C` bit 0; el invitado `0x8C09DF02`
lo consume con `0x8C097B00`, que exige `s32[+0x1C] > 0` y
`s16[+0x02] <= s16[base] + umbral` (`base` = `0x8C27CA80` si `word1 == 0`, si
no `0x8C217998`). En Tizoc la puerta queda en `Y <= 224 + 296`; en Ralf
219/223→220 usa `base = 0` y umbral 0. La petición forzada `+0xF4` no ejecuta
ese consumidor porque deja `+0xDC = 0x100` (sin los bits `0x01803000`), y no se
observó otro consumidor: la petición 207→208 permanece armada 329 frames
observados mientras el actor sube; eso explica el estancamiento de 208/212 y la
ausencia de `53E0`, no una inalcanzabilidad. Censo nuevo en `scripts/attribute_action_change_gates.py`
(3728 puertas en 41 archivos; `A022` aporta 12). Con la separación mínima de
cuerpos (98 px), el box 111 de 176/182 (~80 px de alcance) no conecta, así que
la rama 177/183 sigue sin observarse. La puerta es un cambio de estado, no un
comando; el disparador de entrada de 207/210 sigue sin identificarse en
Tizoc, pero el [informe de tablas de comandos](../research/runtime/r01-command-tables-207-210-2026-11-12.md)
identifica 207/208 como comandos de Ash y los observa en runtime. R01
sigue abierto. Evidencia:
[puerta de cambio](../research/runtime/r01-action-change-gate-2026-11-12.md).

**Selector de input 12-nov.** Se identificó la cadena de selección de acción
`0x8C075A2C → 0x8C0A4410` y se añadió la traza opt-in
`KOFXI_UNI_ACTION_SELECTOR_TRACE` con el resumen
`scripts/summarize_action_selector_trace.py`
([informe](../research/runtime/r01-input-selector-2026-11-12.md)). El selector
elige entre tablas de 6 (`0x8C12B450`), 8 (`0x8C12B430`) y 21
(`0x8C12B3DC`) candidatos; en Tizoc el candidato 4 (`0x8C07CC98`) devuelve los
especiales 191/197 y el 12 (`0x8C077D12`) los normales 89/95/100/106. Con
qcf/qcb/dp/hcf/hcb (HP y LP, no todas las combinaciones), con comandos
cargados ([4]6/[2]8) y con la barra llena (recortada a 336) **no aparecen
207/210**; el negativo es acotado, no prueba inalcanzabilidad. Ralf salto+HP
produjo 8/11/106/23, no 219/223. La ruta especial
usa `0x8C07CD44 → 0x8C07D114/0x8C07D494`. El addendum del mismo día corrige
la base: la tabla de comandos **no** es `0x8CD630E0`/`+0x4E8` (eso es el
bloque de cuerpo de `0x8C0BD30E`), sino el puntero `+0x00` del descriptor
(`0x8CD62D40` para Tizoc), con cuatro listas de índices en
`block+0x0A/0x38/0x3E/0x42` y los metadatos de 22 bytes en `block+0x44`.
R01 sigue abierto. El informe de la puerta añade dos intentos headless
negativos de consumirla: forzar `+0xDC` (el actor sale del actualizador y la
petición sigue armada) y forzar Ralf 219 (`A022` no se ejecuta).

**Tablas de comandos y 207/210, 12-nov.** El
[informe de tablas](../research/runtime/r01-command-tables-207-210-2026-11-12.md)
decodifica la estructura por personaje (`row = u8[0x8C35B058+char]`,
`block = u32[0x8C35B1F8+row*0x98]`, cuatro listas de índices u16 LE con el
índice en el byte alto y terminador `0xFFFF`, metadatos de 22 bytes con el
actionID en el campo 0) y la deja reproducible con
`scripts/decode_command_tables.py`. El censo de **35 de los 40 personajes**
muestra que **207/210 son comandos de 17 personajes cada uno** (Ash, Terry,
Kim, Ralf, Athena, Kyo…); **Tizoc no los tiene** y usa 209/211. El negativo
de Tizoc queda explicado por datos, no por falta de input. Además se
observaron por primera vez en runtime
las acciones **195, 207, 208 y 209 de Ash**: con tres barras, la onda rodante
A→B→C→D da 195 (Sans-Culottes, cuesta 2 barras); durante la mejora
`QCFx2+K` da 207 y, con la barra rellenada, `QCFx2+E` da 208, que encadena a
209 por el consumidor de peticiones (`0x8C09DF02`, candidato 5). Sin la
mejora, `QCFx2+K` da 194 y `QCFx2+P` da 193; el mismo motion cambia de
lectura según el estado. La traza atribuye 195/207 al candidato 4 y 208/209 a
los candidatos 4/5. Tizoc produce 203/204/191/193/160 con
QCFx2+K/LK/HP/E, pero 209/211 siguen sin disparador identificado. R01 sigue
abierto.

**UNI, lista global de comandos y bancos de efectos, 12-nov.** El
[informe de sección 1](../research/runtime/uni-command-list-and-effect-banks-2026-11-12.md)
cierra dos preguntas: la tabla de comandos es la **sección 1** de cada `.UNI`
de personaje (el bloque de RAM es una copia), y los patrones de comando que
referencia el campo `f1` viven en el archivo global **`cmndlist.cib`** (117
patrones, cargado en `0x8CF6C620`, puntero `0x8C35BD54`; el emparejador
`0x8C07DF88 → 0x8C07E170` usa `(f1+221)&0xFF` como índice). **49 de las 117
entradas del CIB están referenciadas por el roster**: `CIB[19]` es la
plantilla `QCFx2+botón` (Ash 193/194/196/206/207/208 y Tizoc 203/204, medidos
con `QCFx2+K`), `CIB[25]` la de `QCF+P`, `CIB[38]` la secuencia de botones de
Ash 195 y `CIB[4]` la plantilla genérica de 148 acciones. El censo
estático de los 40 personajes da 207 en 20, 208 en 22, 209 en 22, 210 en 20,
211 en 20 y 212 en 18. El último `.UNI` (`0089_0031.UNI`, nombre original
`0031.UNI`) no es un personaje ni un config: es un **banco de efectos
visuales** (secciones 10/11/12/22, 12 animaciones, 114 descriptores, sprites
de energía/explosión; cargado al arrancar en `0x8CEFFDBC`). El grupo `0030`
es una entidad no jugable con ACB/CVB/FCB/TXB, y `0028` una entidad pequeña
con scripts. La semántica de los opcodes del CIB sigue abierta. R01 sigue
abierto.

**Cadena acción→animación→sprite, 12-nov.** El
[informe de cadena](../research/runtime/uni-animation-reference-chain-2026-11-12.md)
documenta el recorrido completo con offsets: Sec1 (actionID + `f1` + `f5`) →
CIB (forma del motion) → Sec5 `0x16+action*4` (entry Sec4) → Sec4 (animIDs,
opcode `0xA001`) → Sec10 (frames, `frame_id`) → Sec11 (TD, `tile_refs`) →
Sec22 (tiles 8×8 de 32 B) → `.PAL`. El botón vive en `f5`, no en el CIB:
`0x01=A`, `0x02=B`, `0x04=C`, `0x08=D`, `0x10=E`, `0x20=Start` (sólo
Adelheid 206 y Shion 235/236 usan Start; el mismo motion con distinto `f5`
produce 203/204 o 206/207/208). Se añadió `scripts/trace_uni_action.py` para
imprimir la cadena por acción. Hueco concreto: **Tizoc 202** apunta a
animaciones 138/139 que no están en su Sec10 (Elisabeth, Tizoc y Kasumi no
tienen ninguna; otros tienen sólo una), así que la acción 202 queda como
referencia colgante o ruta externa, no como animación perdida. R01 sigue
abierto.

**Cobertura UNI y audio, 12-nov.** El
[informe de cobertura](../research/runtime/uni-coverage-and-audio-2026-11-12.md)
cierra el mapa del formato: el camino comando→acción→animación→sprite está
decodificado; quedan semántica fina de Sec3/17/18/19/20, opcodes de Sec4 que
no son `A001` y el render SOSB/SOSP. El `.UNI` **no contiene audio**: hay 359
ADX aparte (300 voces mono 18 kHz, 37 BGM estéreo 24 kHz; `ADX0000`–`ADX0027`
por personaje) y el juego construye `ADX%04X.ADX` (cadena en `0x8C111480`,
dispatcher `0x8C0A1E8C`). El puente estático acción/cue→ADX **no está
validado**; el mejor candidato es la sub-tabla 6 de Sec18 (pista de cues por
acción, `player+0x208`), pero sus valores (`0x50`–`0x6d`…) no son IDs de ADX
directos (`0x57`/`0x84` son BGM). R01 sigue abierto.

**Adelheid 236+Start (Rose), 12-nov.** El
[informe del taunt](../research/runtime/adelheid-236-start-rose-2026-11-12.md)
reprodujo el movimiento: `236+Start` con pasos de 2 frames ejecuta la **acción
206** (con pasos de 3–5 sale el taunt 270). Su script reproduce la animación
175 (1 frame) y crea **dos objetos** con `A003` (acciones 18 y 21) que usan
las animaciones 15/16 y 7/8 de Adelheid, TDs 22/23/24/28/29/19, y se
renderizan como **Rose** (chica rubia con vestido verde) cruzando la pantalla
a ~4 px/frame sin cajas activas. Los sprites de Rose están en el Sec11/Sec22
del propio UNI de Adelheid (`0074_0023.UNI`), no en los bancos 0028/0030/0031.
La duplicación (dos objetos) y el posible audio quedan abiertos. R01 sigue
abierto.

**Acciones universales 12-nov.** Matriz controlada de 27 entradas en Tizoc y
Ash ([informe](../research/runtime/universal-actions-headless-2026-11-12.md)):
los IDs universales coinciden en ambos (caminar `1/2`, agacharse `4`, salto
`8/9/10/11/12/13`, dash `25`, run `29/30`, backdash `35`, normales
`88/92/95/98`, agachado `90/93/96/99`, blowback E `160`, aire `106`, throw LP+LK
`27`, throws 4/6+C/D `176/177`, roll `28`, taunt `270`). Las diferencias son específicas (`100`, `184`,
`94`). La guardia real se midió con P2 atacando: de pie `47/48/49`, agachada
`5 → 51/53`, sin daño; sin guardia las reacciones son `305/308/314`. El aire
con E da `161`. Los normales cerca/lejos se midieron a 58/80/122/224/320 px:
cerca `88/91/94/97`, lejos `89/95/92/98`; a 80 px LP sigue close pero
LK/HP/HK ya son far. Los throws universales 4/6+HP y 4+HK dan `176` (Ash
6+HK `177`) a ~68 px y fallan a 74 px: umbral ≈70 px. La rama `origin/ATG-01`
no tiene estudio de close normals; añade daño CH/guard
(`counter_hit_damage_per_action`, `guard_damage_per_action`) y ACTION_LABELS de
Ralf/Clark, que complementan el informe pero no cambian activación ni empuje.
El informe incluye el mapa del intérprete: parseo
`0x8C0829AC`, selector `0x8C075A2C → 0x8C0A4410`, cadena de botones
`0x8C080034`, emparejador `0x8C07F724`, ruta especial `0x8C07CC98 →
0x8C07CD44`, tablas `0x8C0BD30E` y aplicación en `+0xF4`/`+0xF0`. Quedan
6+LP/4+HP a distancia close y el disparador de 209/211 de Tizoc; 207/210 ya
están identificados como comandos de Ash/Terry/Shen y observados en Ash
([tablas de comandos](../research/runtime/r01-command-tables-207-210-2026-11-12.md)).

| Frente | Evidencia publicada (fecha por fila o informe) | Qué sigue abierto |
|---|---|---|
| Inventario | Resumen generado inspeccionado el 5-nov:3791 direcciones,3791 tamaños conocidos,10281 sitios de llamada en 3791 cuerpos; el resumen del 10-nov da 349 cuerpos C, 298 comparadas, 47 integradas en runtime y 22 aceptadas por escenario. **10-nov:** el unit de despacho tiene 5.700 cuerpos; 1.899 no tienen fila en el manifiesto (heterogéneos: pointer/seed/sweep/branch/call) y 1.204 tamaños declarados difieren del rango emitido. Se añadieron las 10 filas EC94 y se corrigieron `0C5854` 340→378 y `0C5B42` 210→238: el manifiesto pasa a **3801** direcciones y **610.727** bytes, con `0C6338` 410→444, `0C6200` 202→210 y `0A2060` 4.884→5.522 corregidos. Detalle: [auditoría unit vs manifiesto](../reports/inventario-unit-vs-manifest-2026-11-10.md). | Reconciliar la unión y revisar otras regiones; la alcanzabilidad calculada deja 584 candidatas no alcanzadas (no muertas). No tratar los 1.899 unit-only como funciones perdidas ni los 1.204 tamaños como errores unidireccionales: hay fragmentos, datos y over-merges. Las tablas de llamadas/alcanzabilidad siguen calculadas sobre 3791 hasta su recálculo; el resumen lo advierte. El [índice de evidencia](../reports/indice-evidencia-2026-11-05.md) ya está disponible. No son porcentajes de juego terminado. 0C3B34/0C6338 tienen aceptación opt-in acotada; el prototipo semántico rechazado se conserva. 0A2060 tiene composición opt-in detrás de 08258C, documentada abajo, sin override directo propio ni cierre transitivo. |
| Laboratorio | Corpus Duck/Gato reproducible de 3651 frames; snapshots RAM/CPU, audio, flashes y huellas gráficas según cada comparador. | Ampliar escenarios y referencia independiente. No prueba global de CPU/PVR. |
| Sec10 / extras UNI | Handlers 1–7 y C/D ejecutados en el replay Duck/Gato; el slot 0 no está aceptado y C/D se atribuyen provisionalmente a otra ruta. Las dos tablas tienen 29 destinos únicos; la traza observa 15. Los nibbles naturales son solo 0–7; 8/9/A/B/E/F se despacharon forzados y sin override C. | Overrides C, semántica de E/F y consumidores; ramas y modos no observados. |
| E/helper | 65536 operandos del helper, 18432 casos dirigidos de memoria/FPU con 3072 mutaciones; 6912 casos IRQ, 384 entregas reales por ruta y seis retornos no locales. | No hay registro de override ni aceptación en partida. No valida hardware independiente. |
| Sec4 | Las 21 hojas del censo tienen C; intérprete del piloto. Hoja `0x8C079230` aceptada opt-in desde A029 recompilado; `079230`, cola `0B1804` y drenaje `0824B8` compuestos con A029 C en el dominio dirigido, sin llamar a esos originales. **10-nov:** fixtures naturales R01 4/4; `0C6338` natural 3/3 (Ctx/RAM/160 accesos/llamadas) e **IRQ 6/6** (entrada y `0C6200`, `FPSCR=0x00040000`); `0A377A` diferencial instrucción a instrucción 8 accesos/24 ciclos. | A029 C semántico conserva cinco puentes; faltan los otros callees, aceptación natural del coordinador, forwarder `0x8C096792`, replay completo con overrides C, fixture natural de callees y cobertura fuera del piloto. |
| Gameplay / flujo | Pilotos de Ash hit/block/whiff, proyectiles, agarre y supercancel de Shen; estudios de KO y victoria. | Generalización al roster, mecánicas y ciclo completo de partida. |
| EQ-01 | Flycast Dojo 6.46 localizado y probes automatizados del original disponibles. | Estado inicial, inputs y puntos CPU/IRQ alineados; calendario de polls del extra 6. |
| Rendimiento Windows | Último bloque con presentación inmediata: aproximadamente 0,70–0,75× con ventana; headless previo alcanzó 1,07× medio, con intervalos fuera de plazo. **No re-medible en el equipo actual** (macOS 26.5 arm64, sin Wine ni VM); cifras heredadas de un bloque anterior, no de esta sesión. | Fullspeed sostenido con ventana/audio, plazos por frame y latencia. Las medias de bloques distintos no son una comparación controlada. Detalle en el [informe R05](../research/runtime/r05-windows-not-measurable-2026-11-06.md). |
| Rendimiento macOS arm64 | Medido el 5-nov sobre M2 Pro con MoltenVK y el **ROM original**: 59,94 fps sostenidos en ventana durante 10 000 frames de combate (166,97 s host frente a 166,83 s guest), 2,5× sin límite de presentación y 4,1× headless; 0 sin traducir y 0 traps. Frente a Flycast 2.6 en la misma escena: 158 MiB de RSS frente a 582 MiB, y 0,461 frente a 0,329 núcleos. Detalle en el [informe de rendimiento](../research/runtime/f7-macos-performance-2026-11-05.md), la [comparación con Flycast](../research/runtime/bench-flycast-vs-recomp-2026-11-05.md) y el [incidente del ROM](../research/runtime/rom-mod-incident-2026-11-05.md). | No acredita R05 (Windows) ni F7. Sin p99 por frame en macOS, sin partida completa, sin combate en Flycast y sin comparación contra el original; 1,0× es pacing, no el techo. La comparación de RAM/CPU usa una sola escena estática y una muestra por runtime. |
| Portabilidad | Builds de escritorio y controles entre compiladores disponibles en dominios acotados. macOS arm64 verificado el 5-nov: headless (3651 frames sin fallback), ventana Vulkan/MoltenVK con screenshot/render offscreen, `kofxi.texture_cache` 1/1, input `--press` hasta el título, rendimiento medido con el ROM original (59,94 fps en combate, 2,5× sin límite, 4,1× headless) y audio con ≈0,1 % de muestras descartadas. Linux x86-64 gcc 12.2 headless verificado el 8-nov en Docker (sin Vulkan/SDL; 600 frames con 0 sin traducir/0 sin mapear, `kofxi.devices` y `kofxi.resume` PASS); soak de 18030 frames a **1,03×** de tiempo real, 0 sin traducir y 0 sin mapear ([informe](../research/runtime/f7-linux-headless-soak-2026-11-08.md)). | Teclado/mando físico, audio juzgado de oído, escritura de flash, combate completo, corpus por sistema/arquitectura, rendimiento aceptado por plataforma, sesión completa y paquete independiente del repositorio. El soak no mide presentación, audio ni p99 por frame y no acredita R05. |

Las aceptaciones indexadas (22 en el índice actual; el corte del 25-oct
registraba 20) no son un censo exhaustivo de todo el C integrado: en muchas
direcciones el estado sigue sin determinar. Los conteos de funciones o de casos
de prueba **no son porcentajes de juego terminado**.

Fuentes del corte:

- [Resumen del inventario](../decomp/kofxi/function_manifest_summary.md).
- [E/helper: implementación, pruebas y límites](../research/runtime/uni-extra-e-recovery-2026-10-24.md).
- [Sec4: censo, hojas y dependencias pendientes](../research/runtime/f4-sec4-opcode-lift-2026-10-22.md).
- [Cobertura de ambas tablas UNI](../research/runtime/uni-full-dispatch-coverage-2026-10-23.md).
- [Perfil Windows y presentación](../research/runtime/cached-readback-windows-2026-10-23.md).
- [Cierre acotado de F3](../research/runtime/f3-closure-2026-10-10.md).

## 3. Próximo bloque de trabajo

**Siguiente lote principal: A029 y sus dependencias, después el forwarder.**
Los cuatro callsites resource-table ya tienen fixtures RAM+`Ctx` naturales
capturados y validados (§R01), y `0C6338`/`0A377A` ya tienen contraste natural
e IRQ; `0C6200` y `0A2060` ya tienen override opt-in verificado. El siguiente
tramo es componer los callees de `0C3B34` y cerrar los cinco puentes; EC94 ya tiene C. `0C62D6`, `0939B0` y `BF808` ya tienen
override opt-in; `0939B0` ejecutó 6/6 y los tres dieron 670 muestras EQUAL; el IRQ dual de
`0A2060` pasó 2/2, el par EC94 `4ACE/4C32` tiene 58 casos, el resto del grupo A suma 219 y B/C/D/E suma 250; los callees de `0C3B34` tienen 37/37 casos IRQ sintéticos y la composición combinada 77 casos (10 callees compuestos, 2 excluidos). Después, el replay completo con overrides C en el Mac y el cierre transitivo. El resto de frentes
puede prepararse sin esperar. Priorizar cadenas frecuentes que quiten puentes
al original sobre
acumular hojas fáciles. No volver a recuperar E/helper ni las 21 hojas del
censo Sec4 como si no existieran; su trabajo restante es
integración/cobertura o cierre de dependencias.

| Orden / ID | Trabajo | Dependencia | Evidencia necesaria para cerrar el lote |
|---|---|---|---|
| 1 · R01 · en curso | Completar A029 por grupos pequeños de callees; cinco puentes semánticos abiertos. Los cuatro callsites resource-table ya tienen **fixtures RAM+`Ctx` naturales validados 4/4** (10-nov, build macOS `f76979d9…`): `0A23FE` con `0x08000000` y `SP+1500 != 0`; `0A24C8` con `0x02000000` y `!= 0`; `0A24EE/0A24F8` con `0x02000000` y `= 0`; saving-shift `0A2424/0A242E` con `0x08000109` y `SP+1500=0`. El diferencial natural `0C6338` pasó 3/3 (Ctx/RAM/160 accesos/llamadas), el caso **IRQ real pasó 6/6** (entrada del dispatcher y poll de `0C6200`, `FPSCR=0x00040000`, testigos `r8/FR2`) y `0A377A` pasó el **diferencial instrucción a instrucción** (8 accesos/24 ciclos). La [auditoría de cierre transitivo](../research/runtime/r01-transitive-closure-2026-11-10.md) corrigió el grafo: `0C3B34` no llama a `0C6200`; el ciclo vuelve por `0A2060`. La entrada natural de `0C6200` está capturada 3/3 y su C verificado 2.784+3 como override opt-in ([integración](../research/runtime/r01-0c6200-integration-2026-11-10.md), [captura](../research/runtime/r01-0c6200-entry-2026-11-10.md)); `0A2060` tiene override directo opt-in con 189/189 entradas y 670 muestras EQUAL en el escenario Oswald; el candidato combinado de los siete overrides R01 también da 670 EQUAL (0C6338 17/17, 0A2060 189/189, 0939B0 6/6) ([informe](../research/runtime/r01-0a2060-integration-2026-11-10.md)). | Siguiente: grupo EC94, ejecución natural de `0C62D6`/`BF808`, IRQ en callees y el replay completo con overrides C en el Mac. | Cuerpo y callees del recorrido sin puentes pendientes; diferencial de accesos/estado, ABI/ciclos/IRQ pertinentes y replay completo con entradas C confirmadas. Las ramas no cubiertas siguen explícitas. Detalle: [instrucción 0A377A](../research/runtime/r01-0a377a-instruction-2026-11-10.md), [IRQ 0C6338](../research/runtime/r01-0c6338-irq-2026-11-10.md), [fixtures](../research/runtime/r01-natural-fixtures-2026-11-10.md), [cierre transitivo](../research/runtime/r01-transitive-closure-2026-11-10.md) y [entrada 0C6200](../research/runtime/r01-0c6200-entry-2026-11-10.md). |
| 2 · R02 · en curso | Completar el forwarder `0x8C096792` y retirar el puente de A031. A031/A03A usan `uni_interp_resolve_slot` (C) con ciclos exactos; el verificador cubre 1027/57 casos y dos escenarios forzados dan RAM/VRAM/`Ctx` iguales. **Discrepancia resuelta 10-nov:** A031/A03A ahora usan `named(...)` y ya no entran en `default_boot` ni en `all`; sólo el nombre exacto los activa. Smoke con `kofxi_boot`: sin `KOFXI_C_FUNCS` no se registran; con los dos nombres sí; con `all` no. | R01 como orden principal; puede investigarse antes si desbloquea el lote. | Todos los modos necesarios, dependencias y finalizadores verificados; A031 integrado sin delegar en el guest, con regresión de RAM/estado y temporización. La acción 233 natural y el airthrow normal (178) ya están medidos; faltan IRQ, registros volátiles y partida. **Gate medido 10-nov:** P1 en el aire, `j.63214,63214+E` a 2F y medidor ≥224; A031 entries=28. Detalle: [R02 gate](../research/runtime/r02-gate-233-2026-11-10.md) y [forwarder R02](../research/runtime/r02-forwarder-2026-11-08.md). |
| 3 · R03 · en curso (dirigido) | Aceptar UNI recuperado: destinos naturales 6/4 medidos; 8/9/A/B/E/F forzados y despachados; faltan overrides C y consumidores. Los contratos dirigidos de 5/6/8/9/A/B/C/D/F, E/helper, polls de entrada e IRQ/RTE del camino E pasan en Linux x86-64. | Implementación y contrato del destino seleccionado. | Escenarios automatizados con ejecución efectiva; replay individual y compuesto, contadores y límites registrados. Para rutas no alcanzadas, investigar estáticamente sin declararlas muertas. Falta activación runtime y partida. Detalle: [verificadores Linux](../research/runtime/r03-extra-verifiers-linux-2026-11-08.md). |
| 4 · R04 · preparación | Ampliar EQ-01 y resolver calendario de polls. Ya existe `KOFXI_STATE_HASH` (RAM+VRAM+`Ctx`) y dos corridas del mismo binario dan 112/112 muestras iguales; falta la referencia independiente. | Identidad y alineación reproducibles de las dos referencias. | ROM/RTC/flashes/inputs alineados, CPU/FPU/RAM/IRQ en instantes comparables y primera divergencia explicada. Un replay del mismo runtime no cierra esta puerta. Detalle: [hash de estado](../research/runtime/state-hash-r04-2026-11-08.md). |
| 5 · R05 | Alcanzar fullspeed Windows sin sacrificar fidelidad. | Baseline reproducible y perfil actual; aceptación final conserva R04 en el dominio comparado. | Regresiones, ciclos y dispositivos conservados; tiempo host dentro del presupuesto guest, percentiles/plazos por frame y audio sin cortes en hardware declarado. |

**Alcance headless (10-nov).** En este entorno la aceptación se limita a
verificadores dirigidos y escenarios versus headless del recomp; no se ejecuta
Mac, Flycast, Dojo ni una referencia independiente. Las puertas que exigen esos
medios se registran como externas, no como PASS locales.

**Bloqueos vivos (10-nov).**

| Bloqueo | Evidencia | Qué falta / siguiente acción |
|---|---|---|
| Regeneración de llamadas/alcanzabilidad | El manifiesto ya tiene las 12 filas EC94 y los tamaños corregidos, pero `call_site_inventory`/`reachability` siguen sobre 3791; el generador aborta por el informe multi-dirección `0x8c0991be` y falta el proyecto Ghidra reconciliado ([detalle](../reports/manifest-regeneration-blocker-2026-11-10.md)) | No relajar el generador ni reejecutarlo; dejar stale documentado hasta reconstruir Ghidra |
| Replay completo con overrides C | El replay Linux queda en `scene=0`; la captura válida es macOS | Ejecutar la [guía de replay](../guides/r01-replay-overrides-2026-11-10.md) en el Mac con `f76979d9…` |
| REA para SH-4 | MCP configurado y Ghidra 12.1.4 disponible, pero REA rechaza ELF SH-4 (`unsupported ELF architecture`) | Usar Ghidra directo para SH-4; REA sólo para binarios host soportados |
| R03 overrides C | 8/9/A/B/E/F despachan guest; cuerpos C existen pero faltan cinco adaptadores, wrapper E y registro; E/F sin lector | Cablear `call_extra_*` y medir override, no sólo guest; no inventar consumidor E/F |
| R02 aceptación runtime | 233/234/235 y airthrow 178 naturales; el adaptador A031/A03A no hace poll de entrada, ignora `calls->poll` y no propaga `pr`, así que IRQ/FPSCR/reanudación no están cubiertos | Arreglar el adaptador ([diseño y bloqueos](../research/runtime/r02-adapter-irq-gap-2026-11-10.md)) y añadir IRQ/RTE/FPSCR!=0/reanudación; después una sesión completa |
| IRQ/natural en callees de `0C3B34` | 37/37 casos IRQ sintéticos y 77 casos de composición (10 compuestos, 2 excluidos); 0 callees aparecen con los fixtures R01 | Conseguir el fixture natural con `CAE8[low]=0x8C0C3B34` y bits 12/8 limpios; no declarar aceptación |

**Revisión cruzada SFA3, 08-nov (solicitada 10-nov).** El
[informe SFA3](../research/runtime/sfa3-recomp-feature-review-2026-11-08.md)
revisa un port Dreamcast ajeno (GPLv3-or-later) para decidir qué ideas merecen
reimplementación limpia sobre dream-recomp. **No se copia código**; la
licencia no es compatible. No cambia R01–R05 ni el inventario. Agenda:

| Idea SFA3 | Encaje | Estado actual | Siguiente paso |
|---|---|---|---|
| Hash de estado por vblank con RAM/VRAM/audio/`Ctx` | R04/F1 | `KOFXI_STATE_HASH` cubre RAM 16 MiB, VRAM 8 MiB, `Ctx` y **ARAM 2 MiB** desde el 10-nov; el comparador acepta columnas opcionales | Falta estado de dispositivos/registros de audio; después, referencia independiente |
| Traza de lecturas con PC | R01/F6 | El C emitido ya lleva comentarios de dirección y `on_ram_read` existe; no hay traza opt-in de `(PC, lectura)` | Instrumentación opt-in para auditar la tabla de recursos de A029; no es aceptación |
| Input: hotplug, pérdida de foco, nombre de dispositivo y macros 3P/3K | F5/F7 | `InputMenu` tiene rebinding/deadzone; faltan hotplug/foco/macros | Añadir al frente de entrada, sin tocar simulación |
| Fullscreen real, CRT/PVM y escala 4–6× | F7/producto | Menú con escala 1–3, SHARP/SMOOTH y presentación | Extender `present.frag`/menú, off por defecto; 5–6× exige revisar taps |
| Paquete autónomo/actualización | F9 | Sin paquete | Usar SFA3 sólo como referencia de arquitectura |
| Netplay delay+lockstep | Futuro R06/F7 | R04 abierto; no hay estado inicial equivalente | No implementar antes de determinismo/referencia |
| Widescreen 16:9 | Futuro, después de fidelidad/rendimiento | Estudio Hor+ ajeno; game-specific | Repetir estudio con estructuras de KOF XI, no portar |
| Fibers para task switch, HLE BIOS Dreamcast, overlays por firma | — | KOF XI ya compila scheduler/BIOS AW; overlays sin evidencia de necesidad | **No aplicar** sin fallo reproducible |

El orden recomendado por el informe es: hash + comparador (R04/F1), traza de
lecturas (R01/F6), input (F5/F7), producto (F7), paquete (F9); netplay y
widescreen quedan como frentes separados.

**Piloto Fightcade, 06-nov (solicitado):** se obtuvo acceso TCP al replay KOF XI
`1793711488331-3701`, con cabecera Dojo v3 e inputs P1/P2, sin consultar el
catálogo HTTP bloqueado por Cloudflare. El lector estricto pierde encuadre en
el stream; no hay todavía replay completo validado ni reproducción. Se conserva
la captura original y un savestate histórico candidato, sin modificar saves del
usuario. Deben resolverse formato/fin de stream, determinismo en Dojo y estado
inicial equivalente antes de comparar contra recomp. Preparación de R04, **sin
cambiar prioridades ni aceptación**: [receta, evidencia y límites](../research/runtime/fightcade-replay-pilot-2026-11-06.md).
El segundo replay corto, `1793804014826-6269`, sí alcanza EOF con 14880 IDs
consecutivos y framing íntegro, sin reparar bytes. Tras intentos x86/Rosetta
sin combate visible, Dojo 6.53 nativo arm64 carga el savestate histórico y
reproduce selección y combate en ventana (capturas con nombres y contador;
combate verificado en `3643 / 14880`).
La sesión completa, determinismo y comparación con recomp siguen abiertos.
Véase el mismo informe para hashes y límites por intento.
**Limpieza local autorizada, 06-nov:** se vació `artifacts/` (4225 archivos,
12173484690 bytes lógicos). Se conservan los informes, pero las capturas,
snapshots y binarios locales allí citados ya no están disponibles. Esto afecta
a la disponibilidad de evidencia, no vuelve a ejecutar ni revoca por sí solo
resultados históricos. [Inventario, autorización y verificación](../research/runtime/artifacts-cleanup-2026-11-06.md).
La petición de scripts portables, almacenamiento acotado y muestreo se concreta
en [build-fightcade-replay-harness](../../openspec/changes/build-fightcade-replay-harness/proposal.md),
**aprobado expresamente por el usuario para implementación por etapas**.
Primer incremento implementado: CLI de descarga/validación, preparación y run
local Dojo macOS, sample offline y compare fail-closed. Regeneración exacta del
replay corto y transporte loopback de 14880 frames; 70 tests Python pasan.
Sigue **bloqueada** la captura guest/final: Dojo 6.53 excluye Lua en Apple;
faltan determinismo y estado inicial equivalente en recomp. El manifiesto tiene
un candidato, no una muestra aceptada de cinco. Sin cierre de R04 ni cambio de
prioridades/inventario. [Receta, TDD, resultados y bloqueos](../research/runtime/fightcade-replay-harness-2026-11-06.md).


**Lote UX y rendimiento, 05-nov (solicitado):** en paralelo a R01 se abre un
frente de producto con cuatro entregas: menú de lanzador
(arcade/versus/training), entrada directa al combate sin select, precarga y
actualización parcial de texturas para eliminar los frames de 40–52 ms, y bucle
de revancha sin game over. La idea de precargar al inicio del round es correcta
para recursos estáticos, pero no cubre texturas que el juego reescribe cada
frame; por eso el plan separa precarga de actualización parcial. Detalle, orden,
aceptación y riesgos en el
[plan de modos, precarga y ritmo](../plans/plan-modos-precarga-rendimiento.md). No cambia
R01–R05; el orden es A → C.1 → B → C.2/C.3 → D.

**Menús adicionales del host, 08-nov (solicitado):** se abre un frente de
pantallas que el juego original no tiene, con el menú del host como base:
páginas SYSTEM/CHEATS/DISPLAY/INFO, cheats de entrenamiento opt-in, vídeo
(escala/CRT/fullscreen) y diagnóstico. Todo off por defecto; ninguna opción
altera la aceptación R01–R05. La integración dentro del Option/Pause del juego
queda como investigación separada (M4). Detalle, fases y aceptación en el
[plan de menús adicionales](../plans/plan-menus-extra-host.md). El 8-nov se implementaron
la base M0 y M1: páginas SYSTEM/CHEATS, cheats opt-in de vida/super/tag y P2 a
1 de vida, aplicados al final del frame y sin eventos nuevos en el scheduler;
A/B headless con el mismo binario (control P1 107/39, cheat P1 65535/224/tag
224, 0 sin traducir y 0 sin mapear). La página INFO y DISPLAY/CRT siguen en
M2/M3, y la integración en el juego en M4; nada de esto cierra R01–R05.
Evidencia: [informe de menús extra](../research/runtime/menus-extra-cheats-2026-11-08.md).

**Ejecución autorizada, 05-nov:** primer incremento de A (lanzador con equipos y
perfiles internos) y C en verificación. Dos A/B aislados AC Ash→Oswald y BD
Ash→Shen sitúan el bache en el cambio, no en idle: eliminar el cálculo twiddle
por píxel reduce máximos de 41,75/42,82 ms a 9,46/9,46 ms, sin frames >20 ms
en 2000/2200 frames unthrottled/sin audio, con digests por render y muestras de
combate iguales. No es aceptación global ni equivalencia independiente. Esa
evidencia justifica optimizar el decoder antes de subrects; precarga sigue
pendiente. B debe reconstruir tareas/barreras de recursos, no saltar a un PC
supuesto; D espera esa entrada. Recetas, corrección del diagnóstico anterior y
límites en el [informe de ejecución](../research/runtime/modos-quickshift-ejecucion-2026-11-05.md).
El par adicional BD con pacing/audio reduce máximo 45,36→17,72 ms, p99 a
17,44 ms y 10→0 frames >20 ms en 2200 frames, con paridad por render/estado y
0 muestras de audio descartadas (no mide underruns/calidad). Pasan las seis
suites dirigidas y dos tests del arnés. B tiene capturada la entrada natural
`0x8C0CA038` con contexto `0x8C213C54` y su estado mínimo (selector 5, fase de
orden 10, recurso 0, equipos/orden preparados). La entrada directa se ha intentado de tres formas: desde el scheduler (SIGBUS),
con `run_guest` en vblank (contexto corrupto/fallo posterior) y encolando
`0x8C0CA038` con `0x8C079B32` (sin aborto, pero estancada en `0x02010303` frente
a `0x03020303` de la ruta guionada). La escena y el reloj se resuelven fijando la escena previa `0x0302`, pero los
recursos dependen del cargador `0x8C081EBC` que dispara la selección: sin ella
faltan 159 palabras de la tabla de recursos, con ella 20, y adelantar la
transición deja el combate con reloj 0 y salud 0/1. El llamado «cargador» `0x8C081CE0` es en realidad la **entrada de escena**
(`r4` = base de listas `0x8C18F444`, `r5` = contexto `0x8C213C54`). Invocándola
así, con `human` por lado (P1=1, P2=2), antes de la progresión
`0300→0301→0302` se alcanza `0x03020303` con **reloj 99→88 y P1 112→57** (el
oponente actúa; cámara cercana). La cifra histórica de salud de P2 no era fiable
por un error de formato de la traza, corregido en el lote TA descrito abajo.
Queda: P1 con paleta por defecto (verde);
se descartó que fuera la tabla `0x8C21768C` (no se lee en combate): el watch
MMIO sitúa la subida de paleta en `0x8C081FD0`, que la directa no ejecuta porque
no registra la tarea por frame con callback `0x8C081CE0` (nodo `0x8C18FC44`).
Con un nodo sintético la subida se dispara (272 escrituras), pero la ronda se
reinicia; registrándola por el scheduler (`0x079918`) sólo llega a 3. Sin forzar
las escenas intermedias el render es correcto y el reloj arranca, pero la tabla
de recursos queda vacía y P1 sale verde; la doble entrada llena la tabla y
arranca el reloj pero deja el render blanco. Sembrar la tabla no quita el verde. El constructor de selección `0x8C0668E4`
(encola `0x8C066974`) sí: dejando correr la selección, el combate llega con
reloj y **P1 rojo**, entonces interpretado como paleta correcta aunque
`0x21768C` siga vacía. La captura del lote de liberación de texturas muestra
que sigue siendo una silueta monocroma: la paleta de P1 no está aceptada. La
cabecera de modo `0x8C27CB5C` (0x100 frente a 0x300) cambia el HUD de
CHALLENGER a SCORE/STAGE 01/PRESS START: sembrarla da una partida Arcade con P1
rojo. Quedan rectángulos blancos de HUD; sembrar la tabla `0x21768C` y reaplicar
todas las subidas de VRAM de la ruta natural no los cambia, y cargar la paleta
natural tampoco. La causa medida es **1 textura sentinel** (`tcw=0xFFFFFFFF`, dirección fuera de
VRAM) en la ruta directa (la natural no la pide); el renderer ya dibuja sin
textura al fallar, así que el blanco es el color base de ese polígono. Además la
directa re-decodifica 7,5× más por el churn de paleta. También quedan el HUD en CHALLENGER y moneda/START con reloj 0. La segunda llamada a la entrada (`=2`) rellena la tabla pero
rompe el render. El auto-select del lanzador (A) sigue siendo la ruta de
producto. El bucle de evento se probó por progresión
natural: 5 combates en un proceso, reloj reiniciado a 99 y 31,5 MB de texturas
vivas = pico; es progresión de etapas y usa salud fijada, no revancha idéntica
(esa depende de B). No se declara completo el lote UX. Detalle en el
[informe de entrada directa](../research/runtime/direct-entry-b-2026-11-06.md) y
el [informe de rematch](../research/runtime/rematch-d-2026-11-06.md).

**B, sentinel TA y liberación de recursos (continuación del 06-nov):** localizado
el fallo `012FA2→012E30→0249E0→03FC10→040960`: el asignador gráfico devuelve 3,
la reserva falla y quedan IDs en los records `12A914`/`12B598`. No faltaba
llamar simplemente al registro. La directa omite las liberaciones por escena
observadas en la natural. `KOFXI_DIRECT_TEXTURE_RESET=1`, diagnóstico apagado
por defecto, ejecuta la liberación guest `0242C4` después de retirar las tareas
anteriores: mismo binario y etapa 2, **120/330 → 0/322** headers inválidos y
captura con escenario/barras del HUD recuperados. No fuerza punteros ni filtra
polígonos; no es aceptación de esa liberación global como ruta de producto.
Hay diferencias de inicialización/temporización (1591 frames distintos en la
proyección de lógica de una corrida de 8000), sin equivalencia independiente.
P1 responde a derecha/izquierda y ataques con daño de P2 **112→100→88→73**, sin
escrituras de salud, en un replay dirigido; no es validación completa de combate.
Siguen P1 monocromo, retratos repetidos/equipos e inicialización pendientes:
**B y revancha idéntica D abiertos**. Corregidas la traza desalineada de P2
(112, no el antiguo «1») y la confusión entre captura Arcade y selección ya
realizada. Evidencia previa en el [origen TA](../research/runtime/b-ta-origin-2026-11-06.md);
estado, recetas y límites en el [lote de liberación guest](../research/runtime/b-guest-texture-release-2026-11-06.md).

**B, preparación de personajes (06-nov, candidato rechazado):** la directa
sembraba IDs visibles `team+150`, mientras el combate consume `team+14D`;
`06C984` confirma ID/color/variante en la natural. El opt-in
`KOFXI_DIRECT_PREPARE_TEAMS=1` reproduce sólo el prefijo del record y pasa sus
tests de escrituras, pero **no llega a combate válido**: 0 headers y sin actores
vivos. Se localiza una reserva RAM fallida: `0E910C→02364E`, arena `3698A4`,
petición de 1 531 904 bytes, retorno 0. El reset gráfico no resuelve ese ciclo
de RAM. Medir la arena y reconstruir liberación/ownership de salida de escena
antes de aceptar la preparación; no saltar a D. 47 Python/8 CTest y ambos builds
PASS no son aceptación runtime. [Receta, fallo y límites](../research/runtime/b-character-init-2026-11-06.md).

**B, arena RAM (06-nov):** medida exacta previa a la reserva confirma
**fragmentación**: 3 957 280 bytes libres en siete bloques, mayor payload
1 462 688 frente a 1 531 904 pedidos. La directa conserva el override de carga
`131E60→3698A4`; la natural lo retira en frame 705, después de destruir la arena
(`0235D6`) y liberar su respaldo (`021A08`) desde `0D9134`. Desactivar sólo el
override mediante `KOFXI_DIRECT_FILE_ARENA_RESET=1` **también falla** (sin actores
ni headers). Reconstruir ownership/cargas/tareas de esa salida antes de liberar
el respaldo; no resetear la arena con referencias vivas. Observador on/off con
RAM completa idéntica en un control; 51 Python/8 CTest y ambos builds PASS,
**B/D siguen abiertos**. [Recetas, cifras y límites](../research/runtime/b-ram-arena-2026-11-06.md).

**B, limpieza guest y equipos (06-nov):** `KOFXI_DIRECT_SCENE_CLEANUP=1`
ejecuta la cancelación natural `0D6666`, que retira objetos/tareas y registra
el destructor multiframe por scheduler; el respaldo se libera en frame 803.
El estado de fin es 5, no 0. Con entrada **2000** (esperar hasta 6000 permite
volver a presentación), la directa crea **IDs 0,1,2/7,6,9**, 338 headers/0
sentinel, cero accesos sin mapear y captura con P1 detallado y retratos distintos,
**sin resets global de texturas ni aislado de arena**. El control sin limpieza,
mismo binario/horario, no crea actores. P1 camina izquierda/derecha y daña a P2
112→100 sin fijar salud. Sigue opt-in: faltan readiness sin frames fijos,
confirmación completa de selección y referencia independiente/aceptación
integrada; **B/D abiertos**. 51 Python/8 CTest y ambos builds PASS.
[Recetas, A/B y límites](../research/runtime/b-scene-cleanup-2026-11-06.md).

**Pausa solicitada por el usuario, 06-nov:** guardar resultados con commit/push
y recuperar disco host, sin continuar B/D. Se conserva evidencia clave y se
limitan descartes/compresión a los experimentos de esta sesión; dumps/trazas
pesados no constituyen un respaldo remoto. [Checkpoint y conservación](../research/runtime/b-checkpoint-2026-11-06.md).
Ejecutado tras publicar `dabbdc0`: retirados 57 keyframes intermedios,
comprimidos/verificados 232 archivos; recuperados 1,95 GB (1,82 GiB),
conservando los finales clave. El trabajo permanece detenido por petición del usuario.

**Verificación del slowdown, 06-nov:** el bache del Quick Shift ya no se
reproduce en seis repeticiones con vsync (tres AC Ash→Oswald y tres BD
Ash→Shen), audio abierto y directorios nuevos: cero frames >20 ms, máximo
17,7–17,8 ms, cambio en el mismo `fight_frame 1713` y ninguna decodificación
lenta en la ventana. El exceso sobre 16,68 ms es jitter de entrega, no un frame
doble. La traza de texturas registra **0 primeros usos durante el combate** y
5 peticiones >1 ms antes de readiness: las texturas del combate no aparecen de
la nada. Por eso precarga y subrects no tienen objetivo en esta ventana; siguen
abiertos para las cargas (`Sec22 → VRAM` sin mapear) y B/D no avanzan sin su
reconstrucción. Recetas en `scripts/repeat_quick_shift.py` y
`scripts/analyze_texture_trace.py`.

**Lectura nula del attract, 06-nov:** resuelta como ruta latente del guest. El
inicializador `uni_8c0e23bc` deja `obj+0x208 = NULL`; una reinicialización borra
un texto válido y el manejador `8C0E8B8C` sigue leyendo `p[-1]`. Se reproduce en
Arcade (frame 13718 en la corrida de 20 000) y la partida continúa con el 0 que
devuelve el runtime. No se siembra ni se repara el campo. Sonda acotada
`KOFXI_TEXT_PROBE=1` y detalle en el
[informe de la lectura nula](../research/runtime/attract-null-text-read-2026-11-06.md).
El mismo lote imprime el modo efectivo al arrancar: un `settings.txt` en versus
hacía que una corrida sin flags no ejecutara el attract. La captura del lanzador
en ventana ya incluye el overlay con `--screenshot-presented` y muestra los
valores persistidos (training, equipos, escala 3×, filtro, presentación, FPS);
la navegación física con teclado/mando sigue pendiente. Detalle en el
[informe del lanzador](../research/runtime/launcher-window-2026-11-06.md).

**Mipmaps, 06-nov:** no aplica. KOF XI no marca ninguna textura como mipmapped
(0 de 347 633 peticiones medidas en combate y menús). Una cadena generada en CPU
se probó y se retiró: producía un frame de 75 ms y audio descartado sin cambiar
un solo píxel de la captura del frame 8000. Detalle en el informe de ejecución.

**Resistencia y audio, 06-nov:** primera corrida de 12 000 frames de combate
(200 s, vsync y audio). Sin fugas de textura (26,58 MB vivas = pico, 0
evicciones), RSS 217 MB, 3 frames >20 ms y ninguno >33 ms. Un parón de arranque
de 1 s hizo que la recuperación de ritmo produjera audio en ráfaga: 38 400
muestras descartadas (0,29 %). `0060-pace-rebase-after-stall.patch` acepta el
tiempo perdido cuando el host llega >100 ms tarde en vez de correr para
recuperarlo. Con un SIGSTOP provocado de 2 s, la corrida completa no descarta
ninguna muestra. No cierra F7/R05: falta serie temporal de memoria, causa del
parón de arranque y prueba en otras escenas. Evidencia en el
[informe de resistencia](../research/runtime/soak-combate-audio-2026-11-06.md).

**Combate Arcade completo, 06-nov:** con un replay de inputs por frame y salud
fijada como intervención de diagnóstico, el flujo llega a combate (6574), lo
termina (17706, pantalla **WINNER** del equipo), pasa por **NEXT STAGE — Beach**
(18250) y entra en el combate siguiente (19398). Capturas y traza de escenas en
`artifacts/modes-perf/20261106-arcade-match/`. No es una partida natural: P1 es
invulnerable y P2 está a 0 por escritura del host; no acredita IA ni equilibrio.
De paso se corrigió `KOFXI_POINT_HEALTH` en modo `cap`, que leía el miembro
activo en `team+3` en vez de `team+0x53`. Detalle en el
[informe del combate Arcade](../research/runtime/arcade-full-match-2026-11-06.md).

**Mapeo Sec22→VRAM, 06-nov:** primer paso de C.2 con evidencia: volcado de VRAM
y búsqueda por contenido de los tiles de `0004_0000.UNI`. Ash tiene **2** tiles
residentes en selección y **1 299** en combate (1 230 lineales, 69 twiddled) en
`0x2C0420..0x6EF860`. Es un mapa post-hoc, no un plan de carga. La copia RAM→VRAM ya está
identificada: `fn_8c040ec0` (offset VRAM, origen RAM, longitud) →
`gfx_mem_copy` → `0xA4000000+offset`, con staging en `0x8C21Cxxx`. La captura en la llamada de upload
(`KOFXI_UPLOAD_DUMP`) ya da un **registro enumerable**: 1 790 tiles distintos con
frame y destino VRAM (`scripts/map_sec22_uploads.py`). Se implementó un precargador
(`KOFXI_PRELOAD_UPLOADS`) que reaplica los registros con presupuesto: 2 471
registros / 1 MiB en 2,37 ms y paridad total, pero **ahorro 0** porque el guest
re-sube los mismos bytes. La pre-decodificación en caché tampoco: 5 371 primeros
usos suman 28,36 ms en ~7 800 frames (~0,004 ms/frame). La escena no tiene
hitches tras C.0: C.2 queda implementado pero **sin objetivo medible** hasta que
haya una escena con hitch real. Detalle en el
[informe Sec22→VRAM](../research/runtime/sec22-vram-map-2026-11-06.md).

**Escritura de flash, 06-nov:** el SYSTEM MENU del BIOS (TEST/SERVICE) se usó
para cambiar LANGUAGE de SPANISH a JAPANESE y SAVE&EXIT. El volcado
`--dump-flash` difiere del cargado en 23 bytes y, al recargarlo, el menú vuelve
a mostrar JAPANESE: la escritura del guest persiste. La flash AMD del cartucho
(`aw_bios_flash.bin`) no se escribe en esa ruta (`programs=0`, hash idéntico),
así que los ajustes del BIOS viven en la flash de consola. Queda pendiente el
guardado propio del juego y la prueba de corte de energía. Evidencia en el
[informe de flash](../research/runtime/flash-write-2026-11-06.md).

**Transparencias, 06-nov:** medido el límite actual sin cambiar el renderer. Los
translúcidos se ordenan por polígono con un único depth (el vértice más
cercano); dos superficies que se cruzan no pueden ordenarse así. Prueba
sintética (`kofxi.translucency`): **512/1024 píxeles (50 %)** del área de cruce
con el orden invertido frente a la mezcla por píxel. En escena real, la sonda
`KOFXI_TRANSLUCENT_OVERLAP` cuenta 1,64 M de pares solapados en 7875 frames y
casi todos con rangos de profundidad intercalados: la ambigüedad es estructural,
aunque no se ha medido error visible. Se implementó una mitigación opt-in por
celdas (`KOFXI_TRANSLUCENT_SPLIT`, apagada por defecto): 0/1024 píxeles mal en la
prueba sintética, +0,84 ms de mediana y 0,059 % de píxeles distintos en una
captura real. Se implementó también depth peeling real, opt-in. El diagnóstico mostró que
KOF XI dibuja casi todo en la lista translúcida (1 opaco, 138 translúcidos), así
que 2 capas no alcanzaban: con 8 capas la escena queda completa, 0/1024 en la
prueba, 2,89 % de píxeles distintos, +0,43 ms de mediana y 0 frames >20 ms / 0
audio descartado con vsync. Sigue apagado hasta comparar contra una referencia. Convergencia medida: 12 y 16
capas dan la misma imagen y 8 difiere 0,41 %, así que no faltan capas; lo que
falta es la referencia externa.
Evidencia en el
[informe de transparencias](../research/runtime/translucency-per-pixel-2026-11-06.md).

**Exploración lateral de audio, 26-oct:** se contrastó el bloque corto
`ADX0000–ADX000D` (identificado auditivamente por el usuario como Iori) con el
UNI `0066_001F`. Hay enlaces estáticos acción→animación, pero ninguna referencia
ADX ni correlación runtime que asigne un clip a un movimiento. La numeración
pequeña puede confundirse con índices comunes; revisar bloques con números más
altos solo serviría para priorizar candidatos, no para atribuirlos. No altera la
prioridad: R01 sigue siendo el lote principal. (El bloqueo de los cuatro
callsites resource-table quedó superado el 9/10-nov; esta nota es histórica.) Evidencia, receta y límite en el
[estudio de correlación de ADX de Iori](../research/audio-iori-adx-movement-correlation-2026-10-26.md).

### R01: dependencias concretas de A029

**Objetivo.** Completar A029 y sus dependencias retirando puentes semánticos
por composición verificada, no por traslado del bridge, stubs ni PASS dirigidos.
La cronología completa de esta investigación se conserva en el
[archivo R01](../archive/r01-cronologia-2026-11-05.md); aquí queda solo el
estado vigente.

**Ocho dependencias históricas y estado actual:**

| Dependencia | Cuerpo y composición | Puente |
|---|---|---|
| `0x8C079230` | Hoja C; 3072 gates, 384 memoria y 288 IRQ; A029 C la llama 12825 veces en replay | **Retirado** en A029 C ([recuperación](../research/runtime/a029-079230-recovery-2026-10-24.md), [integración](../research/runtime/a029-079230-integration-2026-10-24.md)) |
| `0x8C0B1804` | Cola C con resolver C; 426005 casos y cuatro composiciones A029 | **Retirado** en el dominio probado ([recuperación](../research/runtime/a029-0b1804-recovery-2026-10-24.md)) |
| `0x8C0824B8` | Drenaje C con ABI de tres argumentos en pila; 1024 diferenciales y composición sobre frame 3650 | **Retirado** en el dominio probado ([recuperación](../research/runtime/a029-0824b8-recovery-2026-10-25.md)) |
| `0x8C082616` | Cuerpos `082616/082664/0829AC` y caller de registros/contexto; integrado opt-in | **Abierto** ([contrato](../research/runtime/a029-082616-composition-contract-2026-10-25.md), [caller](../research/runtime/a029-caller-routes-irq-2026-10-25.md), [integración](../research/runtime/a029-context-integration-2026-10-25.md)) |
| `0x8C0844FC` | Movimiento/FPU C (`0844FC/084142`, `0840FA` reutilizada); compuesto opt-in | **Abierto** ([movimiento](../research/runtime/a029-motion-register-composition-2026-10-25.md)) |
| `0x8C08258C` | Cola C + dispatcher `0A2060` C detrás del sitio de llamada; opt-in explícito | **Abierto** ([cola→dispatcher](../research/runtime/a029-event-queue-dispatch-composition-2026-10-25.md), [replay](../research/runtime/a029-event-dispatch-replay-2026-10-25.md)) |
| `0x8C076808` | Coordinador C entry-only; compuesto bajo el caller opt-in | **Abierto** ([coordinadores](../research/runtime/a029-coordinator-composition-2026-10-25.md)) |
| `0x8C078F80` | Coordinador C entry-only; compuesto bajo el caller opt-in | **Abierto** ([coordinadores](../research/runtime/a029-coordinator-composition-2026-10-25.md)) |

**Siguen cinco puentes semánticos:** `082616`, `0844FC`, `08258C`, `076808` y
`078F80`. **10-nov:** el caller compuesto `uni_a029_context_regs` pasó un
replay headless Linux (670 muestras, RAM/VRAM/`Ctx`/ARAM iguales, 6.967 entradas/retornos por
componente; variante con `event_dispatch`/`0A2060`: 189 entradas, 90 desde
`08258C`); es regresión del mismo runtime, no retira puentes. Detalle: [auditoría de puentes](../research/runtime/r01-bridges-audit-2026-11-10.md)
y [replay E1](../research/runtime/r01-a029-context-headless-2026-11-10.md). Tener cuerpo C, un replay opt-in o una aceptación acotada **no** los
retira. Permanecen además callees originales explícitos (`0C6338`, `0A3806`,
los 38 destinos directos y la transformación tipo5 del dispatcher, entre otros)
y el resume emitido. La cadena de recursos `0824B8→0C6338→0C6200` y
`08258C→0A2060` tiene cuerpos C aislados; `0C3B34` y `0C6338` están integrados
opt-in, pero no son cierre transitivo.

**Bloqueo de estado cerrado.** Los cuatro callsites `0A23FE`, `0A24C8`,
`0A24EE` y `0A24F8` ya tienen llamada y guarda naturales capturadas en la
grabación Arcade manual del 9-nov, y esas entradas se convirtieron en fixtures
RAM+`Ctx` validados 4/4 el 10-nov: `0A23FE` con `SP+24=0x48000109`
(`0x08000000`) y `u32[SP+132+1500]!=0`; `0A24C8` con `0x4200030F` (sin
`0x08000000`, con `0x02000000`) y `!=0`; `0A24EE/0A24F8` con `0x42000103` y
`=0`. Falta el replay completo con los overrides C activos (Mac) y la
aceptación runtime. La búsqueda acumulada previa (786 RAM de 16 MiB, 755
CPUs, 137 logs y 157 `events.ndjson`) no los había encontrado; esa ausencia
no probaba inalcanzabilidad y está superada por la sesión manual. Los
fixtures se derivaron de la captura natural: no se sembraron estados ni se
intervino callees. Evidencia:
[captura manual](../research/runtime/r01-arcade-manual-2026-11-09.md),
[búsqueda instrumentada](../research/runtime/a029-resource-path-search-2026-10-27.md),
[auditoría post-retorno](../research/runtime/a029-event-dispatch-postcall-audit-2026-10-26.md),
[captura Versus](../research/runtime/a029-resource-oswald-snapshot-audit-2026-10-29.md)
y [replay Saving Shift](../research/runtime/a029-saving-shift-dispatch-replay-audit-2026-10-26.md).

**Fixtures R01, 10-nov — de bloqueo a captura y contraste:** el
replay de la grabación manual con el binario candidato actual (`e09c7b…`)
completa 24 000 frames pero deja `scene=0` todo el tiempo y no produce ninguna
llamada a `0A2060`/`0C6338`/`0A377A`; por tanto no hay snapshots de entrada
que convertir en fixtures. Se descartó que fuera falta de compilador: hay
Docker (`kof02um-build:bookworm`) y se reconstruyó el commit `2c447f1` en
Linux (`bcb138f…`), pero ese binario **tampoco** entra en escena (12 000
frames, `scene=0`, 0 llamadas). Inyectar monedas y desplazar los inputs
+50/+100/+200/+400/+800 no cambió nada. La grabación manual está atada al run
de macOS (menú/selección/timing) y el binario macOS `aarch64` no se puede
ejecutar en Linux/Docker. No se sembraron fixtures desde el candidato. Queda
listo `scripts/kofxi/validate_r01_natural_fixtures.py` para validar los
cuatro fixtures (RAM 16 MiB, bytes de entrada contra ROM, guardas de retorno)
y `scripts/kofxi/capture_r01_natural_fixtures.sh` para generarlos en el Mac.
**Actualización 10-nov:** el `26b3ca…` original no está en el Mac, pero
`build/recomp-macos` (`f76979d9…`) reprodujo la grabación (test a23fe a 12k
frames y captura completa de los cuatro callsites a 24k). Los cuatro fixtures
se subieron y validaron **4/4** (frames, callers y guardas idénticos a la
tabla del 9-nov). El diferencial natural de `0C6338` contra
`uni_a029_0c6338_regs` pasó **3/3** en `a23fe/a24c8/a24f8`: Ctx, RAM de
16 MiB, 160 accesos ordenados y llamadas iguales. `0A377A` pasó el
**diferencial instrucción a instrucción** (fixture `a24ee`, Ctx completo,
16 MiB, 8 accesos ordenados, 24 ciclos, 4 controles negativos). El caso
**IRQ real de `0C6338` pasó 6/6**: TMU0 pendiente, handler `RTE` con testigos
`r8/FR2`, `FPSCR=0x00040000`, entrega en la entrada del dispatcher (delta 0)
y en el poll de `0C6200` (delta 1), con Ctx/RAM/180 accesos/llamadas/polls/
IRQ/RTE/pending iguales. La auditoría de cierre transitivo corrigió el grafo:
`0C6338 → 0C3B34 → 0A2060 → 0A23FE/0A242E/0A24C8 → 0C6338`; `0C6200` es una
rama directa y `0C3B34` no la llama. La composición de callees está verificada (10 compuestos, 2 excluidos); siguen abiertos el fixture natural y la aceptación,
la reanudación interna, los registros volátiles en partida, el replay completo
con overrides C y la aceptación runtime. Esto **no cierra R01** ni retira
puentes. Detalle:
[instrucción 0A377A](../research/runtime/r01-0a377a-instruction-2026-11-10.md),
[IRQ 0C6338](../research/runtime/r01-0c6338-irq-2026-11-10.md),
[fixtures](../research/runtime/r01-natural-fixtures-2026-11-10.md),
[cierre transitivo](../research/runtime/r01-transitive-closure-2026-11-10.md)
y [evidencia negativa del replay Linux](../research/runtime/r01-natural-fixtures-blocker-2026-11-10.json).

**Trabajo que sigue abierto:** cobertura restante de destinos del dispatcher
(`079A54`, `0A0648`, `0A0E28`, `0A0E9C`, `0C6338`), cierre transitivo y
composición de callees ya recuperados. `0A377A` ya tiene diferencial
instrucción a instrucción y `0C6338` tiene contraste natural e IRQ; `0A3806`
quedó verificado el 09-nov y su adaptador ABI es opt-in; `0BC6D4`, `0BC714` y
`0BC734` se recuperaron y compararon el mismo día. La integración más barata
es el grupo EC94, seguida de la ejecución natural de `0C62D6`. Los 12 handlers EC94 ya tienen C y verificador: grupo A 277 casos (58 del par + 219) y B/C/D/E 250 casos (`5238/53E0/4F9C/59E0/4D9C`); `4D9C` cubre sus dos polls IRQ internos. Sigue la composición de callees y el replay
([análisis](../research/runtime/r01-ec94-handlers-2026-11-10.md)).
R04 y R05 pueden preparar sus
frentes según §3; ningún avance parcial retira un puente ni cierra R01. El
8-nov se repitió la búsqueda headless en 23 escenarios A029 en Linux: se
reprodujeron las dos fronteras conocidas (9+9 en cada saving-shift) y los
cuatro callsites siguieron en 0. El 9-nov la sesión manual los reprodujo; el
10-nov la captura macOS y los contrastes natural/IRQ los fijaron. El bloqueo de
estado queda cerrado, no así R01. Receta y límites en el
[informe Linux headless](../research/runtime/r01-linux-headless-2026-11-08.md).

**Retomar R01 (orden sugerido):**

1. **`0A377A` instrucción a instrucción — hecho.** El `inc` original y el
   adaptador C se comparan sobre el fixture natural: Ctx completo, 16 MiB,
   8 accesos ordenados, 24 ciclos y 4 controles negativos. Pasó. Detalle:
   [informe](../research/runtime/r01-0a377a-instruction-2026-11-10.md).
2. **IRQ y `FPSCR!=0` — medido en la entrada natural.** `0C6338` pasa 6/6 con
   TMU0, handler `RTE` con testigos `r8/FR2`, `FPSCR=0x00040000`, entrega en
   la entrada y en `0C6200`, comparando Ctx/RAM/180 accesos/llamadas/polls/
   IRQ/RTE/pending. Faltan el fixture natural de los callees de `0C3B34`, variantes
   `FR/SZ/PR/RM` y reanudación interna. Detalle:
   [informe](../research/runtime/r01-0c6338-irq-2026-11-10.md).
3. **Replay completo con overrides C.** En el Mac, con `f76979d9…` y la
   grabación: comparar `KOFXI_C_FUNCS=none` contra
   `uni_a029_context_regs` (los cinco puentes) y, en una segunda pasada, añadir
   `uni_a029_event_dispatch`/`uni_a029_0a2060_regs`, con `KOFXI_STATE_HASH` y
   `scripts/compare_state_hash.py`. Esto cubre toda la sesión, no sólo las
   cuatro entradas. Receta lista:
   [guía de replay con overrides](../guides/r01-replay-overrides-2026-11-10.md).
4. **Cierre transitivo — grafo corregido.** `0C3B34` no llama a `0C6200`; el
   ciclo vuelve por `0A2060`. `0C6200` ya está recuperado y es override opt-in;
   `0C62D6`, `0939B0` y `BF808` ya tienen override opt-in; `4ACE/4C32` tienen C y
verificador; faltan ejecución natural de dos, la composición de callees y el replay; retirar
   puentes sólo con diferencial, no con PASS dirigido. El volcado EC94 añadió
   12 handlers al verificador y sus 10 filas al manifiesto; falta regenerar
   llamadas/alcanzabilidad antes de declarar completa la unión. Mapa:
   [auditoría](../research/runtime/r01-transitive-closure-2026-11-10.md) y
   [tablas](../research/runtime/r01-dispatch-tables-2026-11-10.md).
5. **R02 — decisión aplicada.** A031/A03A usan `named(...)`: no entran en
   `default_boot` ni en `all`, sólo por nombre. La ruta natural a 233/234/235 ya está medida
   (`j.63214,63214+E`, P1 en el aire, pasos de 2 frames, medidor ≥224 y
   A031 entries=28; [detalle](../research/runtime/r02-gate-233-2026-11-10.md));
   quedan IRQ, registros volátiles y partida; el airthrow normal es 178.

**No cerrado:** aceptación natural/runtime, fixture natural de los callees y reanudación,
equivalencia CPU/PVR independiente, todas las ramas, el replay completo con
overrides C y el cierre transitivo. El replay de 3651 frames del mismo binario
es regresión, no aceptación independiente.

**Criterio de cierre R01 (medible).** R01 se cierra sólo cuando:

1. los cinco puentes semánticos (`082616`, `0844FC`, `08258C`, `076808`,
   `078F80`) tienen composición/diferencial y dejan de delegar, o una
   exclusión justificada con evidencia;
2. `0C6338`, `0C3B34`, `0C6200`, `0A2060` y los callees necesarios del
   recorrido están integrados con contrato de accesos, ciclos, IRQ y
   reanudación, o tienen una exclusión justificada; `092C28` y `086F54` aún no
   tienen C y deben recuperarse o excluirse con evidencia antes de cerrar;
3. el replay completo con overrides C da `EQUAL` en RAM/VRAM/`Ctx` en el Mac,
   con 0 destinos sin traducir y 0 accesos sin mapear; para los cinco puentes
   hay que incluir `uni_a029_context_regs` y, en la variante del dispatcher,
   `uni_a029_event_dispatch`/`uni_a029_0a2060_regs`, no sólo
   `0C6338/0C3B34` ([guía](../guides/r01-replay-overrides-2026-11-10.md));
4. un escenario natural alcanza los cuatro callsites y ejecuta los overrides
   sin forzar acciones, con aceptación runtime;
5. el manifiesto refleja estados y evidencia, incluida la unión de los 12
   handlers EC94, y el corpus de regresión pasa.

Un PASS dirigido o el replay del mismo runtime no sustituyen 3/4.

**Lectura headless del criterio.** 1, 2 y 5 se pueden medir con verificadores,
manifiesto y escenarios versus headless. Para 2, la lista nominal es: los cuatro
cuerpos (`0C6338`, `0C3B34`, `0C6200`, `0A2060`), los 12 EC94, y los callees
con evidencia de llamada (`0C62D6`, `0939B0`, `BF808`, `0B16D4`, `0825E4`,
`08D170`, `092C28`, `086F54`). E2 compone `0CF610` en `078F80` (96+219
casos PASS) y deja `079130` original. 3 y 4 exigen el replay Mac y no se declaran
PASS locales; el replay Linux de la misma grabación sigue en `scene=0`.

### Condiciones del bloque

- Auditar ciclos y puntos de IRQ de los overrides al integrarlos. A033 ya
  demostró que omitir ciclos puede alterar RAM de partículas aun cuando el
  combate parezca idéntico.
- R04 puede preparar y capturar referencias desde ahora; su posición no obliga
  a posponer la detección de errores de CPU hasta terminar UNI.
- R05 puede perfilar y ensayar cambios antes, pero no aceptar una optimización
  que oculte divergencias de fidelidad. Blancos medidos: `write32`, rutinas guest
  `0x8C03C6E4`/`0x8C022EE8`, ARM7/DSP y `decode_texture`. Volver a medir antes
  de escoger el cambio; las muestras no son tiempos exclusivos.
- La auditoría de inventario se mantiene en cada lote: el corte del 5-nov
  resolvió los cuatro tamaños pendientes, añadió 37 entradas (25 del dispatcher `0C6338`, un destino directo y 11 de
  `0C0D67xx`) y actualizó llamadas/alcanzabilidad; sigue
  pendiente la unión global y revisar otras regiones. No sumar bytes de proyectos
  independientes sin comprobar solapamiento.
  La regeneración completa del manifiesto
  (`scripts/kofxi/generate_function_manifest.py`) sigue bloqueada y **no** se usa:
  con el índice runtime actual aborta en `0x8c0991be` (informe multi-dirección sin
  campos planos) y, sorteando esa comprobación, su salida reduciría los estados
  derivados del corte pre-lote (`c_written`327→325, `compared`229→218; hoy
  342/291) y quitaría `runtime_acceptance`
  a `0x8c0c3b34`/`0x8c0c6338`, ausentes del índice. Por eso el inventario se
  actualiza por edición puntual de `function_manifest.json` y el resumen con
  `render_function_manifest_summary.py`; alinear índice/informes y regenerar sin
  perder estados queda pendiente. La extensión opt-in de runtime actualiza además
  `function_runtime_evidence.json` para `0x8c08258c`.
- El censo de los 43 UNI no tiene ningún nibble natural > 7: `0x8064`
  despacha 6/4 y 8–F solo se alcanzan forzando el u16 del stream. Ya se
  despacharon 8/9/A/B/E/F forzados; faltan overrides C y la semántica/consumidores. Una
  intervención forzada sirve como prueba dirigida, no como aceptación natural.
- No hacen falta nuevas sesiones manuales Duck/Gato para repetir el corpus
  existente. Capturar manualmente solo lo que no pueda obtenerse con él o con
  escenarios automatizados. Mejoras visuales de escala/filtrado quedan después
  de fidelidad y rendimiento.

## 4. Fases restantes y puertas de aceptación

Los IDs F0–F9 se conservan para dar continuidad al historial. Un estado cerrado
para un piloto no acredita cierre global ni elimina mantenimiento posterior.

| Fase | Estado vigente | Puerta de salida |
|---|---|---|
| F0 · Inventario/base | Base establecida; mantenimiento abierto. Triage 10-nov: 1.899 unit-only y 1.204 mismatches; cinco cortes aplicados en manifiesto/reachability (`0x8C0E6FD0=464`, `078F80=382`, `0EBEEC=628`, `0532E0=428`, `0DADFC=1274`). La regeneración global sigue bloqueada; no es aceptación runtime. | Direcciones, cuerpos, procedencia, dependencias y recetas actualizados, incluidas las reconciliaciones pendientes del corte actual. |
| F1 · Laboratorio | Infraestructura establecida; aplicar a cada lote. | PASS/FAIL/SKIP explícitos, fixtures aislados, observables definidos y controles negativos que detecten divergencias sembradas. |
| F2 · Scripts/animación piloto | Primera cadena cerrada en su dominio. | Conservar su regresión; la generalización pertenece a F4. No confundir con todos los handlers o todos los scripts completos. |
| F3 · Acción de combate C | Piloto Ash cerrado en su dominio. | Conservar hit/block/whiff; no extrapolar CPU, ciclos, RAM global ni roster. |
| F4 · Gameplay completo | En curso, no cerrado. | Matriz de mecánicas/personajes y excepciones aceptada, con lógica C integrada y contratos temporales pertinentes. |
| F5 · Juego y servicios | Abierto, con recorridos parciales documentados. | Ciclo completo de partida, presentación, audio, entrada y persistencia aceptados. |
| F6 · Cierre de código/fallback | Abierto. | H1: corpus sin intérprete y sin destinos pendientes dentro del alcance. H2: además, sin traducción automática de la lógica necesaria. |
| F7 · Escritorio | Pruebas parciales; macOS arm64 headless, ventana Vulkan/MoltenVK, caché de texturas e input scriptado verificados el 5-nov; Linux x86-64 headless con soak de 18030 frames a 1,03× el 8-nov (sin ventana ni audio). Aceptación abierta. | Mismo corpus y sesión completa por plataforma/arquitectura, rendimiento, servicios y build reproducible. |
| F8 · Consolas | Viabilidad/aceptación pendientes. | Toolchain, backend y presupuestos comprobados; corpus y sesiones en cada dispositivo real. |
| F9 · Entrega | Abierto. | Paquetes reconstruibles, instalación limpia, recursos del usuario, licencias y soporte documentados. |

Camino principal: **R01–R05 → generalización F4/F5 → F6 → aceptación F7/F8 → F9**.
F4 y F5 pueden alternarse según dependencias. Los smoke builds y pruebas de
viabilidad de plataformas empiezan antes de F6 para detectar restricciones;
no requieren esperar a que todo esté decompilado, pero tampoco cierran el port.

### F4 — Backlog funcional

- [ ] Cerrar las cadenas comunes Sec4/Sec10 y sus dependencias (R01–R03).
- [ ] Movimiento y estados: orientación, suelo/aire, saltos, aterrizajes y esquinas.
  Los saltos y la física están medidos. **Esquinas:** celda Ash vs Oswald creada;
  `world_x` de P2 satura en 1504 durante 549/840 frames, con Δx 126/127 antes de
  la pared y Δx 0 en los 7 empujes siguientes. Base vs `all`: 0 diferencias de
  estado; los +24/+9 ciclos de 505/585 son reatribución entre frames (el total
  se reiguala) y el mínimo son tres overrides corrientes, ninguno R01.
  Detalle: [celda F4](../research/runtime/f4-corner-2026-11-10.md) y
  [bisección](../research/runtime/f4-cycle-bisect-2026-11-10.md).
- [ ] Input: buffers, prioridades, comandos, ventanas y aceptación/rechazo.
- [ ] Contacto: normales, guardia, agarres, proyectiles y excepciones de receptor.
- [ ] Reloj y score base del Judgement/time-over (base resuelta; tabla completa pendiente): el reloj está resuelto
  (`0x8C27CB78` y mirrors) y el score del indicador también: `s16` en
  `0x8C27D392`, rango −90…+90, 0 = amarillo, positivo = P1, negativo = P2;
  reset por ronda, KO fija ±90 y el timeout decide por signo/0. Medido con la
  pelea de dos sentidos (`judgement-two-sided.toml`): 0→3→15→18 y luego 6 al
  conectar P2. Detalle:
  [informe del score de judgement](../research/runtime/judgement-score-2026-11-09.md).
  **Tabla completa pendiente:** install supers, throws/guard cancel/saving
  shift, draw en runtime y bonus de líder. En este build el 5A/5C dan 3/12 con
  y sin líder (el bonus no se reproduce), así que la columna 2/8 no se puede
  validar con el recomp. Detalle:
  [validación de la tabla](../research/runtime/judgement-table-validation-2026-11-10.md).
  No cambia R01–R05.
- [ ] Combos y recursos: cancelaciones, hitstop/hitstun, escalado, límites y redondeos.
- [ ] Equipos: líder, orden, cambios y reglas específicas de XI.
- [ ] IA, RNG y progresión con semilla; condiciones de victoria, derrota y tiempo.
- [ ] Matriz personaje × mecánica × condición: ambos jugadores y orientaciones,
  clases equivalentes justificadas y excepciones probadas por separado.
- [ ] Resolver consumidores/formatos UNI aún abiertos según el
  [plan especializado](../plans/plan-uni-secciones-abiertas.md), sin confundir parser con
  semántica runtime. Mantener cada piloto aceptado como regresión.

No se exige enumerar ciegamente todas las combinaciones: justificar las clases
de comportamiento. Las diferencias sin explicar son fallos, no tolerancias nuevas.

### F5 — Backlog de juego completo y servicios

- [ ] Coordinación y scheduler: tareas, creación/destrucción, orden de eventos,
  IRQ y timers. Recuperar o sustituir cada servicio con un contrato comprobado.
- [ ] Arranque → attract/créditos → selección/orden/líder → combate → relevos/KO
  → victoria/derrota/continue → final y retorno a menús. Recorridos largos y repetidos.
- [ ] HUD, textos, efectos, cargas y descarga de recursos.
- [ ] Gráficos: orden, paletas, transparencia, prioridad, VRAM/caché y regresión visual.
- [ ] Audio: disparos, mezcla, streaming, bucles, pausas y sincronización; comparar
  eventos/señal antes del backend cuando sea posible.
- [ ] Entrada: dos jugadores, teclado/mandos, reasignación, desconexión y pérdida de foco.
  Incluye hotplug, nombre de dispositivo y macros 3P/3K (revisión SFA3); no toca la simulación.
- [ ] Persistencia: rutas por plataforma, escrituras seguras, formato/compatibilidad
  y recuperación ante interrupciones; tests con saves propios temporales.
- [ ] Consolidar interfaces de `decomp/hal/` y `recomp/devices/`, evitando dos
  implementaciones del mismo servicio sin justificación.

### F6 — Dos cierres distintos

- [ ] Actualizar grafo con llamadas indirectas, tablas, callbacks, bloques interiores,
  aliases, relocaciones y posibles escrituras de código; revisar rutas no observadas.
- [ ] Clasificar todos los cuerpos y dependencias del alcance, con sustituciones
  probadas o exclusiones justificadas. Resolver los pendientes necesarios.
- [ ] Medir destinos, **instrucciones y tiempo** interpretados; cero entradas en
  una partida corta no demuestra ausencia global de fallback.
- [ ] Revisar pendientes históricos del emisor y bloques `0x8C0645xx..0x8C0647xx`
  mediante una medición actual. No reabrir `0x8C0A9D9C` como fallo sin comprobarlo:
  su arreglo ya está documentado en el [README del recomp](../../recomp/README.md).
- [ ] Construir y aprobar el corpus con `DREAM_DEV_INTERPRETER=OFF`;
  destinos sin resolver producen diagnóstico explícito, no ejecución silenciosa.
- [ ] **Para H2**, retirar también la traducción automática de la lógica necesaria;
  debe poder compilarse sin regenerar sus funciones desde el binario original.
- [ ] Separar módulos estabilizados: scripts, animación, actores, contacto,
  reglas, escenas y recursos; conservar procedencia y retirar wrappers ya migrados.
- [ ] Auditar overflow, shifts, conversiones, alineación, aliasing, límites y FPU;
  sanitizadores y casos de borde donde sean viables. Conservar el oráculo original.

### F7–F9 — Portabilidad, distribución y mantenimiento

- [ ] Fijar matriz de OS/arquitectura/compilador y debug/release, con hardware
  disponible. Distinguir controles entre compiladores de controles entre arquitecturas.
- [ ] Mantener C99 en el núcleo y C++ donde lo requiere el runtime; direcciones
  guest de 32 bits, despacho estático y adaptadores ABI explícitos durante la transición.
- [ ] Pin de dependencias, presets CMake y build desde checkout limpio; cambios
  de integración en `recomp/patches/`, sin editar manualmente el submódulo.
- [ ] Aprobar corpus lógico, gráficos, audio, entrada, archivos y sesión completa
  por destino; comparar estado por frame sin normalizar diferencias de gameplay.
- [ ] Medir frecuencia lógica original, CPU/GPU, memoria máxima, cargas, audio y
  latencia. Definir presupuestos por equipo; presentación no cambia la simulación.
- [ ] Producto F7: fullscreen real, CRT/PVM y escala 4–6× como opciones off por
  defecto (revisión SFA3), después de fidelidad y rendimiento.
- [ ] Switch/PS4: comprobar vía de desarrollo, toolchain, carga, despacho, entrada,
  audio y escena representativa; después backend, RAM, suspensión y aceptación real.
- [ ] Paquete autónomo sin rutas del repositorio, configuración/saves propios e
  importación de recursos desde la copia local del usuario; revisar lo distribuido.
- [ ] Registrar licencias/avisos y probar instalación/actualización limpias,
  conservando saves compatibles. Publicar hashes, hardware y límites conocidos.
- [ ] Mantener regresiones, diagnóstico de primera divergencia y recetas para
  actualizar compilador, runtime, recursos derivados y anotaciones.

## 5. Contrato de aceptación común

Para aceptar un lote, declarar su dominio y conservar:

1. **Identidad:** commit o diff local, submódulo, compilador/opciones, hashes de
   ejecutable/ROM/recursos, RTC/seed, flashes iniciales, inputs y puntos de muestreo.
2. **Comparación:** retornos, registros/FPU, memoria y orden/ancho de accesos,
   efectos externos, ciclos, polls y IRQ según el contrato de esa función.
   Distinguir qué comparadores observan RAM completa y cuáles solo una ventana.
3. **Integración:** probar que se ejecutó el C candidato. Contador cero, fixture
   incompleto, omisión o timeout nunca son PASS. Probar módulos solos y compuestos.
4. **Independencia:** señalar si el oráculo comparte intérprete/runtime con el
   candidato. Referencias compartidas son regresiones, no sustitutos de EQ-01.
5. **Producto:** aprobar el recorrido funcional y sus controles positivos/negativos;
   no extrapolar unas acciones, personajes o frames a todo el juego.
6. **Rendimiento:** tiempo host frente al mismo intervalo guest, calentamiento,
   variación, percentiles y misses de plazo; ventana/audio y equipo declarados.

Si aparece una divergencia, guardar el primer caso y resolverla o dejar el lote
abierto. No recortar campos, quitar audio, omitir instrucciones/dispositivos ni
modificar el gameplay para producir igualdad o mejorar una cifra de velocidad.

## 6. Procedimiento para ejecutar y actualizar el plan

1. Tomar el primer R pendiente o registrar aquí la dependencia que cambia el orden.
2. Elegir un resultado observable; listar funciones, ramas, recursos y bridges necesarios.
3. Reutilizar evidencia existente; capturar solo lo que falta, con estado inicial aislado.
4. Recuperar un lote pequeño, comparar, integrar y ejecutar su escenario y regresiones.
5. Actualizar manifiesto, documentación estable y anotaciones Ghidra mediante export.
6. Añadir informe fechado con receta, resultado y límites; revisar el diff antes
   de guardar un commit coherente. El presente plan no autoriza commits automáticos.
7. Actualizar **primero el estado vigente y la tabla R de este documento**;
   los planes especializados enlazan el detalle, no mantienen otra prioridad rival.

Para cerrar una tarea registrar fecha, referencia de código, evidencia y alcance.
Si solo está cerrada una parte, conservar la restante como pendiente explícita.
No añadir sucesivos «actualización posterior» sobre instrucciones contradictorias:
reemplazar el estado vigente y remitir la evolución a informes o al historial.

Si trabajan varias personas, coordinar cambios a `uni.c`; escritura en Ghidra y
uso de Flycast-GDB son recursos exclusivos. Este plan no inicia agentes ni
trabajos paralelos automáticamente.

No hay base para prometer fecha de finalización. Medir esfuerzo por lote
(análisis, captura, C, equivalencia, integración y retrabajo) y revisar estimaciones
al cerrar cadenas, F4/F5 y pruebas de plataforma. No estimar por número de hojas.

## 7. Historial y referencias técnicas

- Plan original creado el **08-oct-2026**. Su cuerpo anterior y checklists quedan
  preservados en el [histórico hasta el 23-oct](../archive/plan-maestro-decomp-port-historico-2026-10-23.md).
- **13-nov-2026 (bilinear del port de Dreamcast):** se estudiaron los tres
  offsets del TXT de `track04.iso` (`0x522`, `0xa9084`, `0xa9108`) y se
  identificaron como `or` que activan el **TSP FilterMode** (bits 13-14) en el
  setter global `0x8C010516` y en `fn_8c0b8f4e` (`ctx+0x494`). El port carga el
  binario en `0x8C010100` y el recomp en `0x8C010000`: las direcciones guest
  del TXT no valen en el recomp (desfase de 0x100; usarlas cae en stores y
  llamadas ajenas). Los bugs de cancelación/skill documentados pertenecen al mod
  "bilinear" de Atomiswave que anula funciones, no a los bits TSP. Se añadió un
  override opt-in del host (`TEXTURES < POINT >`, `textures=point`,
  `KOFXI_TEXTURES=point`) que fuerza point sampling en el sampler sin tocar el
  guest (`recomp/patches/0075-textures-point-sampling.patch`), más
  `recomp/scripts/verify_bilinear_sites.py` para verificar los sitios y el
  desfase. Verificado: parche aplica tras 0074, build headless Linux, 76/76
  tests de dispositivos, boot de 600 frames con 0 sin traducir/0 sin mapear y
  sintaxis de los ficheros Vulkan; el A/B visual y gameplay siguen pendientes
  (sin SDL3/Vulkan de ventana en este entorno). No cierra fases ni acepta
  gameplay. Evidencia:
  [bilinear del port de Dreamcast](../research/runtime/bilinear-dc-port-2026-11-13.md).
- **12-nov-2026 (integración ATG-01):** toggle host-side de la revancha
  `A+Start` / `B+Start` del parche v10 para probarla en el recomp sin regenerar
  el payload. Como el traductor AOT incrusta los literales, la puerta se
  reproduce con overrides de `0x8C06625C` (wrapper) y `0x8C07A118` (SAVE de
  orden/posiciones en `pc 0x8C069A22`), más la fila `A/B+START REMATCH` en
  `CHEATS` y el token `rematch`. El SAVE de orden, la decodificación de A/B y
  B+Start (líder/orden con el mismo equipo) están verificados en headless con
  escena `3`, la llamada de fin de equipo que produce el versus del recomp; se
  acepta además la `8` del parche v10 y `KOFXI_REMATCH_SCENE` restringe la
  lista. La prueba del usuario en arcade confirmó B y destapó que A+Start
  arranca el combate mientras corre la secuencia de entrada (~550 frames) con
  vida/reloj/punto anteriores y sin actores. Se añadió el reset del parche v6 y
  se tradujo el ROM parcheado real de ATG (`ax3201p01.fmem1`, 258 bytes distintos
  del original, idéntico al script v10 salvo dos bytes ajenos): el ROM también
  deja los personajes ausentes hasta ~650 frames y luego estáticos, así que el
  fallo A+Start es del parche v10, no del toggle host. Se probó además con
  console/board flash borradas (0xFF): el juego arranca, pero el save no cambia
  el fallo (el callback de victoria llegó con `wipe=0` y no hubo join).
  Recomendación inmediata: B+Start; A+Start queda como reproducción fiel y
  `KOFXI_REMATCH_A_SELECT=1` como alternativa experimental. No cierra la
  revancha D ni es aceptación de gameplay. Evidencia:
  [toggle de revancha](../research/runtime/rematch-toggle-2026-11-12.md).
- **12-nov-2026 (revancha en 0x0308):** segunda vía solicitada por el usuario:
  disparar en la entrada de `0x0308` (declaración del ganador), no en `0x030A`.
  Prototipo host-side con snapshot de los dos bloques de equipo al entrar al
  combate y restauración en la entrada de `0x0308` (`fn_8c0d1e14` y
  `fn_8c0d1d60`). Se activa con el cheat `rematch`; `KOFXI_REMATCH_LEGACY_030A=1`
  conserva la vía v10 de `0x030A`. Resultado headless: la escena no sale de
  `0x03020303`, los
  dos equipos vuelven con orden/punto/líder/vida iniciales y el combate nuevo
  responde (actores, daño, reloj); no hay `0x0308`/`0x030A`/`0x0302` ni recarga.
  Se midió que los words crudos muestran `A+Start` en esa pantalla (`p1=FF73`,
  `p2=FFF3`), que el SAVE del v10 en `pc 0x8C069A22` guarda `00FFFFFF` y que
  saltarse la secuencia de entrada acaba en fault `0x400`. Límites: la segunda
  revancha seguida no se llegó a medir (el segundo KO no se alcanzó en la
  ventana), versus de producto (no dos humanos), solo headless y sin ROM/
  hardware; no cierra la revancha D. Evidencia:
  [revancha en 0x0308](../research/runtime/rematch-ko-entry-2026-11-12.md).
- **13-nov-2026 (menú de revancha de 3 opciones):** se fija el diseño del menú
  minimalista en la determinación del ganador: ambos jugadores votan A = revancha,
  B = order select, C = seguir el curso normal; timeout 6 s (360 frames) con
  default a continuar; prioridad `order > rematch > continue`. La base host ya
  implementa loser-only A/B, snapshot inicial, overlay de una línea y el menú para
  draw/derrota que el router manda a `0x0304`/`0x0306` (draw por tiempo medido como
  `0x0303 → 0x0306`, sin `0x0308`; reinicio en el sitio probado). Se midió que el
  curso normal posterior a `0x0308` va a `0x0302` (order select), no a character
  select; el character select (`0x0301`) y el random select siguen sin confirmarse
  dentro de ese flujo. Candidatos de fichas: `0x8C369660`/`0x8C369662` (+1 por
  moneda en versus; decremento/continue resuelto en M1.2). **M1 (lógica) hecho y
  probado en headless:** votos P1/P2, A rematch/B order/C continuar, prioridad
  order > rematch > continue, timeout 360 y gate de ficha con override; con ambos
  votos la elección se ejecuta en el acto, pero el default/timeout cae en el router
  natural (~532 frames). El **menú gráfico centrado queda aparte (M-GUI)**. Se
  documentó e implementó la política de moneda con el menú abierto (0 fichas →
  solo C; moneda 0→positivo reinicia la ventana y habilita A/B; free play salta la
  regla). M1.1: el router se retiene y una moneda después del timeout reinicia la
  ventana; el default sin votos sigue saliendo en el router (~532). Faltan la
  semántica/decremento de contadores y el flag real de free play. No hay
  ROM/hardware. Plan, fases M0–M5 y presupuesto de memoria:
  [menú de 3 opciones](../plans/plan-menu-revancha-3-opciones.md).
- **13-nov-2026 (M1.2: fichas, wins y menú solo 2P):** la prueba en ventana del
  usuario reportó cuatro cosas. Se midió y corrigió: (1) los u16
  `0x8C369660`/`0x8C369662`/`0x8C369664` son copias del gestor de créditos; la
  fuente es `0x8C38C542`/`0x8C38C544`/`0x8C38C546` y el continue decrementa
  ambas capas (1→0 con una moneda; 2→1 con dos). El menú ahora consume la ficha
  al aceptar A/B y el valor no se repone. (2) El cierre de combate actualiza
  `team+0x64` (victorias, versus: 0→1) y `team+0x9C` (puntuación, arcade:
  157 400→309 000); el snapshot los borraba y ahora se conservan (wins 1 tras la
  revancha; puntuación 309 000 tras el order select). (3) El menú es **solo para
  dos jugadores**: en arcade 1P el lado 2 es CPU (`human=2`), no se abre y el
  ganador sigue su recorrido normal. Con dos jugadores, si el perdedor no vota, C
  por defecto llama al router original (sin `CONTINUE?`/`GAME OVER` forzado) y el
  ganador sigue su run como sin el hack; si el menú ya se ofreció en `0x0308`, no
  se repite el prompt en `0x0304`/`0x0306`. (4) A/B restauran el equipo ya
  resuelto y no re-tiran el random; queda como limitación declarada. Todo
  headless, sin ROM/hardware. Evidencia:
  [observaciones del menú de revancha](../research/runtime/rematch-menu-observaciones-2026-11-13.md).
- **13-nov-2026 (estado actual del cheat de rematch):** se congela el
  comportamiento real del prototipo en
  [estado actual del cheat](../research/runtime/rematch-cheat-estado-actual-2026-11-13.md):
  menú solo 2P, A/B/C, timeout 6 s, ficha, wins/puntuación y flujos 1P/2P, con
  la lista de puntos no cerrados. **No es la especificación final**: el usuario
  hará una especificación desde cero porque la lógica todavía no está 100 %
  cerrada.
- **12-nov-2026:** estudio dirigido de **close normals** (88/91/94/97) con
  estático de `Section 10` y medición headless. El criterio correcto de
  activación es `hitbox_active & 1` (slot 0), no la caja explícita: un registro
  puede mantener el slot sin repetir geometría (Oswald 94/97). Con ese criterio
  Ash coincide exactamente en las cuatro ventanas (6–8, 8–10, 5–6, 5–7) y
  Oswald en 88/91/97 (94 confirma el inicio f7; el fin se contamina por
  contacto). Empuje medido (`world_x`, Ash vs Kim): ligeros +57 al golpear y
  ~+59 al bloquear; pesados +97 al golpear y +127 al bloquear. Censo estático
  de los 40 personajes añadido (`scripts/census_close_normal_activation.py`);
  las ventanas no son universales (inicio 2–16, duración 2–12). Sonda de
  ejecución natural EC94/`0C62D6`/`BF808` con Tizoc: **0 entradas** en los
  siete overrides; resultado negativo acotado, no prueba de inalcanzabilidad.
  R01 sigue abierto. Evidencia:
  [close normals](../research/runtime/close-normals-activation-pushback-2026-11-12.md)
  y [sonda EC94](../research/runtime/r01-ec94-natural-probe-2026-11-12.md).
  En la misma fecha, la [atribución EC94](../research/runtime/r01-ec94-attribution-2026-11-12.md)
  enlazó estáticamente acción→anim→selector (`scripts/attribute_ec94_selectors.py`)
  y la comprobó con peticiones dirigidas: Tizoc 207/210→`4D9C`, 208/212→
  `4F9C`+`5238`, Kula 203→`59E0`, con los patrones de llamada esperados
  (`4D9C`→`BF808`+`0C62D6`, `5238`→`0C62D6`). Cuatro peleas CPU vs CPU
  (3600 + 3×12 000 frames) ejecutaron `0C62D6` **280 veces naturalmente** y
  `BF808` 5 veces; ningún handler EC94 se alcanzó de forma natural. Dos barridos
  de input con pad (25 + 42 intentos, qcf/qcb/dp/hcf/hcb y dobles motions ×
  botones) tampoco registraron 207–212 (EC94=0). Los índices 6/7 (`53E0`) no se
  observaron porque las anims 177/183 no se ejecutaron en la petición forzada.
  La petición `+0xF4` y la marca CPU son diagnósticos de host; R01 sigue
  abierto.
  En la misma fecha, la [puerta de cambio](../research/runtime/r01-action-change-gate-2026-11-12.md)
  refutó que `A022` codifique el comando de 207/210: `00D0`/`00D4` son las
  acciones siguientes (208/212) y el tercer operando es un umbral escalado.
  `A022` escribe `+0x43C/+0x43E/+0x440` y enciende `+0x46C` bit 0; el invitado
  `0x8C09DF02` lo consume con `0x8C097B00` sólo si `s32[+0x1C] > 0` y
  `s16[+0x02] <= s16[base] + umbral` (`base` = `0x8C27CA80` si `word1 == 0`,
  si no `0x8C217998`). En Tizoc la puerta es `Y <= 224 + 296`; en Ralf
  219/223→220 es `base = 0`, umbral 0. La petición `+0xF4` deja `+0xDC = 0x100`
  (sin los bits `0x01803000`), así que la ruta del intérprete no llega a
  `0x8C09DF02` y no se observó otro consumidor: la petición 207→208 queda
  armada 329 frames mientras el actor sube. Eso explica el estancamiento de
  208/212 y la ausencia de `53E0`, no una inalcanzabilidad. Censo nuevo
  `scripts/attribute_action_change_gates.py` (3728 puertas, 41 archivos; `A022`
  aporta 12). Con la separación mínima de cuerpos (98 px), el box 111 de
  176/182 (~80 px de alcance) no conecta, así que 177/183 sigue sin observarse.
  El disparador de entrada de 207/210 sigue sin identificarse.
  En la misma fecha, el [selector de input](../research/runtime/r01-input-selector-2026-11-12.md)
  identificó `0x8C075A2C → 0x8C0A4410` y las tablas de 6/8/21 candidatos, y
  añadió la traza `KOFXI_UNI_ACTION_SELECTOR_TRACE` con
  `scripts/summarize_action_selector_trace.py`. En Tizoc el candidato 4
  (`0x8C07CC98`) devuelve 191/197 y el 12 (`0x8C077D12`) 89/95/100/106; con
  qcf/qcb/dp/hcf/hcb (HP y LP), comandos cargados y barra llena (336) no
  aparecen 207/210. El negativo es acotado. La ruta especial usa
  `0x8C07CD44 → 0x8C07D114/0x8C07D494`; el addendum del mismo día corrige la
  base (la tabla de comandos es `block+0x00`, `0x8CD62D40` para Tizoc, no
  `0x8CD630E0`/`+0x4E8`, que es el bloque de cuerpo).
  En la misma fecha, la [matriz de acciones universales](../research/runtime/universal-actions-headless-2026-11-12.md)
  midió 27 entradas en Tizoc y Ash: caminar `1/2`, agacharse `4`, salto
  `8/9/10/11/12/13`, dash `25`, run `29/30`, backdash `35`, normales
  `88/92/95/98`, agachado `90/93/96/99`, blowback E `160`, aire `106`, throw LP+LK
  `27`, throws 4/6+C/D `176/177`, roll `28`, taunt `270`; las diferencias (`100`, `184`, `94`) son
  específicas. La guardia real con P2 atacando da de pie `47/48/49` y agachada
  `5 → 51/53`, sin daño; sin guardia las reacciones son `305/308/314`, y E en
  el aire da `161`. Los normales cerca/lejos se midieron a 58/80/122/224/320
  px: cerca `88/91/94/97`, lejos `89/95/92/98`; a 80 px LP sigue close pero
  LK/HP/HK ya son far. Los throws universales 4/6+HP y 4+HK dan `176` (Ash
  6+HK `177`) a ~68 px y fallan a 74 px (umbral ≈70 px). La rama
  `origin/ATG-01` no tiene estudio de close normals; añade daño CH/guard
  (`counter_hit_damage_per_action`, `guard_damage_per_action`) y ACTION_LABELS
  de Ralf/Clark, que complementan el informe sin cambiar activación ni empuje.
  El informe añade el mapa del intérprete (parseo
  `0x8C0829AC`, selector `0x8C075A2C → 0x8C0A4410`, cadena `0x8C080034`,
  emparejador `0x8C07F724`, ruta especial `0x8C07CC98 → 0x8C07CD44`). Quedan
  6+LP/4+HP a distancia close y el disparador de 209/211 de Tizoc; 207/210 ya
  están identificados como comandos de Ash/Terry/Shen y observados en Ash.
  En la misma fecha, el [informe de tablas de comandos](../research/runtime/r01-command-tables-207-210-2026-11-12.md)
  decodificó la estructura por personaje y la dejó reproducible con
  `scripts/decode_command_tables.py`: `row = u8[0x8C35B058+char]`,
  `block = u32[0x8C35B1F8+row*0x98]`, cuatro listas de índices u16 LE con el
  índice en el byte alto y fin `0xFFFF`, y metadatos de 22 bytes con el
  actionID en el campo 0. El censo de **35 de los 40 personajes** da 207/210
  como comandos de 17 personajes cada uno (Ash, Terry, Kim, Ralf, Athena,
  Kyo…) y **no** de Tizoc (209/211), lo que explica el negativo de Tizoc por
  datos. Se observaron en runtime 195
  (onda A→B→C→D con 3 barras), 207 (`QCFx2+K` durante la mejora), 208
  (`QCFx2+E` con 3 barras) y 209 (consumidor `0x8C09DF02`, candidato 5);
  sin la mejora, `QCFx2+K` da 194 y `QCFx2+P` da 193. R01 sigue abierto.
  En la misma fecha, el [informe de sección 1 y CIB](../research/runtime/uni-command-list-and-effect-banks-2026-11-12.md)
  confirmó que la tabla de comandos es la **sección 1** de cada `.UNI` de
  personaje (el bloque de RAM es una copia) y que los patrones de comando
  están en el archivo global `cmndlist.cib` (117 patrones, cargado en
  `0x8CF6C620`, puntero `0x8C35BD54`; el emparejador `0x8C07DF88 →
  0x8C07E170` indexa con `(f1+221)&0xFF`). **49 de las 117 entradas del CIB
  están referenciadas**: `CIB[19]` es `QCFx2+botón` (Ash 193/194/196/206/207/
  208 y Tizoc 203/204), `CIB[25]` `QCF+P`, `CIB[38]` la secuencia de botones
  de Ash 195 y `CIB[4]` la plantilla genérica de 148 acciones. El censo estático de los 40
  personajes da 207 en 20, 208 en 22, 209 en 22, 210 en 20, 211 en 20 y 212
  en 18. El último `.UNI` (`0089_0031.UNI`, nombre original `0031.UNI`) es un
  banco de efectos visuales (secciones 10/11/12/22, 12 animaciones, sprites
  de energía/explosión, cargado en `0x8CEFFDBC`), no un personaje ni un
  config; el grupo `0030` es una entidad no jugable con ACB/CVB/FCB/TXB y
  `0028` una entidad pequeña con scripts. La semántica de los opcodes del CIB
  sigue abierta.
  En la misma fecha, el [informe de cadena](../research/runtime/uni-animation-reference-chain-2026-11-12.md)
  documentó el recorrido acción→animación→sprite con offsets (Sec1 → CIB →
  Sec5 `0x16+action*4` → Sec4 `0xA001` → Sec10 `frame_id` → Sec11 TD →
  Sec22 tiles de 32 B → `.PAL`) y añadió `scripts/trace_uni_action.py`. El
  botón vive en `f5`: `0x01=A`, `0x02=B`, `0x04=C`, `0x08=D`, `0x10=E`,
  `0x20=Start` (sólo Adelheid 206 y Shion 235/236). Hueco: **Tizoc 202**
  apunta a animaciones 138/139 ausentes de su Sec10; Elisabeth, Tizoc y
  Kasumi no tienen ninguna y otros tienen sólo una, así que la acción 202 es
  una referencia colgante o externa, no una animación perdida.
  En la misma fecha, el [informe de cobertura](../research/runtime/uni-coverage-and-audio-2026-11-12.md)
  cerró el mapa del formato: el camino comando→acción→animación→sprite está
  decodificado; quedan semántica fina de Sec3/17/18/19/20, opcodes de Sec4
  que no son `A001` y el render SOSB/SOSP. El `.UNI` no contiene audio: hay
  359 ADX aparte (300 voces mono 18 kHz, 37 BGM estéreo 24 kHz; `ADX0000`–
  `ADX0027` por personaje) y el juego construye `ADX%04X.ADX` (cadena en
  `0x8C111480`, dispatcher `0x8C0A1E8C`). El puente estático acción/cue→ADX
  no está validado; el mejor candidato es la sub-tabla 6 de Sec18 (pista de
  cues por acción, `player+0x208`), pero sus valores (`0x50`–`0x6d`…) no son
  IDs de ADX directos (`0x57`/`0x84` son BGM).
  En la misma fecha, el [informe del taunt de Adelheid](../research/runtime/adelheid-236-start-rose-2026-11-12.md)
  reprodujo `236+Start` (acción 206) con pasos de 2 frames (3–5 dan el taunt
  270). El script crea dos objetos con `A003` (acciones 18/21) que usan las
  animaciones 15/16 y 7/8 de Adelheid (TDs 22/23/24/28/29/19) y se renderizan
  como Rose, la hermana, cruzando la pantalla a ~4 px/frame sin cajas. Los
  sprites están en el Sec11/Sec22 de `0074_0023.UNI`, no en 0028/0030/0031.
  La duplicación y el audio quedan abiertos.
- **10-nov-2026:** fixtures R01 4/4; `0C6338` natural 3/3 y con IRQ real 6/6
  (TMU0, handler `RTE` con testigos `r8/FR2`, `FPSCR=0x00040000`, entrega en
  la entrada y en `0C6200`); `0A377A` con diferencial instrucción a
  instrucción (Ctx, 16 MiB, 8 accesos, 24 ciclos); `0C6200` recuperado en C y
  verificado 2.784 casos + 3 entradas naturales; `0A2060` con override directo
  opt-in, 189/189 entradas y 670 muestras EQUAL; `0C62D6`, `0939B0` y
  `BF808` con C verificado y override opt-in (96+32+6 casos; 0939B0 6/6; el
  candidato de los siete overrides dio 670 EQUAL); auditoría del
  cierre transitivo que corrige el grafo (`0C3B34` no llama a `0C6200`; el
  ciclo vuelve por `0A2060`); manifiesto a 3801 direcciones con EC94 y tamaños
  R01 corregidos; `KOFXI_STATE_HASH` añade ARAM; R02 pasa a opt-in estricto
  (`named`, fuera de `default_boot` y `all`) y la ruta natural de 233/234/235 ya pasa con
  `j.63214,63214+E` con P1 en el aire (P2 en el aire solo para conectar).
  R01/R02 siguen abiertos. Evidencia:
  [0A377A](../research/runtime/r01-0a377a-instruction-2026-11-10.md),
  [IRQ 0C6338](../research/runtime/r01-0c6338-irq-2026-11-10.md),
  [0C6200](../research/runtime/r01-0c6200-integration-2026-11-10.md),
  [0A2060](../research/runtime/r01-0a2060-integration-2026-11-10.md),
  [cierre](../research/runtime/r01-transitive-closure-2026-11-10.md) y
  [R02](../research/runtime/r02-forwarder-2026-11-08.md).
- **10-nov-2026 (continuación):** EC94 completo con C (grupo A 277 + B/C/D/E 250 casos)
  (58 del par + 219 de `5588/56F4/5854/5B42/5C38`); callees de `0C3B34` con 37/37 casos IRQ sintéticos y composición combinada 77
  casos (10 compuestos, 2 excluidos), aunque ningún callee aparece con los
  fixtures R01; R03 corrige el selector (ningún nibble natural >7, `0x8064`
  despacha 6/4) y mide despacho forzado de 8/9/A/B/E/F; R02 alcanza naturalmente
  233/234/235 con `j.63214,63214+E`, P1 en el aire, pasos de 2 frames y
  medidor ≥224 (A031 entries=28), y mide el airthrow normal 178; el caller A029
  completo pasa un replay headless Linux (670 muestras EQUAL, 6.967
  entradas/componente; variante con dispatcher 189/90). Manifiesto 349 C/296
  comparadas/47 integradas; F0 triage propone cortes. Evidencia:
  [EC94](../research/runtime/r01-ec94-bcde-2026-11-10.md),
  [IRQ callees](../research/runtime/r01-0c3b34-irq-callees-2026-11-10.md),
  [R03 runtime](../research/runtime/r03-slot8-runtime-2026-11-10.md),
  [R02 gate](../research/runtime/r02-gate-233-2026-11-10.md),
  [R02 airthrow](../research/runtime/r02-airthrow-normal-2026-11-10.md),
  [E1](../research/runtime/r01-a029-context-headless-2026-11-10.md) y
  [F0](../reports/f0-triage-2026-11-10.md).
- **05-nov-2026:** viabilidad macOS arm64 headless, ventana Vulkan/MoltenVK,
  input scriptado y teclado físico (moneda, Start, selección de equipo y VS);
  medición de rendimiento con el ROM original (59,94 fps sostenidos en combate,
  2,5× sin límite de presentación, 4,1× headless; con audio, ≈0,1 % de muestras
  descartadas),
  comparación medida con Flycast 2.6 (158 frente a 582 MiB de RSS, 0,461 frente
  a 0,329 núcleos), carga de flash de 128 KB con rechazo de archivos inválidos y
  menú de sistema F2/P con modo, vídeo, persistencia y salida; corrección del
  origen del ROM (el payload compilaba un zip modificado que anula dos
  funciones; restaurado el original, guarda de hash en la extracción y
  verificación pública CRC32/SHA-1/SHA-256 con `make verify-rom`); plan de
  modos, precarga de recursos y ritmo estable escrito y enlazado;
  corrección de parches CRLF, presets macOS, consolidación editorial de R01 y
  reconciliación del inventario `0C6338`/`0C0D67xx` (3791 direcciones, 0 tamaños
  desconocidos). No cambia R01–R05 ni cierra F7. Evidencia:
  [macOS headless](../research/runtime/f7-macos-headless-2026-11-05.md),
  [macOS ventana](../research/runtime/f7-macos-window-2026-11-05.md),
  [input macOS](../research/runtime/f7-macos-input-2026-11-05.md),
  [input físico macOS](../research/runtime/f7-macos-physical-input-2026-11-05.md),
  [rendimiento macOS](../research/runtime/f7-macos-performance-2026-11-05.md),
  [Flycast vs recomp](../research/runtime/bench-flycast-vs-recomp-2026-11-05.md),
  [flash macOS](../research/runtime/f7-macos-flash-2026-11-05.md),
  [menú de sistema](../research/runtime/f7-macos-system-menu-2026-11-05.md),
  [incidente del ROM modificado](../research/runtime/rom-mod-incident-2026-11-05.md),
  [checksums del ROM](../rom-checksums.md),
  [auditoría del plan](../reports/auditoria-plan-maestro-2026-11-05.md) y
  [reconciliación de inventario](../reports/reconciliacion-inventario-0c6338-2026-11-05.md).
- **24-oct-2026:** consolidación de autoridad documental, estado vigente, H1/H2,
  lotes R01–R05 y backlog restante. Incorpora E/helper sin promoverlo a aceptación
  runtime ni cerrar EQ-01, fullspeed o fases globales.
- [Decisiones de memoria/plataforma](../plans/plan_port_multiplataforma.md): conservar
  sus contratos técnicos; el orden de ejecución lo decide este documento.
- [Integración dream-recomp](../plans/plan_dream_recomp.md) y [recetas actuales](../../recomp/README.md).
- [Decisiones de validación revisables](../plans/decisiones-validacion-original.md).
- [Cadena semántica UNI](../plans/plan-uni-decomp-semantic.md) y [escenarios versus](../recomp/offline-versus.md).
- [PS2 como segunda fuente y alcance separado](../plans/plan-port-ps2-uni.md).
