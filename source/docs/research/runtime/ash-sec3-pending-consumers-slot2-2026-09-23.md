# Sec3: entrada compartida de consumidores pendientes

Fecha: 2026-09-23.

## Captura

Se ejecutó la sonda de entradas de consumidores sobre `kofxi_2.state`:

```sh
python3 scripts/probe_sec3_consumer_entries.py \
  --slot 2 --entries 1,7,8,9,10,11,12 \
  --transition-input --settle 6 --window 0.45 \
  --gdb-port 3284 --quiet \
  --json-output /tmp/sec3_pending_slot2.json
```

El breakpoint `0x8C0BD39E` se alcanzó dos veces, durante `start` y
`menu-confirm-start`. No hubo entradas en `0x8C0BCF8C`, `0x8C0BD284` ni
`0x8C0BD718`.

Como controles adicionales, `slot 4` con `--tag-input` produjo cero hits en
los cuatro puntos, y una corrida desde reset con `--no-autoload` durante boot/
attract también produjo cero hits. Son negativos acotados a esas escenas; no
descartan las rutas de combate, victoria u otros inicializadores.

La corrida adicional con `--ko-input` sí alcanzó `0x8C0BCF8C` dos veces. Sus
registros fueron, respectivamente, `r4=0x105, r5=1, r6=0, r7=0` y
`r4=0x105, r5=1, r6=5, r7=0x100`. Esta es evidencia runtime de Sec3[1]; la
sonda no la mezcla con el consumidor compartido de [7–10].

La misma configuración con `--ko-button BTN_WEST` (especial) y luego con
`--ko-button BTN_NORTH` (close-LP) repitió exactamente esos dos registros y
no produjo hits en `0x8C0BD39E`, `0x8C0BD284` ni `0x8C0BD718`. El selector
observado aquí depende de la ruta de parámetro del KO, no se promueve como
semántica universal de todos los movimientos.

## Argumentos observados

Las dos capturas fueron idénticas:

```text
r0..r7 = 0xDC, 0x1000, 0x1000, 0x8C0BD39E, 0x1, 0x100, 0x0, 0x0
r4 = 1
r5 = 0x100
r6 = 0
r7 = 0
```

`0x8C0BD39E` es una función compartida por Sec3[7], [8], [9] y [10]. Su
desensamblado guarda el byte de `r4` y selecciona el getter con este mapa:

```text
r4 = 0  -> getter(..., 7, ...)
r4 = 1  -> getter(..., 8, ...)
r4 = 2  -> getter(..., 9, ...)
r4 = 3  -> getter(..., 10, ...)
```

Por eso las dos entradas observadas con `r4=1` confirman específicamente
Sec3[8]. `index_hint=7` de la sonda sigue siendo sólo el primer índice de la
lista compartida y no debe usarse como resultado.

## Siguiente paso

Repetir la misma sonda en una escena que produzca `r4=0`, `2` o `3`, y cubrir
así Sec3[7], [9] y [10]. Sec3[1], [11] y [12] requieren sus propios callers o
escenas auxiliares.

## Repetición con tag y KO controlado

El 2026-09-23 se repitió la captura en slot 2 con `--transition-input
--tag-input --ko-input`, una ventana de 1 s y una sola instancia de Flycast.
El resultado raw está en `/tmp/sec3_pending_slot2_full.json`.

El breakpoint `0x8C0BD39E` volvió a producir exactamente dos entradas, en
`start` y `menu-confirm-start`, con:

```text
r4=1, r5=0x100, r6=0, r7=0
```

El mapa estático de la función vuelve a identificar estas entradas como
Sec3[8]. No aparecieron hits en `0x8C0BCF8C` (Sec3[1]), `0x8C0BD284`
(Sec3[11]) ni `0x8C0BD718` (Sec3[12]), y el KO no abrió una ruta nueva en
esta ventana. Esto replica Sec3[8] bajo controles adicionales, pero no cambia
el alcance de los negativos ni cierra los índices restantes.

## Confirmación estática de la selección

La revisión del bloque `0x8C0BD39E–0x8C0BD444` confirma que `r4` se conserva
como un byte de categoría en la pila (`r15+59`); no es el índice físico leído
directamente del UNI. La función ramifica explícitamente:

```text
categoría 0 → getter(..., 7, ...)
categoría 1 → getter(..., 8, ...)
categoría 2 → getter(..., 9, ...)
categoría 3 → getter(..., 10, ...)
```

La repetición con tag y KO conserva categoría `1` en las dos entradas
observadas, por lo que ampliar la duración de esa misma secuencia no basta para
cubrir [7], [9] o [10]. La búsqueda debe cambiar la ruta que produce la
categoría —por ejemplo, una transición/handler distinto— y registrar primero
ese byte antes de atribuir otro subíndice.

## Repetición ampliada — tag y KO, 2026-09-23

