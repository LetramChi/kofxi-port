# Plan de investigación: líder de equipo en runtime

## Objetivo

Determinar cómo el juego identifica al líder de cada equipo y validar que ese
criterio es el que habilita los LDM (por ejemplo, Sans-Culottes de Ash, Joker
de Oswald y el LDM de Shen). El resultado buscado es:

1. ubicación del dato o algoritmo en RAM;
2. relación con los tres miembros y el personaje activo;
3. comprobación conductual con el mismo LDM en dos órdenes de equipo.

## Principios de control

- No asumir que existe un booleano `is_leader`: puede ser un índice de slot,
  un puntero al primer miembro o una comparación entre dos campos.
- Las direcciones absolutas cambian entre boots/savestates. Registrar siempre
  offsets relativos y firmas de estructuras.
- Separar tres conceptos: orden elegido, personaje activo y líder del equipo.
- No usar el éxito/fallo del input como única evidencia: confirmar también
  consumo de barras y transición de `actionID`.

## Fase 0 — Inventario del savestate de character select

1. Identificar el archivo/slot exacto y hacer una copia sin modificar.
2. Arrancar Flycast con GDB y detenerlo antes de enviar inputs.
3. Capturar un baseline de RAM (idealmente 16 MiB) y anotar:
   - pantalla actual (character select, team select o leader/order select);
   - personajes visibles y lado P1/P2;
   - dirección de la Character Descriptor Table, si está poblada;
   - bloques de equipo ya conocidos (`0x8C27CBE0`/`0x8C27CDD8` sólo como
     candidatos, nunca como direcciones permanentes).
4. Guardar el baseline con timestamp y checksum del savestate.

**Criterio de salida:** sabemos en qué pantalla está el savestate y podemos
recargarlo sin perder el estado original.

## Fase 1 — Construir pares de estados controlados

Desde el savestate original, navegar la selección real y guardar dos estados:

- **Estado L:** Shen (o Ash) elegido como líder.
- **Estado N:** el mismo personaje elegido como segundo/tercer miembro.

Mantener idénticos, en lo posible, rival, orden de los otros miembros y
opciones. Si el usuario guía la pantalla, anotar cada confirmación y slot.

Capturar RAM en tres momentos para cada estado:

1. inmediatamente después de confirmar el orden;
2. al entrar a la pelea, antes de mover al personaje;
3. con el personaje activo en neutral (`actionID=0`).

## Fase 2 — Reducir el diff

Comparar L contra N y clasificar cada diferencia:

- punteros/direcciones (ruido entre boots);
- datos de personaje/UNI (esperables por personaje);
- índices pequeños `0/1/2` o bits estables por slot;
- campos que sólo cambian al cambiar el líder.

Prioridad de búsqueda:

1. registros de la Character Descriptor Table de los tres miembros;
2. headers de los bloques de equipo;
3. struct caliente del personaje activo;
4. referencias cruzadas desde los punteros de equipo hacia cada descriptor.

Un candidato sólo pasa de fase si permanece estable durante varios frames y
se invierte al cambiar L↔N.

## Fase 3 — Validación temporal y de código

Para cada candidato:

1. poner watchpoint de lectura mientras se intenta el LDM;
2. registrar PC, dirección y valor leído;
3. repetir con un DM normal como control negativo;
4. comprobar si la lectura ocurre durante la validación del input o durante
   la selección del personaje activo.

Si no aparece un byte aislado, probar la hipótesis de comparación:

```text
leader_slot == current_player_slot
```

o de puntero:

```text
leader_descriptor_ptr == active_descriptor_ptr
```

## Fase 4 — Prueba conductual del LDM

Con barras suficientes y una ventana de observación larga:

| Estado | Personaje | Input LDM | Resultado esperado |
|---|---|---|---|
| L | Shen/Ash/Oswald líder | input correcto | consume barras y cambia `actionID` |
| N | mismo personaje no líder | mismo input | no ejecuta LDM; botón base puede aparecer |

Registrar también vida, barras, personaje que entra y estado de banca. Un
`actionID` de ataque normal sin consumo de barras no cuenta como éxito.

## Fase 5 — Conclusión y documentación

La hipótesis queda **confirmada** sólo si el candidato de RAM (o comparación
de campos) predice correctamente los dos estados y el resultado del LDM.

