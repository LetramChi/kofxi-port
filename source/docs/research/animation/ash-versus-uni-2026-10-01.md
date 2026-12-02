# Ash: captura UNI en versus headless

## Primer experimento

```sh
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/ash-vs-kim.toml \
  --uni-probe fs_extracted/0004_0000.UNI --uni-first 0 --uni-last 90 \
  --out artifacts/uni-decomp/ash-versus/first-whiff
python3 scripts/analyze_recomp_uni.py \
  artifacts/uni-decomp/ash-versus/first-whiff/uni-probe
```

El versus completó 600 frames, código 0. La sonda se activa explícitamente;
los límites 0..90 son relativos al evento `ready`, no al boot. Las muestras
siguen tomando el reloj del scheduler; no equivalen a muestras exactas en vblank.
El subdirectorio `uni-probe/` conserva secciones originales, metadata,
`events.ndjson` y `analysis.json`, separados de los eventos del launcher.

Resultados observados:

- `ready` en guest 5969; ventana UNI 5969..6059.
- 8.413 lecturas, 90 muestras y cero diferencias contra los bytes originales.
- Ash: acción 0 en 76 muestras y acción 89 en 14.
- Acción 89: Sec4 entrada 61, animación 81, ocho registros Sec10 observados.
- Cada registro de anim81 tiene 16 lecturas con argumentos que identifican
  Ash como receptor en el lector original `0x8C082D78`.
- Los descriptores Sec11 180..187 tienen lecturas coincidentes con la acción.
  Esa coincidencia todavía no prueba aplicación de cajas, colisión o daño.

Este experimento reproduce 89, no la acción 88 de la captura anterior. Los
sidecars ya distinguen entrada 61/anim81 de entrada 60/anim80. Este primer experimento no cerraba la causa de la selección 88/89.
Las capturas posteriores y el predicado recuperado, descritos abajo,
confirman la selección cercana/lejana.

## Segundo lote C iniciado

La tabla de handlers `0x8C12B0B0[0x28]` apunta a `0x8C099166` (A028).
Se recuperaron dos funciones en `decomp/kofxi/src/uni.c`:

- `uni_script_a028`: guarda el cursor recibido en objeto+3FC. Si el byte +438
  tiene bit 4, llama a `0x8C095FD6`; si no, limpia bit 2. Devuelve `0x10`.
- `uni_restart_saved_script` (`0x8C095FD6`): copia +3FC a +3F8, limpia bit 4,
  activa bit 2 y pone a cero el word +404. Mantiene las lecturas y escrituras
  separadas del original.

El nibble bajo del retorno controla el consumo de words en el dispatcher;
`0x10` no significa consumir dieciséis words. Estas funciones están en estado
`verified`: cada una pasó 1.024 comparaciones SH-4/C (256 valores del byte
de flags por cuatro cursores), comparando retorno, lecturas y escrituras
con su orden, ancho y valor, y estado final del objeto. El comparador completo
pasó 11.720 casos. Esta evidencia cubre los casos sintéticos del comparador.
No se sustituyeron funciones del recomp.

## Trabajo pendiente del objetivo

1. A028 y el reinicio comparados contra el original, incluyendo ambos gates (completado).
2. Reconstruir el avance alcanzado de `0x8C082D78` usando anim81 y la traza
   previa de anim80; mantener una función C por función original.
3. Escritor del actionID y elección cercana/lejana 88/89 observados y recuperados (completado).
4. Triada de acción 88 con P2 controlado confirmada por vida/stun/guardia y estados.
   Falta explicar la aplicación causal de cajas en los consumidores.
5. Incorporar semántica y evidencia nueva al parser, sidecars y editor.

La captura es el primer avance de esta continuación, no el cierre del plan.

## Sonda del escritor de acción