Se ejecutó además:

```sh
python3 scripts/probe_sec3_consumer_entries.py \
  --slot 2 --entries 1,7,8,9,10,11,12 \
  --transition-input --tag-input --ko-input --ko-button BTN_SOUTH \
  --settle 8 --window 1.0 --gdb-port 3312 --quiet \
  --json-output /tmp/sec3_pending_slot2_ko2.json
```

El resultado volvió a contener sólo dos hits en `0x8C0BD39E`, durante
`start` y `menu-confirm-start`, ambos con `r4=1`, `r5=0x100`, `r6=0` y
`r7=0`; el KO preparado (`P2` a una vida y P1 a 48 unidades) no produjo una
entrada adicional. No hubo hits en los lectores de [1], [11] ni [12]. Esto
fortalece el control negativo para esta escena, pero confirma que el siguiente
experimento debe cambiar el handler/estado que genera la categoría, no repetir
inputs sobre el mismo savestate.

## Callsite indirecto observado — `0x8C07FC16`

Ghidra localizó en `0x8C07F724` la preparación de una llamada indirecta cuyo
literal `0x8C07FCA4` apunta a `0x8C0BD39E`. Se añadió un breakpoint en el
callsite exacto `0x8C07FC16`, después de cargar los argumentos y justo antes
del `jsr @r3`. En la corrida con transición y tag apareció una entrada:

```text
acción: menu-confirm-start
PC:     0x8C07FC16
r4:    0x00     ← categoría
r5:    0x00000004
r6:    0x0000010E
r7:    0x00
```

Como `0x8C0BD39E` mapea `r4=0 → Sec3[7]`, esto demuestra una ruta runtime que
intenta la rama Sec3[7], aunque en esa ventana no se observó una lectura
posterior del payload en el propio breakpoint compartido. La misma captura
tuvo una entrada separada en `0x8C0BD39E` con `r4=1`, que confirma Sec3[8]
como antes. El campo `r5=4` es el segundo parámetro del lector, no la
categoría; la sonda quedó corregida para conservar ambos roles separados.

## Controles adicionales de escena — slots 3/4 y reset

Se repitió la sonda del callsite en los estados guardados 3 y 4. Ambos
alcanzaron `0x8C07F724` 75 veces, pero no llegaron al callsite
`0x8C07FC16` ni a ninguno de los getters vigilados. Los hashes de los archivos
son distintos, por lo que no son copias idénticas; ambos convergen, sin
embargo, en la misma ruta observable durante esta ventana. Este resultado no
permite asignar ninguna categoría nueva.

Como control separado, el arranque desde reset durante 20 segundos
(`--no-autoload`) no produjo callers, callsite ni getters Sec3. Es consistente
con que boot/attract no ejecute la cadena de combate; no descarta las rutas de
pelea, victoria o tag.

Los próximos experimentos deben partir de una escena de combate/victoria real
o de un caller alternativo de `0x8C07F724` identificado estáticamente. Repetir
los estados 3/4 o prolongar el attract no tiene señal suficiente para cubrir
Sec3[9]/[10] (`r4=2/3`) ni los lectores independientes [11]/[12].

## Origen de la categoría y experimento controlado

Ghidra resolvió la llamada indirecta de `0x8C07F724`: en runtime
`0x8C07F784 → 0x8C07A3E2`, y el retorno queda en `r0` después de
`0x8C07F750`. La función `0x8C07A3E2` calcula:

```text
category = source & 3
if (source & DAT_8C07A404) category += 4
```

El pool `0x8C07F77E` contiene `0x00DC`, por lo que `source` es
`object+0xDC`. La misma captura leyó los demás targets indirectos:

```text
0x8C07F84C → 0x8C07A920
0x8C07FCA4 → 0x8C07A210
```

En el slot 2 normal, la vigilancia del resolvedor observó fuentes
`0x100`, `0x105`, `0x110`, `0x115`, `0x120` y `0x125`, y retornos solamente
`0` y `1`. Esto explica por qué la ruta normal sólo selecciona Sec3[7]/[8].

La sonda añadió `--force-category-source 2|3`: conserva los bits altos y
cambia temporalmente sólo los dos bits bajos de P1/P2 `object+0xDC`. Con
`2`, las escrituras fueron `0x100→0x102` y `0x105→0x106`; el resolvedor
devolvió ocho veces `2`, que estático corresponde a Sec3[9]. Con `3`, las
escrituras fueron `0x100→0x103` y `0x105→0x107`, confirmando la entrada de la
rama que debe devolver `3` (Sec3[10]), aunque la vigilancia de entrypoint no
permitió capturar el retorno en esa corrida.

