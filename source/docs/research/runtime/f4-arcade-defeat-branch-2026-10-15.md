# La rama de resultado del modo arcade: reloj, KO de equipo y cadena de derrota

Fecha: 2026-10-15. Continúa el punto 1 de la tabla «lo que queda» de
`docs/research/2026-10-13-estado-y-punto-de-reinicio.md` («rama de derrota del modo arcade»), que a su
vez venía de `docs/research/runtime/f5-arcade-flow-2026-10-11.md` §7-§9.7. Convención: direcciones
guest, rutas `archivo:línea` y rutas de artefacto; lo no observado se marca `[INFERENCE]`.

**Alcance de este documento.** Todo lo medido aquí es el **combate 3** de la grabación
`artifacts/arcade-runs/20261010T020041.480546Z` (combates 1 y 2 de la misma grabación sólo como
control). No se ha repetido en otro combate, contra otros personajes ni en otra edición, así que
describe **ese recorrido observable** y no una regla del modo arcade. Estos replays corren el
arranque por defecto del recomp (con sus módulos C activados) y **no acreditan equivalencia
C-vs-SH-4** de contexto CPU, RAM global ni IRQ: no son celdas diferenciales, son flujo observado con
muestreo nuevo.

## 0. Resumen

| # | corrida | intervención en el combate 3 | final del combate | `timeover` en el combate | cadena posterior |
|---|---|---|---|---|---|
| A | control | ninguna | 19569, **KO del equipo rival** (sus tres miembros caen) | 0 | `0x0308` → `0x030A` (cierre) → `0x0302` (victoria) → `0x0303` (combate 4) |
| B | pin de salud a **0** desde 14700 | escritura densa del word de salud del punto activo | **no cierra** en 6300 frames | 0 | sin cambio de escena |
| C | pin a **4** desde 14700 | ídem | 25100, **por tiempo** (el flag llega en 24068) | 1 (1033 frames) | `0x030C` → `0x0304` → `0x0306` → `0x0005` → `0x0103` → … → `0x0102` |
| D | pin a **112** + P1 inerte desde 14000 | ídem | 24385, **por tiempo** (flag en 24063) | 1 (323 frames) | **la misma cadena que C** |
| E | **P1 inerte desde 13702**, sin pin | ninguna | 18541, **KO del equipo propio** (cae el tercero en 18135) | 0 todo el combate | **la misma cadena que C y D**, y sigue más allá de `0x0102` |
| F | **cap** a 0 desde 14700 (`1:14700:0:cap`) | sólo escribe mientras la salud esté por encima del objetivo | **17965**, KO del equipo propio | 0 | **la misma cadena que C, D y E** |

Cinco resultados:

1. **La derrota por KO del equipo propio está medida** (E): los tres miembros del jugador caen en
   turno y el combate termina **sin** que el flag de fin por tiempo se active, con el reloj todavía
   en 64. Es el final que `f5-arcade-flow-2026-10-11.md` §7 declaraba inalcanzable en las capturas.
2. **El final por tiempo también está medido, y distinguido del KO por el flag** (C y D: el bit
   `0x00040000` de `0x8C35BF24` se activa 1033 y 323 frames antes de la transición; en el final por
   KO de A y E ese bit **nunca** se activa). El muestreo del `frame` de arcade ganó esos dos campos
   en esta sesión (`clock_real` = `0x27CB78`, `timeover` = bit `0x00040000`).
3. **La cadena de derrota es la misma para las tres causas** (tiempo con P1 a 4, tiempo con empate a
   112, y KO del equipo propio): `0x0308 → 0x030C → 0x0304 → 0x0306 → 0x0005 → 0x0103 → 0x0000 →
   0x0008 → 0x0002 → 0x0004 → 0x0100 → 0x0008 → 0x0104 → 0x0102`. En estas cinco corridas, la
   continuación al combate siguiente (`0x0303`) sólo aparece en la que cierra con **KO del equipo
   rival entero** (A) y en los combates 1 y 2 de A. Es una regularidad **observada en este combate**,
   no una regla del modo: falta el router que la decide (§8.3) y repetirlo en otros combates.
4. **La cadencia del reloj queda medida en el contador real:** 92, 93 y 94 frames por tic (99 tics
   de 99 a 0 en C), y el reloj se inicializa a 99 unos 500 frames después de entrar a la escena de
   combate (51 → 99 en el 14199). Esto cierra la discrepancia declarada en
   `f4-ai-match-remaining-2026-10-11.md` §1.5 («91 frames observados contra 126 de recarga leída»):
   la lectura de 91 era la del espejo visible, y el tic real no es exactamente periódico
   (`92/93/94`), lo que apunta a un contador gobernado por el planificador y no por frame.
5. **El código que elige la pantalla está atribuido** (§7.bis): el fin de combate (`0x0308`) lo
   escribe el mismo camino en los dos desenlaces, y la palabra siguiente la escribe un **arnés**
   registrado dentro de `fn_8c0cdb98`: `0x8C06625C` (victoria → `0x030A`) o `0x8C0EAD2C`
   (no-victoria → `0x030C`), este último tras la guarda `(word de 0x8C27CA8A & 3) != 0`. Medido en
   las capturas: el byte de rango `0x8C27CA9C` pasa a 3 en la victoria, y el word `0x8C27CA8A` pasa a
   1 en las tres derrotas (KO propio y los dos finales por tiempo).
