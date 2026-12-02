# Lote de equipos: reglas medidas del cambio y del lider (11 octubre 2026)

Este documento cierra la parte de **reglas** del lote de equipos (plan maestro, tabla de lotes F4:
«Lider, orden, cambios y mecanismos propios de XI — Reglas equivalentes en situaciones normales y
limite») con evidencia a nivel de objeto. Corrige, ademas, el instrumento con el que se habia medido
el orden del equipo.

## 1. El instrumento correcto: objetos, no el selector

Las muestras del conductor versus traen dos niveles:

- `players[]`: el actor del **selector** (`actors[side]`). Tras un cambio de equipo este selector
  **queda obsoleto**: sigue apuntando al objeto del primer miembro y con su `char_id`. Leer
  `players[].char_id` o `players[].object` despues de un cambio **no** dice quien controla.
- `objects[]` (con `KOFXI_VERSUS_SAMPLE_OBJECTS=1`): los doce objetos de la tabla viva, cada uno con
  `object`, `char_id`, `table_index` y `actionID`. El objeto **que cambia de accion** cuando se pulsa
  un boton es el que esta siendo controlado.

Medido y comprobado: un guion de control **sin** cambio (Ash camina, golpea con B en el 75 y pulsa A
en el 150) hace que el objeto `0x8c19711c` (char_id 0, Ash) pase a la accion **89 en el frame 153**,
es decir **pulsa+3**. Ese mismo objeto y esa misma accion aparecen en la corrida con cambio en el
frame 88, que por tanto **no** cambio el control.

## 2. Reglas del cambio

Con `x+y` en el frame 20, en neutro y al principio de la pelea:

| orden del equipo P1 | objeto que ejecuta las pulsaciones | char_id | accion que ejecuta |
|---|---|---|---|
| `ABC` (Ash, Oswald, Shen-woo) | `0x8c198d24` (tabla 2) | **2** (Shen-woo) | 89 y 95 |
| `ACB` (Ash, Shen-woo, Oswald) | `0x8c197f20` (tabla 1) | **1** (Oswald) | 89 y 95 |

Es decir: **entra el tercer miembro de la formacion**, sea quien sea, y la pulsacion posterior la
ejecuta ese objeto. Las acciones 89 y 95 son el mismo indice de accion en ambos personajes, asi que
el identificador que distingue quien entro es el **objeto** y su `char_id`, no la accion.

**El lider no influye en el destino del cambio.** El mismo guion con `leader = 3` (el tercer puesto
como lider) da exactamente el mismo objeto y el mismo `char_id` que con `leader = 1`: pulsacion del
frame 100 ejecutada por `0x8c198d24`, `char_id 2`, accion 89 en el frame 103 (pulsa+3), y la del 160
por el mismo objeto con la accion 95 en el 163.

## 3. El cambio no se completa fuera de esa ventana

Tres regimenes medidos, todos con el mismo guion de golpe (B en el 75, que conecta):

| cuando se pulsa `x+y` | quien ejecuta la pulsacion de revelacion | lectura |
|---|---|---|
| frame 20, en neutro, sin golpe | `char_id 2` (el tercero) | el cambio se completa |
| frame 88, justo tras el impacto | `0x8c19711c`, `char_id 0` (Ash), accion 89 en el 153 | **no** se completa: identico al control sin cambio |
| frame 130, ya en neutro tras el golpe | `0x8c19711c`, `char_id 0` (Ash) | no se completa, y la pulsacion posterior sale con la accion **87**, no 89 |

No se afirma que Quick Shift (el cambio durante el propio golpe) no exista: se afirma que **este
guion no lo alcanza**. Hacen falta mas condiciones (contacto mantenido, ventana exacta, o el
mecanismo pulsado de otra forma) antes de escribir una regla general.

## 4. Estado en la matriz

Dos celdas nuevas con instrumentacion por objeto, ambas comparando traducido (`KOFXI_C_FUNCS=none`)
contra el arranque por defecto:

- `f4-teams-tag-leader-third`: la regla del lider (leader 3 = leader 1).
- `f4-teams-quick-shift`: el cambio sobre el golpe, con su guion de control sin cambio en el mismo
  repositorio (`recomp/scenarios/f4-teams-no-tag-control.toml`).

