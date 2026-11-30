# Lista completa de comandos de input (`0451_cmndlist.cib`)

> Fuente: `fs_extracted/0451_cmndlist.cib` (3.260 bytes).
> El manifiesto del FS la lista en `0x08A40800` con tamaño 3260.
> En runtime el juego la carga en `0x8CF6C620`; el puntero está en
> `0x8C35BD54`.
> Datos completos: [`f4-ai-cmndlist-2026-10-18.json`](f4-ai-cmndlist-2026-10-18.json).

El archivo empieza con la misma firma que el runtime:

```text
0075 00EC 0106 0120 013A 014E 0162 0176 018A 019E 01B2 ...
```

`word[0] = 0x0075` (117) es el número de sub-scripts; las 117 palabras
siguientes son offsets relativos a la base. Los sub-scripts ocupan
`0x00EC..0x0C8A` sin huecos: la longitud de cada uno es
`2 + 6 * count` bytes, y el siguiente offset coincide exactamente.

## Formato

Cada sub-script:

```text
word[0] = count
count × [word1, word2, word3]
```

- `word1` bit 14: rama/fallback; bits 5..11: parámetro; bits 0..4: contador
  que `fn_8c07e536` extrae con `& 31`.
- `word2`: máscara. `fn_8c0811f8` lo ignora, pero `fn_8c07e536` hace
  `sp+18 &= word2` antes de evaluar la condición. En el archivo es `0x00FF`
  (449 entradas) o `0xFF00` (16).
- `word3`: bits 0..7 son máscara de botón para `fn_8c0811f8` (elige el primer
  bit puesto: 0→1, 1→2, 2→4, 3→8, 4→5, 5→9, 6→6, 7→10). Los bits altos
  (`0x0100/0x0200/0x0400`) **no se propagan** por `fn_8c0811f8`: esa función
  escribe el código mapeado (0 si no hay bit bajo), no el word3 crudo. En
  `fn_8c07e536` sí se usan como condición/trigger.

## Dos consumidores

- **Productor**, `fn_8c0811f8`: decodifica el sub-script y escribe dos arrays
  por slot (`+28` y `+286`) con `param+1` y el código de botón.
- **Consumidor**, `fn_8c07e536`: en `0x8C07E5A6..B6` extrae `word1 & 31`
  (`sp+48`), `(word1 & 0xFE0) >> 5` (`sp+40`) y el bit 14; en
  `0x8C07E5DA..F0` guarda word2 y word3; en `0x8C07E67A..680` enmascara el
  word de estado con word2; en `0x8C07E682..6B2` compara con word3 (igualdad
  si es 0, AND si no); y en `0x8C07E614..6A8` descuenta ambos contadores con
  el valor del array (`param+1`). El bucle sigue mientras `sp+40 > 0`.
  La semántica exacta de “ventana” vs “duración” sigue pendiente. Además,
`sp+40` se inicializa con `param` y se decrementa con `param+1`, así que
queda ≤ 0 tras la primera entrada; la rama `sp+40 > 0` no es un contador de
repeticiones simple en ese camino.

El flujo del consumidor es un **matcher de secuencia**:

- `sp+26` = número de entradas del sub-script.
- `sp+64` = entradas ya emparejadas; se incrementa en `0x8C07E7DC`.
- Al llegar a `sp+26`, devuelve `sp+28` (`0x8C07E7F4`).
- `sp+48` se consume con `param+1` por entrada; si queda negativo, falla.
- `sp+40` se consume igual y underflowea; su rama no es un contador de
  repeticiones simple.

**Hipótesis no confirmada:** `word1 & 31` sería la ventana de input en frames
(los valores observados son 6/8/9/11/18/20, típicos de comandos de pelea).
Para `param`, la hipótesis de carga/hold (40/60) **no está apoyada** por
`fn_8c07e536`: `param` solo inicializa `sp+40`, que se decrementa una vez con
`param+1` y no se usa en otra parte del consumidor. Su propósito real sigue
sin identificar.

Caso de prueba ya identificado: el índice **43** (comando 78, usado en B en el
frame 6197) contiene `[512, FF, 54]`, con `word1 & 31 = 18` y `param = 40`.
Es el primer comando observado con `param != 0`; sirve para estudiar su
propósito, que por ahora sigue sin identificarse.

Intento de captura: B, ventana 235..245, `ENTRY_SNAPSHOT_PC=0x8C07E5DE`,
count 12. Las 12 capturas son de los índices 0/1 (`sp+48=6`, `sp+40=0`) en
frames 6192..6194; el índice 43 (frame 6197) no se alcanza. Para capturarlo
hace falta un store específico de ese comando o un count mucho mayor; no se
ejecutó más.