6. **La derrota también se conduce con un instrumento, si no compite con el juego** (F): el modo
   `cap` deja intacta la escritura del daño y con él el combate sí llega al KO del equipo propio
   (§7.ter), mientras que el pin denso lo bloquea (§4). El límite de la vía del plan no era el
   «contador de salud» sino la forma de escribirlo.

## 1. Instrumento y método

Tres piezas, dos de ellas nuevas:

- **El replay de arcade** ya existía (`KOFXI_ARCADE_REPLAY_INPUTS` + `KOFXI_ARCADE_CAPTURE_DIR`,
  `f5-arcade-flow-2026-10-11.md` §9.1) y el **pin de salud del punto activo** también
  (`KOFXI_POINT_HEALTH`, `recomp/devices/register_devices.cpp:203-227`, sobre
  `kofxi::apply_versus_point_health`). El control acepta ahora dos modos: `pin` (el de siempre,
  escribe el valor cada frame) y **`cap`** (`"lado:frame:valor:cap"`, escribe sólo mientras la salud
  del punto activo esté **por encima** del objetivo), que es el que no compite con la escritura del
  daño (§7.ter).
- **`scripts/make_arcade_replay_variant.py`** (nuevo) expresa una variante de una grabación como un
  directorio de sesión: las mismas entradas con un lado declarado inerte desde su frame (botones a
  cero, stick al centro) y el `instrumentation_environment` del pin. Verificado: reproduce byte a
  byte (`diff` sin diferencias) las `inputs.csv` de las sesiones que antes se armaban a mano.
- **`scripts/study_arcade_defeat_branch.py`** (nuevo) indexa las capturas y deja el resultado
  observable: la cadena de escena descompuesta en sus dos palabras, los límites de combate con
  reloj y flag, el inventario de objetos vivos por lado (altas y bajas), el registro del propio
  control (que el pin escribe en `stderr.txt`) y, si la corrida llevó `--trace-scene-dispatches`,
  los stores de escena/callback ya filtrados. No etiqueta resultados.
- **Los campos nuevos del muestreo de arcade** (`recomp/devices/versus.cpp:371-395`): sin ellos no
  hay forma de separar «cerró por tiempo» de «cerró por KO» ni de ver la decisión del router. El
  contrato temporal del `frame` ahora incluye `clock_real` (`0x27CB78`, el contador que
  `0x8C0A7C50-64` decrementa), `timeover` (bit `0x00040000` de `0x8C35BF24`, el que consume
  `0x8C0CB596`) y `result{side_bits,rank,gate}` (`0x8C27CA8A`, `0x8C27CA9C`, `0x8C369E19`), que son
  las banderas que lee el router de §7.bis.

Coste: ~12 s por 1000 frames de replay con `--keyframe-every 0`; 32000 frames ≈ 6 min, cinco corridas
en paralelo ≈ 8 min. `artifacts/` y `/tmp` están al límite: una corrida murió a media escritura de
`events.ndjson` durante este trabajo (misma firma que la nota de espacio del 13 de octubre), así que
las corridas de esta sesión se escribieron en `/home/tortita/.cache/kofxi-aw-defeat/`.

## 2. Control A: el binario actual reproduce la grabación

`r4a` (sin intervención, 21000 frames) reproduce los segmentos de escena de
`artifacts/arcade-runs/20261010T020041.480546Z` en los mismos frames:

| frame | escena | lectura |
|---|---|---|
| 1044 / 6786 / 13702 | `50463491` | los combates 1, 2 y 3 |
| 5870 / 12792 | `50529032` → `50856706` | cierre de los combates 1 y 2 (palabra `0x0302`) |
| 19570 | `50529032` | cierre del combate 3 |
| 19845 / 20078 | `50856714` / `50987778` | cierre (`0x030A`) y **pantalla de victoria** |
| 20653 | `50463491` | combate 4 |

El combate 3 del control cierra con **`timeover` = 0** y con las bajas de los tres miembros de P2
(`player2_slot0/1/2` en el JSON de evidencia): es el patrón del KO de equipo completo, y el único que
vuelve a `0x0303`.

## 3. El observable correcto en arcade: `actors[]`, no `fighters[]`

`fighters[side].object`/`char_id` es **siempre `0`/`255` para el lado de la CPU** en arcade, por
construcción: `active_object()` (`recomp/devices/versus.cpp:175-183`) exige el bit `0x100` del
descriptor, y un luchador de CPU de arcade lleva `0x200` (el mismo bit que documenta
`VersusCpuControl`, `recomp/devices/versus_resource_control.h:83-98`). Comprobado en el registro: en
el frame 15000 de la grabación, `fighters[1]` sale `object=0, char_id=255` con salud 112.

Esto **cierra la pregunta abierta** de `f5-arcade-flow-2026-10-11.md` §9.6 («sobre el campo vacío de
P2»): no era que el muestreo siguiera sólo al jugador 1, era el criterio de `active_object`. El
observable que trae **todos** los luchadores vivos es `actors[]` (`arcade_actors()`,
`recomp/devices/versus.cpp:185-230`), y de ahí salen las tablas de miembros de este documento. Aviso
de lectura: la tabla de objetos incluye objetos transitorios y algunos parpadean frame a frame
(el objeto caído alterna), así que una «baja» del inventario es un indicio y no una etiqueta.

