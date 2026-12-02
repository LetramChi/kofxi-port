# timer — API de tiempo sobre el TMU del SH-4

> Tablero: `../README.md` · Tracker: `progress.md` · Convenciones: `../../../decomp/CONVENTIONS.md`

Estado: **3 funciones `analyzed`**, ninguna levantada a C.

Tres hojas diminutas (5, 3 y 20 instrucciones) que forman la base de tiempo
del juego. No se buscaron: **aparecieron solas** al resolver en runtime los
`jsr @rN` indirectos de `cart_io`. Entre `cart_io_init` y el loader modo 4
son el destino de **10 de los 20 sitios resueltos**, así que son de lo más
compartido del binario.

Confianza: **A** alta (bytes, asm, xrefs o runtime), **M** media, **B** baja.

## Las tres funciones

| addr | nombre | qué hace | conf. |
|---|---|---|:-:|
| `0x8C021DFE` | `timer_get_ticks` | `return ~TCNT0` | A |
| `0x8C021E08` | `timer_elapsed_ticks` | `return fin - inicio` | A |
| `0x8C021E0E` | `timer_scale_ticks` | `return t * 128 / 100` | A (aritmética), B (unidad) |

### `timer_get_ticks` (0x8C021DFE)

```
mov.l 0x8c021f10,r2   ; r2 = 0xFFD8000C
mov   #-0x1,r0
mov.l @r2,r3          ; r3 = TCNT0
rts
_sub  r3,r0           ; return -1 - TCNT0
```

`0xFFD8000C` es **TMU TCNT0**, el Timer Counter 0 on-chip del SH-4.
Confirmado contra `flycast/core/hw/sh4/modules/tmu.cpp:194`, que lo lista
explícitamente con esa dirección.

La clave está en el complemento: **TCNT0 descuenta**, y `-1 - x` es `~x`, así
que la función devuelve un contador que **asciende**. Por eso la resta de
`timer_elapsed_ticks` sale positiva sin corrección de signo.

ABI estándar SH, sin parámetros, resultado en r0. Hoja.

### `timer_elapsed_ticks` (0x8C021E08)

```
mov  r5,r0
rts
_sub r4,r0            ; return r5 - r4
```

Tres instrucciones, ningún acceso a memoria. `r4` = tick inicial, `r5` = tick
final. ABI estándar SH. Hoja.

### `timer_scale_ticks` (0x8C021E0E)

```
return (t / 100) * 128 + ((t % 100) * 128) / 100;
```

Es `t * 1.28`, calculado separando cociente y resto **para no desbordar los
32 bits** al multiplicar por 128. Usa `libc_umod` (`0x8C0FC43C`, puntero en
el pool `0x8C021F14`) y `libc_udiv` (`0x8C0FC2CC`, pool `0x8C021F18`) — las
dos levantadas y `verified` en este mismo repo.

**Por qué NO se llama `timer_ticks_to_us` ni `_to_ms`:** el factor `128/100`
está confirmado byte a byte, pero la **unidad física de salida no**. Depende
del prescaler configurado en `TCR0` del TMU, que no se ha leído. Ponerle un
nombre con unidad sería inventar, y `CONVENTIONS.md` lo prohíbe. Para
cerrarlo: leer `TCR0` (`0xFFD80010`) en runtime, o cruzar con el reloj de
periférico del Atomiswave.

## Por qué importa

El mapa de `cart_io` decía "DMA **con timeout**" desde el principio, pero sin
saber cómo se medía ese timeout. Es esto: los loaders toman un tick al
empezar, otro al terminar, y comparan. `cart_io_init` además usa el trío para
lo que parecen esperas calibradas — llama con constantes `0x23D`/`0x23F` y
`0x252`/`0x254`, y `timer_scale_ticks(2)`.

Que `timer_scale_ticks` dependa de `libc_udiv`/`libc_umod` cierra un círculo
bonito: las rutinas de división software que se levantaron en esta misma
sesión no son un detalle de compilador, están en el camino caliente de la
base de tiempo del juego.

## Pendiente

1. **La unidad de salida de `timer_scale_ticks`** (ver arriba). Leer `TCR0`.
2. Levantar las tres a C. Son triviales salvo por un detalle: `TCNT0` es un
   registro de hardware, así que va por `hal_mmio`, y hace falta añadir
   `SH4_TMU_TCNT0` (`0xFFD8000C`) a `hal_regs.h`. Ojo: ese header lo
   comparten los dos targets, así que tocarlo obliga a correr también la
   suite de la BIOS.
3. Buscar el resto del módulo. Estas tres están sueltas en `0x8C021DFE`–
   `0x8C021E40`; casi seguro hay más funciones de tiempo alrededor, y el
   `0x8C02xxxx` es el mismo bloque donde vive la tabla de descriptores de
   filesystem que usa `cart_io`.
4. Contar cuántos módulos más usan el trío: tiene pinta de ser la base de
   tiempo de todo el juego, no solo de `cart_io`.
