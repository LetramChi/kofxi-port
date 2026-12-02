# Scheduler y escenas — primera decompilación

## Alcance

Esta nota reúne la primera exportación headless de Ghidra y las corridas desde
`kofxi_6.state`. La ruta attract/demo y la ruta arcade se mantienen separadas.

## Máquina común de escenas

La cadena estática observada es:

```text
setter 0x8C0950CC
  → registro genérico 0x8C079B32
  → callback de tarea
  → transición/preloader específico
```

`0x8C0950CC` conserva el estado anterior, escribe el nuevo `u16` y limpia el
contador asociado. Los stores vistos en `0x8C0CB678` pertenecen a
`FUN_8C0CB596` y decrementan `0x8C27CB90`; `0x8C0CB678` no es una función
independiente.

`0x8C0CD84C` devuelve un selector de escena y `0x8C0CD9C4` lo despacha a los
pools de callbacks en `0x8C0CDAD8` y `0x8C0CDB7C`. La tabla estática recuperada
contiene las familias `0..7`, pero todavía no existe una asignación runtime
completa de cada caso a attract, selección o pelea.

## Attract/demo

La región `0x8C0D8B00–0x8C0D9460` contiene funciones reales de la familia demo:

| Función | Evidencia estática |
|---|---|
| `0x8C0D8B84` | registra `DMO_CLEAR_TASK` y limpia su objeto |
| `0x8C0D8BD4` | reserva/valida buffers por índice y dimensiones |
| `0x8C0D8E4E` | carga `DEMO_BEHIND_READ` y `DEMO_BEHIND_VTRANS` |
| `0x8C0D8F18` | compara ticks para un timeout |
| `0x8C0D8F68` | libera/cierra una entrada de demo |
| `0x8C0D9048` | libera recursos de una entrada indexada |
| `0x8C0D93D0` | limpia el byte global de demo |
| `0x8C0D93DA` | lee el byte global de demo |
| `0x8C0D93EC` | resuelve una entrada de tabla de demo por uno/dos bytes |

Esto es consistente con la evidencia visual: el slot 6 puede permanecer en
`INSERT COIN`, mostrar el opening demo después de una espera larga y entrar en
una pelea Benimaru–Terry sin pasar por selección arcade.

La captura CPU-only de 120 s también aporta una cadena de attract posterior:

```text
0x8C0EA498
  → descriptor 0x8C0E98EC
  → handler 0x8C0698A8 (LeaderDirector / LEADER_SEL_DEBUG)
  → task 0x8C0EACCC
  → task 0x8C069A84
  → task 0x8C06A218 / 0x8C069AB0
```

Esto no demuestra que el attract muestre una pantalla Leader Select: el
handler puede estar reutilizado como constructor de roster para la pelea demo.
Sí demuestra que la ruta demo reutiliza la familia de callbacks Leader Select,
mientras la ruta arcade probada seleccionó `0x8C0A5EC8` y evitó esa rama.
La diferencia de contexto queda sustentada por el descriptor runtime y por el
C estático de `0x8C0698A8`, pero todavía requiere una captura visual durante
ese intervalo para saber si la pantalla se renderiza o se salta.

La continuación del JSON CPU-only identifica además el bootstrap de demo:

```text
0x8C0C9FAC
  → FUN_8C0950CC(0x0102)
  → GAME_PLAY_DEMO
  → FUN_8C0CA0C8 (inicialización incremental de roster)
```

`0x8C0C9FB8` limpia globals, registra la etiqueta `GAME_PLAY_DEMO` y enlaza
`0x8C0CA0C8`. `0x8C0CA038` es la variante real: registra `GAME_PLAY` y usa el
mismo inicializador de roster. En la corrida sin inputs apareció `0x8C0C9FAC`
pero no `0x8C0CA038`; por eso el opening demo reutiliza el pipeline de roster
sin ser todavía la entrada arcade a una pelea real.

## Entrada arcade mínima

La corrida autocontenida con `settle=150` y `BTN_SELECT → BTN_START` produjo:

```text
0x8C0EA218
  → 0x8C0950CC(r4=0x0201)
  → 0x8C07A118(r4=0x8C0A5EC8)
  → 0x8C079B32(r4=0x8C0EA2C4)
```

Antes de `0x8C0EA218`, la máquina de selección escribió en
`0x8C369956` la secuencia:

```text
0x01 → 0x02 → 0x03 → 0x04 → 0x05
```

Los PCs de los stores fueron `0x8C0D919C`, `0x8C0D925A`, `0x8C0D92EA`,
`0x8C0D9370` y `0x8C0D93D4`. Son instrucciones dentro de funciones mayores,
no cinco funciones nuevas.

`0x8C0EA2C4` queda registrada como tarea posterior por frame. La instrumentación
por frame debe reservarse para ventanas cortas porque detiene el render y hace
que una captura de pantalla quede atrasada.

## Callback de finalización del selector

La reconstrucción estática de `0x8C0EA2C4` muestra dos condiciones distintas:

```text
si 0x8C130D71 != 0:
    llamar 0x8C0C8758(-1, 0, ..., 0x8C35BE94, 0x8C12EF3C)

si 0x8C36A320 >= 0x0E10:
    llamar 0x8C079B32(0x8C0EA364, contexto)

0x8C36A320++
```

Por tanto, `0x8C0EA2C4` es un task temporizado: no cambia de escena apenas
aparece el estado `0x0102`; primero deja correr el contador hasta `0x0E10`
(3600 ticks, aproximadamente un minuto a 60 Hz) y entonces registra el
callback `0x8C0EA364`.