Si el LDM funciona en L pero no en N sin encontrar un byte único, documentar
el algoritmo observable y dejar explícito que el líder es un estado derivado.

Actualizar entonces:

- este plan con offsets/firmas reproducibles;
- `docs/plans/plan_debugging_runtime.md` con la evidencia y los descartes;
- `docs/architecture/formats/uni-animations.md` sólo si se demuestra que algún campo del
  UNI participa directamente (no asumirlo por correlación).

## Primer paso práctico

Usar el savestate de character select para obtener primero el **Estado L** y
guardar una captura inmediatamente después de la pantalla de leader/order
select. No enviar todavía el LDM: antes hay que conservar el baseline y crear
el Estado N equivalente.

## Registro de ejecución 2026-08-26 — baseline inicial

- Se verificó que no había procesos Flycast activos antes de comenzar.
- Se arrancó una sola instancia de `flycast-gdb` con `SavestateSlot=1`.
- El archivo cargado fue `/home/tortita/.local/share/flycast/kofxi_1.state`.
- La tabla `playerTablePtr` (`0x8C217FD0`) devolvió cero en los 12 slots:
  esto confirma que el estado está todavía en la pantalla de selección y no
  en una pelea.
- Se guardó una captura completa de 16 MiB en
  `/tmp/leader_select_baseline.bin` (SHA-256:
  `c8da84f455e6ed6a4b02a3902bd2292d77ae802701638ab24be835fb27067867`).
- No se enviaron inputs después del baseline. La siguiente acción debe ser
  navegar visualmente la selección para producir el par líder/no-líder; no
  conviene continuar a ciegas porque el intento anterior no permitía saber si
  los taps habían confirmado personajes.

### Prueba controlada posterior

- Se verificó entorno limpio y se arrancó una sola instancia con el mismo
  `kofxi_1.state`.
- Se confirmó nuevamente que `playerTablePtr` estaba vacío.
- Se envió exactamente un `LP` a P1 y se volvió a leer la tabla: los 12
  punteros continuaron en cero. No hubo transición detectable a una pelea.
- La instancia se cerró y la verificación final no mostró procesos Flycast ni
  daemons activos.

### Prueba de selección completa 2026-08-26 — orden confirmado visualmente

Se ejecutó el flujo completo con los dos lados y el mapeo físico invertido
explicitado (`--pad-player P2` para el 1P lógico):

1. Confirmación de líder en ambos lados (`DOWN + A` para 1P, `A` para 2P).
2. Espera de 3 segundos hasta `Order Select`.
3. Espera adicional de 1 segundo tras la confirmación visual.
4. `ABC` enviado a ambos lados.

El usuario confirmó visualmente el orden resultante:

- 1P: Ash primero, Oswald líder segundo, Shen tercero.
- 2P: Oswald líder primero, Shen segundo, Terry tercero.

La captura inmediata aún mostró `playerTablePtr` en cero porque el juego estaba
pausado en `Order Select`, antes de crear los structs de combate. Próxima ronda:
dejar avanzar unos segundos después de que empiece la pelea y capturar entonces
la tabla de jugadores y sus descriptores, sin modificar el orden ya validado.

La ronda automática posterior esperó 15 segundos: el usuario observó que el
estado seguía en la transición posterior al loading del stage, antes de que
aparecieran los personajes. Por tanto, `playerTablePtr=0` no fue un fallo de
selección. El script se ajustó para sondear la tabla durante la espera y pausar
en cuanto aparezca un puntero, con timeout configurable.

### Hallazgo de mapeo y primer estado válido de combate

En la captura `leader_probe_20260826_135023.bin`, el usuario observó:

- 1P: Ash líder, primer orden.
- 2P: Oswald activo, Shen líder en segundo orden.

El resultado explica una confusión del experimento: ese boot enumeró
`P1→puerto 0` y `P2→puerto 1`, pero el comando usó `--pad-player P2` para
intentar modificar 1P. Por tanto, `DOWN + A` modificó realmente 2P y produjo
exactamente el Shen-líder observado. El experimento sí demostró que la
selección de líder funciona, pero no cambió el lado que se pretendía.