Una captura con `KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8C07E5B6` (pre-store) confirma
`sp+48 = 6` para las entradas de los índices 0/1. El `sp+40` de esa captura
todavía es el valor viejo, porque la sonda captura antes de ejecutar el
store; no sirve para leer el parámetro ya escrito. El PC debe llevar el
prefijo `0x`: sin él, el parser base 0 falla con “expected comma in entry
snapshot PCs”.

## Representaciones de input

Hay dos representaciones distintas:

- **UNI `0x74..0xC3` (80 bytes):** códigos canónicos
  `01 02 04 08 11 12 14 18 … F1 F2 F4 F8 0F 1F … FF`.
- **Runtime `0x8C110F54` (32 bytes):** mapa de bitmasks
  `0001 0002 0004 0010 0040 0008 0020 0080 …`.

`fn_8c07f4dc(index)` toma `index & 15`, lee el mapa y hace
`resultado = mapa[index] | (word & 0x3F00)`. No es la tabla UNI; es la
normalización a bitmask que usa el consumidor para comparar con `word3`.

La tabla UNI son 20 grupos de 4: 16 grupos `(n, 1/2/4/8)` para `n=0..F`, más
4 grupos `(n, F)` para `n=0..F`. Ejemplo: `0x54` = grupo 5, botón 4.

La comparación real en `fn_8c07e536` resuelve la ambigüedad:

```text
boton = word[tabla + 28 + idx*4 + 2]
norm  = fn_8c07f4dc(boton)       # bitmask
norm &= word2                    # word2 = 0x00FF o 0xFF00
if word3 == 0:  require norm == 0
else:           require (norm & word3) != 0
```

Por tanto **`word3` es una máscara/condición**, no un código canónico de UNI;
el solapamiento con la tabla de 80 códigos es incidental. `word2` selecciona
el byte bajo o alto del bitmask normalizado.

## Verificación

Un parse independiente del `.cib` comparado contra `scripts[]` del JSON dio
**0 diferencias** para los **117 sub-scripts** y las **465 entradas**,
incluidos offsets, counts y las tres palabras de cada entrada.

## Estadísticas

| dato | valor |
|---|---|
| sub-scripts | 117 |
| entradas | 465 |
| offsets | `0x00EC..0x0C8A` |
| counts | 1:1, 2:32, 3:25, 4:28, 5:9, 6:9, 7:5, 8:2, 9:1, 10:3, 12:2 |
| entradas con bit 14 | 3 |
| entradas con `word2=0xFF00` | 16 |
| entradas con parámetro ≠ 0 | 14 |

Distribución de `word1 & 31` (bits 0..4): 11→206, 8→69, 18→52, 20→43,
6→30, 13→29, 9→22, 30→6, 12→5, 2→2, 1→1. El parámetro ≠ 0 aparece sobre
todo con low5=18 (40/60) y una vez con low5=11 (4). No hay un mapeo simple
low5 → botón; la semántica exacta sigue abierta.

## Casos especiales

Bit 14:

| índice | entrada | palabras |
|---:|---:|---|
| 31 | 0 | `4008 FF 0000` |
| 32 | 0 | `4008 FF 0000` |
| 32 | 1 | `400B FF 0000` |

`word2=0xFF00` (índices 30, 38, 49, 50, 51): 16 entradas, todas con
`word3` en `0x0100/0x0200/0x0400` y `word1` 8/B. Ejemplo: índice 49,
entrada 0: `0008 FF00 0200`.

Parámetro ≠ 0:

| índices | palabras | lectura |
|---|---|---|
| 24,25,26,27,28,29,43,54,55 | `0512 FF xx` | parámetro 40 |
| 111,112,113,114 | `0792 FF xx` | parámetro 60 |
| 47 (entrada 2) | `008B FF 0000` | parámetro 4 |

## Correspondencia con el runtime

Los índices ejercitados en las trazas coinciden exactamente con el archivo:

| índice | offset | target runtime | count | primeras entradas |
|---:|---|---|---:|---|
| 1 | `0x0106` | `0x8CF6C726` | 4 | `6 FF 4`, `6 FF 0`, `6 FF 4`, `6 FF 0` |
| 4 | `0x014E` | `0x8CF6C76E` | 3 | `8 FF 4`, `B FF 40`, `B FF 2` |
| 5 | `0x0162` | `0x8CF6C782` | 3 | `8 FF 80`, `B FF 2`, `9 FF 8` |
| 43 | `0x062E` | `0x8CF6CC4E` | 2 | `8 FF 8`, `512 FF 54` |

