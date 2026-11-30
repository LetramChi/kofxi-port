# F5: hasta dónde llega el flujo de partida en las capturas de arcade (11 octubre 2026)

> **Actualización (22-oct-2026)**: el flujo del arcade ya se ha **visto** (con
> el arnés visual): el arranque, la pantalla de VS, la carga del escenario, el
> combate, el fundido de la transición de ronda y la pantalla de "NEXT STAGE".
> Ver [`arcade-visual-flow-2026-10-22.md`](arcade-visual-flow-2026-10-22.md).
> Esta nota sigue siendo la del **índice en RAM** del flujo, que es lo que
> resume los 21 segmentos de escena y los cinco combates.

Primer dato objetivo del lote F5 («Cerrar arranque, attract, créditos, selección, orden/líder,
carga de escenario, cambios de ronda, KO, victoria, continue, final y retorno a menús»). Se
indexa la captura de arcade más larga que hay en el repositorio sin inferir nada del marcador:
solo cambios de escena y cruces de salud.

Evidencia: `docs/research/runtime/f5-arcade-progression-2026-10-11.json`, producida por
`scripts/study_recomp_arcade_progression.py` sobre
`artifacts/arcade-runs/20261010T020041.480546Z/events.ndjson`.

## 1. Lo que la captura sí recorre

`33446` frames, **21 segmentos de escena**, desde el arranque hasta el final de la captura. La
forma de la secuencia (valor de escena, primer frame):

| segmentos | escena | lectura |
|---|---|---|
| 0..42 | `0` (pc `0x8C0102AA`) | arranque |
| 43..47 | `7` | transición de arranque |
| 48..162 | `459265`, `33620736` | logos/attract |
| 163..1043 | `50332417`, `50397954` | menús (con créditos: la placa registra `coin_pulses=2`) |
| 1044..5869 | `50463491` | **combate 1** |
| 5870..6237 | `50529032` / `50856706` | transición de ronda |
| 6786..12791 | `50463491` | **combate 2** |
| 13702..19569 | `50463491` | **combate 3** |
| 20653..26991 | `50463491` | **combate 4** |
| 28290..33445 | `50463491` | **combate 5** (la captura termina aquí) |

Es decir: arranque, attract, créditos, selección, carga de escenario, **cinco combates** y las
**transiciones de ronda** intermedias están recorridas y son reproducibles.

## 2. Lo que la captura no recorre

`positive_to_zero_health = 0` y `actor_positive_to_nonpositive_signed16_health = 0`: en 33 446
frames **ningún luchador cruza la salud a cero**. Las rondas de esta captura terminan por
**tiempo**, no por KO. Por tanto quedan sin evidencia de recorrido:

- el **KO** y lo que dispara (entrada del siguiente miembro del equipo, cierre de ronda por KO);
- **victoria/derrota** como resultado calculado;
- **continue**, **final** y **retorno a menús**.

## 3. Cómo cerrarlo

El conductor de versus ya puede forzar la salud del punto activo: la orden `health` de
`[[health]]` (escrita con `kofxi::apply_versus_point_health`, `kofxi::VersusPointHealth`) escribe
la misma palabra que el muestreador publica como `health` y registra un evento
`point_health_override` para que la intervención quede auditada. Con ella:

1. `recomp/scenarios/f4-teams-tag-ko.toml` fuerza a cero la salud del jugador 2 en el frame 60 y
   deja al jugador 1 sin pulsar nada: el observable es el `point` (miembro activo) y el `char_id`
   de cada lado, para ver si al caer entra el siguiente miembro.
2. Repetir el forzado hasta agotar los tres miembros lleva la partida al cierre de combate, que es
   donde aparecen victoria/derrota y el retorno a menús.

Eso convierte el flujo de KO/victoria/final en algo reproducible con el mismo instrumental que el
resto de la matriz, sin depender de jugar una ronda entera.

## 4. Límites

- Una captura, un recorrido. Los cinco combates son del mismo modo de arcade; no se distinguen
  aquí victorias, derrotas ni continuaciones porque ninguna ocurrió.