La matriz pasa a 17 filas. Las dos nuevas arrastran la divergencia temporal declarada del lote
(ver `f4-timing-tag-route-2026-10-11.md`); la equivalencia de **conducta** es lo que acreditan.

## 5. Limites

- Un equipo por lado, dos ordenes, un guion de golpe.
- No cubre cambios por KO, por fin de ronda ni por tiempo agotado: el conductor de escenarios no
  puede forzar vida todavia (solo el recurso de equipo, via `resource_controls`, que escribe
  `0x8C27CBDC + lado*0x1F8` y `+4`).
- No cubre los medidores de XI (Quick Shift/Saving Shift) mas alla de la observacion de la seccion 3.

## 6. El cambio por KO: el contador no basta, el golpe si (medido el 11 de octubre)

Forzar el contador de salud a cero **no** dispara la transicion. Medido: con la salud del jugador 2
en 0 desde el frame 60 y hasta el 358 de la corrida (`artifacts/versus/ko-test/`), su `point` no
avanza y su accion sigue siendo 0: el valor del contador se queda escrito (el evento
`point_health_override` registra `before=112 → after=0` y las muestras siguen leyendo 0), pero la
maquina de estados no cambia de luchador por eso.

Lo que si lo dispara es **el golpe con la salud a cero**. Con el mismo forzado en el frame 60 y el
jugador 1 golpeando con `b` en el 75 (`recomp/scenarios/f4-teams-tag-ko.toml`,
`artifacts/versus/ko-test2/`):

| frame | lectura |
|---|---|
| 60 | salud del P2 forzada a 0 (evento `point_health_override`) |
| 84 | el contador del P2 vuelve a 65535 (lleno) y su accion pasa a 322: entra luchador nuevo |
| 125..201 | el primer miembro (`char_id 1`, Oswald) sigue vivo y luego desaparece |
| 290 | el P2 queda con `char_id 6` (Terry) en accion 0, es decir **el segundo miembro controlado** |
**Regla, confirmada el 12 de octubre con el instrumento correcto.** Al caer, **entra el siguiente
miembro del equipo**. Lo que hace falta es mirarlo en la tabla de **objetos** (que trae `descriptor`
y de ahi `slot`), no en el muestreo de jugador. Medido en
`artifacts/versus/match-ko/` (tres intentos de KO encadenados, `recomp/scenarios/f4-ai-match-ko.toml`):

| slot del jugador 2 | char_id | frames | papel |
|---|---|---|---|
| 0 | 1 (Oswald) | 0..201 | activo; sale con el KO |
| 0 y luego 1 | 48 | 125..417 | objeto nuevo de la transicion |
| **1** | **6 (Terry)** | **0..2199**, con accion 0 desde ~400 | **el segundo miembro, controlado** |
| 2 | 9 | 0..2199 | tercero, en banquillo (accion 87) |

> **Errata (19 de octubre de 2026).** El `point` de `active_object()` no se leía de un campo del
> juego: `team+3` no lo referencia el programa traducido. El miembro activo real está en
> `team+0x53`. El «se queda en 0 durante la transicion» de abajo era el byte equivocado; con el
> campo correcto el selector sigue al miembro entrante (frame 194 en el relevo del `ko-chain`).
> Ver [ord01-cierre-point-2026-10-19.md](ord01-cierre-point-2026-10-19.md). La conclusión de
> metodo (leer los objetos) sigue siendo válida.

**Trampa de metodo, importante para cualquier lectura futura del KO.** El muestreo de **jugador**
(`players[]`) dice `char_id = 255` («sin actor») en cuanto cae el primer miembro, y **no** porque no
haya nadie: `active_object()` (`recomp/devices/versus.cpp:182-183`) exige **bit `0x100` y `slot`
igual al `point` muestreado**, y el `point` (leido de `team+3`) **se queda en 0** durante la
transicion. Es decir, el mismo campo que se queda obsoleto tras un cambio de equipo (ver la
seccion 1) se queda obsoleto tambien tras un KO. **Tras un KO hay que leer los objetos**, y de
ellos el `slot` activo, no el `char_id` del muestreo de jugador.

Esto corrige dos lecturas equivocadas seguidas: la primera atribuyo la entrada del relevo a un objeto
de banquillo; la segunda, al contrastar solo el muestreo de jugador, concluyo lo contrario de lo que
pasa. La regla original era la correcta.
