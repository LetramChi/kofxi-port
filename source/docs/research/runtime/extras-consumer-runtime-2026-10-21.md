# El consumidor runtime del canal de extras de Sec10 (21-oct-2026)

> Cierra el hueco que quedaba en
> [`plan-estudio-extras-section10.md`](plan-estudio-extras-section10.md): los
> ocho nibbles ya tenían semántica **de escritura**, pero no se sabía **quién
> lee** lo que escriben. Con un observador de lecturas sobre el actor se ha
> localizado el consumidor y su semántica exacta.
>
> ```text
> aux = la estructura del actor
>
> nibble 2 → actor+0x28 / +0x2C   (crudo)        ┐
>                              (nibble 3 limpia estos campos)
> nibble 7 → actor+0x40 / +0x44   (crudo; flag 4)
> nibble 5 → actor+0x20 / +0x24   (×16)         ┐
> nibble 4 → actor+0x18 / +0x1C   (×256)        ├→ se suman al acumulador 16.16
> nibble 3 → actor+0x18 / +0x1C   (×256; limpia +0x20/+0x24 y +0x28/+0x2C)
> nibble 6 → actor+0x18 (1.º u16)               ┘   y a actor+0x5C
> nibble 6 → actor+0x34 (2.º u16)               → multiplicador 16.16
>                                                 (el handler lo aplica y el
>                                                  consumidor lo repite cada frame)
> ```

## 1. El instrumento: el observador de lecturas

El guest ya tenía un observador de lecturas de RAM principal
(`KOFXI_UNI_READ_RANGE="lo:hi"`, parche `0016-uni-ram-read-observer.patch` +
`0017-uni-read-instruction-pc.patch`). Registra cada lectura dentro del rango
con su PC:

```json
{"kind":"read_range","seq":812,"frame":6206,"read_pc":2359776498,"ctx_pc":2359776512,
 "pr":2359776512,"address":2350516844,"size":4,"value":54272,
 "r4":2350488428,"r5":2350488428,"r6":0,"r7":0}
```

Como los punteros de actor son deterministas para un escenario dado (con el
escenario de la sonda: P1 = `0x8C19711C`, P2 = `0x8C199B6C`), basta con pasar
el rango del actor:

```bash
KOFXI_UNI_READ_RANGE="8c197134:8c197154"   # actor+0x18 .. actor+0x38 de P1
```

El rango se normaliza a offsets (`addr & 0xFFFFFF`), así que el mismo comando
sirve para cualquier actor cuyo puntero se conozca.

## 2. `aux` es el actor

Los handlers de nibble reciben en `r5` la estructura "aux". En una captura de
entrada al handler del nibble 6 (`0x8C083C20`) con `KOFXI_UNI_ENTRY_SNAPSHOT_PC`
(el registro de contexto da los cuatro argumentos):

```text
entry-8c083c24-0: frame=6194 r4=0x8CA3BAAA r5=0x8C199B6C r6=0x00000001 r7=0x8C199B6C
```

`r5 = 0x8C199B6C` es **exactamente el actor del defensor** (el mismo puntero
que el muestreo del versus llama `object` para P2). O sea que **los offsets
`aux+N` son offsets del actor**, y la tabla de los ocho nibbles se traduce
así:

| nibble | handler | escribe en | escala |
|---:|---|---|---|
| 1 | `0x8C083966` | limpia el grupo entero | — |
| 2 | `0x8C0839E8` | `actor+0x28` / `actor+0x2C` | cruda |
| 3 | `0x8C083A70` | valor en `actor+0x18` / `actor+0x1C`; limpia `+0x28/+0x2C` y `+0x20/+0x24` según modo | ×256 |
| 4 | `0x8C083AFC` | `actor+0x18` / `actor+0x1C` y `actor+0x20` / `actor+0x24` | primer s16 ×256; segundo s16 ×16 |
| 5 | `0x8C083B9C` | `actor+0x20` / `actor+0x24` | ×16 |
| 6 | `0x8C083C20` | `actor+0x18` (1.º u16 `<<8`) y `actor+0x34` (2.º u16 `<<1`) | mixta |
| 7 | `0x8C083CF2` | `actor+0x40` / `actor+0x44` | cruda, flags +0x30/+0x31 = 4; limpia +0x28/+0x2c |

Los flags de eje que el nibble 5 escribe van a `actor+0x30` y `actor+0x31`
(byte a byte, como flags), no a "ejes" nuevos.

Corrección del 23-oct: el nibble 4 usa dos escalas distintas. El primer s16
alimenta `+0x18/+0x1c` con ×256; el segundo alimenta `+0x20/+0x24` con ×16.
La tabla anterior resumía ambos como ×256. La recuperación C y las pruebas contra
instrucciones originales confirman esa diferencia; ver
[contrato dirigido](uni-nibble4-contract-2026-10-23.json).