- El índice se apoya en cambios de escena y salud; no identifica por sí solo qué escena es el
  «continue» o el «final». Eso se fija cuando un recorrido los alcance y se pueda anotar el valor
  de escena correspondiente.

## 5. Hito de F6: el juego corre sin el interprete de desarrollo

El gate de la fase F6 («construir con `DREAM_DEV_INTERPRETER=OFF`; cualquier destino pendiente debe
producir un diagnostico explicito») **pasa** con el arreglo del emisor del 11 de octubre
(`recomp/patches/0027-emitter-store-scan-fixes.patch`).

Antes del arreglo, ese mismo binario se detenia en el primer destino sin traducir:

```
fault: untranslated call target 0x8c0a9d9c from pc 0x8c0bebdc
```

y `0x8C0A9D9C` era exactamente el candidato que el plan nombraba como pendiente, excluido del
traductor porque el emisor no terminaba con el. Con el bucle de almacenes acotado, la build sin
interprete recorre el escenario completo:

- `build/nointerp/games/kofxi/kofxi_boot` con `recomp/scenarios/f4-teams-tag-leader-third.toml`:
  **200 frames de pelea completados, 200 muestras, cero fallos de destino sin traducir**
  (`artifacts/versus/nointerp-gate2/`).

Es la salida intermedia que pedia el plan («build estatico jugable sin interprete en los casos
aceptados») para los casos cubiertos por la matriz. Los que quedan son los otros blancos conocidos
(`0x8C0645xx..0x8C0647xx`, bloques interiores) y las rutas de la matriz que aun no se han corrido
en esta configuracion.

### El corpus aceptado entero, sin interprete (11 octubre 2026)

El gate no se quedo en un escenario: la matriz de mecanicas F4 **tal como estaba entonces (20
celdas)** se corrio contra el binario sin interprete (`--binary
build/nointerp/games/kofxi/kofxi_boot`, registro en
`docs/research/runtime/f6-nointerp-matrix.json`). Las celdas añadidas despues no estan acreditadas
en esa configuracion; ver el limite anotado en
`2026-10-12-pausa-y-punto-de-reinicio.md`.

| | con interprete | sin interprete |
|---|---|---|
| celdas aceptadas | 20 de 20 | **20 de 20** |
| filas con 0 frames de diferencia de ciclos | 14 | **14** |
| filas con 1-9 frames | `f4-input-priority` 1, `f4-combos-shen-supercancel` 5, `f4-contact-shen-grab` 5, `f4-input-window` 8, `f4-input-charge-threshold` 9, `f4-input-charge-retention` 9 | identicas |

Es decir: el mismo corpus aprobado se comporta igual y **mide los mismos tiempos** sin el
interprete de desarrollo, que es la condicion que el plan pone para la salida intermedia de F6.
El conductor de la matriz gano un `--binary` para poder repetirlo.

Lo que sigue faltando en F6 son los otros blancos conocidos (`0x8C0645xx..0x8C0647xx`, bloques
interiores) y las rutas que la matriz no visita.

## 6. El final de combate alcanzado en versus (12 octubre 2026)

Con el reloj de ronda localizado y su disparador medido (seccion 5 y
`f4-round-end-trigger-2026-10-11.md`), el conductor de versus ya puede agotar la ronda a voluntad y
la partida avanza sola. Escenario `recomp/scenarios/f4-ai-match-timeout.toml`, corrida en
`artifacts/versus/match-test/` (2400 frames, el reloj agotado en los frames 60, 800 y 1600):

| frame | escena | `timeover` | lectura |
|---|---|---|---|
| 0 | 50463491 | 0 | combate (el mismo valor que en las capturas de arcade) |
| 137 | 50463491 | 1 | el reloj real desborda y el juego pone el flag |
| 433 | 50529030 | 1 | transicion de ronda (el indice de arcade la tiene como 50529032) |
| 721 | 50724869 | 1 | escena siguiente |
| **724** | **328193** | 1 | pantalla final: ahi se queda las 1676 muestras restantes |

Dos cosas quedan medidas y una no:

- **El combate de versus se cierra con un solo final de ronda**: la partida pasa a la pantalla final
  en el frame 724 y ya no vuelve al combate. Los agotamientos posteriores (800 y 1600) no tienen
  efecto porque el reloj de esa escena no es el de combate.
- **El flag de fin por tiempo no se limpia**: se queda en 1 el resto de la corrida.
- **Lo que no se ha identificado es que pantalla es `328193`** (y `50724869` antes): no aparecen en
  el indice de las capturas de arcade, que nunca salieron del combate. El candidato para
  identificarlas es el selector de escena recuperado (`0x8C0CD84C`, que convierte los bits de
  resultado en los retornos 1/2/4/6/7 documentados en `f4-scene-continuation-selector-2026-10-10.md`),
  y esta escrito como la siguiente comprobacion.

Con esto el flujo de F5 deja de ser una lista de escenas esperadas: el combate, el final de ronda
por tiempo y el paso a la pantalla final son alcanzables y reproducibles en versus, con la escena
como observable por frame.
## 7. Salida del combate y cambio de escena tras los menus: medido, sin etiquetar

**Correccion.** Una version anterior de esta seccion llamaba Player Select a `328193` y menu a las
escenas siguientes, citando `arcade-entry-2026-09-23.md:50`. Esa cita estaba leida al reves: el
documento dice lo contrario -«La evidencia **si descarta** que `0x0201` sea suficiente para
identificar Player Select, porque `0x0201` ya fue observado durante la pelea demo Benimaru-Terry»- y
ademas este mismo documento etiqueta `33620736` como logos/attract en su seccion 1. Se corrigen las
dos cosas y se conserva solo lo que la corrida mide.

Lo medido, con `recomp/scenarios/f4-ai-match-timeout.toml` (sin input,
`artifacts/versus/match-test/`) y `recomp/scenarios/f4-ai-match-return.toml` (con input del jugador
1 a partir del frame 730, `artifacts/versus/match-return/`):

| frame | escena | con input | lectura acotada |
|---|---|---|---|
| 0..432 | 50463491 | igual | combate |
| 433 | 50529030 | igual | tras el flag de fin por tiempo |
| 721 / 724 | 50724869 / 328193 | igual | el juego sale del combate y **se queda** aqui 1676 muestras |
| 917 | - | **33620736** | **cambia** al pulsar: el input mueve esta pantalla |
| 1218 | - | **50332417** | vuelve a cambiar |

Es decir: (a) el combate **se cierra** con un final de ronda por tiempo; (b) el juego **sale a una
pantalla** (`328193`) donde sin input **no pasa nada**; (c) con input **la escena cambia** dos veces
mas, a valores que el indice de las capturas de arcade registra (`33620736` en su segmento de
logos/attract y `50332417` en el de menus), o sea **escenas del juego** y no un estado propio de
versus.

Lo que **no** esta establecido y no se reclama: **que** pantalla es `328193` ni cuales son las dos
siguientes. `0x0201` esta explicitamente descartado como identificador suficiente de Player Select
por la evidencia del repositorio, y `33620736` esta etiquetado como logos/attract en la seccion 1,
asi que llamar «Player Select» o «menu» a nada de esto seria atribuir etiquetas que la evidencia no
sostiene. Lo que la corrida acredita son **cambios de escena** y que el input los produce, no
victoria, continue, final ni Player Select.

Lo que sigue abierto del tramo: etiquetar esas escenas (la ruta es el selector `0x8C0CD84C` y sus
devoluciones 1/2/4/6/7, con los experimentos ya escritos en
`f5-final-screens-2026-10-11.md`), el final por KO encadenado a la pantalla de resultado, y arrancar
una partida nueva desde esas pantallas sin reiniciar el binario.

---

## 6. Las 21 escenas del flujo, medidas sobre la grabacion completa (13 octubre 2026)

Fuente: `artifacts/arcade-runs/20261010T020041.480546Z/events.ndjson` (grabacion completa de 33476
frames, `kind=frame`; los campos `scene` y `scene_counter` vienen en cada frame). Es la primera vez
que el flujo se lee con la salud a la vista, y cambia dos conclusiones anteriores.

