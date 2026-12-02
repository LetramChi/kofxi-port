# Entrada directa al combate (frente B): estado y primer intento (6-nov-2026)

## Estado mínimo reconstruido en `0x8C0CA038`

A partir del snapshot de entrada `entry-2349637688.ram/.cpu.bin`
(`artifacts/modes-perf/20261105-launch-entry-trace/`), la entrada natural de la
transición de combate ocurre con:

| Campo | Valor |
|---|---|
| Escena previa (`0x8C27CB64`) | `0x03010302` |
| Selector (`0x8C369956`) | `5` (confirmado) |
| Fase de orden (`0x8C18F1FE`) | `10` |
| Recurso (`0x8C217544`) | `0` |
| Equipos | P1 `0,1,2`; P2 `7,6,9` |
| Orden | `0,1,2` en ambos |
| Asignaciones | `0x80, 1, 2` (líder en el primer slot) |
| Salud de los puntos | `0` (aún sin inicializar) |

La función `0x8C0CA038` fija escena `0x0303` con `0950CC(771)`, instala el
callback `0CD9C4`, registra el descriptor `111C14` y encola la tarea `0CA0C8`.
No construye por sí sola el combate: asume equipos, orden y recursos ya
preparados.

## Primer intento de entrada directa

Se añadió un experimento opt-in (`KOFXI_DIRECT_ENTRY=<frame>`,
`recomp/devices/register_devices.cpp`):

1. Sesenta frames antes, escribe equipos/orden/líder y el selector `5`/fase `10`
   en RAM del guest.
2. En el frame indicado llama a `dream::gen::fn_8c0ca038(sys.ctx, sys.memory)`.

Resultado con `KOFXI_DIRECT_ENTRY=1200` (escena Arcade, sin audio):

```
direct entry: teams seeded at frame 1140
direct entry: calling 0x8C0CA038 at frame 1200
scene sequence: 0x0 → 0x7 → 0x70201 → 0x3030303 (frame 1201)
return code 138 (SIGBUS)
```

La escena **sí salta** a `0x03030303` (combate), pero el proceso aborta
inmediatamente después. La llamada se hizo desde un callback del scheduler,
dentro de la ejecución guest; la cadena de `0x8C0CA038` usa retornos no locales
y tareas que necesitan un marco de ejecución guest válido. No es un fallo de los
datos sembrados: es el contexto de invocación.

## Iteraciones (misma sesión)

| Intento | Resultado |
|---|---|
| 1. Llamar `0x8C0CA038` desde el scheduler | Escena salta a `0x03030303`, proceso **SIGBUS (138)** |
| 2. `run_guest` en vblank | Devuelve; el contexto queda corrupto y el guest muere en `0xFFFFFFFF` |
| 2b. `run_guest` + restaurar `Ctx` | Corre 2 400 frames más; escenas `0x02010303`/`0x03030308`; falla en `0x40800004` |
| 3. Encolar con `0x8C079B32(cb=0x8C0CA038, ctx=0x8C213C54)` | **Sin aborto (rc=0)**, pero se queda en `0x02010303` |

Evidencia: `artifacts/modes-perf/20261106-direct/run2.log` (SIGBUS),
`run5.log` (fault tras restaurar) y `run6.log` + `flow6.ndjson` (sin aborto,
escena estancada).

Comparación con la ruta guionada: la guionada entra en `0x03020303` con salud
112; la entrada directa se queda en `0x02010303` con salud 0. La diferencia no
es de equipos/orden (sembrados y verificables), sino de las tareas/barreras que
la selección deja preparadas antes de `0x8C0CA038`.

## Comparación de tareas (`KOFXI_TASK_TRACE`)

Traza de las listas de prioridad en `0x18F444`:

| Momento | Escena | Tareas |
|---|---|---|
| Guionada, frame 4980 (antes de entrar) | `0x03010302` | **16**, incluye `06A218`, `06ACF4`, `06B886`, `06D068`, `06D89C` |
| Guionada, frame 5040 (entrada natural) | `0x03020303` | **0** (consumidas al entrar) |
| Directa, frame 1140 (sembrado) | `0x070201` | 4 de carga: `0818B0`, `081954` |
| Directa, frame 1200 (transición encolada) | `0x070201` | 4 de carga |
| Directa, frame 1320 | `0x02010303` | 4 de carga |
| Directa, frame 1620 | `0x02010303` | **14** de escena: `0744E0`, `0745C8`, `0AFF80`, `0B07DA`, `0D1A12`… |
| Directa, frame 1740 | `0x02010303` | 12, estancada |

La transición encolada **sí se ejecuta**: cambia la escena y registra tareas de
escena. Pero el estado resultante no es el de la entrada natural: ésta llega a
`0x03020303` con las listas vacías, mientras la directa se queda en
`0x02010303` con tareas pendientes. La diferencia no son equipos/orden (idénticos
y verificados) sino la secuencia de carga/registro que la selección deja hecha.

Evidencia: `artifacts/modes-perf/20261106-taskcmp/natural/tasks.ndjson` y
`.../direct2/tasks.ndjson`.

### Barreras de recurso y tareas de carga

`KOFXI_TASK_TRACE` incluye ahora `resource` (`0x8C217544`) y los dos primeros
words del bloque de datos de cada tarea:

| Momento | Escena | `0x8C217544` | Tareas | Cargadores `0818B0/081954` |
|---|---|---:|---:|---|
| Guionada 4920–4980 | `0x03010302` | 0 | 16 | 0 |
| Guionada 5040 (entrada) | `0x03020303` | 0 | 0 | 0 |
| Directa 1140–1320 | `0x070201`/`0x02010303` | 0 | 4 | 4 |
| Directa 1620–2160 | `0x02010303` | 0 | 12–14 | 0 |

La barrera `0x8C217544` **no distingue las dos rutas**: vale 0 en la entrada
natural y en la directa. Los cargadores `0818B0/081954` sólo aparecen en la ruta
directa temprana y desaparecen al llegar a las tareas de escena.

Conclusión: el bloqueo no es esa bandera. La ruta natural **vacía sus 16 tareas
al entrar**; la directa conserva 12–14 tareas de escena pendientes en
`0x02010303`. Falta reproducir cómo la selección consume/retira esas tareas, no
esperar una bandera.

Evidencia: `artifacts/modes-perf/20261106-resourcecmp/{natural,direct}/tasks.ndjson`.

### Retirada de tareas frame a frame (4980–5060)

Traza densa (`KOFXI_TASK_TRACE_FRAMES=4980:5060`) de la ruta guionada:

```
4980 scene=0x03010302 n=16 callbacks 06A218 06ACF4 06B1E0 06B4A2 06B886 ...
4991 scene=0x03010302 n=0  (las 16 retiradas)
4992 scene=0x03020303 n=0
```

La retirada es **total y en bloque**, antes del cambio de escena: no hay una
barrera que espere; el gestor de escena vacía sus listas y sólo entonces pasa a
`0x03020303`. Evidencia:
`artifacts/modes-perf/20261106-taskwindow/natural/tasks.ndjson`.

Reproducir ese vaciado en la ruta directa (escribir 0 en las 16 cabezas de
`0x18F444` y luego encolar `0x8C0CA038` con `0x079B32`) **no desbloquea**:

```
1200 direct entry: run_guest/enqueue
1201 scene=0x02010303
4000 frames: sin combate, rc=0
```

La escena cambia, pero no a `0x03020303`. El sospechoso ya no es la retirada de
tareas: es si la llamada encolada a `0x8C0CA038` se ejecuta realmente y qué
espera el estado `0x02010303` antes de la pelea. Falta instrumentar la entrada a
`0x8C0CA038` en la ruta directa (el hook de `KOFXI_LAUNCH_TRACE` sólo existe con
el driver de versus activo) y comparar el estado de escena `0x02010303`.

### La llamada encolada sí se ejecuta

Con `KOFXI_ENTRY_TRACE` (hook propio, funciona en Arcade) y volcado de escena:

```
1201 target=0x8C0CA038 r4=0x8C213C54 r5=2 scene=0x00070201 selector=5
1201 target=0x8C079B32 ... (registro de tareas de la escena nueva)
1201 scene=0x02010303
```

- `0x079B32` **sí** registra y `0x8C0CA038` **sí** se ejecuta (mismo `r4/r5` que
  la entrada natural).
- La función escribe los bytes bajos `0x0303`, pero la palabra de escena queda
  en `0x02010303`; la natural es `0x03020303`.

La diferencia está en los bytes altos (etapa/modo), no en las tareas ni en el
callback. El intento directo no ha sembrado el estado de etapa que la selección
deja listo, así que la escena nueva carga pero no llega a pelea.

Volcados: `artifacts/modes-perf/20261106-entrytrace/dump/entry-8c0ca038.{ram,cpu.bin}`
y `scene-02010303.{ram,cpu.bin}`; traza en `entries.ndjson`.

### Diff de estado de escena

Comparación de `scene-target.ram` (natural, `0x03020303`) contra
`scene-02010303.ram` (directa):

| Dirección | Natural | Directa |
|---|---|---|
| `0x8C27CB5C` | `0x00000300` | 0 |
| `0x8C27CB64` | `0x03020303` | `0x02010303` |
| `0x8C27CB68` | `0x00000101` | 0 |
| `0x8C27CB6C` | `0x00000101` | 0 |
| `0x8C27CB84` | `0x0000129D` | `0x00000488` |
| `0x8C27CA7C` | `0x00520000` | 0 |
| `0x8C27CA88` | `0x00000300` | 0 |

Los bytes que difieren dentro de la palabra de escena son `0x8C27CB66`
(submodo: `02` vs `01`) y `0x8C27CB67` (etapa: `03` vs `02`).

Al sembrar esos bytes y los words de cabecera, la escena pasa a
`0x03020201` antes de la llamada (frame 1141), pero al ejecutarse
`0x8C0CA038` vuelve a `0x02010303` (frame 1201). Es decir: **la transición los
reescribe** desde otra fuente; no basta sembrarlos antes.

Evidencia: `artifacts/modes-perf/20261106-scenediff/natural/dump/scene-target.ram`
y `artifacts/modes-perf/20261106-direct/{flow8,flow9}.ndjson`.

### El byte que faltaba: la escena anterior