Otra corrección del 23-oct: el nibble 3 no deposita su valor ×256 en
`+0x28/+0x2c`: esos campos se ponen a cero. El valor va a `+0x18/+0x1c`, y
`+0x20/+0x24` también se limpian según modo. Lo confirma la comparación original
y el replay del [nibble 3](uni-nibble3-integration-2026-10-23.md). Los conteos de
lecturas históricos de la siguiente tabla conservan su alcance de 200 frames.

## 3. El consumidor: `0x8C084142`

El observador de lecturas da el mapa completo de quién lee cada campo
(escenario Ralf contra Oswald, 200 frames):

| campo | PC que lo lee | nº de lecturas | quién lo escribe |
|---|---|---:|---|
| `actor+0x18` | `0x8C084284`, `0x8C0842B6`, `0x8C0842D4`, `0x8C084294` | 185 | valor: nibbles 3/4/6 |
| `actor+0x1C` | `0x8C084438`, `0x8C084478`, `0x8C084812` | 185 | valor: nibbles 3/4 |
| `actor+0x20` | `0x8C0842D2` | 167 | valor: 4/5; nibble 3 limpia |
| `actor+0x24` | `0x8C084476`, `0x8C08481A` | 185 | valor: 4/5; nibble 3 limpia |
| `actor+0x28` | `0x8C084244`, `0x8C084256` | 185 | valor: 2/7; nibble 3 limpia |
| `actor+0x2C` | `0x8C0843FA` | 185 | valor: 2/7; nibble 3 limpia |
| `actor+0x30` | `0x8C084174`, `0x8C0842A2`, `0x8C0842C6`, `0x8C084548`, `0x8C0845D6`, `0x8C08E7AE` | 185 | flags de eje |
| `actor+0x31` | `0x8C084316`, `0x8C084446`, `0x8C08446A`, `0x8C08455E`, `0x8C084620`, `0x8C08E81C` | 185 | flags de eje |
| `actor+0x34` | `0x8C0842B2` | 18 | nibble 6 (2.º u16) |

Todos los lectores (menos `0x8C083C84`, que es el propio handler del nibble 6
leyendo lo que acaba de escribir) están en la función **`0x8C084142`**, que es
la que el plan ya identificaba como "caller de transformación".

## 4. Qué hace el consumidor

Traduciendo el SH-4 (`frame+16` = el actor, `frame+4` = un acumulador 16.16,
`frame+2` = el signo ±1, `frame+3` = flags):

```text
// 1) actor+0x18  (nibbles 4 y 6)
acumulador16.16  +=  ±2 · actor[0x18]
actor[0x5C]       +=  ±1 · actor[0x18]

// 2) actor+0x28  (nibbles 2, 3 y 7) -> posición X
actor[0]  (word)  +=  ±2 · actor[0x28]        ; actor[0] es la x (16 bits)
actor[0x28] = 0

// 3) flags del actor (actor+0x30)
si actor[0x30] & 1:  actor[0x18] += actor[0x20]
si actor[0x30] & 2:  actor[0x18]  = transformar(actor[0x18], actor[0x34])

// 4) actor+0x2C  (nibbles 2, 3 y 7) -> posición Y
actor[2]  (word)  +=  ±2 · actor[0x2C]        ; actor[2] es la y (16 bits)
actor[0x2C] = 0
```

El signo sale de `frame+2` (±1) y del bit 1 de `frame+3`; `actor[0x5A` (la
palabra en `actor+90`) da el sentido del movimiento.

**O sea: los displacements de los extras se suman a la posición del actor
(×2) y a un acumulador 16.16 de posición; y el valor `actor+0x18` se puede
multiplicar antes por un factor (nibble 6) o sumarle el desplazamiento del
nibble 5.**

## 5. La "transformación relativa al actor" del nibble 6

El nibble 6 escribe dos cosas: el valor a aplicar (`actor+0x18`, el 1.º u16
desplazado `<<8`) y un factor (`actor+0x34`, el 2.º u16 desplazado `<<1`).
**Y se multiplica él mismo** antes de dejar el valor listo:

```text
0x8c083c54: r3 = word(cursor)        ; el 1.º u16
0x8c083c56: r3 <<= 8
0x8c083c58: actor+0x18 = r3          ; el valor 16.16
0x8c083c6a: r3 = word(cursor+2)      ; el 2.º u16
0x8c083c70: r3 <<= 1
0x8c083c72: actor+0x34 = r3          ; el factor 16.16
0x8c083c7a: actor+0x30 = 2           ; el flag de eje (bit 1)
0x8c083c8a: bsr 0x8C0840FA           ; transformar
0x8c083c8e: actor+0x18 = resultado   ; el valor ya escalado
```

