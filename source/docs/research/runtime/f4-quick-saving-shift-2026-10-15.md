# Quick Shift, Saving Shift y el skill bar (lote de equipos)

Fecha: 2026-10-15. Base de código: `9b1e451`.

La celda `f4-teams-quick-shift` de la matriz de mecánicas decía que su guion **no alcanzaba** el
Quick Shift, y el lote de equipos tenía pendiente decir **de dónde salen** los eventos de store que
el ítem pide. Este documento cierra las dos cosas: localiza el medidor que la mecánica consume
(`0x8C27CBE0`), mide el Quick Shift y el Saving Shift con sus controles, y **separa las tres
mecánicas de equipo por la secuencia de acciones con la que empiezan**, que es lo que hacía falta
para no confundirlas.

Lo que **no** acredita: igualdad de ciclos, de RAM global o de IRQ, ni que la ventana medida se
generalice a otros guiones, distancias u orientaciones (§7).

## 1. Resumen

| mecánica | secuencia de P1 (medida) | botón | ventana medida | medidor |
|---|---|---|---|---|
| **Quick Shift** | `94` (ataque) → `85` → `86` → `87`, entra el compañero (`83`/`84`/`0`) y **ejecuta él la pulsación de revelación** | AC (`a+b`) → 2º miembro (Oswald, char 1); BD (`x+y`) → 3º (Shen, char 2) | frames `1710`/`1714` (AC) y `1708` (BD), con un HP que conecta en el `1700` | ≥ un stock del skill bar (`112` de `224`) |
| **Saving Shift** | `305` (hitstun) → `74` → `71` → `87`, control transferido | AC (`a+b`) | frames `2412`…`2436`, con el golpe del rival conectando en el `2400` | barra llena (`224` = dos stocks) |
| **Tag Out** (control) | `66` → `67` → `87` | AC o BD | cualquier frame en el que el ataque propio **ya terminó** | ninguno |

La revelación (la pulsación suelta al final del guion) sólo dice **quién quedó controlado**: no
distingue por sí sola qué mecánica produjo el cambio. Por eso cada barrido se clasifica por la
**secuencia inmediata** a la pulsación.

## 2. Botones (calibración medida)

`scripts/calibrate_versus_buttons.py` corre 15 conjuntos de botones contra el mismo guion (Ash
quieto 60 frames y una pulsación) y atribuye por la acción resultante. Medido:

| conjunto | acción | lectura |
|---|---|---|
| `a` | 89 | LP |
| `x` | 92 | LK |
| `b` | 95 | HP |
| `y` | 98 | HK |
| `c` | 160 | (botón C suelto) |
| `a+b` | **66** | **AC = Tag Out** |
| `x+y` | **66** | **BD = Tag Out** |
| `a+x` | 27 | AB (esquiva) |
| `a+y`, `b+x`, `b+y`, `c+x`, `c+y`, `b+c` | 89/92/95/92/98/95 | no son parejas de cambio |

Es decir: **AC = `a+b` y BD = `x+y`**, y las dos hacen Tag Out. La equivalencia con las letras del
FAQ («Tagging is now done using A+C or B+D») queda **derivada** de la medición, no supuesta: los
singles dan A = `a` = LP (89), B = `x` = LK (92), C = `b` = HP (95), D = `y` = HK (98), de modo que
A+C = `a+b` y B+D = `x+y`. Lo confirma la propia revelación del guion de calibración, sin ataque de
por medio: con `a+b` queda controlado el **segundo** miembro (Ash 87, Oswald 0) y con `x+y` el
**tercero** (Ash 87, Oswald 87, Shen 0).

## 3. El skill bar: `0x8C27CBE0`

El control de recursos por defecto (sin `address`) escribe **`0x8C27CBDC`** (el stock de DM/LDM) y
**`0x8C27CBDC+4` = `0x8C27CBE0`**, el skill bar del jugador (equipo + `0x8C`; P2 = `0x8C27CDD8`).
Extendiendo el rastro de recursos del equipo (`KOFXI_UNI_TEAM_RESOURCE_OFFSETS=38,3c`) se ve su
curva con la pelea en neutro (6000 frames, `KOFXI_C_FUNCS=none`):

