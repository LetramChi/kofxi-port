# Decompilación — tablero

> Orden de trabajo futuro: [plan maestro de decompilación y portabilidad](../plans/plan-maestro-decomp-port.md).
> Consolidado el 24-oct-2026: define el estado vigente, los lotes R01–R05,
> las fases restantes y sus criterios de cierre. Manda sobre el orden de trabajo.

> Inventario vigente: [manifiesto por dirección](kofxi/function_manifest.json) y
> [tracker TSV](kofxi/function_manifest_tracker.tsv) y
> [resumen generado](kofxi/function_manifest_summary.md). Los inventarios de
> [llamadas](kofxi/call_site_inventory.tsv) y [alcanzabilidad estática](kofxi/function_reachability.tsv)
> detallan destinos, entradas referenciadas y candidatos sin llamarlos muertos. El progreso anterior
> con notas detalladas se conserva como evidencia histórica en `kofxi/progress.md`.

Índice técnico de decompilación y recursos de trabajo. Para decidir qué sigue,
leer primero el plan maestro; este tablero enlaza los módulos y sus evidencias.

> [`COMO_RETOMAR.md`](../archive/COMO_RETOMAR.md) conserva el handoff histórico de septiembre:
> útil para contexto y trampas de método, no como estado o prioridad actual.

