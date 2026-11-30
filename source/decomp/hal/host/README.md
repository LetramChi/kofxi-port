# Backend real de la HAL

Primera implementación de `hal_mmio` y `hal_sh4` que **no** es un stub de
tests: modela el estado que el juego observa, en vez de registrar accesos y
devolver ceros.

Es el eje B de [`../../../docs/reports/distancia-a-la-meta.md`](../../../docs/reports/distancia-a-la-meta.md),
el que no depende del porcentaje decompilado.

## Dos capas, y por qué

```
decomp/hal/host/     modelo de registros y estado del SH-4    C99 puro, sin deps
decomp/hal/sdl2/     ventana, reloj de pared, input           SDL2
```

Casi todo el valor está en `host/`, así que **no depende de SDL**: su test
corre headless y en CI, sin display. `sdl2/` es deliberadamente fino.

Consecuencia práctica para el port: Switch y PS4 no usan SDL2 y tienen las
restricciones de generación de código que documenta
`../../../docs/plans/plan_port_multiplataforma.md`. Para esas dos hay que
reescribir **solo la capa de plataforma**; `host/` vale tal cual.

## Qué modela, y por qué esos registros

Solo lo que está documentado en este repo a partir del binario. Nada
inventado:

| Registro | Comportamiento | De dónde sale |
|---|---|---|
| `SH4_TMU_TCNT0` | descuenta a `tmu_hz` | `timer_get_ticks` devuelve `~TCNT0` → [`timer.md`](../../../docs/decomp/kofxi/timer.md) |
| `SB_ISTNRM` / `SB_ISTERR` | escribir un bit lo **limpia** | `gfx_irq_handler` hace `*reg = bits` para el ack → [`registry.md`](../../../docs/decomp/kofxi/registry.md) |
| `SB_IML4NRM/4EXT/6NRM/6ERR` | almacenamiento | máscaras que decide el juego |
| `SR` (IMASK, bits 7:4) | sección crítica | `cart_io_set_irq_mask`, y en línea en `registry_register_handler` |

Todo lo demás cae en una **tabla dispersa que cuenta accesos**. Eso no es un
descarte: `hal_host_unknown_top()` dice exactamente qué hardware toca el
juego y aún no está modelado, ordenado por frecuencia. Es una lista de
trabajo generada por el propio juego en vez de por nuestra intuición.

## Qué NO modela

Nada de PVR2, AICA ni DMA del cart. Son el eje C del informe y no se pueden
inventar: cualquier cosa escrita ahí sería ficción que además costaría
desandar. Sus registros quedan contados en la tabla dispersa.

**La ventana de SDL2 se abre en negro a propósito.** El port arranca y corre
la máquina de tiempo e interrupciones, pero no renderiza. Fingir un dibujo
solo daría falsa sensación de avance.

## El punto de integración

El backend **no** reimplementa la cadena de interrupciones del juego
(trampolín de `VBR` → despacho por categoría → handler). No hace falta: basta
con avisar cuando hay una interrupción pendiente y no enmascarada, y dejar
que el código levantado haga el resto.

```c
hal_host_set_irq_sink(mi_dispatcher);   /* recibe el código INTEVT */
```

Eso es lo que ya anticipaba `registry.md`: *"a la HAL le basta invocar
`registry_dispatch_category` con la categoría correcta"*. El seam está
puesto ahí.

## La única constante que es una conjetura

`tmu_hz`, la frecuencia a la que descuenta `TCNT0`. Depende del prescaler de
`TCR0`, que **no se ha leído del hardware todavía** (ver `timer.md` §
Pendiente). Está aislada en el parámetro de `hal_host_init` justamente para
que calibrarla sea cambiar un número y no tocar código.

## Correr los tests

```sh
cmake -S decomp/kofxi -B build/kofxi
cmake --build build/kofxi && (cd build/kofxi && ctest)
```

El test `hal_host_backend` no necesita ni la imagen del cart ni display.
Cobertura por mutación: **5/5 detectadas** — TCNT0 contando al revés, el ack
almacenando en vez de limpiar, el IMASK ignorado, el acarreo de fracciones
perdido, y los registros modelados contados como desconocidos.

## Siguiente paso

`hal_host_unknown_top()` sobre una corrida real dirá qué implementar después,
con datos. Hoy no hay bucle de juego que lo ejercite porque solo hay 30
funciones levantadas; en cuanto haya uno, esa lista es el orden de trabajo
del eje C.