Los parches 0019/0020 etiquetan las instrucciones de store y añaden un
observador opcional de RAM. La sonda registra `action_write` cuando una
escritura intersecta el word objeto+EC de un actor de la tabla 217FD0.
El evento contiene PC exacto si está etiquetado, PC de contexto, PR,
argumentos r4..r7, dirección/ancho/valor y estado previo del actor. El callback
se ejecuta antes del store; `old_actionID` y `players` son valores anteriores.
La ventana conserva los mismos límites relativos al versus. Fuera de ella
se desactiva el observador. La sonda se validó en las capturas nativas siguientes. El predicado
recuperado y observado explica la condición cercana/lejana 88/89.

### ABI del lector de animación

El call directo en 082C02 y el prólogo 082D78 confirman siete argumentos:
r4 estado, r5 Sec10, r6 array de descriptores, r7 contexto del primer grupo
de extras; pila: array de cajas, segundo contexto de extras y objeto.
En la primera lectura de registro (082DB6), los cuatro argumentos guardados
están en SP+44/+40/+3C/+38 y los tres de pila en SP+4C/+50/+54.
`decoder_args` captura esos valores desde RAM sin activar lecturas recursivas.
Por tanto, r7 por sí solo no identifica el objeto del argumento final.

Pools del caller leídos del binario: 082C56=0314, 082C58=029C,
082C5A=00EA y 082C64=8C0BC7B8. El helper 082310 consume exactamente un
word del cursor (incrementa dos bytes y retorna el word con signo); no es
un lector de longitud variable. La función completa 082D78 llega hasta
0838FA e incluye callbacks indirectos y aplicación de campos de cajas.
La reconstrucción C debe cubrir ese recorrido completo.

Los escenarios `ash-close-hit.toml` y `ash-close-block.toml` son candidatos
para contacto: Ash mantiene derecha 44 frames y pulsa A en +75; en el segundo,
Kim mantiene derecha de +60 a +119. El nombre del escenario describe la
intención; impacto/bloqueo requieren evidencia de la ejecución.

## Escritor de acción: captura positiva

Receta: escenario `ash-vs-kim.toml`, ventana relativa 0..100,
`artifacts/uni-decomp/ash-versus/action-writer-whiff`. Completó 600 frames con
código 0: 9.127 lecturas UNI, 100 muestras, cero diferencias de bytes,
25 eventos `decoder_args` y dos escrituras de actionID (89 y regreso a 0).
El análisis sigue separando coocurrencia de enlace por argumentos.

En guest 6001 (ready+32), 06E538 escribe u16 89 en Ash+EC; el valor anterior
es 0. El evento `action_commit_args` confirma pending +F0=89, seleccionado=89
y retorno del llamador 075B44. En ASM, 075B3A guarda el resultado de
0A4410 en +F0 y 075B40 llama a 06E3A8. Esto cierra el punto de commit, pero
falta confirmar la rama del selector que produce 88 o 89.

La captura de ABI confirma, para anim81: estado=Ash+268,
descriptores=Ash+29C, arg4=Ash, cajas=Ash+314, segundo contexto=8C1906A0 y
objeto final=Ash. Los ocho offsets Sec10 leídos en la entrada del decoder son
11232,11272,11298,11336,11356,11376,11402,11422. El decoder no está todavía
recuperado en C.

## Exportación y consulta del editor

El exportador acepta varias opciones `--runtime-evidence`, valida cada UNI
hash/captura y deduplica por hash de traza. Conserva metadatos por captura y
cada observación identifica su traza; una ventana única no representa una
mezcla de ejecuciones. Los consumidores existentes siguen recibiendo la lista
de observaciones filtrada por acción.

El sidecar de Ash conserva la traza anterior (88/95) y la primera headless (89).
Los handlers `/api/mapped_info?char=00&action=88`, `89` y `95` devolvieron 200,
con observaciones exclusivamente de la acción pedida y ambas trazas presentes.
Los comandos A001 y A028 incorporan `consumer_semantics`: handler, gate,
consumo de operandos, retorno, efectos y documento de evidencia. Esa semántica
verificada del código se distingue de la ejecución del comando en una captura.

## Contacto y comparación de la variante cercana

Las siguientes ejecuciones completaron 180 frames y tienen cero diferencias
UNI. Todas usaron la misma semilla/equipos/orden y el botón A en +75.