## 4. Pin a 0 (B): el golpe llega, el relevo no

`r4b` = `--pin 1:14700:0`, 21000 frames. En el combate 3, que en A cierra en el 19569:

- el pin se aplica **6300 frames seguidos** (14700-20999) y su registro dice `point=0` en **todos**
  ellos, con dos escrituras efectivas (112→0 en el 14700 y 65535→0 en el **14853**);
- en el **14852** el golpe del rival deja el word en `-3` (`65533`) y en `-1` (`65535`) según lo que
  lee cada lector del frame (`read_range_trace` de `p5b`), y el pin lo devuelve a `0` en el 14853, así
  que desde ahí todo el mundo lee 0;
- el objeto del miembro activo de P1 queda en la **acción de caída** (`300`, alternando en la tabla)
  durante el resto de la ronda, con salud 0;
- la salud del punto activo de P2 (`fighters[1].health`, que sigue el slot `team+3`) no vuelve a
  cambiar tras el 14199;
- **no hay transición de escena** en 6300 frames, y el reloj sigue bajando (33 al final de la
  corrida) sin que el flag se active: la ronda ni se resolvió ni había llegado a su tiempo.

Lectura acotada: con la escritura densa de 0, el miembro cae pero **el punto activo no avanza**
(el registro del control lo mide directamente), y el combate no llega a su final dentro de la
ventana. No se afirma *por qué* el relevo no ocurre; §8.2 lleva el experimento que lo decide.

## 5. Pin positivo (C): la pelea sigue y acaba por tiempo

`r4c` = `--pin 1:14700:4`, 32000 frames:

- el pin se aplica 17300 frames con 15 escrituras efectivas: el juego escribe el valor dañado (`1`,
  `3`) y el pin lo devuelve a `4` al frame siguiente, así que **P1 no cae** y no hay cambio de
  miembro;
- el combate 3 dura **13702-25100**; el reloj llega a 0 en el 23976 y **el flag `timeover` se activa
  en el 24068** (1033 frames con el flag puesto) hasta la transición del 25101;
- la cadena posterior (palabra baja de cada escena; la alta es la palabra baja de la anterior):

```text
0x0308 (25101)   0x030C (25371)   0x0304 (25665)   0x0306 (26410)
0x0005 (26698)   0x0103 (26700)   0x0000 (27336)   0x0008 (27337)
0x0002 (27340)   0x0004 (27343)   0x0100 (28113)   0x0008 (30024)
0x0104 (30027)   0x0102 (30551)
```

- al final de la cadena hay un **montaje de combate nuevo**: en el frame 31040 la tabla de objetos
  trae miembros con `char_id` 15/16/17 en P1 y 3/4/5 en P2 (acción 256/261) mientras la escena sigue
  en `0x01040102`.

## 6. Control D: la salud al final no decide la cadena

`r4d` = `--pin 1:14000:112` **y** P1 inerte desde 14000, 32000 frames. Es el control que decide si la
cadena de C es «derrota por comparación de salud» o «final por tiempo»:

- combate 3: 13702-24385; el reloj llega a 0 en el 23971 y el flag se activa en el 24063 (323
  frames); **ningún miembro de P2 cae** y el word de P1 se queda en 112 (18000 frames de pin, 193
  escrituras efectivas: el registro del control muestra los golpes del rival —`before` 107, 101,
  108— repuestos a 112);
- la cadena de palabras posterior es **la misma que la de C**, palabra por palabra (con los frames
  desplazados):

```text
0x0308 (24386)   0x030C (24930)   0x0304 (26317)   0x0306 (27640)
0x0005 (27928)   0x0103 (27930)   0x0000 (28566)   0x0008 (28567)
0x0002 (28570)   0x0004 (28573)   0x0100 (29343)   0x0008 (31254)
0x0104 (31257)   0x0102 (31768)
```

Con P1 a 4 (C) y con P1 a 112 y empate (D) el juego entra la misma secuencia: en este par, el valor
de la salud en el momento del final no cambia la cadena.

**Corrección de método.** El registro de D también corrige una generalización de
`f5-arcade-flow-2026-10-11.md` §9.6/§9.7: allí se concluyó que «con P1 inerte el CPU no golpea», y en
D el CPU sí golpea a un P1 inerte (las 193 escrituras efectivas del pin son sus golpes). Lo que §9.6
midió es una propiedad de **aquel** combate (el 1 de esa grabación), no una regla del modo.

## 7. El final por KO del equipo propio (E): la derrota buscada

`r4e` = P1 inerte desde 13702, **sin pin**, 32000 frames. Es la vía natural que el punto 1 del reinicio
pedía («un guion con actores válidos»), y funciona:

| miembro de P1 | cae en | acción | el reloj entonces | `timeover` |
|---|---|---|---|---|
| slot 0 (Ash, `char_id` 0) | 15971 | 328 | 87 | 0 |
| slot 2 (Shen-woo, `char_id` 2) | 17032 | 322 | 75 | 0 |
| slot 1 (Oswald, `char_id` 1) | 18135 | 607 | 64 | 0 |

