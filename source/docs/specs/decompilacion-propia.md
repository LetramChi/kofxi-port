# Especificación de la decompilación propia

[Mapa general](README.md) · [Maestro](../plans/plan-maestro-decomp-port.md) ·
[Convenciones técnicas](../../decomp/CONVENTIONS.md)

Contrato formal en revisión: [manual-decompilation](../../openspec/changes/adopt-repository-specifications/specs/manual-decompilation/spec.md).

## Objetivo y fronteras

Recuperar el comportamiento del ejecutable Atomiswave en C mantenido, con
procedencia por función, contratos de memoria/ABI y comparación reproducible.
El objetivo actual es equivalencia funcional; matching binario es una fase
distinta, no un requisito ya demostrado. El núcleo usa C99; la integración
con el runtime requiere adaptadores C++ y contexto SH-4 explícito.

| Entrada | Identidad / uso |
|---|---|
| KOF XI | `decrypted/ax3201p01.fmem1.dec`; archivo completo importado en `0x8C00FF00`, payload desde `file+0x100` en `0x8C010000` |
| BIOS Sammy | `roms/bios0.ic23`, 128 KiB, CRC `719b2b0b`; análisis base P0 `0x00000000` |
| PS2 | Segunda fuente MIPS para comprender y emparejar; no sustituye el contrato SH-4 ni autoriza añadir exclusivos |
| Anotaciones | `docs/decomp/{bios,kofxi}/ghidra_symbols.json` y `types.h`; exportar desde Ghidra, no editar a mano |

Los proyectos Ghidra, ROMs y muchos dumps/capturas son externos o ignorados.
Un enlace a una receta no demuestra que sus datos estén presentes en este checkout.

## Componentes existentes

| Superficie | Módulos / responsabilidad |
|---|---|
| `decomp/kofxi/src/` | `startup`, `libc`, `cart_io`, `timer`, `registry`, `gfx`, `dbgmenu`, `dispatch`, `dispatch_table`, `main_loop`, `uni` |
| `decomp/kofxi/include/` | Contratos, estructuras guest y declaraciones por módulo |
| `uni_a029_*_regs.c`, `uni_resource_regs.c` | Cuerpos con registros/frame explícitos para preservar contexto, accesos, FPU y temporización del dominio comparado |
| `decomp/bios/src/` | Arranque, backup/flash, cartucho, hardware, inicialización, lanzamiento, memtest, vídeo y gráficos |
| `decomp/bios/asm/` | Trabajo ensamblador/linker de BIOS; no confundir con aceptación de un port completo |
| `decomp/hal/` | Interfaces de memoria, MMIO, ROM y estado SH-4 |
| `decomp/hal/stub/` | Backend de pruebas |
| `decomp/hal/host/` | Modelo parcial de registros, tiempo e IRQ; contabiliza accesos desconocidos |
| `decomp/hal/sdl2/` | Capa fina de ventana/reloj/input; no es el renderer Vulkan de DreamRecomp |
| `scripts/ghidra/`, `scripts/kofxi/`, `scripts/bios/` | Export/import, inventarios, preparación de referencias y verificaciones |

La HAL propia **no modela PVR2, AICA ni DMA de cartucho completos**; su ventana
negra no equivale al juego dibujando. La ejecución gráfica existente del proyecto
está en la vía [DreamRecomp](dream-recomp.md).

## Requisitos y escenarios