`DREAM_WATCH_WRITE=0x0C27CB66:2` muestra quién escribe la palabra:

| Ruta | Frame | PC | Valor |
|---|---|---:|---|
| Natural | 667 | `0x8C066930` | `0x0201` |
| Natural | 2994 | `0x8C066A1A` | `0x0300` |
| Natural | 3509 | `0x8C069A08` | `0x0301` |
| Natural | 4992 | `0x8C0CA042` | **`0x0302`** |
| Directa | 1201 | `0x8C0CA042` | `0x0201` |

`0x8C0950CC` **copia la escena anterior** (mitad baja de `0x8C27CB64`) a
`0x8C27CB66` y escribe la nueva. La ruta natural llega a `0x03020303` porque
venía de `0x0302`; la directa venía de `0x0201`.

Fijar la escena actual a `0x0302` antes de encolar produce exactamente el mismo
word que la ruta natural:

```
1201 scene=0x03020303
1800 clock=99  p1 health=112  p2 health=1
2280 clock=95  p1 health=112  p2 health=1
```

Evidencia: `artifacts/modes-perf/20261106-watch/` y
`20261106-direct/{flow10.ndjson,fight/}`.

### Lo que aún falta: recursos y oponente

La escena y el reloj ya son correctos, pero el combate no está completo:

- P2 se queda con **salud 1** (la natural: 112).
- La captura muestra HUD vacío y un luchador como silueta amarilla; la etapa
  cambia entre corridas (nieve/iglesia), señal de estado de etapa sin inicializar.
- Esperar 600 frames en `0x0302` antes de la transición **no** carga los
  recursos: la carga la dispara la selección, no la palabra de escena.

Siguiente objetivo de B: identificar las tareas/estado que cargan HUD,
personajes y oponente de etapa (P2) y sembrarlos o ejecutarlos antes de
`0x8C0CA038`. La parte de escena/reloj queda resuelta.

### Qué falta exactamente (diff en escena 0x0302)

Volcado de la escena `0x0302` en ambas rutas
(`KOFXI_SCENE_DUMP_VALUE=0x0302`, máscara `0xFFFF`) y diff de RAM:

| Región | Palabras distintas | Ejemplos |
|---|---:|---|
| Cabecera de escena `0x8C27CB40` | 3 | `CB84` `0x0D01` vs `0x129D` |
| Bloques de equipo | 26 | campos de color/slot `0xFFFFFF00` vs `0xFFFFFFFF` |
| Área de recursos `0x8C217000` | **159** | `0x8C21768C` = `0x8CD30640` (natural) vs **0** (directa) |
| Área de etapa `0x8C365000` | 7 | `0x8C369660` `0x00010001` vs `0x00030003`; `0x8C36968C` `0x1600` vs `0x2300` |

La directa **salta los cargadores**: hay 159 palabras de la tabla de recursos sin
poblar y los campos de etapa/oponente son otros. Por eso P2 queda a salud 1, el
HUD no aparece y la etapa cambia entre corridas. Sembrar esos punteros a mano no
es viable (son recursos cargados, no constantes).

Conclusión: la entrada directa necesita **recorrer la secuencia de escenas**
`0x0300 → 0x0301 → 0x0302` (VS/carga) para que el juego ejecute sus cargadores,
en vez de saltar directamente a `0x0302`. La parte de escena/reloj ya está
resuelta; la siguiente iteración es reproducir esa progresión con
`0x8C0950CC` y dejar correr sus tareas antes de `0x8C0CA038`.

Evidencia: `artifacts/modes-perf/20261106-recdiff/{natural,direct}/dump/scene-target.ram`.

### Cargador de recursos y conflicto con la secuencia

`DREAM_WATCH_WRITE=0x0C21768C:16` identifica al cargador: en el frame 699,
`0x8C081EBC` escribe los punteros de la tabla de recursos
(`0x8CD30640`, `0x8CF59640`…). Ese frame es la **entrada en selección** tras
moneda/start.

Resultados al combinar ambos pasos:

| Variante | Recursos distintos | Escena final | Reloj / salud |
|---|---:|---|---|
| Sin moneda/start | 159 palabras | `0x03020303` | 99→81, P1 112, **P2 1** |
| Con moneda/start + escenas sembradas | **20 palabras** | `0x03020303` | **0**, P1 0, P2 1 |

Entrar en selección carga casi todos los recursos, pero la secuencia de escenas
cambia (`0x03000300` en vez de `0x02010300`) y el combate queda sin reloj ni
salud. Las dos piezas no se pueden sembrar por separado: la carga y la progresión
las encadena el grafo de tareas de la selección.

Conclusión para la siguiente iteración: **conducir la selección de forma normal**
(como la ruta guionada) y limitar la entrada directa a interceptar el último
paso, o reproducir su tarea de carga completa. Sembrar escenas por separado no
es suficiente.

Evidencia: `artifacts/modes-perf/20261106-watch/resource/run.log`,
`20261106-direct/select{,2}/{dump,flow.ndjson}`.

### Interceptar solo la transición final (selección normal)

Con el driver de versus haciendo la selección normal y encolando `0x8C0CA038`
antes del cambio natural:

```
4500 direct entry: enqueue
4501 scene=0x03020303
5580 clock=0 p1 health=0 p2 health=1
```