Ninguna de las dos alteraciones produjo el callsite `0x8C07FC16` ni un getter
Sec3 en esa escena. Esto no refuta las ramas: al cambiar el estado base, las
tablas/condiciones de transición ya no encontraron un registro compatible.
El siguiente experimento debe modificar la fuente sólo alrededor de una
transición válida, o localizar una tabla que ya use estados bajos `2/3`, y
ejecutar después la captura ligera caller/callsite sin el breakpoint del
resolvedor.

## Ventana extendida sobre slot 2

Una repetición con la misma secuencia, transición y tag, pero `--window 3.0`,
produjo 204 entradas en `0x8C07F724`. Sólo una llegó al callsite
`0x8C07FC16`, durante `back`, con:

```text
r4=0, r5=0x4, r6=0x1D, r7=0
```

No aparecieron getters en `0x8C0BD39E`, `0x8C0BCF8C`, `0x8C0BD284` ni
`0x8C0BD718`. La duración adicional, por tanto, no cambia la cobertura:
el siguiente instrumento debe distinguir las familias de callers del matcher
(`0x8C080120`, `0x8C0803D8`, `0x8C080488`, `0x8C080534`, `0x8C0805E0`,
`0x8C080764`, `0x8C080842` y `0x8C080CD0`–`0x8C080E08`) antes de atribuir
Sec3[9]/[10] o [11]/[12].

La repetición de categoría `2` con toda la secuencia de combate ampliada
(normales, crouch, salto y command normals) produjo 93 entradas al preparador,
pero siguió sin alcanzar `0x8C07FC16` ni `0x8C0BD39E`. Es un control negativo
más fuerte para la escena de `kofxi_2.state`: ni las entradas de combate
adicionales hacen que la tabla seleccionada acepte un registro de Sec3[9].

El mismo barrido del resolvedor sobre `kofxi_3.state`, con transición, tag y
inputs de combate, produjo exactamente las mismas seis fuentes
(`0x100`, `0x105`, `0x110`, `0x115`, `0x120`, `0x125`) y ningún valor con bits
bajos `2/3`. Los archivos de estado son distintos, pero las dos escenas
convergen en la misma familia de estados observables durante esta sonda.

Como control de procedencia, el watchpoint temprano sobre `P1/P2+0xDC` se armó
antes del autoload mediante espera activa del puerto GDB y no observó stores CPU
en 15 segundos. Esto deja abierta la posibilidad de restauración directa/DMA;
no debe interpretarse como que el campo nunca se escribe.

También se integró `--force-win` en la sonda de consumidores, reutilizando la
misma preparación de KO documentada por `probe_win_runtime.py`. En slot 2 la
escritura fue verificada (`P2 active/visible health: 0x7000→0`), pero la
secuencia no entró en una transición de victoria observable: sólo repitió
fuentes `0x100/0x105`, sin callsite ni getters Sec3. Queda como control de
preparación, no como evidencia de consumo de una pose de victoria.

## KO preparado antes de inputs — control de posición

La captura independiente `capture_damage_trial.py` confirmó en una sesión
limpia que el protocolo de posición funciona: Ash partió en `x=880`, P2 en
`x=928`, el close-LK produjo el delta `112→106` y la captura se guardó en
`/tmp/ash-close-lk-current.json`.

La sonda Sec3 se ajustó para preparar el KO antes de enviar cualquier input,
igual que esa captura de daño. En la repetición, `ko_setup` usó P1
`0x8C196D3C`, P2 `0x8C19978C`, posiciones `0x370/0x3A0`, y el ataque final
alcanzó `0x8C07FC16` durante `ko-btn_south`:

```text
r4=0, r5=0x4, r6=0x61, r7=0
```

Esto confirma la ruta de categoría `0 → Sec3[7]` en el control KO. No hubo
lectura posterior en `0x8C0BD39E`, `[11]` ni `[12]`; por ello la captura no se
promueve como consumo de una pose de victoria y Sec3[9]/[10] siguen abiertas.

## Sec3[11] — callsite independiente de roster

La revisión de xrefs en Ghidra encontró un caller directo del lector de
Sec3[11] (`0x8C0BD284`) en `0x8C0CAD92`, dentro de la inicialización de roster
(`uni_initialize_roster_objects`, entrada aproximada `0x8C0CCAA0`). Sec3[12]
(`0x8C0BD718`) no tiene xrefs estáticos en el programa analizado, por lo que
no se debe tratar como una segunda ruta equivalente sin evidencia adicional.

Se añadió a `probe_sec3_consumer_entries.py` el watcher opcional
`--watch-independent-callers`, expuesto también como
`WATCH_INDEPENDENT_CALLERS=1` en `make probe-sec3-consumers`. La captura
enfocada sobre `kofxi_2.state` (`slot=2`, `entries=11`, ventana de 1 s después
del autoload) produjo:

```json
{
  "0x8c0bd284": 0,
  "0x8c0cad92": 0
}
```