Comparación de structs: el byte `player+0x4B2` vale `0` en los tres miembros
de P1 y `1` en los tres de P2. Es un marcador de lado/equipo, no de liderazgo,
porque no cambia entre los miembros del mismo equipo. La búsqueda del líder
debe continuar en el estado global de equipo o en una comparación de índices;
el orden de joysticks debe registrarse en cada boot antes de mandar inputs.

### Capturas completas por etapa (misma ronda)

Se guardaron snapshots de 16 MiB en:

- `/tmp/leader_leader_select_20260826_135644.bin`
- `/tmp/leader_order_select_20260826_135818.bin`
- `/tmp/leader_fight_20260826_135913.bin`

La última captura detectó los seis punteros de jugador, pero todavía durante la
entrada (`actionID=256/258/261`). Tras reanudar 15+10 segundos, P2 llegó a
`actionID=0` y P1 permaneció en `actionID=5`; los slots de banca quedaron en
`87`. Esto fija una señal práctica: `playerTablePtr` indica inicialización de
combate, pero no necesariamente neutralidad; para una captura estable hay que
esperar además a que termine la animación de entrada.

Corrección metodológica adicional: `HAT:DOWN` queda latched en el daemon. La
secuencia de líder debe enviar `HAT:NEUTRAL` inmediatamente después de `A`;
dejarlo sostenido puede explicar que P1 aparezca agachado y altera la lectura
de sus estados de entrada.

Interpretación: el estado requiere una secuencia adicional de navegación o el
input no tiene foco en esa pantalla. No se deben mandar más botones sin
observación visual del usuario; el baseline original permanece intacto.

### Comparación offline de las tres vistas (leader/order/pelea)

Se compararon byte a byte las capturas completas de la misma ronda
(`135644`, `135818`, `135913`), filtrando primero por cambios que aparecieran en
**order select y permanecieran iguales al entrar a la pelea**. El resultado fue
negativo para los bloques conocidos: `playerTablePtr` sigue en cero durante
leader/order y recién se materializa en la pelea; los structs de jugador todavía
no existen en las dos vistas de selección.

En los bloques globales de equipo (`0x8C27CBE0` P1 y `0x8C27CDD8` P2) no aparece
un booleano de líder. El único cambio compacto es el contador en `+0x14`
(`9 → 11 → 3` entre las tres etapas), acompañado por la instalación de
punteros a subregistros al comenzar la pelea; por su patrón es un estado de
fase/tamaño de selección, no el líder elegido. En `0x8C27CBA5` aparece un
`00 → 01` al pasar a order select, pero no persiste en la pelea y queda rodeado
por campos de UI/cursor, por lo que tampoco es candidato de líder.

Conclusión parcial: estas capturas confirman que el orden y el líder se
materializan más tarde, al construir los subregistros de equipo, y no dejan un
flag sencillo en los bloques observados. Para aislarlo hace falta una segunda
ronda con líderes distintos manteniendo el mismo orden, y comparar los
subregistros recién creados (o poner un watchpoint sobre el byte que cambia al
confirmar el líder), no seguir buscando en los snapshots de selección actuales.

### Ronda controlada: ambos líderes en slot 2, orden `ABC`

Se repitió la prueba mandando un `DOWN` a **ambos** daemons antes de confirmar,
con `HAT:NEUTRAL` entre cada paso. La observación visual confirmó que el
segundo slot quedó marcado como líder en ambos equipos, mientras el primer slot
entró como combatiente inicial contra el primer slot rival. Capturas:

- `/tmp/leader_leader_select_20260826_141454.bin`
- `/tmp/leader_order_select_20260826_141523.bin`
- `/tmp/leader_fight_20260826_141614.bin`

La comparación de la captura de pelea contra la ronda anterior encontró sólo
7–10 bytes distintos por struct, todos en offsets comunes (`+0x29C`,
`+0x29D`, `+0x400`, `+0x404` y coordenadas `+0x430`), con los mismos cambios
en los seis personajes. No apareció un cambio exclusivo del segundo slot ni
del equipo que pueda ser un flag de líder. Los bloques globales de equipo
(`0x8C27CBE0`/`0x8C27CDD8`) quedaron idénticos entre ambas peleas.