La escena llega, pero **no es jugable**: reloj 0 y salud 0/1. La transición
natural ocurre en 4992 y sí termina en combate con salud 112; adelantarla rompe
la inicialización porque la selección todavía no ha terminado su carga.

Conclusión: la transición no se puede adelantar ni sustituir sin reproducir
antes `0x8C081EBC` y el grafo de tareas que carga recursos/oponente. B, tal como
está planteado («sin pasar por la selección»), queda **bloqueado en la
reconstrucción del cargador**, no en la escena ni en el callback.

### Intento de registrar el cargador `0x8C081CE0`

El cargador que puebla la tabla se registra con
`0x8C079918(r4=0x8C081CE0, r5=0x8C111004, r6=9, r7=4, pila=0)`. Se reprodujo ese
registro desde vblank con `run_guest` antes de las escenas:

```
1100 loader registrado
1200/1500/1800 escenas 0300/0301/0302
2400 enqueue 0x8C0CA038
```

Resultado: **39 palabras** de recursos distintas (peor que las 20 con
moneda/start), reloj 0 y salud 0/1. Registrar el cargador aislado no basta:
depende del estado de selección/etapa que no está reconstruido.

B queda bloqueado en reproducir el cargador **con su estado de entrada**, no en
la llamada.

### Estado justo antes del cargador (RAM comparada)

Volcado por frame: natural en 698 y directo en 1105
(`KOFXI_FRAME_DUMP_VALUE/_DIR`):

| Campo | Natural 698 | Directo 1105 |
|---|---|---|
| Escena | `0x02010300` (selección) | `0x00070201` (título) |
| Selector | 5 | 0 |
| P1 human | 1 | 0 |
| P2 human | 0 | 0 |
| Tabla de recursos | 0 palabras distintas | 19 palabras distintas (tareas) |

El cargador natural se ejecuta **dentro de la escena de selección**; el directo
lo registraba desde el título. Se reordenó a `0300 → cargador → 0301 → 0302` y
se ajustó `human` (P1 1, P2 0). Resultado: **39 palabras** de recursos
distintas, reloj 0 y P2 a 1. El orden era necesario pero no suficiente: el
cargador depende además del grafo de tareas/estado que crea la selección al
entrar, no solo de la escena y la bandera.

B sigue bloqueado en reproducir ese grafo. No se intenta sembrar más variables a
ciegas.

### El cargador se ejecuta, pero con otros argumentos

Con `KOFXI_DIRECT_LOADER=1` y `KOFXI_ENTRY_TRACE`:

| Ruta | Frame | r4 | r5 |
|---|---:|---|---|
| Natural | 670/699 | `0x8C18F444` | `0x8C213C54` / `0x8C00EF07` (pila) |
| Directa | 1301+ | **`0x8C18F460`** | **`0x43B40000` (360.0)** |

- El cargador **sí se ejecuta** (10 entradas registradas), así que el registro con
  `0x079918` funciona.
- Pero recibe otro bloque de datos: `r4` está desplazado `+0x1C` y `r5` es un
  float `360.0` en vez de un puntero de pila.

Eso explica las 39 palabras distintas y el reloj 0: el cargador corre con el
contexto equivocado. Reproducir el grafo de la selección significa crear el
bloque de tarea que produce esos argumentos, no solo registrar el callback.

B queda bloqueado aquí con evidencia de argumentos, no solo de síntomas.

### Corrección: `0x8C081CE0` es la entrada de escena, no una tarea

El intento anterior lo registró con `0x8C079918` como si fuera un callback de
tarea; por eso recibía `r4=0x8C18F460` y `r5=360.0`. Al desensamblar la función
se ve que **no es un cargador de tarea**: es la entrada de escena. Copia
constantes, recibe `r4 = base de listas de tareas` y `r5 = contexto de escena`, y
más adelante (en `0x8C081EBC`) rellena tablas de recursos.

La ruta natural la llama así:

| Frame | `r4` | `r5` |
|---:|---|---|
| 670 | `0x8C18F444` (base de listas) | `0x8C213C54` (contexto de escena) |
| 699 | `0x8C18F444` | puntero de pila |

Invocándola **como entrada de escena** (no registrándola) antes de la progresión
`0300 → 0301 → 0302`:

```
1000 scene entry 0x02010300 (r4=0x8C18F444, r5=0x8C213C54)
1200/1500/1800 escenas 0300/0301/0302
2400 enqueue 0x8C0CA038
2401 scene=0x03020303
4080 clock=88  p1=112  p2=1
```

Por primera vez la escena de combate **tiene reloj corriendo** (99→88), P1 con
salud 112 y P2 a 1, y se ven escenario y luchadores. Esos valores coinciden con
la ruta natural de Arcade medida en el mismo punto (reloj 99, P1 112, P2 1).

Límite: la captura (`artifacts/modes-perf/20261106-direct/sceneentry/frame.png`)
muestra cámara abierta y **CHALLENGER** en ambos lados, es decir, un combate en
estado de demo/challenger, no una partida de jugador verificada. Añadir
moneda/START antes de la siembra devuelve reloj 0 y P1 0
(`sceneentry6/flow.ndjson`). La tabla `0x8C21768C` sigue sin poblarse en el
volcado de `0x0302`, aunque el combate renderiza.

