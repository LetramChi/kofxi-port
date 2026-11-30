# Lote de input: frontera de ventana medida (11 octubre 2026)

## Diseno

`recomp/scenarios/f4-input-window-ash-oswald.toml`: el **jugador 2 no actua** (control neutral), y el
jugador 1 hace ocho pruebas separadas **80 frames** para que cada una empiece desde reposo. En cada
prueba pulsa `a` durante tres frames y `b` durante tres frames a un hueco creciente. Sin esa
separacion, a partir de la segunda prueba el jugador arranca en un estado no neutral y la prueba no
mide la frontera (fue el primer defecto del guion, corregido).

La lectura sale de la **serie de accion por frame** de los muestreos de versus (no de los eventos por
PC de store, que no son comparables cuando ejecuta un cuerpo C).

## Resultado

| hueco (frames) | inicio | pulsacion inicial | segunda pulsacion |
|---|---|---|---|
| 2 | reposo (id 0) | accion 89 | **rechazada** (sin accion nueva en el tramo) |
| 4 | reposo | accion 89 | **rechazada** |
| 6 | reposo | accion 89 | **rechazada** |
| 8 | reposo | accion 89 | **rechazada** |
| 12 | reposo | accion 89 | accion 95, **6 frames** despues de la pulsacion (buffer) |
| 16 | reposo | accion 89 | accion 95, **3 frames** despues (buffer) |
| 24 | reposo | accion 89 | accion 95, **3 frames** despues (buffer) |
| 32 | reposo | accion 89 | accion 95, **3 frames** despues (buffer) |

- Ocho de ocho pruebas empiezan en reposo y la pulsacion inicial produce accion: el ataque que inicia
  la prueba **esta demostrado**, no supuesto.
- La **frontera** queda entre el hueco 8 (rechazada) y el 12 (aceptada y en buffer), con un retardo de
  buffer de 3-6 frames.
- Las dos corridas (arranque por defecto y `KOFXI_C_FUNCS=none`) dan **series de accion identicas**,
  que es la evidencia pedida: las mismas pulsaciones se aceptan y se rechazan en el mismo momento
  logico.

## Limites declarados

- Un solo par de botones (`a` seguido de `b`) y un solo par de personajes; no es la matriz completa de
  ventanas ni de comandos.
- **Prioridades**: esta celda no mide que boton gana cuando se pulsan dos a la vez. La celda de
  prioridades (`f4-input-priority-ash-oswald`) es una regresion muestreada y su declaracion dice que
  no establece esa condicion: en esa ruta el jugador 1 esta bajo presion del rival y sus pulsaciones
  no parten de reposo. Falta un experimento con pulsaciones simultaneas desde reposo y controles
  aislados de cada boton.
- Los eventos por PC de store siguen siendo observaciones no verificadas.

## Corrección: es una ventana de rechazo, no un buffer

La lectura inicial ("en buffer, 3-6 frames después") no distinguía buffer de **latencia normal**, y la
revisión tenía razón: en la corrida anterior la latencia de una pulsación aceptada ya era de 3 frames.
Se añadieron **controles aislados** en `recomp/scenarios/f4-input-window-controls-ash-oswald.toml`
(jugador 2 sin acciones):

| prueba | pulsación | serie de acción observada |
|---|---|---|
| solo A | frame 20 | reposo hasta 22, **89 desde 23** (latencia 3), 89 hasta 36, reposo en 37 → la acción 89 dura 14 |
| solo B | frame 100 | reposo hasta 102, **95 desde 103** (latencia 3), sigue más allá de 119 |
| A y B, hueco 8 | A 180, B 188 | 89 de 183 a 196 y después **reposo**: la pulsación cae **dentro** de 89 y se **rechaza** (no aparece 95 ni tarde) |
| A y B, hueco 16 | A 260, B 276 | 89 hasta 276 y **95 desde 279** = pulsación + 3: aceptación **directa**, no buffer |
| A y B, hueco 32 | A 340, B 372 | 89 hasta 356, reposo, y **95 desde 375** = pulsación + 3: aceptación **directa** |

