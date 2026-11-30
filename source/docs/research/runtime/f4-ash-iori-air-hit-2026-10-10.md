# F4: proyectil de Ash contra Iori en el aire

Escenario: `recomp/scenarios/projectile-control-ash-iori-jump.toml`.
Carga normal de Ash y A en +70; P2 pulsa arriba un frame en +80.
Ambas sesiones completan 180 frames con mismo binario, seed, flash e inputs.

Ash inicia 188 en +72. Iori pasa por preparación 8 y salto 14; en
+104 recibe el contacto mientras y=606, frente a y=672 en el suelo.
En +106 cambia a reacción 322 y vida 112→103.

La comparación guest frente a todos los módulos C aceptados pasa:
180 muestras de jugadores, 1235 objetos (155 temporales), 0x600 bytes
por objeto y parejas de contacto iguales. El cálculo de daño C entra.
Evidencia: `f4-ash-iori-air-hit-2026-10-10.json`.

Esto confirma un impacto aéreo concreto, no toda la lógica aérea,
invulnerabilidad, trayectorias, otros receptores ni igualdad CPU/RAM global.

## Control con salto temprano

Pulsar arriba en +55 produce aterrizaje antes del proyectil; no es evasión.
El contacto en +102 ocurre a y=672; en
+104 Iori entra en reacción 305
y vida 112→103. Base/C pasan 180 frames, 1252 objetos (172 temporales),
objetos completos y contacto iguales; selector y daño C ejecutados.
Evidencia: `f4-ash-iori-landed-hit-2026-10-10.json`.

La reacción aérea 322 y la reacción de suelo 305 quedan diferenciadas
en controles observados, sin asumir que esto cubra todas las reacciones.
Un nuevo control manteniendo arriba diez frames en +80 está en ejecución.

## Salto alto neutral: impacto durante el descenso

Mantener arriba diez frames en +80 produce salto 11: en +104 Iori
está a y=488, pero el proyectil contacta posteriormente en +118
a y=598. En +120 aparece reacción 322 y vida 112→103. Las rutas
guest/C coinciden durante 180 frames, 1226 objetos (146 temporales),
objetos completos y contactos; cálculo de daño C ejecutado. Evidencia:
`f4-ash-iori-high-air-hit-2026-10-10.json`.

No es evasión: retrasar el contacto no lo elimina. Está en ejecución
un control de salto hacia Ash, con el mismo timing y duración de arriba.

## Salto hacia Ash: evasión confirmada

Mantener arriba+izquierda diez frames en +80 produce salto 12 desde
+87. Iori conserva 112 de vida durante 180 frames; no hay contactos
aceptados en guest ni C. Ash ejecuta 188 (exigido por el comparador).
Coinciden jugadores, 1176 objetos (96 temporales), objetos completos y
lista vacía de contactos. Evidencia: `f4-ash-iori-air-evasion-2026-10-10.json`.

Esto acredita evasión por esta trayectoria; no demuestra invulnerabilidad
ni rechazo del contacto por un gate. Las cuatro condiciones registradas son
impacto aéreo con salto corto, impacto tras aterrizaje, impacto al descender
de salto alto y evasión con salto hacia delante. Falta el espejo P2.

## Evasión espejo con Ash P2 confirmada

Personajes observados [31,0] (Iori P1, Ash P2). Iori inicia salto 12
en +87 y mantiene 112 de vida. Se exige acción 188 en P2 y cero
contactos en ambas rutas. Pasan 180 frames, 1176 objetos (96 temporales),
objetos completos y jugadores. Evidencia:
`f4-ash-p2-iori-air-evasion-2026-10-10.json`. El espejo del impacto
con salto corto sigue en ejecución.

## Impacto aéreo espejo confirmado

Con Ash P2 e Iori P1, el contacto ocurre en +104
a y=606; reacción 322 y vida
112→103 en +105. Pasan 180 frames, 1235 objetos
(155 temporales), objetos completos, jugadores y contacto, con acción 188
en P2 exigida y daño C ejecutado. Evidencia:
`f4-ash-p2-iori-air-hit-2026-10-10.json`. La matriz parcial reúne seis
controles confirmados; los espejos cubren impacto aéreo y evasión.

El contacto se acepta en +104 en ambos espejos, pero la muestra de reacción
y vida aparece en +105 para Iori P1 y +106 para Iori P2. La equivalencia
probada es base/C dentro de cada escenario; no se afirma igualdad temporal
entre jugadores ni se atribuye la diferencia a input lag.