| Captura | Aproximación/defensa | Acción Ash | Vida/stun/guardia mínimos de Kim |
|---|---|---:|---|
| `action-writer-close-hit` | derecha 44 frames, Kim neutral | 88 | 109 / 107 / 112 (dump +90) |
| `action-writer-close-block` | derecha 44; Kim atrás desde +60 | 89 | 112 / 112 / 107 (dump +90) |
| `close-88-block` | derecha 44; Kim atrás desde +75 | 88 | 112 / 112 / 109 (muestras) |
| `close-88-whiff` | derecha 37; Kim neutral | 88 | 109 / 107 / 112 (muestras) |

El último nombre describe un intento de whiff, pero fue un impacto; no se
clasifica como golpe al aire. El escenario actual `ash-close-whiff.toml`
prueba salto de Kim en +75 y requiere nueva confirmación.

`close-88-block` registró 12.041 lecturas y `close-88-whiff` 12.099, con
ventana relativa 0..140. En ambas, 075B3A guarda 88 en +F0, el dispatcher
reporta índice 12 y 06E538 hace commit en +77. `distance_predicate` capturó,
para el botón 0100 de Ash en ese frame, distancia/umbral 67/106 y 92/106,
respectivamente: ambos predicados son cercanos. El evento captura el retorno
de distancia en el store 07FF98 y el umbral en RAM que el original lee en
07FFA6; `far` es la comparación reconstruida, no una lectura del retorno final.
Hay evaluaciones de candidatos rechazados: no interpretar todos los eventos
como decisiones que llegaron a ejecutar una acción.

### Identidad del defensor durante daño

El dump del impacto muestra Kim acción 304, descriptor 0105 y puntero de
animación +200=NULL. El launcher y la sonda filtraban por ese puntero, de modo
que antes omitían a Kim durante la reacción y mostraban sentinelas. Se corrigió
la identidad usando descriptor primario/lado/slot activo en el launcher y
actor primario/facing en las muestras de sonda. Las capturas nuevas conservan
la acción 304 y posición del defensor. El launcher ahora registra también
stun y guardia del `PlayerExtra` activo, además de vida.

### Verificación C y editor

El nuevo lote recupera el predicado de distancia 07FF10 y siete dependencias
completas. El comparador pasó 23.551 casos, sin warnings en su build final;
el C sigue compilando C99 con warnings como errores. Ninguna función de este
lote sustituye aún el recomp.

La API devuelve ahora la entrada Sec4 y sus comandos para cada acción; Ash
88/89/95 resolvieron entradas 60/61/67 y consumidores A001/A028. El visor de
acciones añade un panel plegable con capturas y semántica verificada, mostrando
la limitación de coocurrencia. Se verificaron handlers y sintaxis JavaScript;
queda pendiente revisión visual del panel en navegador.

## Triada de acción 88 confirmada

La primera evasión (`close-88-evade`, salto en +75) también recibió el golpe:
Kim pasó por 8/11 y reacción aérea 362, perdiendo 3 de vida y 5 de stun.
La receta actual adelanta el salto a +60. `close-88-early-jump` completó la
acción 88 sin cambio de vida/stun/guardia: 12.119 lecturas, cero mismatches,
14 muestras de Ash 88 y retorno a neutral. Los controles de impacto y bloqueo
conservaron 21 muestras de 88; esa diferencia no se etiqueta como hitstop
hasta resolver su consumidor de tiempo.

```sh
python3 scripts/analyze_recomp_versus_trials.py --action 88 \
  --trial whiff=artifacts/uni-decomp/ash-versus/close-88-early-jump \
  --trial hit=artifacts/uni-decomp/ash-versus/close-88-whiff \
  --trial block=artifacts/uni-decomp/ash-versus/close-88-block \
  --out docs/research/animation/ash-88-controlled-trials-2026-10-01.json
```