| frame | escena | lectura |
|---|---|---|
| 0 | `0` | arranque |
| 43 | `7` | BIOS/logo |
| 48 | `459265` | |
| 101 | `33620736` | |
| 163 | `50332417` | intro |
| 485 | `50397954` | intro |
| 1044 | **`50463491`** | **combate en curso** (salud viva; 4800 frames ≈ 80 s) |
| 5870 | **`50529032`** | **transicion de ronda** (271 frames) |
| 6238 | **`50856706`** | pantalla de cierre de combate |
| 6786 | `50463491` | combate siguiente |
| 12792 | `50529032` | transicion |
| 13056 | `50856706` | cierre |
| 13702 | `50463491` | combate |
| 19570 | `50529032` | transicion |
| 19845 | `50856714` | cierre |
| 20078 | **`50987778`** | **pantalla de victoria + frase** (575 frames) |
| 20653 | `50463491` | combate siguiente |
| 26992 | `50529032` | transicion |
| 27276 | `50856711` | cierre |
| 27758 | **`50791170`** | **pantalla de victoria + frase** (532 frames) |
| 28290 | `50463491` | combate siguiente |

Las dos escenas de victoria son **distintas entre si** y cada una va seguida de un combate nuevo:
son la pantalla del ganador con su frase (`docs/winquotes-decoded.txt`), y **no** un menu de
continuar. Con P1 sin perder nunca, el flujo solo ejercita la rama de victoria.

## 7. Primer cruce de salud a cero del flujo de arcade

El documento anterior declaraba «cero cruces de salud a cero» en las 33446 frames. Con la salud por
frame de la grabacion, **si hay uno**: en el frame **30562** la salud del **jugador 2** pasa de 1 a 0
y en el acto el campo toma el valor `65535` (que es -1 con signo, el centinela de no-vivo), mientras
la del jugador 1 se mantiene en 73. Alrededor: frame 30400 P2=9, 30450 P2=7, 30500 P2=7, 30550 P2=1,
30600 P2=65535. Es decir, **el KO si ocurre dentro de la grabacion**, en el cuarto combate, y su
desenlace entra en la escena de victoria.

Esto responde a la pregunta de derrota/victoria en el unico sitio donde tiene sentido -el modo
arcade, no versus-: la victoria esta medida (`50987778` / `50791170` mas la transicion `50529032` y
el cierre `508567xx`), el KO esta medido (`P2 -> 0 -> 65535`) y lo que falta es la **rama de
derrota**, que la grabacion no ejerce porque P1 no llega a perder. Su via queda acotada: forzar la
salud del punto activo de P1 a cero en el modo arcade (no en versus, donde el conductor no tiene
concepto de resultado, ver `f5-final-screens-2026-10-11.md` §5).

## 8. Forzado de salud en el modo arcade (implementado y verificado)

La rama de derrota necesitaba poder bajar la salud del punto activo en el modo arcade, donde el
dispositivo de versus no corre. El helper de versus (`kofxi::apply_versus_point_health`,
`recomp/devices/versus_resource_control.h:47`) **solo necesita la imagen de memoria** -resuelve el
punto activo por `team = 0x8C27CB54 + lado*0x1F8`, lee el indice en `team+3`, y escribe la salud en
`team + 0x150 + punto*0x20 + 4`-, asi que se reutiliza tal cual. Lo que faltaba era el punto de
llamada por frame en el camino de arcade: se anadio en `recomp/devices/register_devices.cpp`, dentro
del callback del mando de 2P (que el bucle de maple invoca en cada frame), y se lee de la variable de
entorno:

```sh
KOFXI_POINT_HEALTH="lado:frame:valor[;lado:frame:valor...]"   # lado 1|2, valor 0..0xFFFF
```

El runner de arcade descartaba toda variable `KOFXI_*` que no estuviera en su `PRESERVED_ENV`, asi
que se anadio a esa lista (`scripts/run_recomp_arcade.py`).

**Verificacion del enganche** (arranque corto, 2500 frames, `release build/recomp/games/kofxi/kofxi_boot`):