El resultado es un negativo acotado: el savestate restaura objetos ya creados
y no vuelve a ejecutar el inicializador de roster dentro de la ventana. No
permite concluir que Sec3[11] no se use. El próximo experimento debe arrancar
desde boot o desde una escena que reconstruya roster, y mantener el watcher
de `0x8C0CAD92` junto con el lector `0x8C0BD284` para correlacionar sus
argumentos `r4-r7`.

### Corrección de cobertura cold-boot y máquina de estados

La dirección `0x8C0CAD92` fue revisada directamente en Ghidra: es una
instrucción `jsr @r3` real dentro de `uni_initialize_roster_objects`
(`0x8C0CCAA0`). La instrucción previa carga `r3` desde `0x8C0CADD4`, cuyo
literal es `0x8C0BD284`; por tanto, esta ruta sí llama al lector de Sec3[11],
no a una función auxiliar desconocida. La máquina que conduce el inicializador
es `0x8C0CA0C8`: lee el global `0x8C27CB98` como estado `0`, `1` o `2` y sólo
llama al inicializador en el estado `1`. Su caller estático inmediato es un
registro de callback (`0x8C0C9FF4`), que instala el handler en un objeto para
que un dispatcher genérico lo invoque más tarde.

Las primeras pruebas cold-boot podían perder breakpoints: a los 0,4 s la ROM
todavía estaba copiando el ejecutable mediante MPR/DMA y podía sobrescribirlas.
La sonda ahora espera que `0x8C0CADD4` contenga los bytes `84 d2 0b 8c`
antes de instalar cualquier breakpoint. En la captura extendida la firma llegó
después de 25 polls; los pools indirectos ya eran válidos (`0x8C07F784 →
0x8C07A3E2`, `0x8C07F84C → 0x8C07A920`, `0x8C07FCA4 → 0x8C07A210`) y aun así
se observaron cero hits en:

```text
0x8C0CA0C8  roster_state_machine
0x8C0CAD92  Sec3[11] roster callsite
0x8C0BD284  Sec3[11] reader
```

También se probó un savestate de pelea con el global `0x8C27CB98` forzado de
`00000000` a `01000000`; el readback fue correcto, pero la máquina tampoco
recibió llamadas. Esto demuestra que el callback no pertenece al ciclo activo
de esos savestates y que escribir su estado aislado no basta para registrarlo.
El cold boot con moneda/start/input de combate tampoco activó el callback en
la ventana observada. El resultado es un negativo reproducible de cobertura,
no una ausencia de Sec3[11]. El siguiente paso correcto es localizar la
rutina que registra ese callback y activar la transición/escena que crea el
objeto de roster; no conviene seguir ampliando inputs de pelea.

La sonda añadió además el callsite de registro `0x8C0C9FF8`, que Ghidra
conecta con `0x8C079B32`: en esa instrucción `r4` debe ser el handler
`0x8C0CA0C8` y `r5` el objeto de tarea. La captura cold-boot con firma de
código válida tuvo cero hits también en ese registro. Así, el estado actual de
la cadena es:

```text
registro 0x8C0C9FF8  →  dispatcher de tareas  →  0x8C0CA0C8
                                                   → 0x8C0CAD92
                                                   → 0x8C0BD284
```

El primer enlace no se ejecuta en boot/attract ni en la secuencia de inputs
probada; el próximo experimento debe seguir el creador del objeto de tarea o
entrar a la escena específica de selección/roster.

## Dos preparadores de escena para el mismo callback

La recuperación de funciones no definidas en Ghidra delimitó dos preparadores
que convergen en el handler `0x8C0CA0C8`:

| entrada | evidencia de escena | operación común |
|---|---|---|
| `0x8C0C9FB8` | referencia etiquetada `GAME_PLAY_DEMO` | limpia globals, prepara la escena demo y registra `0x8C0CA0C8` |
| `0x8C0CA038` | referencia etiquetada `GAME_PLAY` | limpia globals, prepara la escena de juego y registra `0x8C0CA0C8` |

En ambas rutinas el último callsite es un registro indirecto: la variante demo
usa `0x8C0C9FF8` y la variante de juego `0x8C0CA07A`; los dos pasan el handler
`0x8C0CA0C8` y un objeto recibido en `r5`. Ninguna rutina tiene caller directo
en los xrefs actuales, lo que confirma que la selección de escena llega por
una tabla de callbacks o un dispatcher de alto nivel. Esto conecta el lector de
Sec3[11] con la fase de juego/demo, pero no autoriza todavía a decir que sus
datos sean “opening”, “player select” o una pose concreta.

