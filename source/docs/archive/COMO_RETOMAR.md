# Cómo retomar — estado al 2026-09-21 (+ PS2, 2026-09-28)

> **Handoff histórico.** Para retomar el trabajo actual, empezar por el
> [plan maestro consolidado al 24-oct-2026](../plans/plan-maestro-decomp-port.md).
> Las cifras y prioridades de abajo pertenecen a sus sesiones originales.

> **Novedad del 2026-09-28:** la versión PS2 se usa como segunda fuente.
> 260 funciones emparejadas, la frontera juego/plataforma medida y el camino
> a la meta actualizado en
> [`../research/2026-09-28-handoff-ps2.md`](../research/2026-09-28-handoff-ps2.md).
> Lo de abajo sigue valiendo para el SH-4.

> El tablero técnico está en [`../decomp/README.md`](../decomp/README.md); las notas por función
> están en [`../decomp/kofxi/progress.md`](../decomp/kofxi/progress.md) y el inventario vigente en
> [`../decomp/kofxi/function_manifest_summary.md`](../decomp/kofxi/function_manifest_summary.md).
>
> Archivado el 2026-11-02 desde `docs/decomp/COMO_RETOMAR.md`. Las rutas
> abreviadas `kofxi/…` del relato histórico se refieren a `docs/decomp/kofxi/`.

## Dónde quedó todo

| | |
|---|---:|
| Funciones `verified` | 93 |
| `lifted` (falta revisión de equivalencia) | **0** |
| `analyzed` (falta levantar el C) | 1 (`dbgmenu_build_ui`) |
| Tests | kofxi **9/9**, bios **19/19** (medido el 2026-10-04; la cifra de kofxi era 8/8 el 2026-09-21) |
| Árbol | todo lo de decompilación commiteado |

Última tanda (misma fecha): los 8 auxiliares del encolado de listas
(`gfx_ta_desc_alloc/submit/set_callback/set_list`, `gfx_dma_src_translate`,
`gfx_slot_arm_mask`, `gfx_pvr_read_field`, `gfx_mem_zero`), 78 mutaciones
muertas de 78. Detalle en `kofxi/gfx.md` § Levantamiento de los auxiliares
del encolado, y después el planificador de transferencias
(`gfx_ta_xfer_schedule/start`; la revisión cazó que los anillos 0 y 1 son un if/else): el ciclo completo del
descriptor (reservar → rellenar → enviar → arrancar el DMA → cerrar) está
ya en código levantado, salvo dos rutinas de preparación (`FUN_8c044320`,
`FUN_8c040e20`).

Módulos con nota propia: `startup`, `libc`, `cart_io`, `timer`, `registry`,
`gfx`. El grueso de lo nuevo está en `kofxi/gfx.md` (secciones
"Levantamiento de ...", en orden cronológico al final) y en
`kofxi/registry.md` (las dos secciones "Levantamiento" del final).

## La sesión del 2026-09-21, en resumen

Se pasó de 41 a 61 funciones `verified`, todas con revisión de equivalencia
contra el ASM (PASS en todas) y mutation testing. Dos piezas completas:

**1. La cadena de interrupciones, entera en código levantado.**
`registry_register_handler` → máscara de Holly → `irq_dispatch_trampoline` →
`registry_dispatch_category` → `gfx_irq_handler` → callback por fuente → fase
de frame. El test de integración (`test_integration_host.c`) la recorre
contra el backend real de la HAL sin ningún paso manual: el sink del backend
llama al trampolín. De paso se arreglaron dos bugs del backend (nivel 4
externo por `ISTEXT`; SR restaurado tras el sink, como hace `rte`).

**2. El driver de IRQ de gráficos y el pipeline de frames.** Los 6 callbacks
de las 14 fuentes gráficas, el watchdog de render y el planificador del
pipeline con sus tres despachos y su cierre. El modelo que salió (detalle en
`kofxi/gfx.md` § Levantamiento del planificador de frame):

```
8 nodos de 0x230 B en 0x8C14ABDC, lista doble, estado en +0x14:
  2  gfx_frame_node_submit_lists   encola las 5 listas del TA (ch2-DMA)
  3  (esperando)
  4  gfx_frame_node_start_render   arranca el render
  5  (esperando fin de render; watchdog armado)
  6  gfx_end_of_render_handler     lo pone al terminar el render
  7  gfx_frame_node_arm_vblank     flip preparado
  8  gfx_vblank_in_handler         lo pone al cumplirse el diferimiento
  -> gfx_frame_node_retire_if_done lo saca y suelta sus bits de máscara
```

Y la transferencia de cada lista: `gfx_ta_list_desc_init` prepara un
descriptor hacia el FIFO del TA (`0x10000000`) que espera dos avisos, el fin
del ch2-DMA (`0x8000`) y el fin de esa lista en el TA (1, 2, 4, 8, 0x10);
`gfx_list_transfer_complete` recibe esos avisos, y cuando se cumple la
barrera arranca la siguiente transferencia o cierra.