Esto descarta, con esta resolución temporal, que el líder sea un byte estable
dentro del `player struct` o de esos bloques globales. El siguiente paso queda
acotado: repetir con ambos líderes en slot 3 y comparar **durante la pantalla
de selección**, o capturar un watchpoint de la escritura que ocurre al
confirmar el líder; la información puede estar en una tabla temporal que se
consume y se borra antes de crear los structs.

### Ronda controlada: ambos líderes en slot 3, orden `ABC`

La segunda ronda confirmó visualmente el mismo orden de entrada, con el tercer
slot marcado como líder en ambos equipos. Al comparar su captura de pelea contra
la ronda de líderes en slot 2, los bloques globales de equipo volvieron a ser
idénticos. En los `player struct` sólo apareció una diferencia localizada en
`+0x27B/+0x27C` de los slots 1 y 2 (además de coordenadas y contadores comunes):

```
             líder slot 2   líder slot 3
 P1 slot 1      03 01          0C 02
 P1 slot 2      01 07          02 1A (cambios de estado comunes incluidos)
 P2 slot 1      01 03          06 02
 P2 slot 2      01 01          04 02
```

Estos bytes son un candidato débil: cambian al mover el líder, pero también
varían entre personajes/equipos y están dentro de una zona de estado de
animación. No forman todavía un booleano ni una máscara reproducible. La
evidencia actual apunta a que el índice de líder se transforma en metadatos de
estado por personaje, o se elimina antes de la pelea; hace falta capturar la
escritura durante la confirmación para resolverlo.

### Intento de watchpoint de escritura

Se añadió soporte cliente para paquetes GDB `Z2/z2` y se probó en una sesión
limpia sobre `0x8C27CBA5`, `0x8C27CBF4` y `0x8C27CDEC`. El servidor de este
build devuelve una respuesta vacía y no arma ningún watchpoint de escritura;
la sesión se canceló antes de enviar inputs. El camino viable es localizar un
breakpoint de código en la rutina de confirmación (o ampliar el servidor/debug
agent para aceptar `Z2`), no insistir con el watchpoint remoto.

### Watchpoint de escritura habilitado — primer disparo

Se recompiló Flycast con hooks de escritura en el intérprete y el servidor ya
acepta `Z2/z2`. En una confirmación real del líder, el primer disparo ocurrió
en `PC=0x8C06B2A2`. El desensamblado de esa dirección es:

```asm
mov.b @(r0,r2),r3
or    r1,r3
mov.b r3,@(r0,r2)
```

El contexto fija `r0=0x50` y `r1=2`, por lo que la rutina hace
`byte[r2+0x50] |= 0x02`. Esto es la primera evidencia directa de un bit de
estado escrito al confirmar el líder, aunque todavía falta imprimir `r2` para
resolver la dirección absoluta y repetir con líder en slot 2 versus slot 3.
El probe fue actualizado para registrar `r2`, la dirección objetivo y el byte
observado en cada hit.

**Dirección resuelta:** `r2=0x8C27CD9C`, destino `0x8C27CDEC`, que es el
campo `+0x14` del bloque global P2 (`0x8C27CDD8`). El byte era `0x09` antes de
la escritura y la instrucción `|=0x02` lo convierte en `0x0B`. Esto explica
directamente el cambio `9 → 11` visto en las capturas y confirma que `+0x14`
es un campo de estado de selección. El probe ahora recoge hasta cuatro hits
para obtener también el bloque equivalente de P1.

La repetición instrumentada resolvió ambos lados: P2 dispara sobre
`0x8C27CDEC` (`r2=0x8C27CD9C`) y P1 sobre `0x8C27CBF4`
(`r2=0x8C27CBA4`). Ambos son `bloque_equipo + 0x14` y ambos ejecutan la
misma rutina `0x8C06B2A2`, que hace `|= 0x02`. El watch se disparó varias veces
por lado, señal de que el bit se mantiene/reaplica durante la transición.
Las capturas completas de esta validación quedaron en `/tmp/leader_*_1455*.bin`;
la tabla de jugadores seguía en cero al límite de espera, por lo que esa
captura es todavía transición y no debe usarse para inferir el líder.

El criterio de captura se endureció: el probe ahora espera simultáneamente que
`playerTablePtr` sea no nulo y que los dos jugadores activos (`+0xEC`) tengan
`actionID=0`. Esto evita guardar la intro (`256/258/261`) como si fuera combate
estable; la próxima ronda debe capturar después de `READY GO`.