El siguiente probe debe vigilar las entradas `0x8C0C9FB8` y `0x8C0CA038`
además de sus dos registros (`0x8C0C9FF8`/`0x8C0CA07A`) para identificar cuál
se activa al entrar a una escena real. La captura cold-boot siguiente armó las
cuatro entradas de forma conjunta y esperó la firma del ejecutable antes de
continuar. La firma fue positiva (`0x8C0CADD4 = 84 d2 0b 8c` tras 25 polls),
pero todos los contadores quedaron en cero para `0x8C0C9FB8`, `0x8C0CA038`,
`0x8C0CA07A`, `0x8C0CA0C8`, `0x8C0CAD92` y `0x8C0BD284`. Esto confirma que
la secuencia cold-boot automatizada llega al código cargado, pero no atraviesa
aún la selección de escena que registra estos callbacks. Las dos funciones
recuperadas fueron guardadas en el proyecto Ghidra; sus nombres son navegación
estática y no semántica final.

La repetición del 2026-09-23 usó boot frío, firma de código positiva tras 25
polls, coin/start y navegación de menú, con breakpoints simultáneos en los
consumidores Sec3[1]/[7..12], los dos preparadores, ambos registros, la máquina
de estado y el callsite Sec3[11]. Todos terminaron en cero hits. El JSON
reproducible quedó en `/tmp/sec3-player-select-20260923.json`; al terminar no
quedaron procesos Flycast ni daemons de pad. Esto refina la conclusión: la
secuencia automatizada no llega a la escena que instala el callback, pero no
permite descartar Player Select porque el input puede haber quedado en otra
pantalla del attract loop.

## Dispatcher estático de escenas

Ghidra permitió recuperar el siguiente nivel de la cadena. La función creada
y guardada como `uni_scene_dispatcher` en `0x8C0CD9C4` llama a
`uni_scene_selector` (`0x8C0CD84C`), obtiene un selector entre `0` y `7` y
despacha mediante dos registros indirectos distintos:

| selector | destino de registro | observación |
|---:|---|---|
| 0 | `0x8C0CDAD8` con `0x8C0CDAD4` | bootstrap `GAME_PLAY`/roster |
| 1 | `0x8C0CDAD8` con `0x8C0CDADC` | preparador alternativo |
| 2 | `0x8C0CDAD8` con `0x8C0CDAEC` | ajusta dos flags antes del registro |
| 3 | `0x8C0CDAD8` con `0x8C0CDAF0` | preparador alternativo |
| 4 | `0x8C0CDB7C` con `0x8C0CDB78` | familia secundaria |
| 5 | `0x8C0CDB7C` con `0x8C0CDB88` | familia secundaria/default |
| 6 | `0x8C0CDB7C` con `0x8C0CDB8C` | familia secundaria |
| 7 | `0x8C0CDB7C` con `0x8C0CDB94` | familia secundaria |

Si el selector no cae en `0..7`, usa el destino del caso 5. Antes del
selector, la función comprueba una condición global y puede tomar una ruta
especial; por ello el próximo probe debe vigilar `0x8C0CD84C`, el dispatcher
`0x8C0CD9C4` y los registros `0x8C0CDAD8`/`0x8C0CDB7C`, capturando `r0`, `r4`
y `r5`. Esto convierte la investigación en una pregunta medible: qué valor
produce el selector en cada pantalla y qué entrada de callback se registra.

La función `uni_scene_selector` se mantiene como nombre descriptivo de
investigación: todavía no se asignan nombres como “Player Select” a los
valores `0..7` sin una captura runtime positiva.

## Registro runtime de tareas — gate de entrada a la escena

La corrida cold-boot del 2026-09-23 añadió un breakpoint en el registrador
genérico `0x8C079B32`, que es el destino runtime de `0x8C0CBBA0`,
`0x8C0CDAD8` y `0x8C0CDB7C`. El registrador produjo 7 llamadas durante
coin/start, pero todos los callbacks observados fueron externos a la cadena
UNI de escenas (`r4` tomó `0x8C0EAAB8`, `0x8C0816D8`, `0x8C0815AC`,
`0x8C08164C`, `0x8C081690`, `0x8C0817A4` y `0x8C0818B0`). Ninguna llamada
registró `r4=0x8C0CBA64`, que es el preloader UNI. Los breakpoints del task,
preloader, selector y dispatcher quedaron en cero.

Esta evidencia es más precisa que el negativo anterior: el sistema de tareas
sí está vivo y registrando callbacks durante el attract/menu, pero la ruta
que instala el preloader de escenas todavía no se alcanza. La próxima sonda
debe conservar `0x8C079B32` y clasificar cada `r4`; el primer registro con
`r4=0x8C0CBA64` será el inicio de la ventana correcta para seguir
`task_update → preloader → selector → dispatcher → roster`.

## Sec3[12] — wrapper de ausencia, no payload adicional

Ghidra decompila `0x8C0BD718` como un wrapper de un solo campo:

```c
record = combat_get_parameter_record(param_1, 0x0C);
return record != NULL ? *(s16 *)record : 0;
```