## Uso en runtime (A)

`fn_8c07e536` se llama desde `0x8C07E4FC` (`fn_8c07e470`) para los slots
0/1/5. En la ventana de 480 frames se ejecutó **1.890 veces** y evaluó estos
índices:

| índice | llamadas |
|---:|---:|
| 0 | 931 |
| 1 | 931 |
| 19 | 18 |
| 48 | 4 |
| 4, 5, 12, 23, 96, 115 | 1 cada uno |

Por slot: 0 → 934, 5 → 748, 1 → 208. `fn_8c07cc08` se llama con los mismos
índices y marca su estado de 2 bits en la tabla `0x8C217500`. Esto es
consistente con un **matcher de comandos de input** consultado por ambos
lados, no solo con una tabla de acciones del CPU.

### Selección de índice

`fn_8c07e3ec` repite el mismo corte que `fn_8c08104c`:

- `r5 < 35`: llama `fn_8c07e01e(slot, r5, flag)`.
- `r5 >= 35`: `index = r5 - 35` y llama `fn_8c07e470(slot, index)`.

En A, `fn_8c07e470` recibe:

| índice | llamadas | frames | llamante |
|---:|---:|---|---|
| 0, 1 | 931 cada uno | 5910..6436 | `fn_8c07e3ec` |
| 19 | 18 | 6079..6319 | `fn_8c07e3ec` (slot 0) |
| 48 | 5 | 6397..6400 | `fn_8c080e40` (slot 5) |
| 4 | 2 | 6258 | `fn_8c07e3ec` |
| 5, 12, 23, 96, 115 | 1 cada uno | 6258 | `fn_8c07e3ec` |

`fn_8c080e40` comprueba el índice 48 y, si matchea, hace
`actor+1176 |= 2`. El frame 6258 es el mismo del comando script índice 4;
ese frame evalúa además 5/12/23/96/115.

La vía **ejercitada** es `fn_8c07f724` (el matcher): en
`0x8C07F870..888` lee `byte[record+18]`; si no es cero, llama
`fn_8c07e3ec(slot, valor, 0)`, que aplica el corte 35 y entra a
`fn_8c07e470`/`fn_8c07e01e`. Esa es la conexión entre el matcher de estado y
la lista de comandos.

El registro mide **24 bytes**: `sp+28 = r5` al entrar (`0x8C07F7C4`), se lee
`byte[+18]` y se avanza `+24` (`0x8C07F890`). El valor de comando sale de la
tabla de personaje que llega en `r5` (`0x8C129798`, `0x8C129888` o los arrays
`0x8C12A470`/`0x8C12A4AC`), no directamente del `.cib`.

En el snapshot `artifacts/uni-probe-synthetic/commit-ram.ram`, la tabla en
`0x8C129798` contiene registros de 24 bytes; los registros 122 y 123 tienen
`byte[+18] = 35` y `36`, que corresponden a los índices 0 y 1. **Pero** el
fallback se llama con `r6=10`, así que solo recorre los primeros 10 registros;
en ese snapshot esos 10 están a cero. Los registros 122/123 pertenecen a otra
zona/tabla no identificada. En ese snapshot las tablas apuntadas por
`0x8C12A470` (`0x8C129900/978/9F0`) también están a cero.

`fn_8c080688` elige la tabla con `valor = fn_8c07feda(fn_8c07f67e(slot))`.
`fn_8c07feda` devuelve 1/2/0 según los bits 3/2, así que la rama
`(valor & 9) == 9` **no se alcanza** en esta ruta y los arrays
`0x8C12A470`/`0x8C12A4AC` no se usan aquí. Las tablas efectivas son
`0x8C129888` (count 5, `valor=2`) y `0x8C129798` (count 10, 0/1). `r6` es el
número de registros de 24 bytes que recorre el matcher, no una máscara.

Origen ROM: `0x8C129798` corresponde al archivo en `0x119898` (mapeo
`RAM - 0x8C00FF00`). Sus primeros 10 registros —los que recorre el fallback—
tienen `byte+18=0`; son patrones de dirección (`word3` 1/2/4/8/16 y flags
`0x400/0x800`), no despachos de comando. Lo mismo ocurre con
`0x8C129888` (5 registros) y con `0x8C129900/978/9F0`. Por tanto los valores
`>=35` no están en estas tablas de patrón; vienen de otros registros/tablas.

### Tablas de estado

Las tablas que recibe el matcher desde `0x8C080xxx` también están en ROM:

| RAM | ROM | count | `byte+18` | llamante |
|---|---|---:|---|---|
| `0x8C12A2A8` | `0x11A3A8` | 3 | `0, 8, 0` | `fn_8c07ffee` (`+1168 & 2` clear) |
| `0x8C12A338` | `0x11A438` | 2 | `0, 0` | `fn_8c080cd0` |
| `0x8C12A368` | `0x11A468` | 5 | `0, 8, 0, 0, 0` | `+1168 & 2` set |
| `0x8C12A3E0` | `0x11A4E0` | 4 | `12, 0, 0, 0` | `+1172 & 1` set |
| `0x8C12A2F0` | `0x11A3F0` | 1 | `0` | `fn_8c080dd0` |
| `0x8C12A308` | `0x11A408` | 2 | **`35, 36`** | `fn_8c080e08` |

Solo `0x8C12A308` despacha comandos de script: sus dos registros son
`cmd 35` y `cmd 36`, es decir, índices **0 y 1**. Eso explica que sean los
dos índices evaluados en cada frame. Las demás tablas contienen `0` o
comandos directos `<35`.

El bloque global de tablas de estado en ROM (`0x11A3A8..0x11A540`) contiene
comandos `0/8/12/35/36`; **no** contiene 19, 48 ni el resto de índices
observados. Esos índices deben venir de otra tabla/zona, probablemente de
datos de personaje, todavía no localizada.

La otra ruta, `fn_8c07e3a6`, lee `command = word[record+4]` y
`mask = word[record+14]`, obtiene el slot con `fn_8c07a3e2(actor+220)` y
llama `fn_8c07e3ec`. **Sí se ejecuta**: el hook directo a `0x8C07E3A6` no la
capturó, pero en la traza de `fn_8c07e3ec` aparece el caller `0x8C07E3CE`
(dentro de `fn_8c07e3a6`) con estos valores:

| `r5` | índice | llamadas | frames |
|---:|---:|---:|---|
| 0 | directo | 350 | 6280..6304 |
| 54 | **19** | 18 | 6079..6319 |
| 39 | 4 | 1 | 6258 |
| 40 | 5 | 1 | 6258 |
| 47 | 12 | 1 | 6258 |
| 58 | 23 | 1 | 6258 |
| 131 | 96 | 1 | 6258 |
| 150 | 115 | 1 | 6258 |

Eso explica los índices 19 y 4/5/12/23/96/115. El índice 48 viene aparte:
`fn_8c080e40` llama `fn_8c07e470(slot, 48)` en 6397..6400.

`fn_8c07e3a6` es el **handler #3** de la tabla de punteros `0x8C12A440`
(ROM `0x11A540`). `fn_8c07dd38` recorre esa tabla en orden, lee
`0x8C12A440[index*4]` y llama al handler con `r4`/`r5`; se detiene cuando
el handler devuelve distinto de cero. La tabla contiene
`0x8C07DD9C, DEA8, DF88, E3A6, E8FC, E94C, EB0A, EBE2, ECB6, ED36, EE80,
C854`.

El descriptor continúa en ROM:

| rango | contenido |
|---|---|
| `0x11A540..0x11A56C` | 12 punteros a handlers |
| `0x11A570..0x11A5A8` | 15 punteros, 5 grupos de 3 (`0x8C129900/978/9F0`) |
| `0x11A5AC..0x11A5E4` | 15 conteos, todos `5` |
| `0x11A5E8..` | siguiente grupo de punteros (`0x8C129A68`, `0x8C129AE0`, …) |

El registro de comandos que recibe `fn_8c07e3a6` viene de esa cadena de
estado, no de la lista global.

La cadena completa es:

```text
fn_8c07cd44(actor, mode)   [slot = fn_8c07a3e2(actor+220)]
  -> fn_8c07d114(r4=word[actor+234], r5=byte de input, r6=registro en stack)
  -> fn_8c07dd38 (tabla de handlers)
     -> fn_8c07e3a6 (handler #3)
        -> fn_8c07e3ec (corte 35)
           -> fn_8c07e01e (<35) o fn_8c07e470 (>=35)
              -> fn_8c07e536 / fn_8c07cc08 (lista 0451_cmndlist.cib)
```

`word[actor+234]` es el **selector de movimiento/comando**; `r5` sale del byte
alto de un word del input. `fn_8c07d114` convierte ese par en el registro que
leen los handlers. Por eso el comando sale del **registro de input del
actor**, no de una tabla de personaje estática.

Campos confirmados del registro que escribe `fn_8c07d114`:

| offset | tamaño | uso / origen |
|---:|---|---|
| `+4` | word | comando (byte) |
| `+10` | word | byte alto del word de entrada |
| `+12` | word | 2 bits (`word >> 2 & 3`) |
| `+14` | word | flags/condición; se modifica en `0x8C07D1F0`, `D29E`, `D3BC` |
| `+33` | byte | 2 bits |
| `+36` | byte | 4 bits (`word >> 4 & 15`) |