**Criterio completo del líder (confirmado en RAM):** la misma rutina copia el
índice desde el registro de selección a `r2+0x01`: `0`, `1` o `2` representan
respectivamente los slots primero, segundo y tercero. Luego escribe
`r2+0x50 |= 0x02` para marcar la selección válida. P1 usa `r2=0x8C27CBA4`
(`0x8C27CBF4` como flag) y P2 `r2=0x8C27CD9C` (`0x8C27CDEC`). Las capturas
confirmaron `1` para líder en slot 2 y `2` para líder en slot 3 en ambos lados.
Esto prueba que existe un único índice de líder por equipo, no un booleano por
personaje; “todos líderes” no es un estado nativo, aunque se puede probar un
índice inválido (`0xFF`) para estudiar el fallback.

### Parche `0xFF` (sin líder) y límite in-game

Se escribió `0xFF` en ambos índices (`0x8C27CBA5`/`0x8C27CD9D`) y se limpió
`0x02` en los flags de validez antes de Order Select. El juego continuó usando
visualmente el mismo líder; por tanto, el índice inválido es rechazado o se
reemplaza por el valor previamente confirmado durante la transición. Esto no
demuestra que el campo sea falso: indica que el parche debe hacerse después de
la última rutina de copia, ya con el timer de combate activo.

La modificación in-game es viable, pero aún no está identificado el campo
equivalente en cada `player struct`. Los seis structs siguen mostrando
`+0x4B2` como marcador de lado (0/1), no liderazgo. El próximo experimento debe
pausar con el timer activo, parchear el índice de selección y/o los metadatos
de entrada, y comprobar una técnica exclusiva de líder; no basta con mirar el
sprite de la intro.

El consumidor del bit fue localizado con watchpoint de lectura en
`PC=0x8C06B22C`: carga `byte[r0+0x50]` y ejecuta `tst #2`. Con el bit activo
salta a la ruta de selección confirmada; con el bit limpio entra en la ruta que
lo vuelve a establecer. Por tanto `+0x50 bit 1` es estado de confirmación o
elegibilidad de la pantalla, no un flag individual de personaje. El índice
único del líder continúa en `+0x01`; no existe representación nativa de
“todos líderes”.

### Prueba automatizada 2026-08-26 — `DOWN + A` con confirmación visual

- El script corregido esperó 5 segundos y el usuario confirmó visualmente
  `Select Team Leader`, `timecount=5`.
- Se ejecutó una sola secuencia `DOWN + A` sobre P1 y se esperó 1 segundo.
- La lectura de `playerTablePtr` al final devolvió los 12 punteros en cero.
- No se considera un resultado negativo: el script cerraba justo después de
  capturar y no permitía inspeccionar la pantalla final. Se corrigió para
  permanecer pausado hasta un segundo ENTER del usuario.
La rutina consumidora fue localizada en `PC=0x8C06B3E6`: carga
`byte[r0+1]` (índice seleccionado) y lo copia a `byte[r3+1]` (registro de
transición). El probe puede ahora parchear `r3+1` en ese punto, evitando que el
valor normal sea restaurado. Esto habilita la prueba in-game de índice inválido
sin tocar la selección original.

**Resultado de la prueba `0xFF`:** al parchear `r3+1` durante la copia, un
slot del segundo jugador desapareció. Por tanto `r3+1` es el índice de
personaje/slot del registro de transición, no el índice de líder; `0xFF` lo
vuelve inválido y el constructor descarta ese jugador. No debe usarse para
simular “sin líder”. El bit de líder sigue siendo el `0x02` en `+0x50`, pero
hay que localizar su consumidor in-game antes de limpiarlo.
Se añadió `scripts/patch_team_leader_live.py` para pruebas durante el timer:
`none` fuerza `team.leader=0xFF`; `follow` copia periódicamente
`team.point` a `team.leader`, simulando que cualquier personaje activo es el
líder. La herramienta pausa brevemente para cada escritura y debe usarse sólo
con una instancia de Flycast.

### Prueba directa con `kofxi_3.state` (2026-08-26)

