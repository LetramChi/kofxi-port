# Estudio · las ventanas de cancelación y qué hay dentro del UNI (20-oct-2026)

> Pregunta: ¿hay alguna propiedad **dentro** de las animaciones del UNI que
> diga cuándo un normal es cancelable a especial o super? Casos de referencia:
> K' cancela muy tarde (incluso en el recovery) y sus crouch C y crouch D se
> confirman a super muy fácilmente; el crouch D de Kula tiene muchos frames
> cancelables (incluso en whiff).

## Respuesta corta

**Sí: hay datos, y son de dos sitios.**

1. **Por frame**, en el registro de Sec10: el cuerpo del registro (los 10 bytes
   que el motor copia a `state+0x16`..`state+0x1F`) lleva los flags que abren
   las puertas de cancelación. En el decomp, el byte `state+0x19` es el que
   mueve los bits de `object+0x49C` y `object+0x498` (las puertas de
   cancelación y de recursos):

   ```c
   else if (!(R8(state + 0x19u) & 2u)) W32(object + 0x49Cu, ... | 0x20000u);
   if (!(R8(state + 0x19u) & 2u))        W32(object + 0x498u, ... & 0xFFFFBFFFu);
   if (!(R8(state + 0x19u) & 0x40u)) { ... }
   ```

   El parser ya los saca: `record.flags2` es la palabra de `state+0x18/0x19`
   (byte bajo = `state+0x18`, byte alto = `state+0x19`), y `record.state`,
   `record.hitbox_mask` y `record.hitbox_active` son el resto del cuerpo.

2. **Por acción**, en la tabla de parámetros del personaje (Sec3): el byte de
   clase de cada acción (el que va en `tabla + 80 + acción`) decide la
   transición en la matriz de cancelación, que el decomp ya tiene:

   ```c
   /* 0x8C07EE94 */
   current = uni_action_classification(selector, variant, current_action) & 0xF0u;
   target  = uni_action_classification(selector, variant, target_action)  & 0xF0u;
   if (current == 0x40u) { if (target == 0x50u || target == 0x60u) return 1u; }
   ...
   ```

   Ese byte se lee en `base + 80 + acción` y su **nibble alto** indexa una
   tabla global de 16 bytes en `0x8C111630` que lo remapea a la clase final.

   **Corrección (21-oct-2026):** la afirmación anterior de que este byte
   «cambia por personaje» (0x0A en Ash, 0x0B en K', 0x0A en Kula) **era
   incorrecta**. Medido de nuevo contra el UNI y contra una imagen de RAM del
   runtime (`artifacts/uni-decomp/ash-versus/f3-contact-entry-capture-2026-10-09/uni-probe/entry-8c0b4c86.ram`):

   - el byte crudo es **0x21 para todas las acciones 88-99 y para los 40
     personajes** (variantes 0-7; las variantes 8+ apuntan a otras tablas);
   - la tabla global `0x8C111630` vale `00 10 20 30 40 50 60 10 10 00 10 10
     00 00 00 00`, así que el nibble 2 remapea a **clase 0x20**;
   - la DB reconstruida lo confirma: las 480 acciones 88-99 de los 40
     personajes tienen `context_class = 32` (0x20) **sin una sola excepción**.

   O sea: **la clase de contexto de los normales no es lo que diferencia a
   K'**. Lo que sí es por personaje es el resto (el frame de acción, la
   animación y sus flags).

## Lo medido: la ventana se puede medir en headless

`scripts/measure_cancel_window.py` hace un golpe controlado y mete la entrada del
super con varios retardos; si la acción del atacante salta a la del super
(199 en Kula), el cancel se salió. Medido **en el recomp** (no es el original):

| normal | retardo 0 | 4 | 8 | 12 | 16 | 20 | 24 | 28 | 32 | 36 |
|---|---|---|---|---|---|---|---|---|---|---|
| Kula 99 (crouch D) | sí | sí | sí | sí | sí | sí | sí | sí | — | — |
| Kula 96 (crouch C) | no | no | no | no | no | sí | sí | sí | sí | sí |