| frame | valor de `0x3C` |
|---|---|
| 0 | 8 |
| 500 | 84 |
| 1000 | 137 |
| 1500 | 175 |
| 2000 | 214 |
| **2127** | **224 (satura)** |

* `112` (un stock) se alcanza en el frame **671** ≈ 11 s (el FAQ dice ~10 s para la primera barra).
* `224` (dos stocks, tope) en el **2127** ≈ 35 s.
* Los vecinos: `0x38` (`CBDC`, el stock de DM/LDM) se mueve **sólo** cuando entra un golpe propio
  (0 → 20 al conectar el HP); `0x34` (`CBD8`) queda en 600 constante y no es un medidor.

### 3.1 Preparación inicial: dejar la barra seteada

Con `[[resource_controls]] player=1 at=10 first=224 second=224` el propio juego registra
`{"kind":"resource_override", "before":[0,10], "after":[224,224]}` y la barra queda llena desde el
arranque. Eso hace que el Quick Shift exista **desde el primer golpe**: con el ataque en el `100` y
AC en el `112` la secuencia es `94` (f109) → `85` (f114) → `86` (f119) → `87` (f136) con Oswald
entrando en `83` y ejecutando la revelación del `200` (`88`). Con la barra natural (≈15 unidades en
el frame 112) ese mismo Quick Shift **no** ocurre: es la calibración que pide el usuario.

### 3.2 Control causal: la barra a cero

`[[resource_controls]] player=1 at=1639 first=0 second=0` deja `0x3C` en 186 → **0** en el 1639 y
vuelve a llenarse a ~0,1/frame (10 en el 1700, 12 en el 1720, 18 en el 1760). Con eso, el guion
completo del Quick Shift (ataque en el 1700, AC en los mismos frames) **no produce ni un solo
Quick Shift**: sólo Tag Out. Es el control que acredita que el medidor es requisito.

## 4. Quick Shift

### 4.1 La secuencia

Con el HP (`b`) que conecta en el `1700` (el rival baja de 112 a 100 de vida) y la barra llena:

```
f1709  P1 ash  94   (ataque)        objs: 0#0=94, 1#3=305 (hitstun del rival)
f1710  P1 ash  85   ← Quick Shift
f1711  P1 ash  85                    objs: 1#1=83  (entra Oswald)
f1719  P1 ash  86
f1736  P1 ash  87                    objs: 1#1=84
f1745  P1 ash  87                    objs: 1#1=0   (Oswald activo)
f1903  ...                            la revelación la ejecuta Oswald (char 1)
```

Sin pulsar el cambio, la misma corrida termina `94 → 0` y la revelación la ejecuta Ash. La
secuencia `94 → 85 → 86 → 87` con el compañero entrando es la firma del Quick Shift.

### 4.2 Quién entra según el botón

| botón | compañero que entra | char | frames con Quick Shift |
|---|---|---|---|
| AC (`a+b`) | **Oswald** | 1 | 1710, 1714 |
| BD (`x+y`) | **Shen** | 2 | 1708 |

Los dos comandos son de cambio, pero eligen **miembros distintos** de la formación. Con `x+y` en
neutro entra el tercero, coherente con lo medido aquí.

### 4.3 La ventana no es contigua, y lo que no lo es resulta ser Tag Out

Barrido de 16 frames con AC y 9 con BD (mismo guion, sólo cambia el frame de la pulsación), cada
corrida clasificada por la secuencia:

| frames | resultado | lectura |
|---|---|---|
| 1708 (BD), 1710, 1714 (AC) | `94`/`...` → **`85` → `86`** | **Quick Shift** |
| 1730…1762 (AC), 1732…1764 (BD) | `94` → **`0`** → `66` → `67` → `87` | Tag Out: la pulsación cae **después** de que el ataque terminó |
| 1700, 1702, 1706, 1716…1726 (AC); 1700, 1716, 1724 (BD) | `94` → `0` | la pulsación no se registra como cambio |