Se añadió `--load-only` a `scripts/leader_select_probe.py` para cargar un
savestate de pelea sin mandar controles de selección. El state 3 carga
correctamente y, tras un segundo de ejecución, `playerTable` contiene seis
descriptores válidos (`8c196d3c`, `8c197b40`, `8c198944`, `8c19978c`,
`8c19a590`, `8c19b394`). Sus campos de acción son no nulos, confirmando que
corresponde a una pelea activa.

No obstante, los bloques usados durante Leader Select (`0x8c27cba4` y
`0x8c27cd9c`) devuelven `leader=00, point=00` durante esta pelea. Por eso el
parche runtime anterior no tenía efecto: esas direcciones son estructuras de
selección, no los equipos runtime. El siguiente paso debe resolver el puntero
de equipo desde los descriptores o desde la rutina consumidora antes de probar
`none/follow`.

La prueba de flujo posterior refinó los parches: escribir `team.leader=FF`
puede ser sobrescrito por la actualización normal del estado antes de la
comparación. Para un modo “ningún líder” persistente, `--runtime-mode
none-hard` reemplaza los `BF` por `BRA` directos a las ramas no-líder. El modo
`all` elimina esos `BF` con NOP. Ambos parches son temporales (solo RAM de la
instancia) y deben validarse con una acción exclusiva de líder; los breakpoints
de flujo confirmaron la entrada repetida a la ruta forzada de `all`, mientras
que `none-hard` requiere aún confirmar el efecto visible en un LDM.

### Validación funcional tras tag (2026-08-26)

Se probó `kofxi_3.state` (Malin vs. Benimaru) con tres barras de super y dos
stocks de skill. En la ejecución normal, los LDM funcionaban para Malin
(`teamPosition=0`) pero no después de hacer tag a Kasumi/Eiji: la barra de
vida podía seguir verde, aunque `team.leader` permanecía en `0` y el criterio
`leader == teamPosition` dejaba de cumplirse.

Se repitió la prueba con el modo `follow`, que copia periódicamente
`team.point` a `team.leader`. Al hacer tag a Kasumi (`point=1`), el siguiente
ciclo registró `leader=1/point=1`, y los LDM pasaron a funcionar también con el
personaje taggeado. Se aumentó el intervalo de sondeo de 250 ms a 3 s para no
interrumpir la ventana de entrada del movimiento.

Esto confirma funcionalmente que el permiso de LDM depende del índice runtime
`team.leader`, no del color de la barra de vida. El parche `follow` es una
forma práctica de convertir el líder en “personaje activo” después de cada
tag; `none-hard` y `all` siguen siendo los modos extremos para forzar las
rutas respectivas.

### Criterio runtime confirmado (2026-08-26)

Un watchpoint de lectura sobre `team.leader` durante `kofxi_3.state` produjo
hits repetidos en `PC=0x8C0A675C`. El desensamblado muestra que la rutina calcula
la entrada del jugador y compara:

```
mov.b @(r0,r1),r2       ; lee team.leader
cmp/eq r1,r2            ; leader == teamPosition
bf ...                  ; si no coincide, camino normal
```

La misma decisión aparece en el segundo bloque (`0x8C0A6786`–`0x8C0A678A`).
Esto confirma que no existe un bit independiente por personaje: el flag
runtime es el resultado de igualdad entre el índice global `team.leader` y la
posición del personaje.

La prueba `--runtime-mode none` escribió `0xFF` en ambos `team.leader` durante
tres segundos sin eliminar jugadores ni invalidar la pelea, pero el juego
puede restaurar el valor en el siguiente ciclo. El modo `none-hard` fuerza la
ruta no-líder directamente y produce cero líderes de forma persistente. Se añadió `--runtime-mode all`, que reemplaza los dos
`BF` (`0x8C0A6764` y `0x8C0A678A`) por NOP mientras la instancia está viva,
forzando el camino de líder para todas las posiciones. Esta última prueba no
mostró crash ni pérdida de slots, pero requiere validación visual de un LDM o
Dream Cancel para considerarla funcionalmente confirmada.

La verificación por flujo se completó después: con `none-hard`, cuatro hits
consecutivos llegaron a `0x8C0A676E` (ruta no-líder); con `all`, cuatro hits
consecutivos llegaron a `0x8C0A6766` (ruta líder). Así queda probado el efecto
del parche sobre la decisión de la rutina, aunque todavía no se ha ejecutado
un LDM visualmente para comprobar sus consecuencias de gameplay.