Así que, en este par de botones:

- una pulsación **durante** la acción se **rechaza**, sin quedar retenida;
- una pulsación **después** de la acción se ejecuta con la latencia normal;
- **no se observa buffer**: lo que parecía buffer era la latencia normal contada desde una pulsación
  hecha al final de la acción.

Las dos corridas dan la misma serie, así que las mismas pulsaciones se aceptan y se rechazan en el
mismo momento lógico. El buffer queda **no observado aquí**, no descartado: puede existir para otros
comandos (los de comando, con ventanas propias) y eso queda como pendiente en vez de afirmarse.

## Lectura final: tres regimenes, con controles aislados y huecos finos

Los controles aislados (solo A, solo B) mas los huecos 8/10/12/14/16/32, todos desde reposo y con el
jugador 2 sin acciones:

- **latencia normal**: 3 frames, medida en solo A (accion 89, que dura 14 frames) y en solo B
  (accion 95).
- **rechazo**: una pulsacion que cae en la parte **temprana** de la accion se pierde. Hueco 8 (la
  pulsacion llega 9 frames antes del fin de 89): no aparece 95 ni en el momento ni tarde.
- **retencion (buffer)**: una pulsacion que cae en los **ultimos ~7 frames** de la accion se retiene
  y sale 1-2 frames despues de que la accion termine, no a la latencia normal. Huecos 10, 12, 14 y 16
  (7, 5, 3 y 1 frames antes del fin): 95 aparece en el fin+1 o fin+2.
- **ejecucion directa**: una pulsacion que llega **despues** de que la accion termine sale a
  pulsa+3. Hueco 32.

Las dos corridas dan la misma serie de accion en todos los casos.

### Como se llego aqui (dos lecturas corregidas)

1. Primera lectura: "huecos 12-32 en buffer, 3-6 frames despues". **Mal**: contaba la latencia normal
   (3 frames) como si fuera retencion, porque las pulsaciones de esos huecos caian al final o despues
   de la accion.
2. Segunda lectura: "no hay buffer, solo rechazo y aceptacion directa". **Tambien incompleta**: los
   controles no incluian el hueco 12, que con la duracion de 89 (14 frames desde pulsa+3) cae dentro
   de la accion y sale despues del fin: es retencion de verdad.
3. Lectura final: los tres regimenes de arriba, con la frontera de retencion en los ultimos ~7 frames
   de la accion (hueco 8 rechaza, hueco 10 ya retiene).

## Limites

- Un par de botones (a -> b) y un par de personajes. La anchura exacta de la ventana de retencion se
  midio en pasos de 2 frames; no es la matriz completa de comandos, que tienen ventanas propias y
  siguen pendientes.
- Prioridades con pulsaciones simultaneas desde reposo: pendiente, con controles aislados por boton.

## Segundo par de botones (`x` -> `a`): los tres regimenes se reproducen

`recomp/scenarios/f4-input-command-window-ash.toml` (nombre enganoso: **no** es un comando) pulsa `x`
en el frame 20 de cada tramo y `a` a un hueco creciente, con el jugador 2 sin acciones y cada tramo
empezando en reposo (comprobado). Resultado:

| hueco | accion de `x` | la pulsacion de `a` |
|---|---|---|
| 2, 6, 12 | 92, con latencia 3, dura 24 frames | **rechazada** (sin accion nueva) |
| 20 (4 frames antes del fin de 92) | 92 | **retenida**: sale 89 en +5 de la pulsacion, tras el fin |
| 30 (despues del fin) | 92 | **directa**: 89 en +3 |

Es decir, el mismo patron que en `a -> b` (rechazo en la parte temprana, retencion en los ultimos
frames, directa despues), con otra accion y otra duracion. Refuerza la regla **de botones**.

