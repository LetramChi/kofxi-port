# Estado y punto de reinicio - 13 octubre 2026

## Que se hizo en esta sesion

1. **Se cerro la cadena del tag por el lado del consumidor.** El llamante que convierte el retorno
   del selector en el campo de accion es el **driver `0x8C075A2C`**, que es C recuperado
   (`decomp/kofxi/src/uni.c:958`): llama a `0x8C0A4410`, y si el retorno no es -1 lee los flags de
   estado por `0x8C0A42C8` y escribe el valor en `context+244` (`+0xF4`) cuando `flags & 0x2020`, o
   en `context+240` (`+0xF0`, la accion pendiente) si no, camino en el que ademas llama al update
   transcrito `0x8C06E3A8`. El otro candidato cercano, `0x8C075952`, es solo un envoltorio.

   Cadena completa, cerrada por los dos lados: `x+y` -> el selector recorre la tabla de 21 -> el
   **candidato 8 devuelve 66** (medido) -> el driver lo guarda en `+0xF0`/`+0xF4` (leido en C) -> la
   accion es 66 (medido).

2. **E3 ejecutado: versus no puede responder al resultado.** Con la salud del punto activo del
   jugador 1 forzada a cero, la cadena de escenas es identica a la normal. El contador de salud no
   decide el resultado, igual que el reloj no dispara el fin de ronda, y el conductor de versus no
   tiene concepto de victoria/derrota.

3. **El inventario de clases de comando, con las tablas volcadas.**
   `docs/research/runtime/f4-input-command-classes-2026-10-11.md`, con las correcciones del dia
   siguiente: todo el input desemboca en **un unico emparejador compartido** (`0x8C07F724`) y las
   tablas de comando **no son listas de punteros** sino arrays de **descriptores empaquetados**.
   El volcado esta en `f4-input-command-tables-dump-2026-10-12.md`, regenerable con
   `scripts/dump_command_tables.py` desde `decrypted/ax3201p01.fmem1.dec`
   (`offset = direccion guest - 0x8C000000 - 0xFF00`, verificado contra `0x8C12B3DC`).

4. **Hallazgo negativo de metodo (input).** Los candidatos se **sondean todos cada frame**: el
   cargado de Ash y el cuarto de circulo de Iori entran los **mismos 17** cuerpos C. La clase de
   comando **no** se distingue por que cuerpo entro; lo que discrimina es que candidato devuelve la
   accion.

5. **F5 medido entero sobre la grabacion de arcade.** El flujo tiene 21 escenas y ahora se sabe que
   es cada una: `50463491` es el combate en curso (4800 frames), `50529032` la transicion de ronda,
   `508567xx` el cierre, y **`50987778` / `50791170` la pantalla de victoria con su frase** (distintas
   entre si, cada una seguida de un combate nuevo). Y se corrige el "cero cruces de salud a cero":
   **en el frame 30562 la salud del jugador 2 pasa de 1 a 0** y el campo toma `65535` (-1 con signo).

6. **F6: la celda de Kyo quedo acreditada sin interprete** (`f4-input-command-window-kyo`), que era
   la que el aviso detecto como no cubierta por la corrida lanzada con 25 celdas.

## Lo que queda, por orden de valor

| # | trabajo | estado | coste estimado |
|---|---|---|---|
| 1 | **Rama de derrota del modo arcade** | **medida el 15 de octubre** (KO del equipo propio, final por tiempo y su distinción por el flag): `f4-arcade-defeat-branch-2026-10-15.md` | quedan etiquetas y router |
| 2 | **Atribucion notacion<->tabla** (input) | cargado y cuarto de circulo atribuidos al candidato 4 (13 oct); el recorrido de tablas corregido el 15 oct (`f4-input-command-classes-2026-10-11.md` §8.10) | quedan los gates y las tablas por clase |
| 3 | **F7..F9** (escritorio, consolas, entrega) | sin empezar | no acotado |
| 4 | Eventos por PC de store | primera mitad cerrada; falta el runtime | 1 h |
| 5 | Equivalencia temporal del resto de filas | diferencias declaradas | no acotado |

### 1. Rama de derrota (el siguiente paso recomendado)

**Cerrada el 15 de octubre** en su parte observable: el guion con actores validos es el combate 3 de
la grabacion con P1 inerte desde el 13702, y con el llegan el KO del equipo propio, el final por
tiempo y la distincion entre ambos por el flag `timeover` (que el muestreo de arcade ahora lleva).
Evidencia y limites en `f4-arcade-defeat-branch-2026-10-15.md`. Lo que el parrafo de abajo daba por
faltante —el guion y la etiqueta de la rama— esta resuelto en su parte medible; lo que sigue abierto
es el nombre de cada pantalla, el router de resultado y repetirlo en otros combates. **No acredita
equivalencia C-vs-SH-4** de contexto CPU, RAM global ni IRQ: son replays con el arranque por defecto,
no celdas diferenciales.