| ID | Contrato / escenario de aceptación | Implementación o evidencia |
|---|---|---|
| REQ-DEC-01 | Cada cuerpo conserva dirección y procedencia; no sumar aliases como funciones distintas | [manifiesto](../decomp/kofxi/function_manifest.json), [resumen](../decomp/kofxi/function_manifest_summary.md), convenciones |
| REQ-DEC-02 | Compilar el núcleo C99 con anchos guest explícitos y layouts comprobados | [CMake KOF XI](../../decomp/kofxi/CMakeLists.txt), headers; `uint32_t` para direcciones, no punteros host |
| REQ-DEC-03 | Reproducir signo, wrap, shifts, alineación, alias y FPU del original; un caso de borde divergente permanece abierto | C de cada módulo y verificadores de `recomp/tools/`; conservar errores originales documentados |
| REQ-DEC-04 | Separar RAM y MMIO y observar orden de accesos cuando el estado final no basta | `hal_mem.h`, `hal_mmio.h`, `HAL_MEM_CHECKED`, `HAL_MEM_TRACE`; builds traced del CMake |
| REQ-DEC-05 | Comparar un cuerpo con el original dentro de un dominio declarado, incluyendo callees y frame guest pertinentes | Verificadores `verify_uni_*`; informes de contratos/composición A029 |
| REQ-DEC-06 | Integrar mediante ABI/contexto vivo y demostrar entradas C efectivas, retornos, IRQ y reanudación pertinente | `recomp/devices/uni_*_abi.h`, `uni_manual.cpp`, evidencia por escenario |
| REQ-DEC-07 | Restaurar anotaciones desde export versionado sin depender de una única sesión Ghidra | [reproducción](../decomp/REPRODUCIR.md), `scripts/ghidra/export_annotations.py` / `import_annotations.py` |
| REQ-DEC-08 | Mantener separados C escrito, comparado, integrado y aceptado; un PASS aislado no cierra R01 | Manifiesto, índice runtime y contrato común del maestro |

Los controles negativos deben detectar diferencias sembradas. Si se compara
contra emitido e intérprete del mismo runtime, declarar esa dependencia común;
no llamarlo equivalencia independiente. Una llamada original conservada sigue
siendo una dependencia aunque el caller esté escrito en C.

## Estado observado

El resumen generado inspeccionado informa **3791 direcciones**, **332 con C
escrito**, **281 comparadas** y **22 integradas/aceptadas por escenario**, con
**0 tamaños desconocidos**. El inventario de llamadas registra **10281 sitios**
en 3791 cuerpos y la alcanzabilidad calculada deja **3207** funciones
potencialmente vivas y **584** candidatas no alcanzadas. Estas dimensiones no
son porcentajes de juego terminado ni un censo exhaustivo de toda integración.
La tabla histórica del maestro conserva cortes previos; para cifras consultar
siempre el manifiesto y el [informe de reconciliación](../reports/reconciliacion-inventario-0c6338-2026-11-05.md).

La BIOS figura cerrada en su dominio histórico: 15 funciones `verified` y
1072/1072 accesos MMIO según [informe final](../decomp/bios/INFORME_FINAL.md).
No se ha repetido ese control ni se extrapola a todos los servicios/plataformas.

En KOF XI, los pilotos F2/F3 tienen cierres acotados; F4–F9 siguen abiertos.
A029 tiene una ruta semántica y una ruta de registros: los cinco bridges
semánticos pendientes no desaparecen por componer cuerpos bajo el caller opt-in.
El dispatcher `0A2060` tiene C y composición opt-in bajo `08258C`; conserva
callees y resume originales explícitos. Véase la especificación del runtime.

## Inventario y validación

- `progress.md`: notas históricas, no fuente de porcentajes actuales.
- `function_manifest.json`: estados por dirección y procedencia.
- `function_runtime_evidence.json`: índice de evidencia runtime, con límites
  de completitud registrados en el maestro.
- Inventarios TSV/JSON de límites, unión, llamadas y alcanzabilidad: no convierten
  destinos indirectos no resueltos en código muerto.
- La regeneración completa con `generate_function_manifest.py` está bloqueada
  por incompatibilidades del índice/informes y pérdida de estados; no ejecutarla
  como mantenimiento inocuo. El maestro prescribe edición puntual y render del
  resumen hasta resolver ese contrato.

Recetas CMake/CTest: [reproducción](../decomp/REPRODUCIR.md) y README de HAL/runtime.
Las pruebas host de módulos, trazas BIOS y diferenciales con ROM no son
intercambiables. En este corte documental todas quedan **NO EJECUTADAS**.

## Dirección vigente

R01 exige cerrar dependencias y cobertura, hoy bloqueada en cuatro guardas de
recursos por falta de estado guest natural apropiado. Después siguen forwarder
R02, aceptación UNI R03, referencia independiente R04 y rendimiento R05, con
las dependencias y trabajo lateral permitidos por el maestro. H2 requiere que
la lógica necesaria compile sin regenerarse del ejecutable original.