- el rival va relevando el ataque sobre cada miembro entrante (las acciones 304/305/308/314/330/357
  del nuevo miembro son las reacciones a los golpes) y **no pierde ningún miembro**;
- el combate termina en el 18541 con el reloj en **64** y con **`timeover` = 0 en todos sus
  frames**: es un final por KO, no por tiempo;
- la cadena posterior es la de C y D (`0x030C` en el 19086, `0x0304` en el 20473, `0x0306`, `0x0005`,
  `0x0103`, … hasta `0x0102` en el 25937) y **continúa más allá**: `0x0103` (27915), `0x0000`
  (28550), `0x0002` (28551), `0x0004` (28554) — otra vez hacia un montaje nuevo (en el 26415 la
  tabla trae `char_id` 9/10/11 y 15/16/17).

Con esto la rama de derrota del modo arcade queda **medida en sus tres disparadores** (tiempo con
desventaja, tiempo con empate, KO del equipo propio) y con el observable que la distingue del fin
ganador: la cadena de escenas tras el combate, no sólo el marcador de salud.

## 7.bis La causa del final: qué código escribe cada pantalla (atribuido)

Con `--trace-scene-dispatches` (que registra los stores con PC exacto, PR y valor) sobre las mismas
dos corridas, la cadena deja de ser sólo observable y queda atribuida. Los eventos filtrados están en
`dispatch_trace` del JSON de evidencia.

| paso | victoria (`p2a`) | derrota por KO propio (`p2e`) | final por tiempo (`p4c`) |
|---|---|---|---|
| fin de combate: registro de la continuación | `0x8C0D1D60` en 19569, llamante `0x8C0CDA68` | **el mismo** `0x8C0D1D60` en 18541, llamante `0x8C0CDA68` | — |
| dispatcher `0x8C0CD9C4` + selector `0x8C0CDA06` | sí, selector = **1** | sí, selector = **1** | sí |
| palabra del fin de combate (setter `0x8C0950CC`) | `0x0308` en 19570 | `0x0308` en 18542 | `0x0308` en 25101 |
| arnés registrado para la pantalla siguiente | `0x8C06625C` en 19844, llamante **`0x8C0CE3D4`** | `0x8C0EAD2C` en 19085, llamante **`0x8C0CE5C0`** | `0x8C0EAD2C` en 25370, llamante **`0x8C0CE5C0`** |
| palabra escrita por ese arnés | `0x030A` (778) en 19845 | `0x030C` (780) en 19086 | `0x030C` (780) en 25371 |
| banderas medidas en el frame anterior | `rank` `0x8C27CA9C` 0→**3** (19844) | `side_bits` `0x8C27CA8A` 0→**1** (19085) | `side_bits` 0→**1** (25370) |

Los dos arneses son idénticos de forma: llaman al setter `0x8C0950CC` con una constante
(`fn_8c06625c`, `kofxi_part_05.cpp:55750` → 778; `fn_8c0ead2c`, `kofxi_part_14.cpp:9337` → 780) y
luego encadenan sus propias llamadas. El que registra a uno u otro es el router `fn_8c0cdb98`
(`kofxi_part_12.cpp`): el bloque de victoria en `0x8C0CE3CA`/`0x8C0CE3D4` —al que saltan cinco ramas
que escriben 1..5 en `0x8C27CA9C`— y el bloque de derrota en `0x8C0CE5B6`/`0x8C0CE5C0`, **guardado
por `mov.w 0x8C27CA8A; tst #3; bt <sin registro>`**, es decir registra `0x8C0EAD2C` sólo si
`(word de 0x8C27CA8A) & 3 != 0`.

Lo medido encaja con esa guarda: en la victoria `side_bits` es **0** y el camino tomado es el del
rango (que escribe 3); en las tres derrotas `side_bits` pasa a **1** un frame antes de que se escriba
la pantalla. Dos consecuencias:

1. **El final por tiempo y el KO del equipo propio convergen en el mismo arnés y la misma palabra**
   (`0x8C0EAD2C` → `0x030C`), con el mismo llamante `0x8C0CE5C0`, así que la coincidencia de la
   cadena en C, D y E no es una coincidencia de tabla: es el mismo código.
2. La palabra de pantalla **no identifica por sí sola la causa** (tiempo contra KO): lo que la
   identifica es el par (bandera, arnés). El flag `timeover` sí distingue el tiempo del KO.

## 7.ter El cap (r5f): la derrota conducida por instrumento, sin romper el relevo

El pin denso del §4 fallaba por **orden dentro del frame** (§8.2). El modo nuevo
`KOFXI_POINT_HEALTH="1:14700:0:cap"` sólo escribe mientras la salud del punto activo esté **por
encima** del objetivo, así que la escritura del daño queda intacta. Corrida `r5f` (32000 frames):

- el cap escribe **3 veces en toda la corrida** (14700: 112→0; y ya en montajes posteriores, 23695 y
  29519), frente a las 6300 del pin: no compite con el juego;
- el combate 3 termina en **17965 con `timeover` = 0** (final por KO, no por tiempo) y entra la
  cadena de derrota: `0x030C` en 18224 → `0x0304` (18517) → `0x0306` → `0x0005` → `0x0103` … → `0x0102`
  (23195) y continúa;