```
kofxi arcade health: lado 1 frame 2000 valor 0
{"kind":"point_health_override","source":"host_diagnostic","frame":2000,"fight_frame":2000,
 "cycles":0,"player":1,"point":0,"address":2351418536,"before":0,"after":0}
```

Es decir, el control se aplica y queda registrado con el mismo formato que usa versus. Lo que falta
para cerrar la rama de derrota es **la corrida que llegue a un combate**: sin entradas el juego se
queda en el arranque/attract (a 2000 frames la salud forzada ya vale 0 de por si, porque aun no hay
combate), asi que hay que dar moneda y start (`--press coin@60,start@120,...`) y forzar la salud dentro
del combate, con la escena observable por `KOFXI_SCENE_DISPATCH_TRACE` o por el registro de eventos.

### 8.1 Estado exacto del forzado de salud

Verificado: el control se aplica (una vez) y se registra como `point_health_override`; en dos
corridas cortas con moneda y start (`--press coin@60,start@120,lp@400,...`, 8000 y 12000 frames) el
control se aplico en el frame pedido.

Lo que falta, y por que: **observar la escena**. En una corrida cruda del binario la traza
`KOFXI_SCENE_DISPATCH_TRACE` no deja un fichero legible y el `--report` es de rendimiento (tiempo de
invitado, interrupciones, RTE), asi que la escena solo se ve por el registro de eventos que escribe
**el runner** (`events.ndjson`, con `scene` y `scene_counter` por frame). El runner de arcade solo
graba o reproduce (`--record` / `--replay`), y el `--replay` necesita un guion nativo que la
grabacion manual de referencia no tiene. Pasos para cerrarla, ya acotados:

1. reproducir la grabacion manual con un guion equivalente (o grabar una sesion nueva) para volver a
   tener `events.ndjson` con la escena por frame;
2. anadir `KOFXI_POINT_HEALTH` a esa corrida forzando la salud del punto activo del jugador 1 dentro
   de un combate (no en el arranque: a 2000 frames el juego aun esta en attract y la salud ya vale 0);
3. leer la escena de resultado y compararla con `50987778` / `50791170`: si es distinta, la rama de
   derrota esta medida.

Nota: el forzado por si solo no hace perder la ronda; baja la salud y el juego resuelve el combate
por su propia cuenta, que es lo que se quiere medir.

## 9. El replay de arcade funciona, y la salud sola no cierra la ronda

### 9.1 Replay de arcade, medido

El runner de arcade no era la unica via: el binario acepta el input grabado por
`KOFXI_ARCADE_REPLAY_INPUTS=<inputs.csv>` y escribe el registro de eventos (con `scene` y
`scene_counter` por frame) en `KOFXI_ARCADE_CAPTURE_DIR`. Con eso se reproduce la grabacion manual de
33447 lineas sin guion nativo:

```
0 -> 7 -> 459265 -> 33620736 -> 50332417 -> 50397954 -> 50463491 (combate, frame 1041)
  -> 50529032 (transicion) -> 50856706 (cierre) -> 50463491 (combate siguiente)
```

Eso es el **replay de arcade** que el plan pedia como evidencia, y deja cualquier experimento de
resultado al alcance: se puede forzar lo que se quiera y leer la escena.

### 9.2 La salud forzada se aplica, pero no resuelve la ronda

Dos corridas con el input grabado y el control puesto en el punto activo de P1:

| corrida | control | efecto observado |
|---|---|---|
| `KOFXI_POINT_HEALTH=1:9000:0` | P1 de 63 a 0 en el frame 9000 | el registro lo confirma y el muestreo ve P1=0 desde el frame 9001 |
| `KOFXI_POINT_HEALTH=1:5000:1` | P1 de 112 a 1 en el frame 5000 | el registro lo confirma |

**Y en las dos la cadena de escenas es identica** a la del replay sin control: el combate sigue
(11060 -> `50529032` -> `50856706` -> `50463491`), y `50856706` es justamente el cierre que acompana a
la **victoria**. Es decir: bajar la salud del punto activo **no** resuelve la ronda por si solo,
exactamente la misma leccion que el lote de equipos dejo escrita para el KO («el contador no basta,
el golpe dispara la transicion»). La ronda la cierra el **evento de dano**, no el contador.

