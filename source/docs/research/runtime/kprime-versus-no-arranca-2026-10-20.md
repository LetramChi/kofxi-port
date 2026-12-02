# K' no arranca pelea en el versus del recomp (20-oct-2026)

> Síntoma: cualquier versus con **K'** en el equipo abre con el reloj de ronda a
> 0 y el flag de fin por tiempo puesto, así que la ronda se cierra sola en el
> frame ~123 y **no hay combate**. Esto bloquea el estudio del dash de K' (y de
> sus normales agachados) en headless.

## Qué pasa exactamente

Con `scripts/check_versus_start.py` (un versus corto por personaje) se ve el
estado inicial de cada pelea:

| personaje | `timeover` | `clock` | escenas | acciones iniciales |
|---|---:|---:|---|---|
| K' | **1** | **0** | 50463491 → 50529030 | 0, 0 |
| el resto (38 comprobados) | 0 | 99 | 50463491 | 0, 0 |

- `timeover` es el flag de fin por tiempo (`0x8C35BF24` bit `0x40000`) y
  `clock` el reloj de ronda (`0x8C27CB78`).
- La escena 50529030 es la **433 del índice de arcade**, la de transición de fin
  de ronda (`f4-round-end-trigger-2026-10-11.md`): la ronda se cierra.
- En el frame 40 de pelea los dos jugadores escriben la **acción 266** (el
  anuncio de tiempo) y en el frame ~97 el estado del jugador pasa a «sin
  objeto» (`char_id` 255).
- Es decir: el **inicio de ronda no llega a ejecutarse** con K' (el reloj no se
  pone a 99 y el flag no se limpia), y la máquina se va por el final por tiempo.

## Alcance

De los 40 personajes del roster:

- **38** abren pelea bien (`timeover=0`, `clock=99`).
- **K'** es el único que arranca con la ronda ya cerrada.
- **Magaki** y **Shion** ni siquiera se pueden seleccionar en el versus
  («requested character has no available selection path»): es una limitación del
  arnés, no del juego.

## Causa raíz: el reloj de ronda se agota en la selección

> La nota completa, con las mediciones y el desbloqueo en el arnés, está en
> [`kprime-versus-desbloqueo-2026-10-20.md`](kprime-versus-desbloqueo-2026-10-20.md).

El diagnóstico completo (con las mediciones y el desbloqueo en el arnés) está en
[`kprime-clock-drain-2026-10-20.md`](kprime-clock-drain-2026-10-20.md). Resumen:
el reloj de ronda (`0x8C27CB78`, 99 s) lo inicializa `fn_8c0ca158` en el
arranque de ronda y lo consume `fn_8c0a7964`, uno cada ~93 frames. La escena 771
dura **9294 frames más** con K' que con Kula, así que el reloj se agota 647
frames **antes** de que empiece la pelea y el bit de fin por tiempo
(`0x40000` de `0x8C35BF24`) cierra la ronda en cuanto empieza. Con el reloj
sostenido y el bit limpiado (controles `[[clock]] boot_at` y `[[flags]]`) la
pelea ya arranca.

## Se acota a la **entrada** de K' como líder

Con K' como **segundo** miembro del equipo (lider = Ash) la pelea arranca
bien: `timeover=0`, `clock=99`, escena 50463491 ✓. Con K' como **líder** (el
que entra a la pelea) es cuando la ronda se cierra sola ✗.

| equipo P1 | resultado |
|---|---|
| `["k-prime", "ash", "oswald"]` (K' líder) | `timeover=1`, `clock=0` ✗ |
| `["ash", "k-prime", "oswald"]` (lider Ash) | `timeover=0`, `clock=99` ✓ |

Así que lo que falla es **la entrada de K'**: el inicio de ronda no llega a
correr (el reloj no se pone a 99 y el flag de fin por tiempo no se limpia) y la
máquina se va por el final por tiempo. Es coherente con que K' tenga una
**entrada y un dash propios** en KOF XI: si esa tarea de escena no termina, el
inicio de ronda se queda esperando.

## Qué no está explicado todavía

- No depende del rival (falla contra Oswald y contra Ash) ✗ ni del orden ✗.
- No es un fallo de arranque: la selección se completa (`order_transition` ×4),
  el `ready` salta y la escena de pelea (50463491) está activa ✓.
- La traza de despachador de escena (`KOFXI_SCENE_DISPATCH_TRACE`) **no emite
  nada** en este build: las escrituras de escena son de 2 y 4 bytes y no pasan
  por el observador de escrituras ✗ (que hoy sólo ve las de 64 bits ✗). Con la
  sonda UNI puesta, el fast path de la RAM principal queda desactivado para esa
  corrida ✓ pero el observador sigue sin ver esas escrituras ✗.
- El siguiente paso natural es la **sonda de entrada** sobre el punto de
  entrada del luchador (`KOFXI_UNI_ENTRY_SNAPSHOT_PC` ✓, el mismo mecanismo que
  usa `f4-round-end-trigger-2026-10-11.md` para la entrada del siguiente
  miembro ✓) y comparar qué tarea queda colgada con K' y sin K'.

## Receta

```text
# un personaje concreto
python3 scripts/check_versus_start.py k-prime

# el roster entero (40 versus cortos)
python3 scripts/check_versus_start.py --all
```