### Estado de jugador: `human` por lado

Comparando los structs de equipo en pleno combate (natural Arcade en 7000 frente
a directa en 3000):

| Campo | Natural | Directa (antes) |
|---|---|---|
| P1 `human` (`team+0x5A`) | 1 | 1 |
| P2 `human` | **2** | **1** |
| P1 `chars` | 0,1,2 | 0,1,2 |
| P2 `chars` | 3,4,5 | 7,6,9 |

Sembrar `human = lado + 1` (P1=1, P2=2) **antes** de la entrada de escena cambia
el resultado: la cámara pasa a primer plano y P1 recibe daño (112→57), señal de
que el oponente actúa. Con `human=1` en ambos lados el combate quedaba en demo
con cámara abierta.

Configuración que hoy da el mejor resultado:

```
KOFXI_DIRECT_ENTRY=2400 KOFXI_DIRECT_SCENE_ENTRY=1
  frame  800  siembra equipos/orden/selector=5/human (P1=1, P2=2)
  frame 1000  entrada de escena 0x8C081CE0 (r4=0x8C18F444, r5=0x8C213C54)
  frame 1200/1500/1800  escenas 0300/0301/0302
  frame 2400  0x8C0CA038
  frame 2401  scene=0x03020303
  reloj 99→88, P1 112→57, P2 1, cámara cercana
```

Captura: `artifacts/modes-perf/20261106-direct/best/frame.png`.

### Lo que sigue faltando

- **P1 sale verde**: la tabla de recursos/paletas `0x8C21768C` sigue a cero en el
  combate directo (176 palabras no nulas frente a 297 de la ruta natural), así
  que el personaje usa una paleta por defecto.
- El HUD superior sigue en **CHALLENGER** en ambos lados.
- Moneda/START antes de la siembra vuelve a reloj 0 y P1 0.
- Una **segunda llamada** a la entrada de escena con `r5=0x8C00EF07`
  (`KOFXI_DIRECT_SCENE_ENTRY=2`) sí rellena la tabla
  (`0x8C21768C = 0x8C86BAE0`, 203 palabras) pero **rompe el render** (pantalla
  blanca). Se conserva como variante diagnosticada, no usable.

### Segunda llamada con marco de pila propio

Se probó la hipótesis de que la corrupción viniera de pasar `r5=0x8C00EF07`
(dirección de la pila viva). En `KOFXI_DIRECT_SCENE_ENTRY=2` la segunda llamada
reserva ahora 256 bytes en `r15` y pasa `r5 = r15 + 8`:

| Variante | `0x8C21768C` | Palabras no nulas | Render |
|---|---|---:|---|
| Una llamada (`=1`) | 0 | 176 | Correcto (P1 verde) |
| Segunda con `r5=0x8C00EF07` | `0x8C86BAE0` | 203 | Roto (blanco) |
| Segunda con marco propio | `0x8C86BAE0` | 203 | Roto (blanco) |

La tabla se rellena igual con el marco válido, pero el render sigue roto. Por
tanto **el puntero no era la causa**: la segunda llamada en sí vuelve a ejecutar
la inicialización de escena en un momento en que el juego ya avanzó, y deja el
render en un estado incompleto. La variante queda como diagnóstico, no usable.

### El verde no es la tabla `0x8C21768C`: es la paleta

Se instrumentó un observador de lecturas (`KOFXI_READ_WATCH`) sobre
`0x8C21768C..0x8C217700` y `0x8C27CC80..0x8C27CD00` durante el combate directo.
Resultado: **cero lecturas de la tabla de recursos**; las 26 lecturas detectadas
son de salud (`0x8C27CCA8/0xCCAA`, valor 112) desde PCs `0x8C076F24..0x8C07731A`.
Sembrar esa tabla no puede cambiar el color del personaje.

La paleta vive en la RAM del PVR (`0xA05F9000`, 1024 entradas). Volcados
(`KOFXI_PALETTE_DUMP_*`):

| Frame | Entradas no nulas | Verdes | Rojas |
|---:|---:|---:|---:|
| 2450 | 272 | 60 | 0 |
| 2600 | 272 | 60 | 0 |
| 3000 | 528 | 90 | 0 |
| 3900 | 529 | 90 | 0 |
| natural 7000 | 800 | 227 | varias |

La ruta directa sube un conjunto de paletas **menor** que la natural y nunca la
roja de Ash. No hay ningún índice donde la natural sea roja y la directa verde:
no es un color cambiado, es un conjunto de paletas distinto/incompleto.

Prueba causal: cargar la paleta natural en el frame 2450
(`KOFXI_PALETTE_LOAD`) hace que los luchadores salgan rojos/marrones durante el
intro (`paletteload/frame.png`), pero el juego **vuelve a subir su propia
paleta** y en el frame 3900 P1 está verde otra vez. Es decir: el mecanismo es la
subida de paleta; el fallo es qué paleta sube el juego, no que falte la subida.

### Quién sube la paleta: la tarea por frame `0x8C18FC44`

Watch de escrituras MMIO a `0xA05F9000..0xA05F9800` con PC
(`KOFXI_MMIO_WRITE_WATCH`, parche `0065-mmio-write-watch`):

