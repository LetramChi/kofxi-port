# `boot_backup_check` — 0x000007A4

Confianza: alta. Fuente primaria: `000007A4_boot_backup_check.asm` y los
literales 0x07BC–0x08BC de la ROM.

La rutina compara dieciséis palabras de 32 bits de 0xA0018000 con dieciséis
palabras del header en 0xAC010010. Son accesos MMIO de 32 bits, con post
incremento de cuatro en ambos punteros. Si todas coinciden, el `bra 0x08C0`
llama noreturn a `boot_launch_game`.

En la primera diferencia dibuja `NOTICE` y `ALL BACKUP DATA WAS CLEARED` con
los dos `jsr` a 0x099C, luego escribe cero 0x8000 veces, con ancho de 32 bits,
desde 0xA0200000. El bloque 0x0814–0x0838 obtiene de la ROM los tres sectores
0xA0010000, 0xA0018000 y 0xA001C000 y, para cada uno, emite con accesos de byte
la secuencia exacta: `AA@A0000555`, `55@A00002AA`, `80@A0000555`,
`AA@A0000555`, `55@A00002AA`, `30@sector`; sondea ese sector con lectura de
byte hasta que es `0xFF`.

El bloque 0x0868–0x0896 programa las dieciséis palabras del header de una en
una. Cada palabra genera cuatro comandos de programa AMD de byte
(`AA`, `55`, `A0`, dato bajo), espera con el countdown volatile 0x1FFF del
`nop; dt r1; bf`, avanza un byte del destino y aplica `shlr8` al origen
sin signo. Tras los 64 bytes espera 0xB4 vsyncs y encadena a
`boot_launch_game`. No hay retorno ni hipótesis pendientes.