- los miembros de P1 caen en turno —slot 0 con el cap, slots 2 y 1 en 16561 y 17647—, es decir **el
  relevo sí ocurre**: es el mismo desenlace que la corrida natural `r4e` (18541, `timeover` = 0), por
  otra vía.

Contraste con el pin del §4: el pin denso deja el combate sin resolver en 6300 frames y el punto
activo sin avanzar; el cap llega a la derrota. Lo que cambia no es el valor escrito sino **si el
instrumento escribe encima de lo que el juego acaba de escribir en ese frame**.

## 7.quater Quién escribe cada bandera del resultado (medido)

El punto 3 de §8 pedía *quién escribe* las banderas que el router lee y *con qué condición*. Se añadió
al sondeo una traza de palabra vigilada (`KOFXI_UNI_WATCH_WORDS`, que registra cada escritura con PC,
valor viejo y valor nuevo, sólo cuando el valor cambia) y se corrieron las tres variantes que ya
existían: victoria (`/tmp/aw2/a`, 20200 frames), derrota por KO propio (`/tmp/aw2/e` = E de §7, 19200)
y final por tiempo (`/tmp/aw2/c` = C, 26000). Las tres terminan el combate 3 (`rc=0`).

| bandera | quién la escribe (PC) | condición medida | victoria | KO propio | tiempo |
|---|---|---|---|---|---|
| `0x8C27CA8A` bit 0 (el que el router prueba con `& 3`) | `0x8C0CED3C`: `r0 = read16(0x8C27CA8A) \| 1` y `write16` | la llamada `0x8C0EB008(*(0x8C27CBE8 + lado*0x1F8))` devuelve `<= 9` | **no se escribe nunca** | 0 → 1 en el frame **19085** | 0 → 1 en el **25370**, y `0x8C0EAE24` la devuelve a 0 en el **25662** |
| byte **alto** de `0x8C27CA9C` (esto es, `0x8C27CA9D`) | `0x8C0CD7C8`: lee el byte, `add #1`, escribe | incrementa en los combates 1 y 2 (ganados) y llega a 3 **sólo en la victoria**; condición exacta por identificar | 1 (f5844), 2 (f12766), **3** (f19544) | 1 (f5844), 2 (f12766) | 1 (f5844), 2 (f12766) |
| byte **bajo** de `0x8C27CA9C` | ramas del brazo de victoria: `0x8C0CE37E` escribe 2, `0x8C0CE388` escribe 3 | la rama que toma el router | **3** en el f19844 | no | no |
| `0x8C27CA96` | `0x8C09491E` | sólo la inicialización del arranque | 0 → `0xFFFF` en el f40 | igual | igual |

**Lo que esto resuelve**

1. **`0x8C27CA8A` no es «el equipo del jugador está KO».** Es la bandera con la que el flujo marca que
   **este lado cierra el combate como derrota**: se pone igual en el final por tiempo (donde ningún
   miembro cayó) y en el KO propio, **desde el mismo PC**, un frame antes de que se registre el arnés
   de derrota. La **causa** (tiempo contra KO) no está en esta bandera: está en `timeover`, como §7.bis
   ya tenía medido.
2. **La palabra `0x8C27CA9C` lleva dos bytes distintos**, y conviene no mezclarlos: el **byte bajo**
   (`0x8C27CA9C`) lo escribe el **brazo de victoria** (2 en `0x8C0CE37E`, 3 en `0x8C0CE388`, medido en
   el frame 19844), que es justo lo que §7.bis ya tenía atribuido; y el **byte alto**
   (`0x8C27CA9D`) lo incrementa `0x8C0CD7C8` al cerrar los combates 1 y 2, y **sólo** llega a 3 en la
   corrida de victoria (en las dos derrotas del combate 3 se queda en 2). Es decir: sube con los
   combates que **avanzan**, y la condición exacta de esa guarda (`0x8C0CD7C8`) queda por identificar.
   El «3» del frame 19544 es ese byte alto; el del 19844 es el byte bajo del brazo de victoria.
3. `0x8C27CA96` sólo recibe la escritura de inicialización (`0xFFFF` en el frame 40) en las tres
   corridas: el bloque `0x8C0CE8A0` que §8 señalaba como candidato no escribe ninguna de las banderas
   vigiladas en estos finales.

**Y la tabla que decide esa condición está identificada** (leída de una instantánea real de la corrida
de derrota por KO, `keyframe-0000019086.ram`, en little-endian como corresponde al SH-4):

```text
[0]  ids=[0,1,2]    nombre="SNK"  +10=0  umbral=1000000
[1]  ids=[3,4,5]    nombre="SNK"  +10=0  umbral= 900000
[2]  ids=[6,7,8]    nombre="SNK"  +10=0  umbral= 800000
...                                       (baja de 100000 en 100000)
[9]  ids=[27,28,29] nombre="SNK"  +10=0  umbral= 100000
```

Cada registro de 16 bytes es `{3 char_id (tres u16), un nombre de 4 B (`"SNK\0"`), un u16 a cero, un umbral de 4 B}` y el valor con el
que se compara es **`team+0x44`** (`0x8C27CBE8`): en esa instantánea vale **1 179 100** para el lado 1 y
**259 300** para el lado 2. `0x8C0EB008` devuelve el índice del **primer** registro cuyo umbral es
`<=` el valor (y 10 si ninguno lo es), así que la condición `<= 9` significa, en estos datos:
**«el valor del lado alcanza al menos el último peldaño (100 000)»**.