El ayudante `0x8C0840FA` es un **producto 16.16 × 16.16 con truncamiento**:

```text
transformar(v, k) =
      (s16(v >> 16)) · k                       ; parte entera
    + ((v >> 8) & 0xFF) · k >> 8                ; parte fractionaria × 256
    + ((v & 0xFF) · k) >> 16                    ; parte fractionaria × 65536
```

Y el **consumidor vuelve a transformarlo cada frame** mientras el flag
`actor+0x30` tenga el bit 1 (`0x8C0842B2` lee el factor, `0x8C0842B6` el
valor y `0x8C0842BC` escribe el resultado). Medido con la traza de
escrituras: el consumidor escribe `actor+0x18` en frames consecutivos
(144 → 172 → 81 → 125 → 44 → 90 …), o sea que **el factor se aplica en cada
frame mientras dure el extra**, no una sola vez.

**Corrección (21-oct-2026):** la primera versión de esta nota atribuía la
transformación sólo al consumidor. Es el handler el que la hace *y* el que
pone el flag; el consumidor la repite cada frame. Además el handler del
nibble 6 limpia también `actor+0x28`, `actor+0x20`, `actor+0x40` y
`actor+0x44` (a cero) y escribe `actor+0x30 = 2`.

## 5 bis. El resto de las escrituras de los handlers

Con la traza de escrituras (`KOFXI_UNI_OBJECT_TRACE_OFFSET`) se ve quién
escribe cada campo y desde dónde:

| campo | escritores | valor |
|---|---|---|
| `actor+0x18` | `0x8C083C58` (nibble 6), `0x8C083C8E` (su transform), `0x8C0842BC` (el consumidor) | el valor 16.16 |
| `actor+0x20` | `0x8C083992` (reset), `0x8C083AA4` | 0 o el desplazamiento del nibble 5 |
| `actor+0x28` | `0x8C083986` (reset), `0x8C083A96` (nibble 3), `0x8C083C50` (nibble 6) | el desplazamiento crudo |
| `actor+0x34` | `0x8C0839A0` (reset), `0x8C083C72` (nibble 6) | el factor 16.16 |

Los PC `0x8C083986`/`0x8C08398C`/`0x8C083992`/`0x8C0839A0` escriben **cero** en
los cuatro campos a la vez: es el **reset del canal** (el nibble 1), que se
dispara al principio de cada animación.

## 6. Lo que queda abierto

- **`actor+0x34` fuera de la transformación**: no se ha encontrado ningún otro
  lector de ese campo. En la captura, sus 19 lecturas son 1 del propio handler
  del nibble 6 (`0x8C083C84`) y 18 de la rama de transformación.
- **El significado de los flags de eje** (`actor+0x30` y `actor+0x31`): se ha
  visto el bit 0 (sumar `actor+0x20`) y el bit 1 (transformar por
  `actor+0x34`) del byte `actor+0x30`, y el bit 4 del byte `actor+0x31`
  (`0x8C084316`), que abre la rama del eje Y. Los demás bits no están
  descifrados.
- **Quién escribe los flags**: los handlers los ponen (el nibble 5 escribe
  `actor+0x48`/`+0x49` en la nomenclatura de "aux", que son `actor+0x30`/
  `+0x31`), pero la tabla completa de qué nibble pone qué bit no está hecha.
- **La escala de la posición**: el factor ×2 de los displacements y el
  truncamiento de la suma al word de 16 bits de la x/y no se han verificado
  contra medidas independientes de posición.

## Herramientas

```bash
# leer el rango de salida del actor (P1 = 0x8C19711C en el escenario de la sonda)
KOFXI_UNI_READ_RANGE="8c197134:8c197154" \
python3 scripts/run_recomp_versus.py --headless --scenario ... \
    --uni-probe fs_extracted/0044_0014.UNI --uni-first 0 --uni-last 199 --out /tmp/x

# ver r5 (el puntero aux) en la entrada de un handler
KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8c083c26 KOFXI_UNI_ENTRY_SNAPSHOT_COUNT=3 ...
```

## Nota de método

Todas las capturas son del **recomp**, no del original. La tabla de lectores es
una medida de runtime; la traducción a pseudocódigo de `0x8C084142` y
`0x8C0840FA` es una lectura del SH-4 descompilado, y lo medido es que esos PC
leen esos campos y que el nibble 6 escribe en `actor+0x18` y `actor+0x34`.