**Correccion de encuadre**: esto **no** mide la ventana de un **movimiento de comando**. En el
escenario `ash-action91-gato-f3.toml` "Gato" es el personaje del jugador 2, no un movimiento (el
comentario del fichero avisa de no inferir la identidad del ataque desde las etiquetas de control), y
el guion nuevo solo tiene pulsaciones sueltas, sin secuencia de movimiento ni carga. Para cerrar
"movimientos de comando" hace falta un especial **confirmado** y su control aislado de exito; la ruta
candidata es la del agarre por comando grabado de Shen (206 -> 207, documentada en
`f4-shen-command-grab-2026-10-10.md`), cuyo guion de entradas se puede copiar del escenario grabado.

## Que hace falta de verdad para los eventos por PC de store (13 octubre 2026)

Correccion de un intento propio: anadir un campo de contexto (`pc_context`, que ya existe en
`action_write`/`pending_action_write`, `uni_probe.cpp:679-691`) **no cierra** este punto. El motivo es
de fondo, no de forma:

- los observadores estan **gobernados por el PC de la instruccion SH-4 de store** (`store_pc == 0x...`,
  `write_instruction_pc == 0x...`). Bajo un cuerpo C esa instruccion no existe, asi que **el hook no
  dispara**, por mucho contexto que se anada al evento.
- el contexto de la llamada C (`sys.ctx.pc`) es **la direccion desde la que se invoco al cuerpo C**, no
  el PC del store que el codigo traducido habria ejecutado. No son intercambiables.

Para reproducirlos hay dos caminos, y ninguno es un campo mas:

1. **Transportar el PC original por el HAL o el puente C**: que cada escritura de un cuerpo C lleve
   consigo el PC del store que representa, de modo que los hooks gobernados por `store_pc` se disparen
   igual que en el camino traducido.
2. **Emitir eventos semanticos equivalentes con contrato explicito**: un evento por escritura con
   (actor, campo, valor viejo, valor nuevo, PC representado) y comparar **los dos caminos** -traducido y
   C- contra ese contrato.

Cualquiera de los dos exige ademas la comparacion de ambos caminos; hoy sigue siendo, como decia este
documento, una observacion no verificada.

### Medido: que hooks disparan bajo un cuerpo C

Corrida con `KOFXI_C_FUNCS=all` y la sonda armada sobre el escenario del cargado (0x8C077... era el
candidato bajo observacion). Resultado de los observadores de escritura:

| observador | disparos | como esta gobernado |
|---|---|---|
| `action_write` / `pending_action_write` | **0** | por **PC de store** (`store_pc == 0x...`) |
| `combat_counter_write` | 54 | por **rango de direccion** (campos de salud/stun/guard del punto) |

**Estos conteos son una observacion, no una explicacion.** La correccion es importante: `action_write` **no**
esta gobernado por el PC de store. `uni_probe.cpp:665-691` lo emite por **solapamiento de direccion** con
`actor+0xEC`/`actor+0xF0`; lo unico con gate de PC dentro de ese bloque es `action_commit_args`
(`PC == 0x8C06E538`). Por tanto "0 action_write contra 54 combat_counter_write" **no** confirma que la
causa sea el gate de PC, ni prueba que esos 54 sean escrituras de cuerpos C.

Lo que queda como pendiente, y hay que comprobarlo antes de atribuir nada:

1. **Si el HAL atraviesa `on_ram_write`**: si los cuerpos C escriben por `hal_mem_write*` sin pasar por
   el observador, entonces la ausencia de `action_write` se explica por el camino de escritura y no por
   el gate.
2. **Si la ventana y los actores corresponden al combate**: la sonda estaba armada con ventana relativa
   sobre un escenario de versus; antes de interpretar los 54 hay que verificar que caen dentro del tramo
   de pelea y sobre actores validos.

Por eso este punto no se cierra anadiendo contexto a los eventos, sino **transportando el PC original**
por el HAL o el puente, o **emitiendo eventos semanticos con contrato** y comparando los dos caminos.

### Respuesta medida: el HAL no atraviesa `on_ram_write`

La comprobacion que este documento dejaba pendiente tiene respuesta, y explica por que `action_write` da
cero bajo un cuerpo C:

```c
// decomp/hal/hal_mem.h:149
static inline void hal_mem_write32(uint32_t addr, uint32_t value) {
    HAL_MEM_TRACED_WRITE(32u, addr, value);
    memcpy(g_hal_mem_ram + hal_mem_resolve(addr, "write32"), &value, sizeof value);
}
```

El HAL escribe **directamente en su buffer** `g_hal_mem_ram`, **no** a traves del objeto de memoria del
runtime. Por tanto las escrituras de los cuerpos C **no cruzan** `on_ram_write`, y el observador del
sondeo -colgado de ese objeto- no las ve. **No es el gate de PC: es el camino de escritura.**

**Consecuencia**: reproducir los eventos por PC de store exige emitirlos **desde el HAL** (en
`HAL_MEM_TRACED_WRITE`, que ya es el punto de enganche previsto) o desde el puente C, no desde el
observador del runtime. Es el camino que este documento proponia, ahora con el sitio nombrado.

### El gancho ya existe: `HAL_MEM_TRACE` → `hal_mem_trace_write`

El sitio para emitir los eventos de store desde el camino C **no hay que inventarlo**: el HAL ya tiene un
hook explicito y documentado en `decomp/hal/hal_mem.h:58-61`:

```c
#if defined(HAL_MEM_TRACE)
void hal_mem_trace_read(uint8_t width, uint32_t addr, uint32_t value);
void hal_mem_trace_write(uint8_t width, uint32_t addr, uint32_t value);
#define HAL_MEM_TRACED_WRITE(w, a, v) hal_mem_trace_write((w), (a), (uint32_t)(v))
#else
#define HAL_MEM_TRACED_WRITE(w, a, v) ((void)0)
#endif
```

Y el comentario dice **exactamente para que existe**:

> Existe porque los tests comprueban propiedades que el estado final de la memoria no distingue: el
> volumen exacto de escrituras, el orden de las fases del arranque, y que un bucle relea su puntero de
> limite en cada iteracion. [...] Ojo: la traza de LECTURAS es de volumen muy alto, asi que quien la
> implemente debe contar o filtrar, no acumular.

Ya hay una implementacion de referencia en `decomp/kofxi/tests/kofxi_stub.c`, hecha para los tests. Es
decir: el hook, su compilacion condicional y un ejemplo de uso existen; lo que falta es implementarlo
para **producir los eventos de store comparables** del camino C, con la guia de contar/filtrar que el
propio comentario da.

**Con esto el punto de los eventos por PC de store queda con ruta nombrada, sitio nombrado y precedente**:
no es una incognita de diseno, es trabajo de implementacion sobre `hal_mem_trace_write` (y decidir que
identidad de actor/campo se adjunta a cada escritura, que es lo que el evento necesita para ser
comparable con el camino traducido).

### El patron que pide el punto ya esta en uso: traza del HAL y comparacion

No hay que disenar nada: **varios verificadores ya implementan el hook y comparan las dos trazas**. El
patron esta en `recomp/tools/verify_uni_transform_callback.cpp:19-21`:

```cpp
struct Access{bool write;unsigned width;uint32_t address,value; bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read (uint8_t w,uint32_t a,uint32_t v){trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){trace.push_back({ true,w,a,v});}
```

y por caso `auto expected = trace;` mas la comparacion contra el otro camino. El interruptor se activa
**por objetivo** en `recomp/CMakeLists.txt` (`target_compile_definitions(kofxi_verify_uni_* PRIVATE
HAL_MEM_TRACE)`), no para el binario del juego.

**Que significa para este punto**: el contrato -lista ordenada de escrituras con ancho, direccion y
valor- existe, esta implementado en mas de veinte tools y ya se usa para comparar SH-4 contra C. Lo que
falta es **aplicarlo a las escrituras de los candidatos de input** (la familia `action_write` /
`pending_action_write`, que hoy da cero bajo C), es decir un verificador que ejecute el cuerpo del
candidato por los dos caminos y compare la traza de escrituras -mas la identidad de actor y campo que el
evento necesita- en vez de esperar al observador del runtime, que nunca las vera porque el HAL escribe
directo en `g_hal_mem_ram`.