El callback hace lo siguiente:

```text
estado = 0x8C0D93DA()       // byte en 0x8C369956
si estado == 0:
    0x8C0D6666()            // reinicializa datos/tabla del selector
estado = 0x8C0D93DA()
si estado == 5:
    0x8C079B50(contexto)
```

`0x8C0D93D0` limpia el estado a cero y `0x8C0D93DA` sólo lo lee. Esto explica
por qué observar un store de estado `05` no basta para afirmar que ya se llegó
a Order Select: la transición efectiva depende de que el callback temporizado
se ejecute después y encuentre el byte todavía en `05`.

`0x8C079B50` no parece ser el selector de personajes; copia el callback
siguiente desde el descriptor de tarea al campo de ejecución. La siguiente
fase de la investigación debe identificar ese descriptor y capturar el primer
callback que se instala después de `0x8C079B50`.

## Descriptor de la rama posterior al selector

La decompilación de `0x8C0EAB7C` resuelve la bifurcación que antes sólo estaba
observada como un puntero:

```c
FUN_8C0950CC(8);
if (scene_submode == 0)
    FUN_8C07A118(&LAB_8C0A5EC8);
else
    FUN_8C07A118(&LAB_8C0698A8);
```

El descriptor `0x8C0698A8` es inequívocamente la rama Leader Select: su C
levantado contiene las cadenas `LeaderDirector` y `LEADER_SEL_DEBUG`, además
de la inicialización específica de `0x8C27CB70/71`.

El descriptor `0x8C0A5EC8` es la rama normal. Hace:

```c
FUN_8C079850();
FUN_8C0A0906();
FUN_8C0950CC(2);
FUN_8C07A118(0x8C0EA3AC);
FUN_8C079B32(0x8C0A5F18, contexto);
```

Así, cuando `0x8C27CB66 == 0`, el juego no entra al Leader Select: instala la
ruta normal y deja `0x8C0EA3AC` como la siguiente transición. En runtime, la
corrida larga registró `0x8C0A5EC8`, no `0x8C0698A8` ni `0x8C0699BC`; esto
explica por qué el attract/arcade probado puede saltarse Leader Select. Aún no
se debe bautizar visualmente la rama normal como Order Select sin una captura
de ventana, pero la bifurcación de código ya está resuelta.

## Qué libera el task intermedio

El callback `0x8C0EA44C` espera la bandera byte `0x8C217544`. Sus writers
estáticos son `0x8C081530` y `0x8C0818B0`:

- `0x8C081530` limpia un buffer de `0x50` bytes y pone `0x8C217544 = 0`;
- `0x8C0818B0` inicializa un objeto de tarea y, cuando su recurso queda
  disponible, pone `0x8C217544 = 1` y llama a `0x8C0D7DD4`;
- al detectar esa bandera, `0x8C0EA44C` registra `0x8C0EA498`.

Esto resuelve el motivo del retraso entre los estados `2` y `4`: no es sólo
un sleep de menú, sino una espera por la finalización de un recurso/tarea
intermedia. El mismo patrón aparece en attract y arcade, por lo que el
dispatcher principal debe tratarse como un scheduler de tareas con barreras de
recursos, no como una tabla simple estado→pantalla.

## Estado actual de interpretación

- `0x0201` aparece en la pelea demo y no es un identificador exclusivo de
  Player Select.
- `0x8C0EA218` sí es una entrada arcade/selector confirmada por la secuencia
  con crédito.
- El estado `0x0102` aparece dentro de la tarea `0x8C0EA2C4`, pero el dispatcher
  UNI y `0x8C0699BC` no se ejecutaron en estas corridas.
- La confirmación posterior al estado `0x05` mostró visualmente `Order Select`
  (`Select 1st Character`) y no mostró `Leader Select` en la ruta normal.
- La ruta visual continuó a `NEXT STAGE / Aqueduct` y a la primera pelea; la
  evidencia y sus límites están en
  `docs/research/runtime/arcade-fight-entry-2026-09-23.md`.
- La exportación estática se refrescó desde el snapshot Ghidra para
  `0x8C024208`, `0x8C0CB596`, `0x8C0CB978`, `0x8C0CBA64`, `0x8C0CA038`,
  `0x8C0CD84C` y `0x8C0CD9C4`; los pares C/ASM están en
  `decomp/_ghidra_export/kofxi/`.

## Archivos de soporte

```text
decomp/_ghidra_export/kofxi/scene_flow/
decomp/_ghidra_export/kofxi/player_select_flow/
/tmp/mainloop-slot6-coin-start-only.json
/tmp/mainloop-slot6-coin-start-followup.json
/tmp/mainloop-slot6-arcade-entry-visual-clean.json
```

## Levantamiento C verificable

La interfaz portable de los observables ya confirmados quedó en
`decomp/kofxi/include/main_loop.h` y `decomp/kofxi/src/main_loop.c`. Conserva
el estado `0x0201`, el timeout `0xE10`, la barrera de recursos y la elección
entre `0x8C0A5EC8` y `0x8C0698A8` según `0x8C27CB66`. No modela todavía roster,
resultado de combate ni victoria: esas partes requieren la evidencia runtime
que aún falta.

`tests/test_main_loop.c` fija tres invariantes: el setup de Player Select y su
timeout, que el estado no implica por sí solo que el recurso esté listo, y que
el submodo cero elige la ruta normal mientras un submodo distinto elige Leader
Select. El build ejecutado el 2026-09-23 terminó con 9/9 tests pasados.