`[INFERENCE]` (por la forma de los datos, no por leer el código que la usa): la tabla es el **cuadro de
puntuaciones por defecto** —diez entradas con equipo de tres personajes, nombre `"SNK"` y umbrales de
1 000 000 a 100 000— y el valor comparado es la **puntuación del lado**. Si eso es así, la bandera
`0x8C27CA8A` bit 0 marca «la puntuación de este lado entra en el cuadro», que es una condición de
*puntuación*, no de salud ni de resultado: eso explica que se ponga igual en el KO propio y en el final
por tiempo (donde la puntuación también está) y que no se toque en la victoria. Lo **medido** es la
tabla, el valor comparado, el umbral mínimo y la condición; el nombre «cuadro de puntuaciones» es la
lectura que encaja con esos datos y queda como inferencia declarada.

**Límite**: son las tres variantes del mismo replay, todas cerrando el combate 3, y la traza sólo
registra cambios de valor (una reescritura idéntica no aparece). Nada de esto acredita equivalencia
C-vs-SH-4 (§8.6).

## 8. Lo que queda abierto

1. **La etiqueta visual de cada pantalla de la cadena** (`0x030C`, `0x0304`, `0x0306`, `0x0005`,
   `0x0103`, `0x0100`, `0x0104`, `0x0102`…): no hay captura visual ni mapa de escenas. Lo medido es
   la cadena y su repetición entre causas, no el nombre de cada pantalla.
2. **Por qué el pin a 0 bloquea el relevo: el instrumento, no el valor.** Lo observado, con
   `KOFXI_UNI_READ_RANGE=8c27cca8:8c27ccac` (ventana 14840-14870):

   | corrida | valor del word en el frame del golpe (14852) |
   |---|---|
   | control (`p5a`, sin pin) | 112 → **105** (positivo) |
   | pin a 0 (`p5b`) | 0 → **-3** (`65533`) → **-1** (`65535`) y `0` desde el 14853 (el pin reescribe) |

   Y el contraste que sí decide: el modo **`cap`** (§7.ter), que **no** reescribe lo que el juego
   acaba de escribir, sí llega al relevo y a la derrota. Conclusión acotada: el pin denso
   **sobrescribe en el mismo frame** el valor del daño, y eso es lo que impide el desenlace.

   **El lector queda atribuido a nivel de instrucción (15 de octubre)**: lecturas de 16 bits en `+8` y
   `+10` de `r3` desde `0x8C07719x`-`0x8C0773Cx` (ver §8.2). Lo que sigue es el texto original del 13
   de octubre:

   Lo que no quedaba atribuido era **el lector puntual**. Los eventos de `read_range` traen `read_pc = 0` en
   todas las filas (el hook lo deja a cero fuera de las instrucciones etiquetadas:
   `"read_pc":"exact-when-tagged-otherwise-zero"`) y el registro **incluye las lecturas del propio
   host**, que conservan el `pr` del invitado; por eso `pr` no identifica al libro de KO y no se
   afirma que ese código leyera salud ni que viera 0. Atribuirlo exige trazarlo desde el lado
   invitado con PC exacto.

   **Arreglado el 15 de octubre, en su parte acotada.** El campo sale de
   `sys.memory.read_instruction_pc`; el parche `0017-uni-read-instruction-pc.patch` añadía
   `ReadPcScope` y `read8/16/32/64_at(pc, addr)` y reescribía `m.read<width>(` a `read<width>_at(pc, ...)`
   **dentro de cinco rangos UNI**, pero el parche `0022-fast-main-ram-reads.patch` cambió el lowering a
   `m.read<width>_fast(` y el matcher dejó de coincidir: el código generado no llevaba **ninguna**
   lectura con PC (0 apariciones frente a 82877 `read*_fast`). El parche nuevo
   `0028-uni-fast-reads-keep-pc.patch` extiende ese mismo bucle a las dos formas y, tras reconfigurar y
   regenerar, el código lleva **10402 lecturas con PC** dentro de los cinco rangos y **82877 lecturas
   rápidas intactas fuera**: la marca sigue acotada a los rangos, que es lo que el comentario del
   parche 0017 ya decía. Las escrituras ya iban etiquetadas (el parche 0019 las etiqueta todas).
   **Efecto en el artefacto**: el binario cambia (`build/recomp/games/kofxi/kofxi_boot`), y las
   corridas versionadas de F6/F7 y las matrices quedan con su `binary_sha256` anterior; el cambio es de
   *accesor* (mismo valor leído, con el PC alrededor), no de semántica.
   **El lector, atribuido y validado (15 de octubre).** Con la ventana
   `KOFXI_UNI_READ_RANGE=8c27cca8:8c27ccac` sobre el replay **sin pin**, la traza da **32190 filas** en
   4199 frames (valores 112 en 30265 y 111 en 1925). En la primera corrida `read_pc` era 0 en todas
   (los `ctx_pc` se concentraban en `0x8C076F2A`, `0x8C0A7784` y `0x8C076F24`, que resultaron ser
   **contexto retenido de los llamantes**, no los lectores). Tras etiquetar los tramos candidatos
   (`0x8C076E00..0x8C077500` y `0x8C0A7700..0x8C0A7900`, parche
   `0029-uni-read-pc-ko-candidate-ranges.patch`) y repetir la corrida **23794 de las 32190 filas traen
   `read_pc`**, y todos caen dentro del tramo etiquetado:

   | `read_pc` | veces | instrucción |
   |---|---|---|
   | `0x8C077266` | 4197 | `mov.w @(8,r3),r0` en `fn_8c07720e` (precedida de un `mov.w r0,@r2` en el 0x8C077262) |
   | `0x8C07719A` | 3850 | `mov.w @(10,r3),r0` |
   | `0x8C0771A0` | 3850 | `mov.w @(8,r3),r0` |
   | `0x8C0773A8`..`0x8C0773C6` | 1925 cada una | dentro de `fn_8c07731a` |

   Es decir: **el word de la ronda se lee con lecturas de 16 bits en `+8` y `+10` del puntero que lleva
   `r3`**, desde el código de `0x8C07719x`-`0x8C0773Cx`. Los candidatos por `ctx_pc` quedan
   **descartados** como lectores. Las 8396 filas restantes sin `read_pc` son lecturas de fuera de los
   tramos etiquetados (o del host): no se atribuyen. El parche 0029 quedó **estrechado** al tramo que sí lee
   (`0x8C077000..0x8C077500`): el candidato `0x8C0A77xx` no dio ninguna lectura y se deja fuera para no
   pagar el accesor sin motivo. Tras reconstruir, el código generado conserva las lecturas `_at` de
   `0x8C07719A` y `0x8C077266` (2 apariciones) y **ninguna** en `0x8C0A77xx` (0), así que la
   atribución del lector sigue en pie.
   **Efecto en el artefacto**: el binario cambió otra vez (0028 y 0029 tocan el emisor); las corridas
   versionadas conservan su `binary_sha256` anterior. El cambio es de *accesor* (mismo valor leído),
   no de semántica.