Si Ghidra o flycast no están disponibles, saltá directo a
[§ Trabajo que NO necesita Ghidra ni flycast](#trabajo-que-no-necesita-ghidra-ni-flycast).

## Estado en una tabla

| Target | Estado | Detalle |
|---|---|---|
| **bios** (`bios0.ic23`) | **cerrada** | 15 funciones `verified`, boot completo, traza MMIO 1072/1072 contra flycast. `bios/INFORME_FINAL.md` |
| **kofxi** (`ax3201p01.fmem1.dec`) | en curso | Cifras vigentes por dirección en el [resumen generado](kofxi/function_manifest_summary.md); estado, prioridades y límites en el [plan maestro](../plans/plan-maestro-decomp-port.md). Las aceptaciones indexadas no son un censo completo de integración ni un porcentaje de juego terminado. |

Las decisiones técnicas de portabilidad están en `../plans/plan_port_multiplataforma.md`;
la viabilidad y aceptación por plataforma siguen el plan maestro y no se deducen
de que aquellas decisiones estén documentadas.

## Dónde está cada cosa

1. `../plans/plan_port_multiplataforma.md` — las decisiones de base y por qué.
    Conserva contratos técnicos; el **plan maestro** manda sobre el orden de trabajo.
2. `kofxi/function_manifest.json` — inventario vigente por dirección, aliases,
   procedencia y estados separados. Ejecutar
   `python3 scripts/kofxi/render_function_manifest_summary.py` para regenerar
   `function_manifest_summary.md` y `function_manifest_tracker.tsv` desde el
   manifiesto. `kofxi/call_site_inventory.tsv` conserva el censo de llamadas
   extraído por Ghidra. `kofxi/progress.md` conserva notas y resultados anteriores.
3. `kofxi/README.md` — mapa del binario y orden de módulos.
4. Notas de análisis por módulo:
   - `kofxi/startup.md` — el CRT y el arranque (todo `verified`).
   - `kofxi/libc.md` — hojas de libc: divisiones, copia y cadenas.
   - `kofxi/cart_io.md` — mapa del módulo cart/G1 (inventario, call graph,
     lotes) + §§ Lote 1, Lote 2 y las dos sesiones de resolución de llamadas
     indirectas, que **mandan sobre el mapa** donde se contradigan.
   - `kofxi/timer.md` — la base de tiempo del juego (TMU TCNT0), tres hojas
     con ~60 call sites en todo el binario.
   - `kofxi/registry.md` — el registro de handlers del binario (~30 call
     sites) y su conexión con las IRQ de Holly y la tabla de `VBR`.
5. `../../decomp/CONVENTIONS.md` — reglas de nombres, estados y C.
6. `REPRODUCIR.md` — cómo reconstruir el proyecto y correr todo.

## Los dos recursos exclusivos

Esto es lo que limita el paralelismo, y es la única regla que hay que respetar:

| Recurso | Regla |
|---|---|
| **Escribir en Ghidra** | **uno a la vez**, sin excepción |
| **flycast-gdb** | **uno a la vez** (acepta una sola conexión GDB) |

Ojo: el MCP de Ghidra está conectado a la **misma instancia** que tienes
abierta en la GUI. Los cambios que hace un agente aparecen en tu ventana y los
tuyos los ve el agente. No se corrompen, pero sí se entrelazan de forma
confusa, y un `save` guarda también lo que el otro dejó a medias. Así que
"escribir en Ghidra" incluye **editar a mano en la GUI**.

Leer Ghidra (decompilar, xrefs, listar) es libre y no cuenta.

La regla vale también para el programa PS2 (`kofxi_ps2`, ver abajo): es otro
programa, pero vive en la misma instancia.

## Segunda fuente: la versión PS2 (SLPS-25660)

El ejecutable PS2 (`ps2_extracted/SLPS_256.60`, MIPS R5900, Metrowerks, sin
símbolos) sale del mismo código fuente del juego. Detalle y cifras en
`../plans/plan-port-ps2-uni.md`. Cómo se usa aquí:

- **No cambia qué se decompila**, que sigue siendo el SH-4. Tampoco cambia
  contra qué se verifica: el C calca el ASM SH-4, y la revisión de
  equivalencia es contra ese ASM.
- **Sí cambia cómo se entiende cada función.** Si una función SH-4 tiene
  gemela MIPS, la decompilación MIPS se lee como segunda fuente para la
  intención (qué campos, qué ramas, qué nombres). Ghidra lee MIPS mucho mejor
  que SH-4.
- **Mide la frontera de la HAL.** Con gemela PS2 = código del juego, portable
  por naturaleza. Solo en SH-4 = capa de plataforma (PVR, G1, AICA,
  interrupciones).
- Los pares se registran en `kofxi/ps2_pairs.json`, con `addr_sh4`,
  `addr_mips` y la evidencia del emparejamiento (cadena compartida,
  constante, forma del call graph). Es la única fuente de verdad: el tracker
  no lleva columna propia.

Advertencias:

- **Los compiladores son distintos.** El inlining, el orden de accesos, las
  relecturas y la forma de los bucles **no** se copian de la PS2.
- Lo que se deduzca solo de la PS2 es **confianza B** hasta que el ASM SH-4
  lo confirme.
- La ISO es un rip de la scene (TGBUS) con cadenas de CRI reescritas. Hasta
  validar el ELF contra el hash de redump, no se usa como referencia exacta
  de código (ver el plan, § 0).

## Mediciones históricas

> Medición consolidada de los tres ejes (decompilación, HAL y subsistemas de
> hardware), con proyecciones de ritmo. Sus cifras son históricas; la línea
> base actual está en [`kofxi/function_manifest_summary.md`](kofxi/function_manifest_summary.md).
> El cierre estático desde la raíz más entradas referenciadas como datos alcanza
> 83,9 % de los bytes medidos; es un proxy de alcanzabilidad, no cobertura de
> código recuperado ni de ejecución. El inventario incluye
> [alcanzabilidad por función](kofxi/function_reachability.tsv), [llamadas](kofxi/call_site_inventory.tsv)
> y [resumen del cierre](kofxi/function_reachability_summary.json).

El resumen anterior de **~2,3 % por funciones es histórico**. El trabajo registrado cubre el arranque
(`startup`), buena parte de `libc` — incluidas las cuatro rutinas de división
software, que solas suman ~650 call sites — y el inicializador del menú de
debug. El lote 1 de `cart_io` está `verified`: es el **primer módulo que toca
hardware**, con `src/cart_io.c` propio y accesos vía `hal_mmio`/`hal_sh4`. El
lote 2 también está `verified`, con pruebas host de seek y lanzamiento GD-DMA.
Desde el 2026-09-21 están además **la cadena de interrupciones entera**
(`registry` + trampolín, recorrida sin pasos manuales en el test de
integración) y **el driver de IRQ de gráficos con el pipeline de frames**
(los 6 callbacks, el watchdog, el planificador y sus estados); ver
`../archive/COMO_RETOMAR.md` § La sesión del 2026-09-21. El orden de
módulos que sigue está en `kofxi/README.md` § Orden de trabajo: `libc` →
`cart_io` → `pvr_resource` → `sx_core` → `menus` → lógica del juego.

Las dos decisiones de base de portabilidad ya están tomadas e implementadas
(`../plans/plan_port_multiplataforma.md`), así que levantar módulos nuevos ya
no arrastra decisiones estructurales.

## Trabajo que NO necesita Ghidra ni flycast

Esto es lo importante para avanzar en paralelo, o cuando las dos herramientas
están ocupadas o no están a mano. Todo lo de abajo se hace con el repo y un
compilador, nada más.

### A. Tests para lo que ya está levantado — cerrado

Las siete funciones de `decomp/kofxi/src/libc.c` tienen casos enfocados. El
constructor `dbgmenu_init_labels` también comprueba sus 63 pares completos,
126 lecturas y 63 escrituras. Las seis pruebas nuevas se validaron por
mutación; ver `kofxi/progress.md`.

### B. Pasar las 6 de `lifted` a `verified` — cerrado

Se revisaron contra `disasm/ax3201p01_full.txt` sin abrir Ghidra. La revisión
detectó y corrigió las relecturas que faltaban en `libc_strncmp`; el tracker
queda en 19 `verified`, 0 `lifted` y 1 `analyzed`.

### C. Backend de la HAL para una plataforma real — hecho

`decomp/hal/host/` implementa `hal_mmio` y `hal_sh4` con estado real (TMU,
ack de interrupciones de Holly, máscaras, IMASK), sin depender de SDL, con
test headless y 5/5 de cobertura por mutación. `decomp/hal/sdl2/` añade
ventana, reloj e input. Ver `../../decomp/hal/host/README.md`.

Lo que sigue en este frente ya no es la HAL sino el **eje C**: PVR2, AICA e
input real. `hal_host_unknown_top()` dará el orden de trabajo con datos en
cuanto haya un bucle de juego que lo ejercite.

### D. Herramientas y análisis sobre la imagen

Todo lo que lea `decrypted/ax3201p01.fmem1.dec` con Python. Ya hay tres
scripts así en `scripts/kofxi/` como referencia:
`scan_call_targets.py`, `gen_dispatch.py` y `scan_code_write_markers.py`.

Cosas concretas que faltan por ahí:

- Cruzar los strings de versión `sx_*` (`0x8C1137D9–0x8C115D49`) con las
  tablas que los referencian, para delimitar los módulos de
  `sx_core` antes de tocarlos.
- Buscar más tablas de punteros y estructuras repetidas en la imagen; el
  método del escaneo de `call_targets` se generaliza.
- ~~**Emparejar funciones SH-4 ↔ MIPS por cadenas compartidas.**~~
  **Hecho (2026-09-28):** `scripts/kofxi/pair_ps2_strings.py` (+ tests en
  `test_pair_ps2_strings.py`) genera `kofxi/ps2_pairs.json` en medio segundo.
  Resultado: 126 cadenas referenciadas en ambos binarios, 107 únicas y
  **64 pares** (18 A, 46 M), más 4 ambiguos (hojas de CRI sin prólogo).
  Control independiente: los 27 pares de CRI conservan el orden de enlazado
  en los dos binarios (0 inversiones de 351). Tres pares coinciden con
  direcciones ya conocidas por otras vías: `0x8C0669EE` (CharaDirector),
  `0x8C0699BC` (LEADER SELECT) y `0x8C0CB596` (TimeOver).
  Las cadenas compartidas son sobre todo **nombres de tareas y directores**
  (`CharaDirector`, `1P INFO`, `HPBAR`, `STAGE SELECT`…) y **CRI**
  (`cvFs*`, `adxf_*`). **El menú de debug de AW no está en PS2**: ninguna de
  sus 64 etiquetas (`MUTEKI`, `No Life`…) ni `Debug Menu` aparece en el ELF.
  Límites del SH-4: 31 de los 64 pares caen en funciones que Ghidra aún no
  creó (`sh4_entry_source` = `prologue` o `probable`); son candidatas
  directas a G2.
- ~~**Propagar los pares por el call graph y medir la frontera.**~~ **Hecho
  (2026-09-28):** `scripts/kofxi/propagate_ps2_pairs.py` es ahora el que
  genera `kofxi/ps2_pairs.json` (llama a la etapa de cadenas). Resultado:
  **260 pares** (64 por cadenas y 196 por call graph), con hold-out de 9/9
  correctos y orden local de 0,75 (0,08 al azar). La frontera es espacial:
  juego en `0x8C060000–0x8C0DFFFF`, y 163 funciones de plataforma llamadas
  desde el juego. Detalle y camino a la meta en
  `../research/2026-09-28-handoff-ps2.md`.
- ~~**Clasificar la superficie de API.**~~ **Hecho (2026-09-28):**
  `scripts/kofxi/classify_api_surface.py` → `kofxi/api_surface.json`.
  Informe y cola de revisión en `../research/2026-09-28-api-surface.md`.
- **Siguiente en esta línea, sin Ghidra ni flycast:** subir el recall
  siguiendo llamadas indirectas (`jalr` en MIPS y las tablas de punteros de
  `call_targets.json` en SH-4).

### E. El otro frente del repo: UNI y animaciones

El trabajo de formato UNI, hitboxes y el visor (`docs/research/animation/`,
`docs/architecture/formats/`, `webapp/`) es independiente de la decompilación
y no necesita ninguna de las dos herramientas. Nota importante que salió de
la última sesión: **el menú de debug del juego no trae visor de cajas de
colisión**, así que validar hitboxes contra el juego por esa vía no es una
opción; hay que seguir por la lectura de RAM o buscar un visor fuera del menú.

## Qué necesita cada herramienta

Para saber qué queda bloqueado cuando una no está disponible.

### Necesita escribir en Ghidra — uno a la vez

- **G2. Crear en lote las ~700 candidatas** de `probable_new_entries` en
  `kofxi/call_targets.json`, más el bloque de `0x8C04F3C4–0x8C04F4E0` (tiene
  prólogo de ISR y ningún límite de función; se llega por la tabla de
  `VBR + 0x200`).
- **G3. El resto de `libc`.** Hecho: las 4 divisiones, `memmove` y
  `movmem_bytes`. Quedan en la ventana los 5 wrappers FPU
  (`0x8C0FC6A0/6F0/740/790/8E4`), los trampolines (`0x8C0FC934/97C/990/A24`) y
  las dos tablas de saltos que Ghidra no reconstruyó (`0x8C0FC500`,
  `0x8C0FC598` — "Too many branches", tarea de GUI).
  Ojo: la ventana **no acaba en `0x8C0FD000`** y dos bloques de dentro no son
  libc; ver `kofxi/README.md` § Orden de trabajo, punto 2.
- **G4. El modelo de interrupciones.** **Avanzado**: el mecanismo central ya
  está identificado — `registry_register_handler` (`0x8C0390FC`, ~30 call
  sites) es el registro de handlers del binario, y cuando se le pasa
  `priority == 0x10` habilita una IRQ real de Holly (`SB_IML4NRM/4EXT/6NRM/
  6ERR`, ya en `hal_regs.h`) e instala un trampolín en la tabla de `VBR`. Ver
  `kofxi/registry.md`. **El trampolín `0x8C039342` ya está analizado**: es el
  manejador central de interrupciones — decodifica `INTEVT>>4`, lee
  `SB_IST*` & `SB_IML*` y despacha por categoría vía
  `registry_dispatch_category`. Con eso el modelo queda descrito de punta a
  punta: registro → máscara de Holly → excepción → trampolín → handlers.
  Lo que queda: el cluster de 14
  IRQs de `0x8C042Axx` y su handler compartido `0x8C042AA0`, y las plantillas
  de `FUN_8c039780` (`0x8C0399E8`, `0x8C0399EC`, `0x8C039A1C`, y las de
  `0x8C03998C`/`0x8C039B54`/`0x8C039CC4`/`0x8C039CCC`).
- **G6. `dbgmenu_build_ui`** está `analyzed` pero no levantada: depende de un
  sistema de widgets sin mapear. Mapear ese sistema desbloquea también el
  resto de los menús. **No tiene gemela PS2**: la versión de consola no
  trae este menú (ver § D), así que la PS2 no la desbloquea.
- **G7. Importar el ELF PS2 como `kofxi_ps2`.** MIPS little-endian de 32
  bits, carga en `0x100000`, sin símbolos. **Requisito previo:** Ghidra
  12.1.2 no trae soporte R5900, y con el MIPS de serie las instrucciones de
  128 bits del Emotion Engine (`lq`/`sq`, MMI) salen como inválidas y cortan
  el flujo. Hace falta una extensión de procesador tipo *ghidra-emotionengine*
  que compile contra 12.1.2. Como es SLEIGH puro, en principio no le afecta
  que el decompilador nativo esté compilado a mano para aarch64, pero hay que
  confirmarlo. Después: firmas de la SDK Sony 3.1 (`PsIIlib*3100`) para
  separar las librerías del código del juego.
- Cualquier "esto está tipado como dato y debería ser código": **el MCP no
  puede borrar datos definidos**, así que es tarea de GUI.

### Necesita flycast — uno a la vez

- **Resolver llamadas indirectas: probar Ghidra ANTES que flycast.**
  `get_xrefs_from` **sobre la dirección del `jsr`** devuelve el
  `COMPUTED_CALL` ya resuelto. Que el decompilador no muestre el destino no
  significa que el análisis no lo tenga — son cosas distintas, y confundirlas
  costó una sesión de breakpoints que no hacía falta. Así se resolvieron los
  20 de los loaders de `cart_io` gratis, y encima cubre los caminos que
  **nunca se ejecutan** (como el EPR modo 1), donde un breakpoint no serviría.
  El runtime queda para lo que depende de **valores**, no de destinos.
  Si aun así hace falta runtime: boot en frío con
  `GDBWaitForConnection=yes`, un breakpoint por sitio, quitarlo al primer
  impacto y leer el registro destino (así se cerraron los 14 de
  `0x8C03E410`). **`XDG_DATA_HOME` a un temporal**, o se pierde la SRAM.
- Confirmar hipótesis que no se resuelven estáticamente.
- Base para cualquier experimento largo: **fijar el timer** con `refill.py`, o
  la ronda termina y se pierde el estado. Y levantar los pads virtuales
  **antes** de Flycast si hacen falta inputs.
- Herramienta de barrido ya hecha y reusable:
  `scripts/kofxi/sweep_dbgmenu_flags.py`, con control de validez incorporado.

## Cómo correr todo

```sh
cmake -S decomp/bios -B build/bios \
  -DATOMISWAVE_BIOS_ROM=$PWD/roms/bios0.ic23 \
  -DATOMISWAVE_CART_IMAGE=$PWD/decrypted/ax3201p01.fmem1.dec
cmake -S decomp/kofxi -B build/kofxi \
  -DKOFXI_CART_IMAGE=$PWD/decrypted/ax3201p01.fmem1.dec
cmake --build build/bios && cmake --build build/kofxi
(cd build/bios && ctest --timeout 300) && (cd build/kofxi && ctest --timeout 300)
```

Esperado: **19/19** en bios, **7/7** en kofxi. Los dos targets comparten
`decomp/hal/`, así que un cambio ahí obliga a correr las dos suites.
