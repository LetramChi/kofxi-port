# `boot_launch_game` — 0x000008C0

Confianza: alta. Fuente primaria: `000008C0_boot_launch_game.asm` y los
literales 0x0918–0x0978 de la ROM.

La rutina lee cuatro palabras de 32 bits del header SDRAM: +0x60 (offset),
+0x64 (destino), +0x68 (longitud) y +0x6C (entry). Escribe `offset >> 1` a
AW_EPR_OFFSETL (0xA05F7000) y el resultado de aplicar después `shlr16`, es
decir `offset >> 17`, a AW_EPR_OFFSETH (0xA05F7004). Programa los registros
GD-DMA en este orden y con ancho de 32 bits: GDSTAR=destino, GDLEN=longitud,
GDDIR=1, GDEN=1, GDST=1. El salto de ocho bytes entre GDDIR y GDEN se conserva.
Sondea GDST con `& 1` hasta cero y luego escribe GDEN=0.

Después escribe CCR (0xFF00001C) con 0x808, conserva la frontera de orden que
forman los ocho `nop` de 0x094E–0x095C, escribe SR completo con 0x700000F0 y
salta noreturn con `hal_sh4_jump_to(0xA0000000 | entry)`. No hay retorno ni
hipótesis pendientes.