**Consecuencia para la via que el plan describia** («el control de salud como via para alcanzar
KO/victoria/final»): el control de salud es **necesario pero no suficiente**. Para la rama de derrota
hace falta ademas que un golpe real alcance a P1, lo que en el modo arcade significa darle entradas
de ataque a P2 (el registro de entradas es un `inputs.csv` por frame y jugador, asi que es un guion
craftable) y no solo forzar el contador. Alternativa mas barata: forzar la salud y dejar que el
proximo impacto del combate la cruce, verificando que el golpe llega (en las dos corridas de arriba
P1 no recibio ningun impacto despues del forzado).

### 9.3 Fijado del valor, y por que tampoco basta

Se cambio el control para que se reaplique desde el frame pedido en adelante (el juego reescribe la
salud del punto: forzar 1 en el 5000 volvia a 63 en el 8000) y se repitio con `KOFXI_POINT_HEALTH=1:5000:0`.
Resultado: `overrides=2` (**dos** aplicaciones en 20000 frames, no 15000) y **la cadena de escenas
identica**, otra vez cerrando en `50856706`, el cierre que acompana a la victoria.

Las dos aplicaciones **no** eran de Maple: eran el resultado de que el helper rechaza
`fight_frame != control.at` (`versus_resource_control.h:49`) y el control pasaba `request.at =
control.at`, de modo que solo escribia en el frame original. Y el timer, ademas, nunca estaba armado:
`sched.add` no activa el timer, hay que pedirlo con `sched.request(handle, tiempo)` y reprogramarlo
desde dentro, como hace el sondeo de UNI (`uni_probe.cpp:333-336`). Corregidas las dos cosas (se pasa
`request.at = frame` y el timer se arma y se reprograma), el pin pasa a ser denso: **7000
aplicaciones** en 12000 frames.

**Conclusion de las tres corridas**: la via de la salud no cierra la rama de derrota ni aplicada una
vez ni fijada. Hacen falta las dos cosas y en el orden correcto: (1) un punto de llamada **por frame**
-el plan lo pide como evento programado, no como callback de pad-, y (2) que un **evento de dano**
alcance a P1, porque la ronda la cierra el golpe y no el contador. De las tres corridas, en ninguna
P1 recibio un impacto despues del forzado: el combate siguio su curso y lo cerro P2.

### 9.4 Negativo acotado: el pin no cierra la ronda (ver limite en 9.4bis)

Con el pin ya denso, `KOFXI_POINT_HEALTH=1:5000:0` (una escritura por frame desde el 5000):

| frame | escena | P1 | P2 |
|---|---|---|---|
| 4999 | `50463491` | 112 | 112 |
| 5001 | `50463491` | **0** | 112 |
| 5500 | `50463491` | **0** | 112 |
| 8000 | `50463491` | **0** | 112 |
| 11059 | `50463491` | **0** | 36 |

El registro confirma el forzado (`before: 112, after: 0`, direccion estable) y **el muestreo ve P1=0
durante seis mil frames**; y sin embargo **la ronda no se resuelve**: el combate sigue hasta el frame
11061, entra en `50529032` y cierra en `50856706`, el mismo cierre de victoria que sin control alguno.

**Lo que esto demuestra, y lo que no.** Demuestra, acotado: fijar con escritura por frame el word
que el muestreo de versus lee como salud del punto activo **no cierra esa ronda**. No demuestra que la
salud sea solo decorativa ni que la transicion dependa exclusivamente de un evento de dano: el helper
escribe `team+0x150+point*0x20+4` y el muestreo lee ese mismo word (`versus.cpp:205-224`), pero esa
coincidencia no dice que lea la logica de KO, ni descarta una transicion por cruce, ni otros campos,
ni el efecto del propio pin sobre la comprobacion. Para cerrar eso hay que seguir **quien lee** ese
word desde el lado SH-4 y localizar la ruta de KO; mientras no se haga, la via de salud del plan no
queda invalidada, solo no probada por esta corrida.