**Lo que ya estaba implementado** (contexto historico): el forzado de salud del modo arcade existe y es un timer del planificador
por frame en `register_devices.cpp` (`KOFXI_POINT_HEALTH="lado:frame:valor[;...]"`, con
`KOFXI_POINT_HEALTH` anadido a `PRESERVED_ENV` del runner). Medido que **el pin no cierra la ronda**
(tres corridas: aplicado una vez, fijado y por frame; el muestreo ve P1=0 durante 6000 frames y la
ronda no se resuelve). El 15 de octubre se midio ademas **por que**: con el pin a 0 el miembro cae
pero el punto activo no avanza (el propio registro del control lo dice: `point=0` en 6300 frames), y
la explicacion del «P2 con `object=0`/`char_id=255`» de la corrida inerte es que `active_object()`
exige el bit `0x100` del descriptor y el lado de CPU de arcade lleva `0x200`.

### 2. Atribucion notacion<->tabla

**Metodo que funciona, ya medido**: `KOFXI_UNI_ACTION_SELECTOR_TRACE=1` **sin** `KOFXI_UNI_PROBE_DIR`
(modo solo-selector, ventana relativa ilimitada) y con `KOFXI_C_FUNCS=none` (con el override C no hay
stores con PC de invitado). Con eso el `stored_index` sale y **el cargado de Ash queda atribuido**: el
candidato indice 4 (`0x8C07CC98` en la tabla volcada `0x8C12B3DC`) devuelve la accion 188. Dos trampas
medidas: con sonda completa la ventana es absoluta y descarta todos los stores, y con el override C el
store buscado no ocurre. Falta repetirlo para el cuarto de circulo y decodificar el descriptor.

## Reproduccion minima

```sh
# volcado de tablas de comando (verificado contra 0x8C12B3DC)
python3 scripts/dump_command_tables.py

# celda de Kyo sin interprete (la que faltaba)
python3 scripts/run_f4_matrix.py --spec docs/research/runtime/f4-mechanic-matrix-spec.toml \
  --only f4-input-command-window-kyo --binary build/nointerp/games/kofxi/kofxi_boot \
  --out-root artifacts/versus-nointerp-kyo --matrix /tmp/f6-kyo.json

# flujo de arcade desde la grabacion completa (21 escenas; la salud por frame esta en events.ndjson)
python3 -c "
import json
d='artifacts/arcade-runs/20261010T020041.480546Z/events.ndjson'
for line in open(d):
    e=json.loads(line)
    if e.get('kind')=='frame' and any(f.get('health')==0 for f in (e.get('fighters') or [])):
        print('salud a cero en frame', e['frame'], e.get('scene')); break
"
```

## Nota de espacio (13 de octubre)

Una corrida de replay murio a media escritura del registro (`rc=1`, `events.ndjson` cortado a media
linea, el log tambien) y la causa fue **cuota de usuario**: el `cp` de la flash inicial respondio
`Disk quota exceeded` aunque `df` daba 38 GB libres en el sistema de ficheros. El directorio
`artifacts/` pesa **63 GB**, de los cuales 5,7 GB son corridas de arcade. Las corridas de prueba de
esta sesion se escribieron en `/tmp` y se limpiaron, pero conviene saberlo antes de lanzar sesiones
largas: si vuelve a morir a media escritura, es esto, no el emulador.

## F6 cerrado: 26 de 26 celdas sin interprete (13 de octubre)

La matriz completa corre **sin el interprete de desarrollo**: 26 celdas, 26 aceptadas
(`docs/research/runtime/f6-nointerp-matrix.json`, versionado). Las seis que faltaban se anadieron al
final con `--only`, que es la forma correcta de reanudar: el script **no salta** las celdas ya hechas,
recorre todas y solo fusiona al escribir, asi que relanzarlo entero repite 20 celdas, consume cuota y
agota su propio timeout.

Fallo y causa de la ultima celda: `f4-ai-round-timeout` abortaba con `versus: unknown native spec
field`. No era el escenario -el spec nativo generado llevaba `clock 60 0 0`, correcto- sino el
**binario `nointerp`, que estaba desactualizado y no conocia el campo `clock`**. Recompilado
(`cmake --build build/nointerp --target kofxi_boot`), la celda pasa. Leccion para la proxima vez: el
build de comparacion se recompila igual que el principal; una celda que aborta al parsear el spec es
lo primero a mirar.
