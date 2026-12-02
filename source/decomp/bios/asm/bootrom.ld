/* bootrom.ld — la ROM se enlaza en 0x00000000 (espejo P0 donde corre el
   bootrom tras el primer salto; ver decomp/CONVENTIONS.md). */
OUTPUT_ARCH(sh)
ENTRY(boot_reset)

SECTIONS
{
    . = 0x00000000;
    .text : { *(.text) }
    /DISCARD/ : { *(.comment) *(.note*) }
}