**Correcciones a notas viejas que salieron al releer el ASM** (todas
corregidas en las notas y en Ghidra): el bit de máscara de los grupos A/B del
registro; el rango de bits de nivel 4 del trampolín (12-18, no 12-26);
`SB_PDTSEL` se escribe con 0; el callback de fin de render se llama con
`+0x08 == 0`; el global `0x8C14BDC0` (modo que difiere las máscaras); y tres
literales de pool que se habían tomado por funciones.

## Lo que queda, por orden

1. **Los callees del driver de gráficos** (~10, todos sin analizar).
   Programación directa del PVR/TA: `start_render`
   depende aún de `FUN_8c04108a`; el estado
   de render pendiente (`gfx_render_state_apply`) llama a nueve rutinas más
   (`0x8C0537E0`, `0x8C043DA0`, `0x8C053880` —sin cargar `r4`—, `0x8C053840`,
   `0x8C0539E0`, `0x8C053BC0`, `0x8C053BD8`, `0x8C0539A0`, `0x8C053A20`).
   Todos están declarados en `gfx.h` y los tests los sustituyen por stubs que
   registran la llamada.
2. **`dbgmenu_build_ui`**, la última `analyzed`. Bloqueada por el sistema de
   widgets, que está sin analizar. La PS2 **no** ayuda aquí: el menú de
   debug no existe en la versión de consola.
   El piloto del método PS2 es la cadena de selección de personajes
   (`kofxi/README.md` § Carril paralelo). `kofxi/ps2_pairs.json` ya está
   sembrado (64 pares); falta G7, importar el ELF con soporte R5900
   (`README.md`).
3. **El resto del binario**: el orden de módulos de `kofxi/README.md` §
   Orden de trabajo sigue valiendo para la plataforma (`pvr_resource`,
   `sx_core`, menús). La lógica del juego ya no espera al final: tiene un
   carril paralelo apoyado en la gemela PS2 (`kofxi/README.md` § Carril
   paralelo). Estamos en ~1,5 % por funciones.

## Cómo se levantó cada función hoy (el flujo que funcionó)

1. Leer el ASM entero (`decomp/_ghidra_export/kofxi/<ADDR>_*.asm`) y **todos**
   los literales de pool con un script sobre `decrypted/ax3201p01.fmem1.dec`
   (little-endian, offset = addr − 0x8C00FF00). No fiarse de la nota.
   **Si la función tiene par en `kofxi/ps2_pairs.json`**, leer además la
   decompilación MIPS de `kofxi_ps2`, pero solo para entender la intención:
   campos, ramas y nombres. Lo que sale solo de ahí es confianza B, y del
   MIPS no se copia nada de forma (orden de accesos, relecturas, bucles),
   porque el compilador es otro. Ver `README.md` § Segunda fuente.
2. Escribir el C con el mismo número y orden de accesos (relecturas
   incluidas). Callees sin levantar: declararlos en el header y definirlos en
   `kofxi_stub.c` (registran llamada y argumentos) y en
   `test_integration_host.c` (abortan).
3. Tests en la stub + mutation testing (script con `touch` al restaurar).
   Cada superviviente o es equivalente (se documenta) o destapa un hueco del
   test (se cubre).
4. Revisión de equivalencia con el agente `decomp-verifier` (modelo sonnet),
   en paralelo con renombrar en Ghidra, `save_program` y documentar.
5. Con PASS: `verified`, `export_annotations.py kofxi`, commit.

## Nueve cosas que aprendimos sobre el método

Valen más que cualquier función concreta.

**1. Para llamadas indirectas, Ghidra antes que flycast.**
`get_xrefs_from` **sobre la dirección del `jsr`** devuelve el
`COMPUTED_CALL` ya resuelto. Que el decompilador no *muestre* el destino no
significa que el análisis no lo *tenga*. Esa confusión costó una sesión de
breakpoints innecesaria. El runtime es para lo que depende de **valores**, no
de destinos — y además el método estático cubre los caminos que nunca se
ejecutan, donde un breakpoint no serviría jamás.

**2. Las tablas de punteros en RAM son el punto ciego sistemático.**
Siete funciones **no tenían límites de función en Ghidra**, todas alcanzables
solo por tabla en RAM. No es mala suerte: el análisis automático no las ve.
Hay que desensamblar la imagen a mano (`scripts/sh4_disasm.py`) y crear la
función. Y cuando la tabla misma está en BSS, solo se puede leer **en
runtime**.

**3. Verificar lo que traen los subagentes no es opcional.**
En cuatro tandas, tres trajeron un error de lectura que solo apareció al
comprobarlo: un registro confundido con su vecino (`IML4ERR` por `IML4EXT`),
una duda dada por cerrada que era otra, y una tabla leída en la dirección de
su *pool* en vez de la tabla — que produjo un "bug del original" que no
existía. Ninguno era descuido tonto; los tres eran confusiones plausibles
entre una dirección y lo que hay cerca.

Corolario de presupuesto: los subagentes rinden para **mapeo amplio** (los
dos `re-mapper` iniciales fueron excelentes), pero para análisis focalizado
cuestan 3-5× y hay que revisarlos igual.