El analizador confirmó capturas completas, muestras consecutivas sin actor
faltante, misma acción P1, equipos/orden/líderes, semilla, binario y UNI,
contadores iniciales iguales, cero mismatches y hash de traza vigente.
Resultado: whiff 0/0/0, impacto -3/-5/0 y bloqueo 0/0/-3 (vida/stun/guardia).
El nombre histórico `close-88-whiff` conserva el intento original que resultó
en impacto; el informe lo clasifica explícitamente como hit.

La captura anterior `ash-normal/run03` ya mostraba Ash 88 en frame 4802,
con x=97 y Kim x=198: diferencia 101, menor que 106. La nueva captura lejana
muestra x=608/928: diferencia 320. Esta comparación concuerda con los
registros ROM 88/89 y el C del predicado; el escritor exacto de la captura
antigua no estaba instrumentado.

El sidecar preserva cinco trazas y adjunta el informe de la triada. La API y
el panel de acción muestran los cambios observados separados de los campos
UNI de daño/stun aún desconocidos. Las funciones recuperadas, semántica de
opcodes y selección cercana/lejana están documentadas en `docs/decomp/kofxi/uni.md`.

### Próximo paso pendiente

Seguir la aplicación de cajas hasta el contacto después de la comparación
del lector descrita abajo. La triada no demuestra todavía qué byte UNI causa
los deltas de contadores ni la duración de hitstun/blockstun. El plan permanece
activo con ese alcance.

## Comparación del lector completo y auxiliares C

`uni_decode_animation` recupera 082D78 hasta 0838FA. El comparador
`recomp/tools/verify_uni_animation.cpp` ejecuta el SH-4 original y luego el C
desde la misma RAM inicial; compara retorno, una secuencia intercalada de
lecturas/escrituras (ancho, dirección, valor) y la RAM final externa. Excluye
tráfico de código/literales y pilas privadas; no afirma equivalencia de la pila ABI.

Con `--lifted-callees` el lado C usa exclusivamente las auxiliares recuperadas
para los targets alcanzados; rechaza targets desconocidos. Se recuperaron
08394C/084E7C (handlers realmente vacíos), 083966/084E96 (reinicios),
082408/082528 (colas extendidas), 0BD30E (registro de cuerpo) y
0C5FCC/0C5FE0 (preparación de trabajo de colisión).

Resultados: 14 registros reales de anim80/81, cada uno con el estado capturado
y cinco variantes de flags, sobre RAM de bloqueo, impacto y golpe al aire:
**252 casos PASS**. Una matriz sintética adicional cubre 256 combinaciones de
flags, descriptores múltiples, seis ranuras de cajas, coordenadas signed,
facing, cursores y ambos formatos extendidos: **256 casos PASS**.
Estas variantes son comparaciones aisladas de función, no nuevas partidas.
No verifican otros tipos de callback ni prueban aún la causa del daño.

Reproducción para cada carpeta de la triada (sustituir `TRIAL`):

```sh
build/recomp/kofxi_verify_uni_animation \
  artifacts/uni-decomp/ash-versus/TRIAL/capture-90-ash-contact-candidate.ram \
  artifacts/uni-decomp/ash-versus/TRIAL/uni-probe \
  --lifted-callees --record-modes \
  11056 11088 11116 11136 11180 11200 \
  11232 11272 11298 11336 11356 11376 11402 11422
```

Para la matriz, reemplazar `--record-modes` y offsets por `--matrix`.
Logs locales: `artifacts/uni-decomp/ash-versus/decoder-*-modes.log` y
`decoder-lifted-matrix.log`. La ruta estática siguiente ya identificada es
082D78 → registros de caja → 0B28DC → 0B299C/0B2AF8 → 0B4768;
debe comprobarse en la triada antes de atribuir semántica de contacto.

### Sonda de contacto: primer impacto verificado

La sonda registra ahora tres eventos adicionales dentro de su ventana:

- `collision_callback_args`: store del prólogo 0B476C; conserva ambos
  punteros y diez bytes de cada caja antes de probar la geometría.
- `collision_queue_args`: store 0B4D10 dentro de 0B4C86; argumentos originales
  guardados en SP+14/SP+10, bytes de cajas y actores activos. Marca la entrada
  al registro del resultado, sin afirmar aún qué reacción de combate sigue.