## 7.quinquies Divergencia con la grabacion del 10 de octubre: una causa aislada y otra no

Comparado el flujo del replay actual (HEAD) con la grabacion
`artifacts/arcade-runs/20261010T020041.480546Z` —**grabacion del recomp** (`mode=record`, binario
`build/recomp/games/kofxi/kofxi_boot`, SHA `50205486...`), no captura de la maquina original; el alcance
de compararla esta en `f3-arcade-capture-2026-10-10.md`. Campos comunes del evento de frame, 33446
frames:

| corrida | primera divergencia | lectura |
|---|---|---|
| HEAD con el entorno por defecto | **f1894**: `cycles` 6320903284 vs 6320903515 (+231), `pc` y registros distintos | causa **aislada abajo** |
| HEAD con `KOFXI_C_FUNCS=none` | **f4680**: solo el contador de `cycles` empieza a derivar (+4, +8, -7, +16...), y desde ahi otros campos arrastran; 10645 frames divergen | causa **no es una regresion de `b71e768`** (17-Oct); sigue abierta y confundida por arquitectura/ventana/audio; ver `f4-f4680-cross-arch-2026-10-17.md` |

**Causa de la primera, aislada**: la dan los **overrides de C por defecto**. El A/B del 15 de octubre
(mismo arbol, mismo entorno, misma flash, 1900 frames) mostro que los parches 0028/0029/0030 **no**
cambian los eventos, y la corrida con `KOFXI_C_FUNCS=none` reproduce la grabacion **hasta el f4679**
frente al f1894 con el entorno por defecto. Es decir: el `env={}` de los `session.json` **no fija el
valor por defecto de una revision a otra**, y en HEAD el defecto ya no es la linea base traducida
(`f4-mechanic-matrix-spec.toml` lo dice para la base de las celdas: `KOFXI_C_FUNCS=none`).

**La segunda queda sin aislar** en el momento de esta nota: con la linea base, el estado del invitado
coincide campo a campo hasta el f4680 y ahi empieza una **deriva de ciclos** de unos pocos por frame.
No es la misma clase que la primera (alli `pc` y registros cambian en el mismo frame). Se sospecho de
los parches del emisor (`0022-fast-main-ram-reads`, `0023-returning-rte-fastpath`,
`0027-emitter-store-scan-fixes`), que tocan como se emite el codigo y por tanto que incrementos de
`c.cycles` quedan. Era `[INFERENCE]`, no medido.

**Correccion (17 de octubre de 2026)**: la sospecha sobre `b71e768` queda **descartada en este
alcance**. `b71e768^` y `b71e768` producen streams de eventos **identicos** en 6000 frames en x86-64,
y HEAD conserva esos mismos campos compartidos; la divergencia f4680 aparece al compararlos con la
grabacion, hecha en **Apple M2 Pro (aarch64)**. Eso no aisla la causa: arquitectura, ventana/audio,
binario exacto y compilador cambian a la vez. Se descarta la regresion de los parches 0021/0022/0023
y posteriores en este alcance, pero la causa sigue abierta. Evidencia, comandos y limites en
[`f4-f4680-cross-arch-2026-10-17.md`](f4-f4680-cross-arch-2026-10-17.md). No usar esta grabacion para
bisecar diferencias de ciclos; la siguiente medicion util es una grabacion x86-64 del mismo guion con
la misma configuracion (o ejecutar el build en aarch64 con esa configuracion).