La función no tiene callers ni xrefs estáticos en el programa actual. El
argumento `0x0C` coincide con la posición del centinela lógico posterior a las
12 entradas físicas de la tabla de offsets Sec3. Por ello Sec3[12] se
clasifica, con confianza media-alta, como ruta de ausencia/sentinel del
resolvedor de parámetros: no hay evidencia de que lea un decimotercer payload
del `.UNI`. La captura runtime con breakpoint en `0x8C0BD718` tuvo cero hits
en los estados probados, consistente con el análisis estático. Queda como
control futuro sólo si aparece un caller indirecto nuevo; no debe priorizarse
como una sección gráfica o de combate independiente.

## Gate de transición UNI — callback vivo y condición estática

La lectura headless de Ghidra sobre `0x8C0CB400–0x8C0CBA70` recuperó el flujo
que faltaba. `FUN_8C0CB596` es un callback activo: en el savestate de pelea
recibió 39 hits durante la secuencia de combate, tag y KO. Su rama que lleva a
`0x8C0CB790` sólo se toma cuando:

```c
*(u16 *)0x8C27CB64 == 0x0102 && --*(int *)0x8C27CB90 > 0;
```

En esa rama llama primero a `0x8C095800` y después registra `0x8C0CB790`
mediante `0x8C079B32`. La rutina `0x8C0CB790`, decompilada en un snapshot
temporal, hace la preparación común (`0x8C0CC1EC`, `0x8C08D0F4`, `0x8C0AABE0`)
y, cuando su contador expira, registra `0x8C0CB978` (task update). Sus pools
son inequívocos:

```text
0x8C0CB83C / 0x8C0CB970 -> 0x8C0CB978
0x8C0CB840 / 0x8C0CB974 -> 0x8C079B32
```

La misma rutina contiene una ruta alternativa gobernada por los bits `0x200`
y `0x10000` de `0x8C35BF24`; esa ruta ajusta flags de dos objetos y termina sin
instalar el preloader. Esto explica el negativo anterior: el registrador
genérico estaba funcionando, pero la condición que convierte este callback en
una transición UNI no se cumplió.

La prueba runtime con `slot=2`, tag, inputs de combate y KO produjo:

```text
FUN_8C0CB596  -> 39 hits
0x8C079B32    -> 11 hits (callbacks de combate, no UNI)
0x8C0CB790    -> 0 hits
0x8C0CB7C6    -> 0 hits
0x8C0CB954    -> 0 hits
0x8C0CB978    -> 0 hits
0x8C0CBA64    -> 0 hits
```

La sonda ahora registra, en cada entrada de `FUN_8C0CB596`, los globals
`0x8C27CB64`, `0x8C27CB90`, `0x8C35BF24`, `0x8C27D394` y `0x8C27CBA4`. El JSON
de esta corrida quedó en `/tmp/scene-transition-fight-20260923.json`; al
finalizar no quedaron procesos Flycast. El próximo experimento debe capturar
la transición real que cambia `0x8C27CB64` a `0x0102` o localizar quién escribe
ese estado, en vez de repetir inputs de combate.

## Rutas upstream adicionales — 2026-09-23

La inspección estática de Ghidra recuperó dos rutas que preparan el callback de
roster, pero que no son equivalentes al dispatcher UNI:

* `0x8C0699BC` prepara explícitamente `LEADER_SELECT`: limpia dos bytes de
  estado, construye el recurso `LeaderDirector`, escribe el estado de escena
  `0x0302` mediante `0x8C0950CC`, y registra
  `uni_roster_callback_bootstrap` (`0x8C0CA038`) a través de `0x8C07A118`.
* `0x8C06E0F2` consulta `0x8C07A47E(0, 2)` y, si el resultado intersecta la
  máscara estática `0x0100`, registra el mismo callback mediante
  `0x8C079B32`. Es un gate de evento, no una escena autónoma.

La decompilación de los registradores evita una interpretación errónea de sus
argumentos:

```c
FUN_8c079b32(callback, object) { if (object) object->callback = callback; }
FUN_8c07a118(value) { global_descriptor->field_0c = value; return 1; }
FUN_8c07a156(value) { init(global + 0x22, value, 0xf); global[0x31] = 0; return 1; }
```

Por eso el hit observado en `0x8C07A118` durante attract, con `r4=0x8C0CDB98`,
es una actualización de descriptor y no la instalación de
`uni_roster_callback_bootstrap`. La sonda ampliada dejó estos resultados en
`/tmp/uni-upstream-idle-20260923.json`: `0x8C0699BC`, `0x8C06E0F2`,
`0x8C07A156` y todos los callbacks UNI tuvieron cero hits; sólo hubo un hit
del registrador genérico de descriptor, uno del registrador de tareas y uno de
`0x8C0950CC` con argumento `7`.

La conclusión actual es que `LEADER_SELECT` tiene un preparador estático
identificable (`0x0302`), pero la secuencia idle no lo alcanza. El siguiente
experimento debe provocar una transición real de selección de líder/roster y
observar si ese preparador desemboca en `0x8C0CA038`; no conviene llamar todavía
a `0x8C0699BC` “Player Select” sin esa captura.