Regla de clasificación (aplicada a todos los barridos de este documento): **`94 → 85/86` es Quick
Shift; `66 → 67` sin haber pasado por `85/86` es Tag Out; `305 → 74/71` es Saving Shift.** Declarar
«se cambió el personaje» sólo por quién ejecuta la revelación fue el error que este criterio evita.

### 4.4 El medidor es requisito

Con la barra puesta a cero en el 1639 (§3.2), el barrido con AC dura los mismos 16 frames y **no
aparece ninguna vez `85/86`**: sólo Tag Out. Con la barra llena, aparecen en 1710 y 1714. La ventana
tan estrecha (2 frames de 16) es coherente con un ataque que conecta y deja al personaje en un
estado que sólo durante pocos frames admite la cancelación.

## 5. Saving Shift

Guion: P2 camina y golpea en el `2400` (P1 quieto, conecta), P1 pulsa AC durante el hitstun, con la
barra llena de forma natural (satura en el `2127`). Barrido de 8 frames:

| frame de la pulsación | secuencia de P1 | lectura |
|---|---|---|
| 2404 | `66` **antes** del `305` | la pulsación llegó antes del golpe: Tag Out |
| 2412, 2420, 2428, 2436 | **`305` → `74` → `71` → `87`** con el compañero entrando | **Saving Shift** |
| 2444 | `305` → `0` → `66` → `67` | fuera del hitstun: Tag Out |
| 2452, 2460 | `66` → `67` | fuera del hitstun: Tag Out |

Es la misma firma que el repo ya tenía documentada para Saving Shift (`305 → 74 → 71`) y el medidor
que gasta es el mismo que el del Quick Shift, lleno (dos stocks). La ventana efectiva del golpe de
este guion cubre los frames 2412…2436 (25 frames).

## 5.bis Coste exacto de cada mecanismo (medido)

La traza de recursos de equipo emite una escritura por frame (el relleno natural, ~0,1/frame), así que
el consumo de una mecánica se ve como una **caída** grande en la serie del skill bar. Con el mismo
guion de cada celda y `KOFXI_C_FUNCS=none`:

| mecánica | frame de la caída | skill bar (`0x3C`) antes → después | coste |
|---|---|---|---|
| **Quick Shift** (AC en el 1710) | **1712** | 192 → 80 | **−112 = un stock** |
| **Saving Shift** (AC en el 2420) | **2422** | 224 → 0 | **−224 = dos stocks** |
| **Tag Out** (`f4-teams-tag-isolated`, 600 frames) | ninguna | 8 → 102 (subiendo) | **0: no gasta el skill bar** |

Es exactamente lo que dice el FAQ (un stock para el Quick Shift, los dos para el Saving Shift) y **cierra
la parte de consumo** que quedaba abierta en el criterio de equipos del plan. Los vecinos medidos en las
mismas corridas: `0x34` vale **600 constante** en los tres casos (no es un medidor), y `0x38` (el stock de
DM/LDM) sube sólo cuando entran golpes propios (0 → 20 en la corrida del Quick Shift, 0 → 15 en el lado
que golpea del Saving Shift).

Evidencia: `coste_de_recursos` en el JSON de este documento. Límite: son tres corridas del conductor de
versus; no declaran nada sobre ciclos, RAM global ni IRQ.

## 5.ter El límite de coste, medido almacén por almacén

Sembrando la barra con el control de recursos y leyendo **todas** las escrituras de `0x8C27CBE0`
(lado 1, `0x3C`) en orden —no sólo el último valor de cada frame— aparece la estructura del medidor:
en cada frame hay ~10 escrituras del PC `0x8C0A5D14` que **conservan** el valor, y una del PC
`0x8C077936` que es el **relleno**. Las corridas del límite (la pulsación del Quick Shift en el 1710
y la del Saving Shift en el 2420):

