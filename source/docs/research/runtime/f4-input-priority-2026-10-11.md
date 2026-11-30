# Lote de input: pulsaciones simultaneas, medidas (11 octubre 2026)

## Diseno

Jugador 2 sin acciones, cada prueba desde reposo, y **cada pulsacion acompanada de la direccion
contraria al rival** (izquierda para el jugador 1) para que el ataque no conecte. Sin eso, el primer
ataque que acierta deja al rival y al estado fuera de juego y las pruebas siguientes no arrancan
neutrales: fue el defecto de la primera version.

Dos formas de medir conviven, porque el orden importa:

- `recomp/scenarios/f4-input-priority-controls-ash-oswald.toml` (900 frames): los cinco controles
  aislados, las combinaciones no contaminantes y al final `a+b` (que deja el estado en 87).
- `recomp/scenarios/f4-input-priority-isolated-ab.toml` y `...-isolated-abc.toml`: `a+b` y `a+b+c`
  solas, porque su estado posterior contamina cualquier prueba siguiente.

## Resultado (todo desde reposo)

| pulsacion | accion | lectura |
|---|---|---|
| `a` | 89 | control |
| `b` | 95 | control |
| `c` | 160 | control |
| `x` | 186 | control (latencia 2) |
| `y` | 187 | control (latencia 2) |
| `a+c` | 89 | **igual que `a`**: `a` tiene prioridad sobre `c` |
| `b+c` | 95 | **igual que `b`**: `b` tiene prioridad sobre `c` |
| `a+b` (aislada) | 66 | accion **propia** de la combinacion, no la de `a` ni la de `b` |
| `x+y` | 66 | la misma accion propia de combinacion |
| `a+b+c` (aislada) | 89 | igual que `a`: la terna no tiene combinacion propia y cae en un boton solo |

**Correccion importante sobre el efecto secundario**: en los ensayos **aislados** `a+b` produce la
accion 66 en el **mismo** luchador y se mantiene al menos 32 frames, sin cambio de personaje, y
`a+b+c` produce 89 y vuelve a reposo. El cambio de luchador (el control pasa a `char_id 2`) solo se
observo en la **secuencia**, despues del ensayo de `x+y`: se registra como observado y **sin atribuir**
a esa combinacion, porque no se aislo. La razon de usar los escenarios aislados para `a+b` y `a+b+c`
es, por tanto, la trazabilidad del actor, no un efecto secundario demostrado.

## Lectura

- Hay **combinaciones designadas** de dos botones que producen una accion propia (66): `a+b` y `x+y`.
- Las combinaciones **no designadas** caen en **un solo boton** y ahi se ve la prioridad: `a+c` juega
  `a` y `b+c` juega `b`, asi que `a` y `b` tienen prioridad sobre `c`; `a+b+c` cae en `a`, que
  tambien tiene prioridad sobre `b` en esa terna.
- Las dos corridas dan la misma serie de accion en todas las pruebas.

## La trampa del selector de actor (y por que la tabla usa los ensayos aislados)

`active_object()` en `recomp/devices/versus.cpp` elige al luchador comparando los bits 4..5 de su
descriptor con el byte de slot activo `team+3`. `arcade_actors()` advierte en el mismo fichero que un
cambio de equipo puede llevar el control al slot 1/2 **mientras ese byte sigue en 0**, asi que tras
un cambio la muestra puede seguir senalando al luchador viejo aunque el nuevo ejecute las acciones.

Eso paso en la secuencia: en los dos ultimos ensayos el actor que actua es **otro** (objeto
`0x8C198D24`, `char_id 2` = Shen-woo), no el jugador 1 de la tabla. Por eso la tabla de arriba toma
`a+b` y `a+b+c` de sus **escenarios aislados**, donde el actor es el esperado (`char_id 0`), y no de
la secuencia. La comprobacion por prueba ahora se hace sobre **todos** los objetos vivos: en las diez
pruebas, el actor que actua esta en reposo (id 0) antes de su pulsacion.

En el experimento de la ventana no hay cambio de equipo (el jugador 2 no actua y no se pulsa ninguna
combinacion), y se comprobo que el objeto del lado 1 no cambia en toda la corrida, asi que sus
conclusiones no dependen de este defecto.

## Limites

- Cinco botones y cinco combinaciones; **no** es la tabla completa de combinaciones ni de prioridades,
  y los **comandos con movimiento** tienen su propia resolucion y siguen sin medir.
- La accion 66 deja el estado 87: su efecto (que el luchador deje de responder a las pulsaciones
  siguientes) queda anotado, no interpretado.