El contraste es el del usuario: el **crouch D se cancela siempre** (incluso en
el frame en que el normal empieza ✓) y el **crouch C sólo a partir del frame
20** (durante el recovery ✓).

Ojo con la medición: la entrada del super empieza con «down», y eso **rompe la
agachada** del normal en los retardos cortos ✓; por eso el 96 necesita más
retardo para llegar al super ✓. La medición es del recomp y del LADO de un
personaje concreto: no sustituye al original.

## El bit que distingue a las movidas "fáciles de confirmar"

El bit **0x80 de `state+0x18`** (el byte que el motor copia a `boxes+0x8C`) está
en los **frames activos** del crouch D de casi todo el roster y en ningún crouch
C (salvo Silber). Ejemplos, con los frames que lo llevan:

| personaje | 96 (crouch C) | 99 (crouch D) |
|---|---|---|
| K' | ninguno | **3** (los frames 2, 3 y 4, justo los de la caja de ataque) |
| Kula | ninguno | 2 |
| Ash | ninguno | 1 |
| Benimaru | ninguno | 3 |
| Duo Lon | ninguno | 1 |
| Elisabeth | ninguno | 1 |
| Kyo | ninguno | 1 |

(Gato queda fuera: su 99 es un ataque de pie ✗, ver el apartado anterior.)

En K' el crouch D lleva `flags2 = 0x0087` **exactamente en los tres frames
con la caja de ataque** (`s0:22@(24,4,32x8)`) y `0x0007` en el resto. La marca
apunta al golpe activo, no a la ventana: aparece una vez o dos, no en toda la
recuperación.

Lo que **no** explica: el crouch C de K', que el usuario describe como
fácil de confirmar, **no lleva ese bit** (ni ningún otro bit de `flags2` que lo
distinga). Así que la ventana no es un flag del frame, o el mecanismo de ese
caso es otro (una entrada que no rompe la agachada, o el estado que el motor
calcula).

## Dos límites de la medición

1. **La entrada del super rompe la agachada.** El 236236 empieza pulsando
   «down», y en los retardos cortos ese «down» cancela la agachada del normal
   ✗. Por eso el crouch C de Kula sólo llega al super a partir del retardo 20
   (cuando ya está en la recuperación) y el crouch D se cancela siempre (la
   ventana está abierta desde el principio). La medición es del recomp y de un
   personaje concreto: no sustituye al original.
2. **K' no llega a una pelea jugable en el versus del recomp.** En el primer
   frame de pelea el reloj de ronda ya está a 0 y el flag de fin por tiempo
   (`0x8C35BF24` bit `0x40000`) ya está puesto: la ronda se cierra en el
   frame ~123 y la escena salta a la de transición de fin de ronda (50529030,
   la 433 del índice de arcade). Los dos jugadores anuncian el tiempo con la
   acción 266 en el frame 40. **No hay combate que medir**, así que el dash de
   K' no se puede estudiar en headless con el recomp actual.

   El diagnóstico es reproducible con `scripts/check_versus_start.py`: para
   cada personaje lanza un versus corto y publica `timeover`, `clock`, la
   primera escena y las acciones iniciales. Con Kula, Ash, Kyo o Kim el
   resultado es `timeover=0, clock=99` y la pelea arranca; con K' es
   `timeover=1, clock=0` y la ronda se cierra sola. De los 40 personajes del
   roster, **K' es el único con ese problema** (y Magaki y Shion no se pueden
   ni seleccionar en el versus). Detalle en
   [`kprime-versus-no-arranca-2026-10-20.md`](kprime-versus-no-arranca-2026-10-20.md).

## Antes del censo: el «crouch C» está bien mapeado

La tabla de nombres (`move_names`) es **genérica**: pone 96 = «Crouching HP»
para todos los personajes, y eso no siempre es cierto. Se comprueba con el byte
`state` del registro, que vale 1 en los ataques agachados y 0 en los de pie:

| acción | state=1 (agachado) | state=0 (de pie) |
|---|---:|---:|
| 90 (crouch A) | 39 | 1 |
| 93 (crouch B) | 39 | 1 |
| 96 (crouch C) | **38** | 1 |
| 99 (crouch D) | **39** | 1 |
| 88, 89, 91, 92, 94, 95, 97, 98 | 0–1 | 37–40 |

**La excepción es Gato**: sus acciones 90/93/96/99 son ataques **de pie**
(state=0) y sus normales agachados están en otras acciones (las 100–105, con
state=2). El resto del roster (39 de 40) comparte el orden, y **K' —el
personaje del caso— está bien mapeado** (96 y 99 con state=1 ✓).

Por eso la tabla del censo de más abajo excluye a Gato: su «crouch D» no es la
acción 99.

## El censo estático

`scripts/census_cancel_flags.py` lista, por personaje y acción, cuántos frames
llevan cada bit de `state+0x18` y de `state+0x19`. Para los agachados:

| personaje | acción 96 (crouch C) | acción 99 (crouch D) |
|---|---|---|
| Ash | sin bit 7 | 1 frame con bit 7 |
| K' | sin bit 7 | **4 frames** con bit 7 |
| Kula | sin bit 7 | 2 frames con bit 7 |
| Shen | sin bit 7 | 1 frame |
| Benimaru | sin bit 7 | 3 frames |
| Duo Lon | sin bit 7 | 1 frame |
| Elisabeth | sin bit 7 | 1 frame |

El **bit 7 de `state+0x18`** está en el crouch D de casi todo el roster y en
ningún crouch C (salvo Silber) ✓ — pero aparece en uno o cuatro frames, no en
toda la ventana, así que **no es la ventana**: es una marca (el motor lo copia a
`boxes+0x8C`) que probablemente *habilita* un comportamiento más largo.

## Lo que falta

- **Qué campo abre exactamente la ventana** todavía no está identificado: con
  los datos estáticos de K' 96 (que el usuario describe como cancelable muy
  tarde) no hay ningún bit que lo distinga ✗. O la ventana no depende de un
  flag del frame, o depende del estado que el motor *calcula* (la fase de la
  acción, el hitstun acumulado, el estado del rival) y el UNI sólo aporta la
  materia prima.
- Falta medir la ventana de K' 96 y 99 (el caso del usuario): en el recomp
  actual **no se puede** (K' no llega a una pelea jugable en el versus), así
  que queda para la máquina con display.
- La clase por acción (el byte de la tabla de Sec3) ya está localizada y se
  puede volcar para todo el roster ✓: es la entrada natural para un visor que
  quiera explicar por qué una transición está permitida.  **Ya está volcada**:
  se lee estáticamente del bloque de configuración del UNI y el webapp la
  publica como `context_class` de cada acción (ver
  [`uni-combat-tables-static-2026-10-20.md`](uni-combat-tables-static-2026-10-20.md)).
- La ventana dura tantos frames como el frame actual tenga **caja de ataque
  activa** (el bit `0x80` de `state+0x18`).  Ese recuento es **estático** y
  está tabulado para los 40 personajes: 22 tienen un único frame con caja de
  ataque en el crouch HK y el resto 2-4 (K' tiene 3).  Ver
  [`attack-box-active-frames-2026-10-20.md`](attack-box-active-frames-2026-10-20.md).

## Receta

```text
# ventana de cancelación de un normal (recomp, headless)
python3 scripts/measure_cancel_window.py --character kula --normal 99 --button y \
  --delays 0,4,8,12,16,20,24,28

# censo estático de los flags por frame
python3 scripts/census_cancel_flags.py fs_extracted --normal 96 --normal 99

# clases por acción de un personaje (runtime)
#   fila = read8(0x8C35B058 + charID); tabla = read32(0x8C35B21C + fila*0x98)
#   base = tabla + u16(tabla); clase(accion) = read8(base + 80 + accion)
```