**Nota de metodo, medida dos veces**: bisecar **subconjuntos de parches no vale**. Quitar los diez
(0018-0027) hace fallar la configuracion, y quitar **uno solo** (0023) tambien: la serie tiene
dependencias entre parches, asi que ningun subconjunto es una unidad valida. La unidad correcta es una
**revision completa** con su propio build.
Para esa via, el primer escalon ya esta localizado: los parches **0021, 0022 y 0023** entraron en el
mismo commit, `b71e768` («Fix redundant RTE unwinding and document KOF XI performance»), de modo que el
corte valido es un build de `b71e768^`. **Ejecutado el 17-Oct**: el corte sigue divergiendo en f4680,
y `b71e768` produce exactamente el mismo stream que su padre; la causa no es ese commit. Ver
`f4-f4680-cross-arch-2026-10-17.md`. Aviso de entonces: la serie de un commit viejo
tiene que aplicar sobre la **revision del submodulo que ese commit fija**, que aqui esta compartida, asi
que un build historico exige ademas poner `third_party/dream-recomp` en su SHA anclado.
**Nota de espacio y cuota (15 de octubre)**: `/tmp` es un tmpfs de 3.1 GB y la extraccion del arbol
historico murio ahi; al repetirla en el sistema de ficheros raiz, el propio `cat` de un fichero de
mensaje respondio «Disk quota exceeded»: **la cuota del usuario estaba llena**, no solo `/tmp`. Se
liberaron ~10 GB podando los directorios crudos de esta sesion en
`/home/tortita/.cache/kofxi-aw-defeat/` (`scratch`, `cost`, `boundary`, `reads`, `calls`, `cpu`,
`fullflow`, `seltrace`, `flags`, `shift-corpus`): sus cifras y sus conclusiones quedan en este documento
y en los JSON, y las ordenes para regenerarlos tambien. El arbol historico (`~/w-old`, 398 MB) se habia
extraido bien; se borro al liberar espacio y hay que rehacerlo. El submodulo se enlaza desde el repo
principal y su SHA anclado es el mismo en `HEAD` y en `b71e768^` (`51a148c7...`), asi que la serie vieja
aplica sobre la misma revision.
**Causa del fallo de configuracion, medida**: el compilador escribe sus temporales en `/tmp` y ahi la
cuota esta agotada, asi que **cualquier build fresco** muere en la comprobacion del compilador:

```
testCCompiler.c:11:1: fatal error: error closing /tmp/cchIlJpg.s: Disk quota exceeded
```

Arreglo: `TMPDIR=/home/tortita/tmp-build` (en el sistema de ficheros raiz) y repetir. Con eso el build
historico de `b71e768^` arranca. La corrida de 6000 frames con `KOFXI_C_FUNCS=none` y su comparacion
se completaron el 17-Oct; el resultado es que `b71e768^` y `b71e768` son identicos entre si y ambos
difieren de la grabacion aarch64 desde f4680.


**Consecuencia de alcance**: todas las corridas de arcade del 13-15 de octubre (incluidas la validacion
del lector de `0x8C27CCA8`, la traza de llamadas y la del selector) usan el mismo defecto y son
comparables **entre si**; para hablar de equivalencia hay que fijar `KOFXI_C_FUNCS=none`, y con ese
ajuste el flujo reproduce la grabacion hasta el f4679.

4. **La reaparición de `50856708` (`0x0304`) que §9.7 atribuía a una corrida inerte** no se
   reproduce aquí: en estas corridas el `0x0304` aparece **después** de `0x030C`, dentro de la
   cadena, y no como palabra de cierre. §9.7 no se ha vuelto a correr; sus números no son
   comparables sin rehacerlo.
5. **El pin sigue siendo un instrumento del host.** Que C y D coincidan con E (que no lleva pin)
   es lo que permite hablar de la cadena sin atribuirla al instrumento; el valor del pin, en cambio,
   sí cambia cómo acaba el combate (4 → tiempo; 0 → sin final).
6. **Límite contractual del artefacto y de los runners:** estas corridas **no acreditan equivalencia
   C-vs-SH-4** de contexto CPU, RAM global, interrupciones ni ciclos. Son replays de la grabación con
   el arranque por defecto del recomp y un muestreo ampliado (`clock_real`, `timeover`), no celdas
   diferenciales base/candidato como las de `f4-mechanic-matrix-spec.toml`; ninguna fila de la matriz
   F4 queda aceptada por este documento.

## 9. Reproducción

```sh
# variante: un lado inerte y/o el pin de salud del punto activo
python3 scripts/make_arcade_replay_variant.py \
  --source artifacts/arcade-runs/20261010T020041.480546Z --out /tmp/var --pin 1:14700:4
python3 scripts/run_recomp_arcade.py --replay /tmp/var --out /tmp/run --max-frames 32000 \
  --headless --keyframe-every 0 --allow-binary-mismatch

# índice de lo observado: cadena de escena, combates con reloj y flag, miembros, control
python3 scripts/study_arcade_defeat_branch.py /tmp/run --out /tmp/run.json
```

Evidencia versionada: `docs/research/runtime/f4-arcade-defeat-branch-2026-10-15.json`.