| corrida | sembrado (frame) | valor en la pulsación | almacén del relleno | almacén del cobro | resultado |
|---|---|---|---|---|---|
| `qs-110` | 110 (f1700) | 110 (f1710) | f1711 `110 -> 112` (`0x8C077936`) | f1712 `112 -> 0` (`0x8C0A5D14`) | **Quick Shift** |
| `qs-111` | 111 (f1700) | 111 (f1710) | f1711 `111 -> 113` | f1712 `113 -> 1` | **Quick Shift** |
| `ss-222` | 222 (f2410) | 222 (f2420) | f2423 `222 -> 223` | **ninguno** | **sin cambio** |
| `ss-223` | 223 (f2410) | 223 (f2420) | f2423 `223 -> 224` | f2423 `224 -> 0` | **Saving Shift** |
| `qs1711-110` | 110 (f1711) | 110 (f1712) | f1711 `191 -> 192` antes del control | **ninguno** | **sin cambio** |
| `qs1711-111` | 111 (f1711) | 111 (f1712) | igual | **ninguno** | **sin cambio** |

Tres cosas quedan medidas, y ninguna depende de suponer una tasa de relleno:

1. **El coste es una resta de los dos valores que se piden**: el Quick Shift cobra `112` exacto
   (`113 -> 1` y `112 -> 0`) y el Saving Shift cobra `224` exacto, con el `224 -> 0` **observado** en
   el f2423.
2. **El cobro no ocurre en el frame de la pulsación**: en `qs-110` la pulsación cae con la barra en
   110 (menos que 112) y el Quick Shift se completa igual, porque el cobro es en el 1712, cuando el
   almacén del relleno ya la había subido a 112. Lo mismo en `ss-223` (223 en la pulsación, 224 en el
   cobro). La condición efectiva se apoya en el valor **del frame del cobro**, no en el de la
   pulsación: los barridos de §4.3 hay que leerlos como ventanas de *confirmación*.
3. **El umbral es exacto, en las dos mecánicas**: con la barra en 223 en el frame del cobro del
   Saving Shift (`ss-222`) no hay ningún cobro ni cambio de personaje y con 224 sí; y plantando en el
   **mismo frame del cobro** (`qs1711-110` y `qs1711-111`), con la barra en 110 y en 111 tampoco hay
   Quick Shift, mientras que con 112 (`qs-110`) sí. Las dos corridas finas muestran además el orden
   real: en el f1711 el relleno escribe `191 -> 192` (PC `0x8C077936`) y **después** el control del
   host escribe el valor plantado, por eso la barra se queda en 110/111 durante los frames del cobro.

Límite: son cuatro corridas de 2000 y 3000 frames del conductor de versus con la barra sembrada por
el control de recursos; no dicen nada de la tasa de relleno (en estas corridas el almacén de relleno
suma +2 en el f1711 y +1, con tope en 224, en el f2423; cifras que **no** se generalizan) ni de
ciclos, RAM global o IRQ.

## 6. Controles

| control | resultado |
|---|---|
| mismo guion sin pulsar el cambio | `94 → 0`; la revelación la ejecuta Ash (char 0) |
| cambio pulsado cuando el ataque ya terminó | Tag Out (`66 → 67`), no Quick Shift |
| skill bar a cero en el 1639 (refleja a ~0,1/frame) | ningún Quick Shift en los 16 frames del barrido |
| skill bar plantada en 224 en el frame 10 | Quick Shift en el frame ~114, imposible con la barra natural |
| AC vs BD | entran miembros distintos (Oswald vs Shen) |

## 7. Límites

* Corridas con el conductor de versus del repo (escenarios `recomp/scenarios/f4-teams-*`), sin
  emulador y sin `awbios`; no declaran igualdad de ciclos, de RAM global ni de IRQ.