**Consecuencia para el plan**: la via que el plan describia -el control de salud como via para
alcanzar KO/victoria/final- **no sirve para la rama de derrota**: forzar el contador no la alcanza ni
aplicado una vez, ni fijado, ni con una escritura por frame. La unica via es que un **golpe real**
alcance a P1, es decir entradas de ataque para P2 (el registro de entradas admite los dos jugadores
por frame, asi que es un guion craftable). El control se conserva como instrumento de presentacion.

### 9.5 Quien lee el word de salud (traza de lecturas)

Con el trazador de lecturas del sondeo (`KOFXI_UNI_READ_RANGE`, en RAM principal) sobre el entorno del
word de salud (`0x8C27CCA8`, el que escribe el helper y lee el muestreo):

| lector (`ctx_pc`) | retorno (`pr`) | veces |
|---|---|---|
| `0x8C076F2A` | `0x8C076F2E` | 4962 |
| `0x8C0A7784` | `0x8C0A7788` | 3364 |
| `0x8C076F24` | `0x8C076F28` | 3228 |
| `0x8C076F30` | `0x8C076F34` | 1672 |
| `0x8C077108` | `0x8C076F28` | 186 |
| `0x8C07731A` | `0x8C076F2E` | 162 |

Cada entrada trae `pr`, asi que el llamante es identificable sin ambiguedad. El grueso esta en la zona
**`0x8C076F24`** -la misma region que `0x8C076870`, que el driver `0x8C075A2C` ya invocaba al cerrar la
cadena del tag- y hay un segundo lector en **`0x8C0A7784`**.

**Estado de la ruta**: los lectores estan localizados, que es lo que el aviso pedia antes de dar por
muerta la via de la salud. `0x8C076F24` **no esta transcrito** en `decomp/kofxi/src/uni.c` (si lo estan
`0x8C076870`, `0x8C076EAC` y `0x8C076EDE`, vecinos), asi que el siguiente paso es transcribirlo o leerlo
en el codigo generado para ver si su lectura de la salud alimenta una comprobacion de fin de ronda o
solo una copia de presentacion.

### 9.6 Con P1 inerte la partida sale del combate: rama distinta, sin causa ni etiqueta

Con el guion de entradas de la grabacion pero con P1 inerte desde el frame 1200, el flujo **sale del
combate** en el frame 14086 y toma escenas que no aparecen en el flujo de victoria (`131076`, `262400`,
`524548`, `17039618`).

**Lo unico que esto demuestra, contrastado con la grabacion de referencia** (el humano jugando, mismos
frames): en la referencia el frame 14086 **sigue** en `50463491`, el combate, y en la corrida inerte ese
es justo el frame en que se sale. Es decir, **es una rama distinta**, y el contraste la localiza en ese
frame. **Nada mas.** No esta medido el reloj, ni el flag de resultado del lado invitado, ni hay captura
visual: por tanto no se puede afirmar que la ronda terminara por tiempo, ni cual de los dos lados gano,
ni etiquetarla como derrota.

**Sobre el campo vacio de P2**: en la referencia el jugador 2 tambien aparece con `object=0` y
`char_id=255` en los frames 5000, 8000, 11000 y 14086, asi que ese campo vacio **no invalida** la
corrida. Lo que demuestra la referencia es solo eso -que alli tambien sale vacio-, no la razon: el
muestreo de versus recorre doce objetos y admite ambos lados como CPU o humano (`versus.cpp:195-208`),
asi que atribuir el vacio a que el muestreo sigue solo al jugador 1 seria una suposicion.

**Sobre la salud**: en la referencia P1 lleva 90 y en la corrida inerte 112 (completa). Es un dato
observado y **no** una explicacion: sin leer el reloj de ronda no se puede decir que la ronda terminara
por tiempo.

**Estado de la via de salud**: **no acreditada, no descartada**. Las tres corridas del pin (secciones
9.2 a 9.4) muestran que fijar el word muestreado no cierra la ronda en el escenario probado, y los
lectores del word quedaron localizados (9.5); queda por recorrer la ruta de KO antes de concluir nada
sobre ella.

