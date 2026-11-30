# Lote de input de combate: primer barrido (11 octubre 2026)

Cobertura con `scripts/uni_coverage.py` desde los puntos de entrada del lote (selector de accion
`0x8C0A4410` y la familia de candidatos `0x8C077xxx` usada por los overrides): 40 funciones
alcanzables en dos niveles, **27 sin cuerpo C**.

Los 26 con unidad generada se transcribieron con `scripts/uni_transcode.py` (ningun rechazo) y se
capturaron en una sola corrida con todos sus *primeros stores* armados:

- **17 verificados**, 1 entrada real cada uno, escenario `f3-ash-b-hit-oswald`: `0x8C07FFD8`,
  `0x8C080034`, `0x8C080842`, `0x8C080A6C`, `0x8C080CD0`, `0x8C080D10`, `0x8C080D84`, `0x8C080DD0`,
  `0x8C0A36EA`, `0x8C07A210`, `0x8C07A3E2`, `0x8C07A920`, `0x8C07DD9C`, `0x8C07F724`, `0x8C080764`,
  `0x8C0A3668`, `0x8C0A3CAC`.
- **9 sin ruta todavia**: `0x8C07914E`, `0x8C080120`, `0x8C08026C`, `0x8C0803D8`, `0x8C080488`,
  `0x8C080534`, `0x8C0805E0`, `0x8C080688`, `0x8C080828`. Cero capturas con `f3-ash-b-hit-oswald`
  (240 frames) y `f3-ash-b-far-whiff-oswald` (240), ambas con `status: complete`: hacen falta inputs
  que no cubre ninguno de los dos.

Nota de herramienta: `scripts/uni_verify_probe.py --entry` ahora acepta el tallo con o sin el prefijo
`entry-`, que es lo que permite verificar varios brazos de sonda en un mismo directorio.

## Los nueve sin ruta: busqueda ampliada

Cuatro escenarios con la sonda armada en el **primer store correcto** de cada uno (no en
entrada+2, que es un error que invalida el negativo), todos con la duracion propia del escenario y
terminando en `status: complete`:

| escenario | frames | capturas |
|---|---|---|
| `f3-ash-b-hit-oswald` | 240 | 0 |
| `f3-ash-b-far-whiff-oswald` | 240 | 0 |
| `ash-action91-gato-f3` | 180 | 0 |
| `shen-close-c-adelheid` | 240 | 0 |

Asi que hacen falta entradas que ninguno de esos guiones produce. Candidatos siguientes: el replay
de arcade (juego real) o un escenario con comandos/ventanas que estos no cubren. Queda como
pendiente registrado, no como fallo del cuerpo.

## Segunda pasada: 23 de 26 verificados

Se mira primero **quien llama** a cada cuerpo (los llamantes ya estan verificados), y luego se elige
el guion que alcanza esas ramas:

| cuerpos | guion que los alcanza | resultado |
|---|---|---|
| `0x8C080488`, `0x8C080534`, `0x8C0805E0` | `shen-recorded-motion-adelheid` (inputs grabados) | 1/1 PASS cada uno |
| `0x8C080120`, `0x8C08026C`, `0x8C0803D8` | `f4-input-sweep-ash-oswald` (guion nuevo de barrido de botones) | 1/1 PASS cada uno |

`recomp/scenarios/f4-input-sweep-ash-oswald.toml` es nuevo: 300 frames, veinte acciones por
jugador (diez botones sueltos y diez combinaciones direccion+boton, cada una seis frames),
desfasadas entre jugadores, para recorrer la cadena de comparaciones por boton de `0x8C080034`
y los bloques de decodificacion de `0x8C080842`.

**Correccion**: la primera version del guion tenia un corte que dejaba solo dos combinaciones
direccion+boton por jugador; se regenero y la celda declara ahora el contenido real. Ademas, la
celda es un **muestreo** de decodificacion: no establece por si sola buffers temporales,
prioridades de comando, ventanas ni rechazos.

### Los tres que faltan, ya diagnosticados

| cuerpo | por que no se alcanza |
|---|---|
| `0x8C080688` | esta detras de un `tst r0,r2` sobre una palabra de tabla en `0x8C080034`: ningun guion probado activa ese bit |
| `0x8C080828` | se llama desde bloques profundos de `0x8C080842`; esa funcion si se ejecuta, pero no llega tan lejos con estos inputs |
| `0x8C07914E` | mismo caso, desde `0x8C080842` y `0x8C080D10` |

Ocho escenarios probados en total para estos tres, todos con `status: complete` y cero capturas.

## Cierre de verificacion: 26 de 26

Los tres ultimos se verificaron con **entradas sinteticas sobre un RAM real** (instantanea del
escenario de movimiento) y los argumentos que le pasa su llamante: `0x8C07914E` 4/4,
`0x8C080688` 2/2 y `0x8C080828` 2/2, comparando devolucion, accesos ordenados y RAM completa
salvo pila privada. Es el mismo metodo usado para los dos cuerpos del commit: valida el cuerpo,
**no** sustituye a una captura viva, que en estos tres sigue pendiente porque sus ramas dependen
de bits de tabla que ningun guion probado activa.

## Activacion del grupo y celda de matriz

El lote entra en el arranque por defecto como grupo propio (`kTranscribedInput`, 26 cuerpos):
**23 por defecto** (los que entraron en algun guion) y los tres de entradas sinteticas opt-in, que
es la regla del arbol. `all` significa, tambien en los dos grupos transcritos, "los validados": un
cuerpo sin evidencia de juego se pide por nombre.

Validacion con el binario final, arranque por defecto contra `KOFXI_C_FUNCS=none`, muestras por
frame identicas por SHA-256 y eventos sin diferencia:

| ruta | muestras | eventos | cuerpos C entrados |
|---|---|---|---|
| `f4-input-sweep-ash-oswald` | 480/480 | 445/445 | 38 |
| `f3-ash-b-hit-oswald` | 360/360 | 384/384 | 35 |
| `ash-vs-kim` | 1200/1200 | 805/805 | 33 |
| `shen-recorded-motion-adelheid` | 600/600 | 513/513 | 38 |
| `f4-movement-ash-oswald` | 480/480 | 447/447 | 39 |

Celda `f4-input-sweep-ash-oswald` (240 frames, candidato `all`, `boot_activated=true`):
`pass | aceptado=True`, con cinco de los ocho cuerpos declarados entrando en esa ruta. La matriz
queda en **8 celdas, 8 aceptadas**.

Nota: `all` no incluia los grupos transcritos hasta esta correccion - solo `default_boot`, el
nombre del grupo, el nombre del cuerpo o su direccion. La celda lo expuso al no encontrar ninguna
entrada declarada; ahora `all` cubre los cuerpos validados de los dos grupos.