- `combat_counter_write`: escrituras que se solapan con vida, stun o guardia
  de los seis slots de los equipos. Conserva campo anterior, store bruto,
  ancho, PC exacto, PR y r4..r7; el observador se ejecuta antes del store.

La compilación terminó. `contact-writers-hit` completó 180 frames, código 0,
con 12.041 lecturas UNI y cero diferencias de bytes. Captura reproducible:

```sh
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/ash-close-hit.toml --frames 180 --headless \
  --uni-probe rom_samples/personajes/0004_0000.UNI --uni-first 0 --uni-last 140 \
  --out artifacts/uni-decomp/ash-versus/contact-writers-hit
```

Los controles de bloqueo y evasión completaron con el mismo binario. Los hashes
de esa nueva serie serán distintos de la triada anterior por la instrumentación;
no se debe mezclar la serie nueva con la anterior para afirmar igualdad de binario.

En +83 hubo un callback y un resultado encolado: caja Ash 88, ranura 0,
`1e0050002000000e0aff` al entrar al callback y `1e0050002040000e0aff` al
encolar, contra Kim neutral, ranura 1,
`00005c0001003f0c0cff`. En +84 el store 07700C aplicó vida 112→109;
077572 aplicó stun 112→106, seguido de 077676, 106→107. El mínimo muestreado
107 representa -5; el store de pérdida es -6. 077676 vuelve a incrementar
en +101, +118 y +136 dentro de la ventana observada.

El ASM y los exports identifican 07700C dentro de 076F60, que consume y limpia
el acumulador `object+0x4A8`; 077572 está en 0774C8 y consume `+0x4BC`.
077676 pertenece a 0775C8, recuperación por temporizador. La cadena estática
de cálculo incluye 0A55A4 → 0A5378/0A54E8 → acumuladores → 076F10.
Los argumentos observados de los tres stores tienen r4=Kim (`8C199B6C`).
Esto localiza los escritores; todavía falta observar productores y entradas
de las fórmulas para atribuir el resultado a bytes concretos del UNI.

Informe con hashes y eventos: `../runtime/ash-88-contact-hit-2026-10-01.json`.
El analizador exige partida completa, análisis UNI sin diferencias ni truncado
y hash de traza vigente:

```sh
python3 scripts/analyze_recomp_uni.py \
  artifacts/uni-decomp/ash-versus/contact-writers-hit/uni-probe
python3 scripts/analyze_recomp_uni_contact.py \
  artifacts/uni-decomp/ash-versus/contact-writers-hit \
  --out docs/research/runtime/ash-88-contact-hit-2026-10-01.json
```

### Triada con PCs de contacto y escritores

Las tres partidas completaron 180 frames y el análisis UNI confirmó cero
diferencias de bytes. El comparador de triadas confirmó acción 88, condiciones
iniciales comunes, mismo binario/UNI y resultados esperados. Informe:
`ash-88-contact-controlled-trials-2026-10-01.json`.

| Control | Candidatos 0B4768 | Resultados encolados 0B4C86 | Stores iniciales en +84 |
|---|---:|---:|---|
| Al aire | 3 (+83/+84/+85) | 0 | Ninguno |
| Impacto | 1 (+83) | 1 (+83) | Vida -3; stun -6 y recuperación +1 |
| Bloqueo | 1 (+83) | 1 (+83) | Guardia -4 y recuperación +1 |

El bloqueo usa la misma caja Ash 88/ranura 0 contra Kim acción 39/ranura 2,
bytes `000058001c003f0c0cff`. El escritor de pérdida de guardia es 077732,
retorno 076F46; el de recuperación es 077814, retorno 076F4C, observado en
+84 y +120. Los informes de bloqueo y golpe al aire están junto al de impacto
en `../runtime/ash-88-contact-{block,whiff}-2026-10-01.json`.