**4. Al levantar, releer el ASM aunque la nota parezca cerrada.** La nota de
`gfx.md` decía `return gfx_frame_phase_dispatch(2);` para los dos handlers
triviales; el ASM devuelve **1**, calculado en el delay slot del `rts`. Es
exactamente la clase de detalle que un resumen en prosa pierde y que el
listado no. Catorce bytes y aún así había un error.

**5. Dos fuentes que se citan entre sí no son dos confirmaciones.** El tamaño
de `cart_io_handle_seek` estaba mal en la tabla de inventario (344 bytes) y la
nota lo justificaba con "coincide con el tamaño del inventario". Salían de la
misma lectura. El cuerpo real son 234 bytes. Cuando dos sitios coinciden,
preguntarse si son independientes antes de contarlo como verificación.

**6. La nota se corrige y Ghidra no.** `gfx.md` había corregido la lectura de
la tabla de fases; los plate comments de Ghidra seguían con la hipótesis vieja
meses después. La herramienta envejece peor que la documentación porque nadie
la relee. Corregir en los dos sitios, siempre, y `save_program`.

**7. Un literal de pool no es una función.** Pasó tres veces en notas
viejas: `0x8C043CE0` (la tabla de fases), `0x8C029924` ("FUN_8c029924", que
no existe) y el límite `0x0080` del trampolín, leído al revés como `0x8000`.
El `mov.l 0xADDR,rN` carga lo que HAY en esa dirección; `jsr @rN` salta a
ese valor. Leer siempre el literal en crudo y en little-endian.

**8. C no fija el orden de evaluación de los operandos.** En
`a() + b()` o `a() != b()` el compilador puede evaluar cualquiera primero, y
aquí cada lectura es un acceso observable por la HAL. Cuando el ASM lee en un
orden, secuenciar con variables temporales. Salió dos veces hoy.

**9. Cuando algo se levanta, los tests de sus callers cambian.** Los tests
usaban los stubs de las funciones sin levantar como "marcas" de que algo
había corrido; al levantarlas, las marcas desaparecen. Lo robusto fue marcar
con nodos inertes que dejan un rastro conocido en el log (ver
`plant_idle_node` en `test_gfx.c`), y comprobar efectos en memoria antes que
posiciones exactas en el log.

## Trampas concretas, para no repetirlas

- **Un registro reutilizado cambia el significado de una variable.** En
  `gfx_render_state_apply`, `r12` guarda `count*4` y más adelante
  `mov #0x8,r12` lo pisa como máscara; el bucle final usa ese r12. Al levantar,
  seguir cada registro hasta su último uso, no sólo hasta el primero.

- **El export de Ghidra puede cortar una función en un `braf`/`jmp @rN`.**
  Las tablas de saltos y sus destinos quedan fuera del cuerpo y el `.asm` no
  los trae (`FUN_8c044160`: 35 destinos ausentes). Si ves un salto indirecto
  o `braf`, desensambla la imagen con `scripts/sh4_disasm.py` y resuelve la
  tabla a mano.

- **`grep` sobre `decomp/_ghidra_export/` no ve `COMPUTED_CALL`.** Da falsos
  negativos: "no tiene callers" puede ser mentira. Usar `get_xrefs_to`.
- **Los delay slots del SH-4 cambian el valor de retorno.** `rts` seguido de
  `mov #1,r0` devuelve 1 aunque justo antes se haya llamado a algo que
  devuelve 0. Leer siempre la instrucción *después* del `rts`.
- **El linter del MCP de Ghidra prohíbe la convención de globals del repo**
  (`g_` + snake_case) y exige húngaro. Húngaro en Ghidra, snake_case en el C
  y en las notas, y anotar el par.
- **`set_comment` con `comment_type: plate` REEMPLAZA el comentario**, no
  añade. Perdí un análisis largo así; se restaura releyendo el anterior antes
  de escribir.
- **`export_annotations.py` lee una copia GUARDADA del proyecto.** Si no
  haces `save_program` antes, exportas el estado viejo sin avisar.
- **Boot en frío de flycast borra la SRAM.** Siempre con `XDG_DATA_HOME` a un
  temporal.
- **Al mutar para validar tests, `touch` los archivos al restaurar.** Si no,
  el build queda obsoleto y la siguiente medición miente.

## Cómo correr todo

```sh
cmake -S decomp/bios -B build/bios \
  -DATOMISWAVE_BIOS_ROM=$PWD/roms/bios0.ic23 \
  -DATOMISWAVE_CART_IMAGE=$PWD/decrypted/ax3201p01.fmem1.dec
cmake -S decomp/kofxi -B build/kofxi \
  -DKOFXI_CART_IMAGE=$PWD/decrypted/ax3201p01.fmem1.dec
cmake --build build/bios && cmake --build build/kofxi
(cd build/bios && ctest) && (cd build/kofxi && ctest)
```

Esperado: **19/19** en bios, **9/9** en kofxi. `hal_regs.h` lo comparten los
dos targets, así que tocarlo obliga a correr las dos suites.