La repetición controlada de la secuencia automatizada de Player Select dejó el
mismo negativo: firma de código válida, siete registros genéricos de tareas y
un registro de descriptor, pero cero hits en `0x8C0699BC`, `0x8C06E0F2`,
`0x8C0CA038`, `0x8C0CB790` y el dispatcher de escenas. El JSON reproducible es
`/tmp/uni-upstream-player-select-20260923.json`. La secuencia sí atraviesa
varias tareas de menú, pero no llega a la ruta de roster que prepara
`LEADER_SELECT`; por tanto el problema pendiente es de navegación/estado de
escena, no de resolución de breakpoints.

## Player Select separado de LEADER_SELECT — 2026-09-23

La captura `/tmp/uni-player-select-setup-20260923.json` sí alcanzó una ruta
distinta y reproducible:

```text
0x8C0EA218  -> 1 hit al mover el cursor (`forward`)
0x8C0950CC  -> r4=0x0201, estado anterior=0x0007
0x8C07A118  -> r4=0x8C0A5EC8
```

La decompilación temporal de `0x8C0EA218` muestra que limpia/arma el objeto,
escribe `0x0201`, inicializa el descriptor `0x8C0A5EC8` y registra la tarea
`0x8C0EA2C4`:

```c
FUN_8c079850();
FUN_8c07a1e4();
FUN_8c010978(0, 0, 0);
FUN_8c0950cc(0x0201);
FUN_8c07a118(&DAT_8c0a5ec8);
...
FUN_8c079b32(&LAB_8c0ea2c4, param_1);
```

El callback `0x8C0EA2C4` es una tarea por frame: incrementa
`0x8C36A320` hasta `0x0E10` y recién entonces registra `0x8C0EA364`. Por eso
un watcher GDB sobre su entrada no debe usarse durante ventanas largas: puede
ralentizar el emulador y dejar el cliente esperando una parada. El probe separa
ahora esos breakpoints bajo `--watch-player-select-tasks`.

Esta evidencia permite clasificar provisionalmente `0x8C0EA218` como
`player_select_setup` con confianza alta, pero no prueba todavía que la ruta
`0x0302` sea alcanzable desde él. La secuencia de botones probada llega a
`0x0201` y no a `0x0302`; el próximo paso es seguir `0x8C0EA364` o localizar la
tabla que lo invoca, usando una captura sin breakpoints por frame.

## Máquina de estado de Player Select — write-watch positivo

La captura `/tmp/uni-player-state-writes-20260923.json` vigiló el destino RAM
real `0x8C369956` y obtuvo la secuencia completa durante la navegación:

| estado escrito | PC del store |
|---:|---|
| `0x01` | `0x8C0D919C` |
| `0x02` | `0x8C0D925A` |
| `0x03` | `0x8C0D92EA` |
| `0x04` | `0x8C0D9370` |
| `0x05` | estado listo antes de Player Select |

El valor `0x0201` escrito por `0x8C0EA218` es, por tanto, la escena de
selección que alcanzan los inputs actuales. El `0x0302` de `LEADER_SELECT`
pertenece a otra ruta posterior o alternativa; no se debe usar `0x0201` como
alias de líder.

La observación posterior de 65 s, sin breakpoints por frame, registró la
instalación de `0x8C0EA2C4` pero no produjo `0x8C0EA364`, `0x8C0699BC` ni el
dispatcher UNI. La tarea sigue instalada con estado `0x05`, así que la
condición adicional está en su contador/flag `0x8C130D71` o en el objeto de
tarea. El probe ofrece ahora `--post-wait-seconds` y
`--watch-player-select-next` para repetir esa observación sin detener el
emulador por frame.

Un control corto con `--watch-player-select-tasks` confirmó que la tarea no es
un registro inerte: produjo 30 entradas de `0x8C0EA2C4` en 2 s. En esas
entradas el contador `0x8C36A320` avanzó (`0x00`…`0x1B`), el flag
`0x8C130D71` pasó de `0` a `1`, y el estado de escena leído dentro de la tarea
fue `0x0102`. Por tanto la tarea alcanza exactamente el valor exigido por el
gate de `FUN_8C0CB596`; los controles combinados todavía no obtuvieron un hit
de ese callback, así que falta localizar el registro/llamada que consume el
estado `0x0102` desde esta tarea.

Ghidra además confirma que `FUN_8C0CB596` no aparece mágicamente al cambiar
ese estado: su instalación pertenece a `FUN_8C0CAEE0`, que llama al registro
genérico con los pools:

```text
0x8C0CB5D4 -> 0x8C0CB596
0x8C0CB5D8 -> 0x8C079B32
```