### El punto tiene DOS mitades, y la segunda es la que importa

Precision para no estrechar el requisito: el plan pide **reproducir los eventos de store en el camino C
del juego**, y eso no se agota con un verificador aislado.

1. **Validar el hook en aislamiento.** El sitio ya casi esta: `verify_uni_action_selector` tiene
   `compare_candidate_leaf` (`:254`), que ejecuta la hoja por los dos caminos y compara el valor pendiente
   resultante (`read16(actor + field_offset)`) mas los ciclos, y su tabla **ya lista las hojas de input**
   (`:1338`, `input_leaves[]`: 08000100, 080d10, 080a6c, 080cd0, 080842, 080dd0, ...) ademas de las dos de
   consumo con sus offsets `0xF2`/`0xF4`. Lo que le falta es comparar **la traza ordenada de escrituras**
   (el contrato de `Access`), no solo el valor final.
2. **Integrarlo en el runtime y comparar en celda.** Un tool que pase **no devuelve los eventos al
   juego**: hay que conectar el hook -habilitar `HAL_MEM_TRACE` para el binario o emitir desde el puente C-
   de forma que `uni_probe` reciba `action_write` / `pending_action_write` **tambien** cuando corre el
   cuerpo C, y luego **replay diferencial en la misma celda de versus**: los mismos eventos, en el mismo
   orden, por los dos caminos.

Sin la segunda mitad los eventos siguen ausentes en las corridas aunque la primera este verde.

### Primera mitad HECHA: el hook dispara y compara trazas

Con `HAL_MEM_TRACE` habilitado en el objetivo del verificador (`recomp/CMakeLists.txt:307`, el que compila
`../decomp/kofxi/src/uni.c`) y la traza implementada en el propio tool, `compare_candidate_leaf` captura
ahora la **lista ordenada de escrituras de cada camino** y las compara. Salida real:

```
hal-trace uni_action_candidate_consume_pending_f2   sh4=0  c=1  coinciden=0   <-- DIFIEREN
hal-trace uni_action_candidate_consume_pending_f2   sh4=0  c=0  coinciden=0
```

**Dos conclusiones**:

1. **El hook funciona**: la escritura del cuerpo C queda registrada (`c=1`), justo lo que antes era
   invisible porque el HAL escribe directo en `g_hal_mem_ram` sin cruzar `on_ram_write`.
2. **La comparacion directa de las dos trazas no vale tal cual**: el camino traducido escribe por el
   **objeto de memoria del runtime** y el cuerpo C por el **HAL**. Son **canales distintos**, asi que
   `sh4=0` no significa "no escribio" sino "no lo hizo por este canal". Para comparar hay que trazar **los
   dos canales** en el mismo ensayo: `on_ram_write` para el camino traducido y `hal_mem_trace_write` para
   el C, sobre el mismo contrato (direccion, ancho, valor, en orden).

### Primera mitad CERRADA: las dos trazas coinciden

Corregido el fallo que hacia que el camino traducido diera cero: **`DcMemory` enmascara la direccion**
antes de compararla con los limites del watch (`dc_memory.h:177`, `(addr & 0x1FFFFFFF) >= watch_lo`), asi
que hay que enmascarar los limites igual. Con `watch_lo = 0x8C196F5C` nunca se cumplia la condicion -el
valor enmascarado es `0x0C196F5C`- y el watch no disparaba jamas.

Con el watch enmascarado y el mismo contrato en los dos canales (ancho en bits, valor enmascarado al
tamano), el verificador compara **la lista ordenada de escrituras** de cada camino y **exige igualdad**:

```
uni_select_input_action: PASS (1 snapshots, 48 comparisons; SH-4 return and external RAM equal)
candidate leafs: PASS (20 SH-4/C edge cases across 2 leaves)
```

