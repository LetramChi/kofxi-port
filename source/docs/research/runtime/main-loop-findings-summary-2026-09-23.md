# Resumen del main loop de KOF XI — 2026-09-23

## Punto de partida

La investigación se ejecutó desde:

```text
/home/tortita/.local/share/flycast/kofxi_6.state
```

La inspección final confirmó visualmente que el slot 6 sigue siendo el
`savestate` del `WARNING`, no una pelea ni una transición posterior. Se usó una
sola instancia de Flycast-GDB por corrida y se verificó el cierre de Flycast y
de ambos pads al terminar.

## Ruta A — attract/demo

La ruta sin input quedó establecida como:

```text
WARNING → INSERT COIN → espera prolongada → opening demo → pelea demo
        → retorno al attract
```

Hallazgos:

- El opening demo aparece aproximadamente después de 90 segundos sin input.
- Se observó una pelea demo Benimaru–Terry.
- Durante esa pelea se registró `PC=0x8C0CB678`, estado `0x0201`, contador
  `0x152` y flags `0x3E613905`.
- Por eso `0x0201` no puede llamarse exclusivamente “Player Select”; el mismo
  valor aparece en una pelea de demo.
- La presencia de `PRESS START` en la captura es el criterio visual usado para
  distinguir demo de pelea arcade.
- La rama de retorno por falta de selección termina nuevamente en la ruta de
  demo (`GAME_PLAY_DEMO`, estado observado `0x0102`).

## Scheduler y escenas

La cadena de callbacks confirmada por ASM/Ghidra y runtime es:

```text
0x8C0EA218  setup de Player Select; escribe 0x0201
    ↓
0x8C0EA2C4  task con timeout aproximado 0xE10/0xE11
    ↓
0x8C0EA364  continuación que espera selector/estado
    ↓
0x8C0EA3AC  resetea la escena y deja estado 4
    ↓
0x8C0EA44C  espera el flag de recursos 0x8C217544
    ↓
0x8C0EA498  espera el estado de recurso 5
    ↓
0x8C0EAB7C  instala estado 8 y selecciona la rama siguiente
```

La barrera `0x8C217544` no es un simple retardo:

- `0x8C081530` limpia el buffer de recursos y escribe el flag en cero.
- `0x8C0818B0` lo lleva a uno cuando el recurso/tarea termina.
- El callback `0x8C0EA44C` sólo continúa después de observar ese flag.

La selección UNI y el dispatcher se revisaron en:

```text
0x8C0CD84C  selector UNI
0x8C0CD9C4  dispatcher UNI
0x8C0CB596  transición/contador común
0x8C0CB978  update/preloader de escena
0x8C0CBA64  preloader
0x8C0CA038  bootstrap de GAME_PLAY y roster
0x8C024208  dispatcher de recursos comprimidos
```

## Ruta B — arcade

La entrada arcade reproducible desde el slot 6, después de insertar crédito y
presionar Start, quedó demostrada como:

```text
WARNING → INSERT COIN(S) / CREDITS 1 → START → HOW TO PLAY → START
        → Player Select → confirmaciones → Order Select
        → NEXT STAGE / Aqueduct → primera pelea
```

La ruta normal no necesita mostrar `Leader Select`. La bifurcación observada en
`0x8C0EAB7C` es:

```c
if (scene_submode == 0)
    callback = 0x8C0A5EC8;  /* ruta normal */
else
    callback = 0x8C0698A8;  /* Leader Select */
```

La rama `0x8C0698A8` contiene los literales `LeaderDirector` y
`LEADER_SEL_DEBUG`; la rama normal instala la continuación de selección y
avanza hacia Order Select.

La primera pelea arcade fue visualmente distinguida de una demo porque no
mostraba `PRESS START`. Se observaron capturas de Player Select, Order Select,
`NEXT STAGE / Aqueduct` y combate real.

## Debug y control CPU

Se corrigió una confusión importante:

```text
0x8C35AB38 |= 0x00000400  → CP / Center Point; sólo dibuja marcadores
0x8C35AB38 |= 0x00080000  → Cpu Select
```

La primera prueba con `CP` no cuenta como CPU-vs-CPU. La escritura del bit
`Cpu Select` correcto fue verificada en RAM, pero la ejecución quedó congelada
visualmente bajo GDB y no se obtuvo todavía evidencia suficiente de dos lados
controlados por CPU.

## Levantamiento C

Se añadió una interfaz C verificable para los observables estables del
scheduler:

```text
decomp/kofxi/include/main_loop.h
decomp/kofxi/src/main_loop.c
decomp/kofxi/tests/test_main_loop.c
```

Las pruebas fijan:

- setup de Player Select y timeout `0xE10`;
- independencia entre estado de escena y flag de recurso listo;
- selección de ruta normal frente a Leader Select.

El build terminó con **9/9 tests pasados**. Este módulo no pretende inventar
la lógica aún no observada de roster, resultado o victoria.

## Lo que queda pendiente

El plan todavía no debe marcar como completadas estas casillas:

1. Confirmar una pelea arcade CPU-vs-CPU real, incluyendo avance normal de
   frames.
2. Obtener una victoria real de esa ruta y capturar el callback posterior al
   KO/Time Over.
3. Correlacionar esa transición con la solicitud de `0614_next_stage.lz` y
   comparar estado, roster y stage antes/después.

`0614_next_stage.lz` ya está identificado estáticamente como el record G1ROM
614 y el pipeline de DMA está instrumentado, pero las corridas de attract y la
confirmación de Order Select por sí sola no constituyen una carga post-victoria.
El experimento correcto requiere un `savestate` inmediatamente después de un
KO de P1 o una corrida jugada manualmente hasta ese punto.

## Commits de esta etapa

```text
0221d1e  Document arcade attract and main loop findings
486f48a  Lift validated main loop scene gates to C
```

`.hist/` queda deliberadamente fuera del repositorio.