La caja de ataque queda enlazada a **Sec10+11156..11161**, dentro de
anim80/registro 3 (inicio 11136, descriptor 177). Bytes UNI:
`00 20 28 0f 0a 0e`. La captura de impacto lee esos tres words en +83:
08231E lee 2000 en 11156, 0830FC lee 0F28 en 11158 y 083168 lee 0E0A en
11160. El C comparado produce x=30, y=80, tipo=20, selector=0 y parámetros
7/8=0E/0A, correspondientes a los bytes de la caja que recibe el callback.
El flag runtime 40 se aplica después por la ruta de colisión/facing; no es un
byte crudo adicional del registro UNI ni un valor de daño.

El próximo enlace pendiente es el productor de los acumuladores de vida,
stun y guardia (4A8/4BC y el de guardia), seguido de sus entradas externas y
fórmulas. La geometría del registro de ataque ya está conectada al contacto;
los nombres y unidades de los parámetros de gameplay requieren ese recorrido.

**Actualización:** el informe `ash-88-formula-hit-2026-10-01.json` cerró ese
enlace parcial. El RAM dump contiene Sec3 completa, idéntica byte a byte a la
Sec3 del UNI de Ash. El getter lee el registro 0 del subarray 0: campo 2 en
Sec3+29 devuelve 4 y campo 6 en Sec3+33 devuelve 6. En la misma resolución,
`0x8C0A55A4` recibe −3 en vida y −6 en stun; la aplicación escribe vida −3
y stun −6, y el temporizador recupera stun. Esto confirma los bytes
de entrada de esta acción y esta captura; los nombres, escalas y
generalización a otros movimientos siguen abiertos. El sidecar ahora expone
los 64 registros de 18 bytes con valores crudos y signedness verificada, sin
etiquetarlos como daño universal.

La traza también atribuye campo 11 (`6`) al retorno del getter en `0x8C0A564C`,
campo 13 (`0`) a `0x8C0A5668` y campo 15 (`7`) a `0x8C0A574C`; corresponden
a consumidores del camino normal de impacto en `0x8C0A55A4`. El informe
conserva PC/caller, resultado y offset Sec3 de cada lectura, y valida el valor
contra los bytes crudos. Sirve para promover la relación de consumo de esta
acción; aún no hemos aislado todos los términos de la fórmula ni repetido los
valores para otras acciones/personajes.

La comparación de la misma acción contra Oswald repitió exactamente la caja
y las lecturas Sec3. El acumulador de vida ya era −4 antes de actualizar la
vida, frente a −3 contra Kim; el stun previo a aplicación fue −6 en ambos
casos. La vida observada cambió −4/−3 respectivamente. Esto sitúa el efecto
del receptor dentro de la fórmula previa al acumulador, coherente con el map
dependiente del defensor recuperado estáticamente. Informe:
`../runtime/ash-88-receiver-map-2026-10-01.json`. Los dos informes de captura
se incorporan al sidecar y al panel de acción 88 del editor con offsets y
hashes; sus valores quedan acotados a Ash 88 y estos dos receptores.

**Triada repetida contra Oswald (2026-10-09):** se ejecutaron escenarios
equivalentes de Ash 88 con el mismo hash de binario
`b0cf1ad9cc9db026a71e613c519d45581629c1ff419c31eca98375561ac7a477` y el
mismo hash UNI `79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9`.
El hit encoló una pareja de acción 88 y produjo vida 112→108 y store de stun
112→106, seguido por recuperación; el block encoló la pareja con acción 39 de
guardia y produjo guardia 112→108, sin cambio de vida; el whiff tuvo tres
candidatos geométricos, pero cero parejas encoladas y cero stores en los
contadores. Los informes conservan las trazas, estado de RAM, parámetros y PCs:
`../runtime/ash-88-contact-oswald-hit-2026-10-09.json`,
`../runtime/ash-88-contact-oswald-block-2026-10-09.json` y
`../runtime/ash-88-contact-oswald-whiff-2026-10-09.json`. UNI pasó el análisis
de bytes sin diferencias en las tres corridas. La triada amplía la
reproducibilidad de estados observados; no valida todavía una cadena de
combate ejecutada con C recuperado.