Es decir: para las hojas de candidato que ya cubria (`consume_pending_f2`/`f4`, 20 casos limite), las
escrituras que hace el **cuerpo C** y las que hace el **camino traducido** son **la misma lista, en el
mismo orden**, sobre los campos semanticos del actor (accion `+0xEC` y pendiente `+0xF0`), con la pila
excluida del filtro. El hook del HAL ya no es una promesa: esta medido contra el camino original.

**Que queda**: extender la misma comparacion a las hojas de input (`input_leaves`, 08000100, 080d10,
080a6c, 080cd0, 080842, 080dd0...), que hoy pasan por su propio camino, y la segunda mitad del punto
(integracion en el runtime y replay diferencial en la celda de versus).

### La extension a las hojas de input encuentra una divergencia real

Aplicada la misma comparacion de trazas (canal del interprete con limites enmascarados + canal del HAL,
mismo contrato y filtro sobre el rango del actor) a las hojas de input, el verificador **falla** en la
primera que comprueba:

```
verify_uni_action_selector: uni_action_candidate_input_080cd0 write trace mismatch:
  sh4=1 c=0 coinciden=0 (sh4[0]=32/8c1973f4/00000000)
```

Lectura: el camino **traducido escribe un word de 32 bits con valor 0** en `0x8C1973F4`, y el **cuerpo C
no escribe nada**. Esa direccion es `actor + 0x498` (`0x8C1973F4 - 0x8C196F5C = 0x498`), el campo de flags
de input que el propio montaje del verificador usa (`hal_mem_read32(actor + 0x498u)`).

Es decir: **el body C de `input_080cd0` omite un store que el codigo original si hace** -un word a cero en
`actor+0x498`-, que es exactamente la clase de diferencia que estos eventos debian exponer. La comparacion
ya no es una promesa: encuentra cosas.

**Siguiente paso concreto**: mirar el cuerpo C de `uni_action_candidate_input_080cd0` y el original
(`0x8C0780D0`..) para decidir si el store a `actor+0x498` falta o esta modelado de otra forma; el
verificador ya da direccion, ancho y valor del que falta.

Nota de estado: con esta comprobacion activa el verificador **falla**, que es el comportamiento buscado:
expone la divergencia en vez de esconderla.

### Retractacion: la "divergencia" era un artefacto de traza incompleta

Correccion importante, y otra vez por ejecutar en vez de leer. El cuerpo C **no escribe solo por el HAL**:
sus callbacks (`invoke_guest_predicate`, `:146-158`) **ejecutan el interprete sobre `lifted`**, asi que
sus stores entran por el **watch de esa memoria**, no por `hal_mem_trace_write`. Al comparar solo el canal
del HAL, la traza C quedaba incompleta y el verificador reportaba como falta un store que simplemente
estaba por el otro canal:

```
# artefacto (traza C incompleta)
uni_action_candidate_input_080cd0 write trace mismatch: sh4=1 c=0 (sh4[0]=32/8c1973f4/00000000)
```

Arreglado -los dos canales C empujan al **mismo vector**, para que la traza quede **intercalada en orden
cronologico**-, y descartando con un `clear` las escrituras de preparacion del caso:

```
rc=0
uni_select_input_action: PASS (1 snapshots, 48 comparisons; SH-4 return and external RAM equal)
candidate leafs: PASS (20 SH-4/C edge cases across 2 leaves)
```

**Resultado real, y es positivo**: las listas ordenadas de escrituras del cuerpo C y del camino traducido
son **identicas**, tanto en las hojas de candidato como en las **hojas de input** (mismo contrato: ancho
en bits, valor enmascarado al tamano, filtro sobre el rango del actor). Es decir, **los stores que emite
el camino C reproducen los del original**, incluidos los que ocurren dentro de las llamadas anidadas al
invitado.

**Leccion de metodo, la tercera de esta serie**: una traza parcial produce divergencias falsas con la
misma apariencia de evidencia que las reales. La comparacion solo vale cuando **los dos caminos tienen
todos sus canales trazados**; si un camino escribe por dos sitios, hay que instrumentar los dos.
