# Módulo `gfx` — bios0.ic23 (hojas de gráficos)

Funciones hoja del bootrom (0x0000–0x09E0): sin prólogo, sin convención de
llamadas estándar. Los registros de entrada/salida se documentan aquí porque
Ghidra (vía MCP) no permite forzar `set_variable_storage` de forma
programática en este binario ("Programmatic variable storage control is
limited"); los prototipos aplicados en Ghidra tienen nombres de parámetro
correctos pero *storage* por defecto (r4/r5/r6/r7), que **no** es el real.
Usar siempre la tabla de esta nota, no el storage que muestra el decompilador.

## 0x00000318 → `gfx_lfsr_next`

- Firma real (registros): `uint32_t gfx_lfsr_next(uint32_t seed /*r0*/) /*retorna en r0*/`
- Callers: `boot_memtest` (0x02C8 y 0x02DC, vía `jsr @r11`) — fuera de este lote.
- Algoritmo (taps confirmados leyendo el pool de constantes 0x340–0x34C:
  `-1, -21, -31, +1`):
  ```
  t1 = x >> 1;  t2 = x >> 21;  t3 = x >> 31;
  return ((x ^ t1 ^ t2 ^ t3 ^ 1) & 1) | (x << 1);
  ```
  Es un LFSR de Galois de 32 bits, polinomio `x^32+x^22+x^2+x+1` (taps en
  bits 32,22,2,1) — generador maximal clásico, usado como patrón de test de
  RAM.
- Confianza: **alta**.

## 0x0000046C → `gfx_blit_rom_to_vram`

- Firma real (registros):
  `void gfx_blit_rom_to_vram(uint32_t dst_offset /*r2*/, uint32_t src_rom_off /*r3*/, uint32_t dst_base /*r4*/, uint32_t width_dwords /*r5*/, uint32_t height /*r6*/)`
- Mecánica: por cada fila (height veces) hace `dst_base += dst_offset` y copia
  `width_dwords` dwords desde `src` (autoincremento `@r3+`, nunca se recarga) a
  `dst_base`. El `bf` del bucle externo (0x47E) vuelve al INICIO de la función
  (0x46C), así que `dst_offset` es en realidad el **stride por fila** y se suma
  también antes de la primera fila. Los 3 callers pasan r2=0x500 (1280 bytes =
  640 px a 16bpp). (Corregido por c-lifter y verificado en el asm; la versión
  anterior de esta nota decía "una vez al entrar".)
- Callers: `FUN_00000350` (boot_hw, fuera de este lote) en **0x406, 0x412 y
  0x41E** — los 3 blits del logo de arranque (60×72, 88×48, 16×16, ver
  `README.md`). Ghidra solo había detectado el xref computado de 0x406 (el
  registro `r1` con la dirección de la función se carga una sola vez y se
  reusa en los 3 `jsr @r1`, y el analizador de xrefs no lo siguió en los dos
  saltos siguientes); se agregaron manualmente las referencias
  `COMPUTED_CALL` en 0x412 y 0x41E con `add_memory_reference`.
- Confianza: **alta** (registros confirmados contra las 3 secuencias de setup
  del caller).

## 0x0000097C → `gfx_wait_vsync_n`

- Firma real (registros): `void gfx_wait_vsync_n(uint32_t count /*r0*/)`
- Espera `count` flancos VBLANK activo→inactivo→activo (un vsync completo por
  iteración), sondeando `SPG_STATUS` (0xA05F810C), bit `0x2000` = vblank.
- Callers: `FUN_00000538` (boot_cart, 4 sitios) y `FUN_00000484` (boot_video,
  2 sitios) — todos fuera de este lote.
- Confianza: **alta**.

## 0x0000099C → `gfx_draw_string`

- Firma portátil:
  `void gfx_draw_string(uint32_t str_rom_off /*r1*/, uint32_t vram_dst /*r2*/, uint32_t len /*r3*/)`.
  El SH-4 original trata r1 como una dirección dentro de la BIOS ROM mapeada;
  el port conserva ese valor como offset de ROM y lee cada carácter con
  `rom_rd_u8(str_rom_off)`, avanzándolo después de cada byte.
- Fuente 16×16 1bpp en **0x0C98** (literal en 0x9E8; antes se anotó 0x0CA8 por error); glifo = `(c & 0xFF - 0x20) * 0x20` (32 bytes =
  16 filas × 2 bytes). Cada bit de fila se expande a un píxel 16bpp (0 → color
  en pool 0x9F0, 1 → color en pool 0x9F4).
- Callers: `FUN_00000538` (boot_cart, 2 sitios) y `FUN_00000484` (boot_video,
  2 sitios) — fuera de este lote.
- Confianza: **alta**.

## Cambios aplicados en Ghidra

- Rename: `FUN_00000318`→`gfx_lfsr_next`, `FUN_0000046c`→`gfx_blit_rom_to_vram`,
  `FUN_0000097c`→`gfx_wait_vsync_n`, `FUN_0000099c`→`gfx_draw_string`.
- `set_function_prototype` en las 4 (con nombres de parámetro correctos;
  storage real documentado arriba, no en Ghidra).
- Plate comments con la mecánica, registros reales y callers.
- `add_memory_reference` (COMPUTED_CALL) 0x412→0x46C y 0x41E→0x46C.

## HAL (propuesta, no implementada)

- `gfx_wait_vsync_n` → `hal_pvr.h`: `hal_pvr_wait_vsync(uint32_t n)` (envuelve
  el poll de `SPG_STATUS`).
- `gfx_blit_rom_to_vram`: implementada sobre `rom_rd_u32le` + `hal_mmio_write32` (sin HAL semántica propia; src y dst son offset de ROM / dirección de VRAM, no punteros de host).
- `gfx_draw_string`/fuente 16×16 → capa de arriba de la HAL (no es acceso a
  hardware puro, mezcla lectura de ROM + escritura VRAM); candidato a quedar
  en lógica de "BIOS UI" que llama a una primitiva HAL de blit por-pixel o
  reusar `gfx_blit_rom_to_vram` con un buffer intermedio.
- `gfx_lfsr_next` no toca hardware — no necesita HAL.