| PC | Escrituras natural | Escrituras directa |
|---|---:|---:|
| `0x8C0125A2` | 1 988 | 196 |
| `0x8C0125CC` | 69 206 | 700 |
| `0x8C081FD0` | **161** | **0** |
| `0x8C0CFF7C` | 98 902 | 18 897 |

`0x8C081FD0` está dentro de `fn_8c081ce0` y es quien dispara la subida de
paleta; en la ruta directa **no se ejecuta nunca**.

La traza de entradas con `pr` explica por qué: en la ruta natural
`0x8C081CE0` se llama **cada frame** (710, 739–748…) con
`r4 = 0x8C18FC44` y `pr = 0x8C079BD6`. El dispatcher `0x8C079B80` hace
`r3 = nodo+8; r4 = nodo; jsr @r3`; es decir, **el callback recibe el nodo de
tarea**, no la base de listas. Nuestras llamadas sintéticas pasaban
`r4 = 0x8C18F444` (base de listas), así que ejecutaban otra rama.

Nodo natural en `0x8C18FC44` frente al mismo nodo en la directa:

| Offset | Natural | Directa |
|---|---|---|
| `+0x04` | 9 (prioridad) | 0 |
| `+0x08` | `0x8C081CE0` (callback) | `0x8C0818B0` |
| `+0x10` | `0x8C193450` | `0x8C193450` |

La directa tiene registrada **otra tarea** en ese nodo; la tarea de escena que
sube paletas no existe. Ese es el eslabón que falta: reproducir el registro de
la tarea por frame con callback `0x8C081CE0` y su bloque de datos, no llamar a
la función desde el host.

### Tarea sintética: la paleta se sube, pero el estado se rompe

Se preparó un nodo en `0x8C18F460` (`+0x04=9`, `+0x08=0x8C081CE0`,
`+0x10=0x8C18F4A0`) y se llamó a `0x8C081CE0` con `r4=nodo` como hace el
dispatcher (`KOFXI_DIRECT_TASK`).

| Ventana | `0x8C081FD0` | Escena | Reloj/salud |
|---|---:|---|---|
| Combate (2400–2700) | **272** | `0x03020303` | **0 / 0** (pantalla negra, CREDITS 3) |
| Selección (1000–1200) | 185 | se queda en `0x03010302` | — |

- La subida de paleta **sí se ejecuta** cuando se pasa el nodo correcto: 272
  escrituras en `0xA05F9200…`, antes 0.
- Pero con un nodo/bloque de datos sintético la tarea **reinicia la ronda**
  (reloj 0, P1 0) o impide la transición a `0x03020303`.
- El bloque `+0x10` que usa la tarea es el estado de escena que crea la
  selección; sin él, la tarea reinicaliza en cada tick.

Conclusión: el mecanismo de paleta está identificado y se puede disparar, pero
para que el combate siga vivo hace falta el **bloque de datos real** de la tarea
(estado de selección/escena), no un nodo vacío. Es el mismo requisito que el
resto de B: reproducir el grafo de tareas de la selección.

### Registro por el scheduler (`0x079918`) con bloque de datos

Se registró la tarea por el mecanismo del juego
(`KOFXI_DIRECT_TASK_REG`), pasando el bloque de datos como argumento de pila
(queda en `nodo+0x10`, como en la ruta natural):

```
1050 scene task registered
1110 task lists cleared (la escena forzada no cambia tareas como la natural)
```

| Medición | Valor |
|---|---|
| Escrituras `0x8C081FD0` | **3** durante la selección |
| Escena final | `0x03020303` |
| Reloj / P1 | **0 / 0** |

La tarea se ejecuta, pero sólo entra en una rama mínima de la subida de paleta
(3 entradas) y la ronda sigue reiniciándose. Conduciéndola desde el host en el
combate se consiguen 272 escrituras, pero también con reloj 0.

El bloque `0x8C193450` es **memoria scratch compartida**: en el frame 737 tiene
`+0x08=0x807FC` y casi todo ceros; en el 743 ya contiene otra cadena
(`"HowToPlay_S_Move.md"`) de otra tarea. No es un bloque privado de la tarea, así
que copiarlo no basta: la subida completa depende del estado de escena/tareas de
la selección.

### Sin pasos forzados: render correcto pero tabla vacía

`KOFXI_DIRECT_NO_STEPS=1` deja correr la escena `0x02010300` sin forzar
`0300/0301/0302` y fija la escena previa a `0x0302` antes de la transición.

| Variante | Tabla `0x21768C` | Reloj / P1 | Render |
|---|---|---|---|
| Una entrada (modo 1) | **vacía** (0) | 99 / 112 | **correcto** (escenario, luchadores, HUD) |
| Doble entrada (modo 3) | **llena** (203, `0x8C86BAE0`) | 99→87 / 112→49 | **blanco** |
| Siembra 4 KiB desde natural @900 | llena | — | **fault** (`0xd31781f3`) |
| Siembra 0x40 de tabla @2390 | llena | 99→88 / 112→23 | correcto pero **P1 verde** |