* La ventana medida es la de **estos** guiones (distancia, orientación y ataque concretos). No se
  generaliza a otros ataques, a ataques aéreos, a proyectiles ni a bloqueos.
* El **gasto** exacto del skill bar sí está medido (§5.bis): −112 en el Quick Shift (frame 1712) y
  −224 en el Saving Shift (frame 2422), leyendo la caída de la serie frente al relleno natural
  (~0,1/frame). Lo que no se midió es la **evolución** del medidor en situaciones límite (por ejemplo
  un golpe que deje la barra por debajo del coste en el mismo frame de la pulsación).
* El mapa de botones se midió con 15 conjuntos sobre un solo guion; no cubre combinaciones de tres
  botones ni entradas direccionales simultáneas.

## 8. Las dos celdas de matriz y su verificación en los dos builds

El spec de la matriz pasó de 26 a 27 celdas: `f4-teams-quick-shift` se reescribió con el guion de la
ventana medida (`f4-teams-quick-shift-window.toml`, 2000 frames) y se añadió `f4-teams-saving-shift`
(3000 frames). Cada celda corre su mitad **base** (`KOFXI_C_FUNCS=none`, el original SH-4) y su
**candidata** (la traducción C) con el mismo guion y las compara
`scripts/compare_recomp_manual_c.py`.

| build | celda | base (SH-4) | candidata (C) | diferencial |
|---|---|---|---|---|
| sin intérprete (F6) | `f4-teams-quick-shift` | `94 → 85 → 86 → 87` | `94 → 85 → 86 → 87` | **pass**, aceptada |
| sin intérprete (F6) | `f4-teams-saving-shift` | `305 → 74 → 71 → 87` | `305 → 74 → 71 → 87` | **pass**, aceptada |
| clang (F7) | `f4-teams-quick-shift` | `94 → 85 → 86 → 87` | `94 → 85 → 86 → 87` | **pass**, aceptada |
| clang (F7) | `f4-teams-saving-shift` | `305 → 74 → 71 → 87` | `305 → 74 → 71 → 87` | **pass**, aceptada |

Las fases de la izquierda se leyeron de las corridas mismas: son la comprobación de que la celda
**no es vacía** (las dos mitades recorren la mecánica) y de que la traducción C la reproduce igual.
Evidencia: `f4-teams-shift-corpus-2026-10-15.json`. El corpus cerrado de F6/F7 conserva sus 26
celdas; estas dos son la ampliación posterior y se acreditan en ese archivo, no dentro de aquellos.

## 9. Reproducción

```sh
# barra y botones
python3 scripts/calibrate_versus_buttons.py --out <scratch>
# rastro del skill bar (0x38 = super, 0x3c = skill bar); el guion es la pelea en neutro
# (los dos equipos del lote, sin ninguna accion) que uso esta sesion como /tmp/neutral-6000.toml
KOFXI_C_FUNCS=none KOFXI_UNI_TEAM_RESOURCE_TRACE=1 KOFXI_UNI_TEAM_RESOURCE_OFFSETS=38,3c \
  python3 scripts/run_recomp_versus.py --scenario <pelea-en-neutro>.toml --frames 6000 --headless --out <scratch>
# barrido de la ventana: el guion de la celda con el frame de la pulsacion variado
python3 scripts/sweep_versus_action_frame.py \
  --scenario recomp/scenarios/f4-teams-quick-shift-window.toml --frames 1700 --last 1762 --step 4 \
  --buttons a,b --out <scratch>/qsA
# celdas de matriz de las dos mecánicas (base KOFXI_C_FUNCS=none vs candidata)
python3 scripts/run_f4_matrix.py --spec <spec con las 2 celdas> --binary <kofxi_boot> \
  --out-root <scratch> --matrix <salida>.json
```

Evidencia en JSON: `f4-quick-saving-shift-2026-10-15.json` (calibración de botones, curva del skill
bar, clasificación de los cinco barridos y las corridas del preajuste). Las capturas quedan fuera
del repositorio.
