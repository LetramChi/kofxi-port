# HAL (hardware abstraction layer)

Interfaces que reemplazan los accesos directos a hardware del Atomiswave.
Un header por bloque de hardware (`hal_pvr.h`, `hal_aica.h`, `hal_maple.h`,
`hal_sh4.h`, `hal_flash.h`...). Cada función documenta qué registros o
direcciones originales reemplaza. La implementación para cada plataforma
destino vive aparte (`decomp/hal/<plataforma>/`).

La HAL la comparten los dos targets (`decomp/bios/` y `decomp/kofxi/`), así que
ningún header de aquí debe incluir nada específico de un target.

| Header | Qué cubre |
|---|---|
| `hal_common.h` | macros de compilador (`NORETURN`). Sin nada de hardware |
| `hal_mmio.h` | registros de hardware por dirección (la dirección **es** el dato) |
| `hal_mem.h` | RAM normal del SH-4 por dirección absoluta de 32 bits (`static inline`) |
| `hal_regs.h` | nombres y direcciones de registros, con la nomenclatura de flycast |
| `hal_rom.h` | lectura de la ROM/cartucho |
| `hal_sh4.h` | estado interno del núcleo: `SR`, `VBR`, `FPSCR`, pila, `sleep`, saltos |

## `hal_mmio.h` frente a `hal_mem.h`

Se confunden fácil y la diferencia importa:

- **`hal_mmio.h`** es para registros de hardware. La dirección es el dato: el
  código original escribe tablas de dirección/valor o hace polling de un
  registro de estado, y no tiene sentido una función semántica por registro.
- **`hal_mem.h`** es para RAM normal (los 16 MiB de SDRAM) a la que el
  original llega por una dirección absoluta: variables globales, la pila, los
  stubs de RAM baja, las marcas de agua del CRT.

## `hal_mem` es inline a propósito

Los seis accesores de `hal_mem.h` son `static inline` sobre un puntero base
(`g_hal_mem_ram`, que instala la plataforma con `hal_mem_set_ram`). El juego
lee y escribe globales por dirección absoluta constantemente, así que una
llamada por acceso no se podría inlinear entre unidades de traducción. Ver
`docs/plans/plan_port_multiplataforma.md` § Decisión 1.

Dos flags de compilación, ambos compilados fuera por defecto:

- `HAL_MEM_CHECKED`: aborta con mensaje si una dirección cae fuera de la SDRAM
  del guest. Para builds de debug y tests.
- `HAL_MEM_TRACE`: activa `hal_mem_trace_read` / `hal_mem_trace_write`, que
  quien instrumente debe implementar. Los tests lo usan para comprobar cosas
  que el estado final de la memoria no distingue: volumen de escrituras, orden
  de fases, o que un bucle relea su puntero de límite. Las escrituras se
  notifican inmediatamente antes de modificar RAM; así el hook puede preservar
  el estado de entrada y restaurarlo después de la comparación.

**Cuidado al instrumentar:** el flag hay que aplicarlo a la unidad de
traducción que hace el acceso, no al ejecutable de test. Como los accesores
son `inline`, instrumentar solo el test deja las aserciones midiendo cero y
pasando en falso. `decomp/kofxi/CMakeLists.txt` resuelve esto compilando los
fuentes dos veces (`kofxi` y `kofxi_traced`).

## Direcciones del guest

Una dirección del SH-4 es siempre un `uint32_t`, **nunca** un `void *`. El
host puede ser de 64 bits, y la misma dirección física se ve por varios alias
(P0 `0x0C...`, P1 `0x8C...`, P2 `0xAC...`, P3 `0xCC...`) que el código
original usa a propósito: por ejemplo, KOF XI llama a las rutinas que tocan
`CCR` por el alias P2 para que corran sin caché. Se espera que cada
implementación colapse los alias al mismo almacenamiento, igual que el
hardware.
