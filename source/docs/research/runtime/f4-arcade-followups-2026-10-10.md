# F4: análisis de la Arcade Run del 10 de octubre

## Fuente

Grabación completa: `artifacts/arcade-runs/20261010T140935.195789Z/`.
La sesión terminó normalmente con 13.704 frames, audio activo y 14 snapshots.
El ejecutable registrado tiene SHA-256
`49cd19ff0a86ef794b2b0d227558bb8abd9962bf7735b4a59bd7dd9d6af1899b`.
SHA-256 de `events.ndjson`:
`48ec4515dd0c6158134893fd066d13b3e3806f2cdf25bb748e515974c43fa9c0`.

El análisis cubre los eventos guardados directamente por la grabación; no se
volvió a ejecutar el replay. Los valores `input_p1` son máscaras digitales del
logger, no una transcripción numérica de movimientos tipo numpad. La sesión no
incluye el archivo de bindings versionado junto con los inputs, así que no uso
esas máscaras para atribuir por sí solas una etiqueta física A/B/C del joystick.

## Orden de rivales y resultados

El roster de actores confirma tres rivales en cada etapa registrada:

| Etapa | Frame aproximado | Rival | Resultado observado |
|---|---:|---|---|
| 1 | 1642–4102 | Elisabeth (`char_id=3`) | KO; vida baja de 112 a 0 |
| 1 | 4094–5275 | Benimaru (`char_id=5`) | KO; vida baja de 112 a 2 y el actor pasa a estado KO en 5156 |
| 1 | 5320–7359 | Duo Lon (`char_id=4`) | KO al frame 6840; antes de desaparecer conserva 1 de vida |
| 2 | 9183–10636 | K' (`char_id=27`) | KO tras bajar de 112 a 0 |
| 2 | 10884–11776 | Kula (`char_id=28`) | KO al frame 11649 con 3 de vida antes del estado KO |
| 2 | 11781–13292 | Maxima (`char_id=29`) | KO; vida llega a 0 en 12790 |

Por lo tanto, Kula estuvo entre K' y Maxima en la segunda etapa, aunque no
aparecía en las notas manuales.

## Ash en la primera etapa

Ash es P1 (`char_id=0`). Contra Elisabeth aparecen varias entradas en la
acción 188, que la tabla local de Ash identifica como Ventôse LP. La primera
entra en el frame 1902; hay más entradas hasta el frame 3892. Durante esa
secuencia Elisabeth pierde vida en múltiples impactos: por ejemplo, 112→102
en 1937, 45→32 en 3073 y 10→5 en 3737. Es evidencia de que la secuencia
conectó repetidamente, aunque los eventos por sí solos no describen el comando
como una cadena de direcciones.

Contra Benimaru se registran 13 entradas a la acción 189 entre los frames
4094 y 5193. La tabla local la etiqueta `[4]6+C (proyectil fuerte)`. Benimaru
pierde vida en impactos de 10 y 8 puntos en pares, por ejemplo en 4444–4445,
4550–4551 y 5082–5083; termina con 2 de vida antes del KO. Esto concuerda con
la serie de proyectiles que anotaste.

Contra Duo Lon aparecen tres entradas de Ash a la acción 193, en los frames
6295, 6470 y 6750; la tabla local la identifica como Thermidor. La primera va
seguida por una caída de 33 a 26 de vida en Duo Lon en el frame 6350. La
segunda comienza cuando Duo Lon tiene 9 de vida y no produce una caída de vida
medible durante esa acción. La tercera comienza con 1 de vida y el rival pasa
al estado KO en el frame 6840. La secuencia respalda tus tres usos del super;
la captura no registra un cero intermedio que permita atribuir con exactitud
el frame letal al proyectil final.

## Shen en la segunda etapa

Shen es P1 (`char_id=2`). En la pelea contra K', antes del supercancel señalado,
K' pierde vida en dos pares: 112→103→93 entre 9649–9677 y 93→83→73 entre
9788–9816. Shen entra en la acción 110 en el frame 10224 mientras
`input_p1=0x200`; luego K' pierde 14 puntos en 10234, 9 en 10255, 4 en 10279
y 7 en 10309. La secuencia coincide con tu supercancel a 236236+C y sí tiene
daño observable después de la activación. La acción 587 de Shen en 9915 es
anterior y queda sin clasificar; no la tomo como el super.

La pelea inmediatamente posterior es contra Kula. Allí Shen entra en acción
122 con `input_p1=0x200` en 10985, 11247 y 11398. En cada caso Kula pierde
13 puntos unos diez frames después (10995, 11257 y 11409). Es evidencia de
tres activaciones/impactos de esa ruta durante la pelea con Kula, adicionales
a las dos interacciones que anotaste.

Contra Maxima, Shen entra en acción 122 con `input_p1=0x200` en el frame
12152. Maxima baja de 56 a 45 en 12207 y sigue perdiendo vida en los siguientes
intercambios hasta llegar a 0 en 12790 y al estado KO en 12819. Esto coincide
temporalmente con el supercancel a 236236+B que reportaste y confirma que la
secuencia tuvo resultado ofensivo. Acción 122 se clasifica localmente como
familia EX/super de varias fases, pero todavía no se ha asignado a un super
concreto de Shen mediante su UNI.

## Conclusiones y límites

- La captura contiene evidencia fuerte de los movimientos de Ash que anotaste:
  acción 188 contra Elisabeth, 189 contra Benimaru y tres entradas a 193 contra
  Duo Lon, con cambios de vida compatibles.
- En Shen, el tramo de K' conserva la secuencia con acción 110 y daño posterior;
  el de Maxima conserva acción 122 y daño posterior. Ambos coinciden con los
  supercancels identificados durante el juego.
- También queda registrado un tercer rival, Kula, con tres entradas de Shen a
  acción 122 que producen tres pérdidas de vida separadas.
- El replay no identifica la rutina que acepta el contacto, el origen de cada
  subhit ni la función C/SH-4 que lo procesa. Tampoco permite etiquetar de
  forma independiente todos los botones físicos. Estos son candidatos
  naturales reproducibles para F4, no una comparación controlada ni cierre de
  la equivalencia del combate.

Fuente de movimientos Ash: `docs/research/runtime/ash-frame-data.md`.
Fuente de nombres de roster: `src/uni_editor.py`.