El handler #3 lee `+4` como comando y `+14` como máscara.

## Reproducción

```sh
python3 - <<'PY'
import struct
data = open('fs_extracted/0451_cmndlist.cib', 'rb').read()
w = struct.unpack('<%dH' % (len(data) // 2), data[:len(data) // 2 * 2])
n = w[0]
for i, off in enumerate(w[1:1 + n]):
    count = w[off // 2]
    entries = [w[off // 2 + 1 + 3 * j: off // 2 + 4 + 3 * j]
               for j in range(count)]
    print(i, hex(off), count, entries)
PY
```

Traza del consumidor (escenario A):

```sh
KOFXI_C_FUNCS=none KOFXI_UNI_TRACE_CALLS=8c07e536,8c07cc08 \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-ai-symmetric-p2cpu.toml --headless \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-first 60 --uni-last 479 --out /tmp/cmd-consumer
```

```sh
python3 - <<'PY'
import collections, json, struct
base = 0x8cf6c620
data = open('fs_extracted/0451_cmndlist.cib', 'rb').read()
w = struct.unpack('<%dH' % (len(data) // 2), data[:len(data) // 2 * 2])
offs = {w[1 + i]: i for i in range(w[0])}
counts = collections.Counter()
for line in open('/tmp/cmd-consumer/uni-probe/events.ndjson'):
    e = json.loads(line)
    if e.get('kind') == 'guest_call' and e['target'] == 0x8c07e536:
        counts[(offs.get(e['r5'] - base), e['r4'])] += 1
for (idx, slot), n in counts.most_common():
    print(n, 'index', idx, 'slot', slot)
PY
```

Traza de la selección de índice:

```sh
KOFXI_C_FUNCS=none KOFXI_UNI_TRACE_CALLS=8c07e470 \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-ai-symmetric-p2cpu.toml --headless \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-first 60 --uni-last 479 --out /tmp/cmd-index
```

```sh
python3 - <<'PY'
import collections, json
counts = collections.Counter()
for line in open('/tmp/cmd-index/uni-probe/events.ndjson'):
    e = json.loads(line)
    if e.get('kind') == 'guest_call' and e['target'] == 0x8c07e470:
        counts[(e['r5'], hex(e['caller']))] += 1
for (idx, caller), n in counts.most_common():
    print(n, 'index', idx, 'caller', caller)
PY
```

Traza de los llamantes de `fn_8c07e3ec` (una corrida corta, 60..479):

```sh
ulimit -v 3000000
KOFXI_C_FUNCS=none KOFXI_UNI_TRACE_CALLS=8c07e3ec \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-ai-symmetric-p2cpu.toml --headless \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-first 60 --uni-last 479 --out /tmp/cmd-dispatch-short
```

```sh
python3 - <<'PY'
import collections, json
counts = collections.Counter()
for line in open('/tmp/cmd-dispatch-short/uni-probe/events.ndjson'):
    e = json.loads(line)
    if e.get('kind') == 'guest_call':
        counts[(hex(e['caller']), e['r5'])] += 1
for (caller, r5), n in counts.most_common():
    print(n, 'caller', caller, 'r5', r5, 'index', r5 - 35 if r5 >= 35 else None)
PY
```

Caso `param=40` (índice 43) en B, frame 6197:

```sh
KOFXI_C_FUNCS=none KOFXI_UNI_TRACE_CALLS=8c07e536 \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-ai-symmetric-p1cpu.toml --headless \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-first 60 --uni-last 479 --out /tmp/cmd-consumer-b
```

```sh
python3 - <<'PY'
import json
base = 0x8cf6c620
for line in open('/tmp/cmd-consumer-b/uni-probe/events.ndjson'):
    e = json.loads(line)
    if (e.get('kind') == 'guest_call' and e['target'] == 0x8c07e536
            and e['frame'] == 6197):
        print(e['frame'], e['r4'], hex(e['r5']), 'offset', hex(e['r5'] - base))
PY
```

## Límites

La lista está completa y es contigua. `word2` y los bits altos de `word3`
tienen uso observado en `fn_8c07e536` (máscara y trigger), pero queda
pendiente el significado exacto de los bits 0..4 de `word1`, del parámetro y
de la condición que elige cada índice desde las funciones de estado. El
índice 43 se leyó con el runtime en `0x8CF6CC4E`, lo que confirma que los
offsets del archivo son relativos a la base y no a una copia distinta.