- La doble entrada **liena la tabla y arranca el reloj**, pero rompe el render.
- La siembra de la región de 4 KiB pisa datos de tareas vivos (fault en el
  dispatcher).
- La siembra de solo las 36 palabras de la tabla no falla, pero **P1 sigue
  verde**: los punteros del volcado natural no reproducen la paleta en la ruta
  directa (apuntan a datos que allí son otros).

Conclusión: la tabla es necesaria pero **no suficiente**; la paleta depende del
estado de escena que crea la selección, y reejecutar la entrada de escena rompe
el estado de TA/render. Falta aislar el cargador de paleta sin reejecutar la
entrada completa, o reproducir el grafo de tareas de la selección.

### El constructor de selección `0x8C0668E4`

La transición del título a la selección no la hace el callback por frame: la
hace `fn_8c0668e4`, que resetea la escena, escribe la escena `0x0300` con
`0x8C0950CC` y **encola el callback `0x8C066974`**. Invocándola desde la ruta
directa (en vez de fijar la escena a mano) la selección corre de verdad.

Corrida con constructor en 1000 y transición en 6000 (sin forzar escenas):

| Medición | Valor |
|---|---|
| Secuencia | `0x02010300 → 0x3000002 → 0x20004 → 0x40100 → 0x40302 → 0x03020303` |
| Reloj | 99→90 |
| P1 | 112→58 (recibe daño) |
| **Color de P1** | **rojo (Ash correcto)**, no verde |
| Tabla `0x21768C` | **0** (sigue vacía) |
| `0x8C081FD0` | 0 escrituras |

Captura: `artifacts/modes-perf/20261106-direct/select3/frame.png`.

Hallazgo: el verde **no era la tabla**. Al dejar correr la selección real, el
juego sube la paleta correcta aunque `0x21768C` siga a cero. Lo que faltaba era
el constructor/grafo de la selección, no el relleno de la tabla.

Límites: quedan rectángulos blancos de UI (texturas de HUD sin cargar), el HUD
sigue en CHALLENGER y la tabla de recursos vacía. La secuencia de escenas no es
idéntica a la natural (la selección avanza por otra ruta), así que aún no es una
partida de jugador verificada.

### Modo de jugador: la cabecera `0x8C27CB5C`

Comparando cabeceras en combate, la natural tiene `0x8C27CB5C = 0x100` y la ruta
del constructor `0x300`. Sembrando esa palabra (y `0xCB68/0xCB6C = 1`,
`0xCB84 = 0x1A0E`) cien frames después de la transición:

| Antes | Después |
|---|---|
| HUD con **CHALLENGER** | **SCORE 00000000**, **STAGE 01**, **PRESS START** |
| P1 rojo | P1 rojo |
| Rectángulos blancos | Rectángulos blancos (igual) |

Es decir: `0x8C27CB5C` es el **modo de juego** (demo/challenger frente a partida
Arcade). Sembrarlo convierte el combate en una partida con HUD de Arcade y
marcador, sin pasar por los inputs de selección.

Límite: los rectángulos blancos siguen; son texturas de HUD/UI que no se cargan
en esta ruta. La partida no se ha validado como jugable con entrada de jugador
(movimiento/golpes) ni con el HUD completo.

### La tabla no alimenta el HUD

Sembrar la tabla de recursos (`0x21768C`, 36 palabras del volcado natural) junto
con el modo de partida:

```
resource seed: 64 bytes at frame 6100
mode seed at frame 6100
```

El resultado es idéntico al modo solo: SCORE/STAGE 01, P1 rojo y **los mismos
rectángulos blancos**. Por tanto las texturas de HUD/UI **no** salen de esa
tabla. Quedan por localizar; el candidato es la carga de recursos de la escena
de selección (subidas a VRAM) que esta ruta no ejecuta.

### Los rectángulos blancos no son VRAM que falte

Se capturaron las subidas de VRAM de la ruta natural completa
(`KOFXI_UPLOAD_DUMP`, 7 600 frames) y se reaplicaron en la ruta del constructor
en el arranque del combate, primero solo con la ventana del combate y después
con **todas** las subidas:

```
preload: 11092 records, 3967904 bytes, 18.23 ms  (ventana 6001..8001)
preload: 11400 records, 5094304 bytes,  4.33 ms  (todas, from 0)
```

En ambos casos la captura es **idéntica**: los rectángulos blancos del HUD
siguen. Por tanto no son bytes de VRAM que falten; el blanco es un problema de
**paleta/estado del HUD**, coherente con que la subida de paleta `0x8C081FD0`
nunca se ejecuta en esta ruta.

### Tampoco es la paleta: los rectángulos persisten

Se cargó la paleta natural completa (`palette-7000.bin`) tras sembrar el modo en
la ruta del constructor:

```
palette load: .../palette-7000.bin at frame 6100
mode seed at frame 6100
```

El fondo cambia de tono, pero **los rectángulos blancos siguen**. Descartadas ya
las subidas de VRAM y la paleta, el blanco es un elemento de HUD cuyo *contenido*
o *textura* no se genera en esta ruta (probablemente el panel de instrucciones o
la barra de salud del modo que la selección prepara). No se ha localizado aún.

### El HUD blanco es una textura que falla, no bytes ausentes

Estadísticas del renderer en la misma ventana:

| Ruta | Texturas decodificadas | **Fallidas** | Cambios de paleta |
|---|---:|---:|---:|
| Natural (Arcade) | 9 244 | **0** | 12 |
| Constructor + modo | 69 637 | **1** | 84 |

El renderer liga un **fallback blanco 1×1** cuando una textura no se puede
decodificar. Esa única textura fallida es la candidata directa a los rectángulos
blancos del HUD. La ruta directa además re-decodifica 7,5× más por el churn de
paleta (84 cambios frente a 12).

Siguiente paso concreto: registrar la clave `(tcw, tsp)` y la dirección de la
textura que falla (y por qué: dirección fuera de VRAM, formato inválido o
paleta), cargarla y comprobar que desaparecen los rectángulos.

### La textura que falla, identificada

Con `KOFXI_TEXTURE_TRACE` en la ruta del constructor (811 163 peticiones) hay
**una sola** que falla:

```
render 5977  tcw=0xFFFFFFFF  tsp=0x949004FF  1024x1024
address=0x0FFFFF8 (fuera de VRAM, 8 MiB)  format=7  vq=1  mip=1  total=0.0008 ms
```

Es un **sentinel**: `tcw=0xFFFFFFFF` y una dirección fuera de VRAM. La ruta
natural no lo pide (0 fallos).

Matiz importante: el renderer **ya** dibuja sin textura cuando la decodificación
falla (`push.mode = 0` y no muestrea el fallback), así que el rectángulo blanco
no es el fallback 1×1 muestreado, sino el **color base blanco** de ese polígono.
Para quitarlo hay que identificar el polígono que usa el sentinel y decidir si
debe saltarse o dibujarse con otro color, no basta con "cargar la textura"
(la dirección no existe).

### Por qué aparece el sentinel

La petición `tcw=0xFFFFFFFF` no es un fallo del renderer: es el **marcador de
«textura no cargada»** que usa el juego cuando el recurso de HUD no está
disponible. En la ruta natural los mismos polígonos llevan una `tcw` válida
porque la selección cargó ese recurso; en la del constructor el recurso falta y
el juego pide el sentinel. El renderer dibuja entonces el polígono sin textura y
con su color base (blanco), de ahí los rectángulos.

Conclusión: la causa raíz vuelve a ser la **carga de recursos de la selección**,
no el renderer ni la paleta. El siguiente paso es ejecutar esa carga (no la
entrada de escena completa) o sembrar los recursos de HUD antes de la
transición.

### Sembrar el modo antes de la transición

`KOFXI_MODE_SEED_EARLY=1` escribe la cabecera de modo en `at-10` (antes de la
transición) en vez de `at+100`:

```
mode seed at frame 5990
```

Cambia el escenario y la cámara (vuelve el escenario de nieve, P1 rojo en primer
plano), pero **los rectángulos blancos siguen**. La carga de recursos de HUD no
depende del modo en el momento de la transición.

### Destinos de VRAM que faltan en la ruta del constructor

Capturando las subidas de ambas rutas (`KOFXI_UPLOAD_DUMP`, 7 600 frames) y
comparando los destinos únicos alineados a 32 bytes:

| Ruta | Destinos únicos |
|---|---:|
| Natural | 2 063 |
| Constructor + selección + modo | 2 250 |
| **Solo en la natural** | **1 623** |

Casi todos los destinos que faltan están en **`0x6C0000..0x7A0000`** (~1,4 MB),
con ~120 destinos por página de 64 KiB. Es el rango candidato de los recursos de
HUD/UI que la ruta natural carga y la del constructor no. Que el renderer pida
`tcw=0xFFFFFFFF` para esos polígonos encaja con que ese rango no se haya
poblado.

## Qué falta para una entrada directa segura

1. Invocar la transición desde un punto con contexto guest (por ejemplo,
   `run_guest` con entrada `0x8C0CA038` en el borde de vblank), no desde el
   scheduler.
2. Comprobar las barreras de recurso: el snapshot tiene `0x8C217544 = 0`; si la
   escena de combate espera recursos cargados por la selección, la entrada
   temprana los echará en falta (la captura muestra salud 0 y aún sin combate).
3. Comparar estado (escena, equipos, orden, salud, contadores y tareas) contra
   la ruta guionada en el frame equivalente.
4. Repetir sin sembrar salud y sin intervenciones para separar “entrada
   preparada” de “partida natural”.

## Límites

- El sembrado de equipos/orden es una **intervención de producto**, no
  gameplay natural ni fixture de R01.
- El intento actual **no es usable**: aborta. Queda detrás de una variable de
  entorno y no afecta al arranque normal.
- No se ha probado todavía el borde de vblank ni la variante con selección
  previa (equipos ya cargados).

## Receta

```sh
KOFXI_DIRECT_ENTRY=1200 \
KOFXI_ARCADE_FLOW_TRACE=<dir>/flow.ndjson KOFXI_SAVE_DIR=<dir>/save \
build/recomp-vk/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --no-audio --rtc-seed 1 --mode arcade --max-frames 4000 \
  --flash <flash> --settings <settings>
```

Artefactos: `artifacts/modes-perf/20261106-direct/run2.log` y `flow2.ndjson`.