**Leccion de metodo**: comparar contra la referencia evito cerrar el item con una premisa falsa -el
campo vacio de P2-, y a la vez el contraste solo autoriza a decir "rama distinta", no a nombrar la causa.

### 9.7 Lectura de la corrida inerte, frame a frame (sin veredicto)

Repetida la corrida con P1 inerte, leyendo escena y salud en cada cambio:

| frame | escena | P1 | P2 |
|---|---|---|---|
| 1041 | `50463491` (combate) | 0 | 0 |
| 11311 | `50529032` (transicion) | **112** | **112** |
| 11854 | `50856708` (cierre) | 112 | 112 |
| 13160 | `50594566` | 112 | 112 |
| 13448 | `50724869` | 0 | 0 |
| 14086 | `327680` | 0 | 0 |

Tres lecturas, todas **sin veredicto**:

1. **El combate no llega al frame 14086**: termina antes, en **11311**, con la misma escena de
   transicion que la referencia (`50529032`). El 14086 es otra pantalla posterior, no el fin de ronda.
2. **En la transicion ambos estan a 112**, salud completa, y 112 es lectura real: el cero que aparece en
   otros frames es el placeholder que emite el muestreo cuando el indice de slot ya no es menor que 3
   (`versus.cpp:393-404`), no salud de nadie. Salud completa en los dos lados es **compatible** con un
   final por tiempo, y no prueba nada por si sola: sin leer el reloj de ronda ni el flag de resultado no
   se puede afirmar.
3. **El cierre difiere de la referencia**: `50856708` aqui contra `50856706` alli. Los cierres vistos en
   todo el estudio son `50856706`, `50856708`, `50856711` y `50856714`: la escena de cierre **codifica**
   algo en sus bits bajos. Eso es una pista concreta para etiquetar resultados, y es donde conviene
   seguir: decodificar esas variantes contra el reloj y el estado del combate.

Queda por tanto donde estaba, y mas acotado: la rama es distinta y se localiza en la transicion de
11311; para etiquetarla hacen falta el reloj de ronda o el flag de resultado (o captura visual).

## Actualización (22-oct-2026): la captura visual ya existe

La ultima linea de arriba ("o captura visual") era una via que no estaba disponible: el
recomp no tenia forma de dejar una imagen de un frame sin ventana. **Ahora si**
(`visual-harness-headless-2026-10-22.md`): el arnés de versus puede pedir la lista de display
de un render y su VRAM, y `kofxi_render_capture` las dibuja en un PNG sin ventana.

Con eso, el **KO, el cambio de miembro de equipo, el cierre de ronda y la
pantalla de victoria** quedan vistos (no sólo medidos). El escenario
`recomp/scenarios/f4-teams-tag-ko.toml` fuerza la salud de P2 a 0 y P1 golpea:

- frame 6114: la acción de P2 pasa a 322 (la del caido);
- frame 6180: en pantalla, el **"DOWN!!"** y Oswald en el suelo;
- frame 6204: `point` de P2 0 -> 1 y `char_id` 1 -> 6 (entra Terry, desde fuera
  de pantalla, x = 2229);
- frame 6206: en pantalla, el retrato de P2 ya es el de Terry.

Y con `recomp/scenarios/f5-team-ko-round-end.toml` (nuevo, agota los tres
miembros del equipo contrario):

- frames 6114 / 6298 / 6477: los tres KOs;
- frames 6204 / 6388: entran Terry (`char_id` 6) y Ryo (`char_id` 9);
- frame **6984**: la escena cambia a **`50529032`** (transicion de ronda) y los
  dos luchadores desaparecen;
- frame 6990/7050: fundido a negro;
- frame 7130/7210: la **pantalla de victoria** ("winner beat by 01").

**La escena de transicion `50529032` es la misma que la que esta nota vio en
el frame 11311 de una ronda cerrada por tiempo**: el camino del KO y el del
final por tiempo llegan a la misma transicion.

Lo que queda de este frente (`continue`, final, retorno a menus) sigue
abierto, pero la via para mirarlo ya no depende de una ventana.