Las capturas mínimas de Player Select no ejecutaron `0x8C0CAEE0`, por lo que
el valor `0x0102` observado dentro de `0x8C0EA2C4` no basta para afirmar que
pertenece a la misma máquina de transición de pelea. Quedan separadas ambas
rutas: Player Select alcanza el estado, mientras que la instalación del
callback UNI de combate sigue sin demostrarse.

## Selector y dispatcher UNI — recuperación estática

La decompilación headless de Ghidra sobre `0x8C0CD84C` y `0x8C0CD9C4`
recuperó la tabla de control que faltaba. `uni_scene_selector` primero compara
el estado de escena apuntado por `0x8C27CB64` con `0x0102`; si coincide,
devuelve `1` inmediatamente. En caso contrario consulta el estado auxiliar de
escena, flags globales y dos helpers de transición. Sus resultados observables
son `1`, `2`, `4`, `6` y `7` (el valor `3` no aparece como retorno directo en
esta versión del selector).

`uni_scene_dispatcher` llama al selector y registra la familia correspondiente:

| selector | registrador | pool de callback/objeto |
|---:|---|---|
| `0` | `0x8C0CDAD8` | `0x8C0CA038` + `param_1` + `0` |
| `1` | `0x8C0CDAD8` | `0x8C0D1D60` + `param_1` |
| `2` | `0x8C0CDAD8` | `0x8C0D1E14` + `param_1` |
| `3` | `0x8C0CDAD8` | `0x8C0D3754` + `param_1` |
| `4` | `0x8C0CDB7C` | `0x8C0D73F8` + `param_1` |
| `5` | `0x8C0CDB7C` | `0x8C0D1D60` + `param_1` |
| `6` | `0x8C0CDB7C` | `0x8C0E9B0C` + `param_1` |
| `7` | `0x8C0CDB7C` | `0x8C0EAD2C` + `param_1` |

Si el selector cae fuera del rango esperado, el dispatcher usa la familia del
caso `5`. La tabla no identifica todavía cuál familia corresponde a Player
Select, opening demo o juego: para eso hace falta una entrada runtime en una
transición real y capturar el `r4/r5` del registrador. El inspector Ghidra fue
ampliado para incluir también las referencias a `0x8C066992`, `0x8C081BE8`,
`0x8C0D93DA` y la bandera `0x8C369E19`.

## Padre de CharaDirector y bifurcación por bandera

`FUN_8C066992` prepara la rama previa a CharaDirector. Escribe `0xFF` en
`0x8C27CAA4`, llama a `0x8C0DB380` y lee `0x8C369E19`; si el bit `0x40` está
presente registra `0x8C081BE8`, y si no registra `FUN_8C0669EE`. La ruta normal
`FUN_8C0669EE` crea el descriptor de CharaDirector, instala el estado `0x0301`
mediante `0x8C0950CC` y enlaza `FUN_8C066992` como callback posterior. Esto
explica por qué el estado `0x0302` de `LEADER_SELECT` no debe confundirse con
Player Select (`0x0201`) y deja la bandera `0x40` como siguiente punto de
observación runtime.

## Estado observado en transición y escritores estáticos

Una captura con `kofxi_2.state`, selector/dispatcher, familias de transición y
watchpoint sobre `0x8C27CB64` produjo 25 entradas de `FUN_8C0CB596`. En todas
las entradas relevantes se observó:

```text
0x8C27CB64 = 0x0303
0x8C27CB90 = 0x00000000
0x8C35BF24 = 0x07000000
0x8C27D394 = 0x03
0x8C27CBA4 = 0x00
```

El mismo experimento capturó actividad en las familias
`0x8C07FFD8`, `0x8C080764`, `0x8C080842`, `0x8C080CD0–0x8C080E08`, pero no en
`0x8C0CD84C`, `0x8C0CD9C4` ni en los ocho call-sites del dispatcher. El
callback de transición está instalado y vivo; la condición que lo convierte en
la cadena UNI sigue sin cumplirse.

La auditoría de referencias de Ghidra reduce los escritores directos del word
de estado a:

* `FUN_8C0950CC`: setter genérico; mueve el valor anterior a
  `0x8C27CB66`, escribe el nuevo estado en `0x8C27CB64` y limpia
  `0x8C27CAA4`.
* `FUN_8C0D9C58`: reset de la máquina; limpia el bloque de globals y escribe
  `0` en `0x8C27CB64`.
* `FUN_8C0D9E30`: reset paralelo de escena; también escribe `0` en
  `0x8C27CB64`, fija `0x8C27CB70` a `2` y reinicializa los flags asociados.

El watchpoint no observó escrituras durante la ventana porque el savestate ya
arranca con `0x0303`; por ello el próximo paso debe armarse antes de la
transición que llame a `FUN_8C0950CC`, o instrumentar sus call-sites, en vez de
esperar que Player Select cambie por sí solo a `0x0102`.
