# Medidor de cuadros: pausa por impacto, guardia y contacto (5-dic-2026)

Base del medidor de cuadros del modo entrenamiento. Medido con el registro de cuadros
(`--registrar-cuadros`, `recomp/devices/kofxi_framedata.cpp`) en dos sesiones en Windows: una pelea
normal contra la CPU (Duck King, Duo Lon y Jyazu contra B. Jenet, Tizoc y Gato) y una de Kyo contra la
CPU detenida (CPU STOP), con golpes al aire, golpes que conectan y bloqueos. 22.009 cuadros con volcado
completo de los dos personajes (`actores-*.bin`).

## Pausa por impacto: `actor + 0x57D`

Un byte por personaje. Al haber contacto (golpe o bloqueo) se carga y baja de 1 en 1 hasta 0. Mientras
dura, la animación queda congelada y la caja de ataque sigue viva.

| golpe de Kyo | atacante | rival |
|---|---:|---:|
| débiles (88, 89, 90, 91, 92, 93) | 6 | 8 |
| fuertes (94, 95, 96, 97, 98) | 9 | 11 |

Encontrado buscando en el volcado un contador regresivo que empiece en cada contacto: `+0x57D` cumple en
101 de 112 contactos en el atacante y 110 de 112 en el rival; ningún otro byte del objeto ni del equipo
se acerca.

**Cuadros congelados = valor + 1**: el cuadro del contacto (el contador queda en N al final del cuadro) y
los N siguientes (el último deja el contador en 0). Regla: un cuadro está en pausa si el contador vale más
de 0 al final del cuadro o valía más de 0 al final del anterior. Con esa regla el golpe que conecta da
los mismos números que al aire:

| golpe | al aire (activo) | conectando: caja viva | pausa | activo sin pausa |
|---|---:|---:|---:|---:|
| 89 LK de pie | 4 | 11 | 7 | **4** |
| 95 HP lejos | 3 | 13 | 10 | **3** |

La investigación del 12-nov-2026 (`close-normals-activation-pushback-2026-11-12.md` § 4.2) ya había visto
la caja alargada en golpe y guardia, pero sin el campo que lo explica.

## Contacto

El contacto es el cuadro en que **empieza la pausa del rival** (su `+0x57D` pasa de 0 a más de 0). Usar
"el rival entra en reacción de golpe" falla en dos casos medidos:

- **Combos**: el golpe siguiente empieza con el rival todavía aturdido por el anterior. Con la regla vieja
  el HP agachado de Kyo salía con "aturdido 4, ventaja -38"; con la pausa da aturdido 19 y ventaja -5.
- **Guardia por cercanía**: el rival se pone en guardia ante el arranque del golpe (cajas de guardia, ver
  abajo) sin que haya contacto. Si después salta y recibe el golpe, es golpe, no bloqueo.

## Acciones (corrige `universal-actions-headless-2026-11-12.md`)

| acciones | qué son | cómo se vio |
|---|---|---|
| 0..7 | neutro | — |
| 8..38 | salto, carrera, dash, rodada | 27 y 28: rodada adelante y atrás (LP+LK), 28 cuadros, sin caja de ataque |
| 39..53 | guardia | todas llevan cajas de categoría 6 (box_id 0x1C-0x1E, "guard" en el visor de odabugs: guardia por cercanía) |
| 88..292 | golpes | menos 256 y 263 (en los dos lados al empezar la ronda) y 270 (burla) |
| 293..295 | otras | sin caja de ataque, no son golpes |
| 296..399 | reacción a golpe | 304/305 de pie, 322 en adelante caída |

## Kyo comparado con wiki.hardedge.org

Arranque con la convención de KOF (el cuadro del primer activo, como la wiki y dreamcancel). El registro
usa esa convención desde esta comparación. Fuente: https://wiki.hardedge.org/index.php?title=Kyo_Kusanagi(KOFXI)
(datos de Rock y ATG). Ventajas medidas: el valor que más se repite; los demás casos son combos.

| acción | golpe | medido arranque / activo / recuperación | wiki arranque / activo | ventaja golpe medida / wiki | bloqueo medida / wiki |
|---:|---|---|---|---|---|
| 88 | 5A cerca | 5 / 4 / 5 | 5 / 4 | +4 / +4 | — / +3 |
| 89 | 5A lejos | 5 / 4 / 5 (25 veces) | 5 / 4 | +4 / +4 | +3 / +3 |
| 90 | 2A | 5 / 4 / 4 | 5 / 4 | +5 / +5 | — / +4 |
| 91 | 5B cerca | 8 / 4 / 7 | 8 / 4 | +2 / +2 | — / +1 |
| 92 | 5B lejos | 7 / 3 / 12 (29 veces) | 7 / 3 | -2 / -2 | -3 / -3 |
| 93 | 2B | 5 / 4 / 4 | 5 / 4 | +5 / +5 | — / +4 |
| 94 | 5C cerca | 4 / 6 / 12 | 4 / 3+3 | — | — |
| 95 | 5C lejos | 10 / 3 / 14 | 10 / 3 | +4 / +4 | +3 / +3 |
| 96 | 2C | 7 / 6 / 20 | 7 / 2+4 | -5 / -5 | — / -6 |
| 97 | 5D cerca | 6 / 3 / 21 | 6 / 3 | -3 / -3 | -4 / -4 |
| 98 | 5D lejos | 14 / 5 / 16 | 14 / 5 | +0 / +0 | -1 / -1 |
| 99 | 2D | 13 / 3 / 18 | 13 / 3 | derriba | derriba |

Los dos tramos de 94 y 96 ("3+3", "2+4") salen como un solo tramo: la caja cambia pero no se apaga.

La wiki confirma además:
- la pausa por impacto: 8 cuadros en débiles y 11 en fuertes, en golpe y en bloqueo (el valor del contador
  `+0x57D` del rival);
- el cuadro de solo guardia: quien sale del aturdimiento puede bloquear un cuadro antes de poder actuar.
  En bloqueo ese cuadro no cuenta como libre, así que la ventaja en bloqueo es la de golpe - 1. El
  registro lo descuenta.

## Pendiente

- Cámara y proyectiles en el Atomiswave (para un visor de cajas; el visor de PCSX2 de odabugs pone la
  cámara 0x30 bytes antes del equipo de P1 y los proyectiles en `equipo + 0xC0`).
- El punto de cuadro del juego no corre en uno de cada ~68 cuadros del contador de vblank; no afecta los
  conteos, que son de cuadros del juego.
- Golpes que derriban: hoy la ventaja sale como un número grande (el rival en el suelo); mostrar "derriba".
- Aturdimiento del rival: la wiki da 12 cuadros (débiles) y 20 (fuertes); el registro cuenta otra cosa
  (aturdimiento sin la pausa). La ventaja, que es lo que importa, coincide.
