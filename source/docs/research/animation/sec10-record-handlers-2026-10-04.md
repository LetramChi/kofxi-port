# Los 13 handlers de registro de Sec10

Fecha: 2026-10-04. Estado: **los 13 levantados y verificados** contra el SH-4
original.

Continúa el punto 1 del "Siguiente lote" de
[el informe nativo](uni-native-first-chain-2026-09-30.md). Ese punto pedía
"recuperar A028 y el avance de estado hacia `0x8C082D78`". **Son dos capas
distintas** y conviene separarlas; ver § Corrección al final.

El análisis salió de leer el binario con `scripts/sh4_disasm.py` sobre
`decrypted/ax3201p01.fmem1.dec`, resolviendo cada literal de pool en crudo,
porque el export de `decomp/_ghidra_export/kofxi/` no estaba disponible.
Después se montó Ghidra headless y se contrastó; ver § Contraste con Ghidra.

## La función contenedora

`0x8C082D78` llega hasta el `rts` de **`0x8C0838F8`** (delay slot hasta
`0x8C0838FB`): **2.948 bytes de span**, 2.800 en el cuerpo según Ghidra.

> Corrige a [`plan_debugging_runtime.md`](../../plans/plan_debugging_runtime.md)
> línea 5271, que da el rango `0x8C082D78-0x8C0831B8`. Ese rango marcaba dónde
> caen dos PCs observados, no los límites: en `0x8C0831B8` hay un control de
> bucle de 4 iteraciones, no el epílogo.
> Confirmado después con Ghidra headless, que da la misma función y el mismo
> final de forma independiente.

Prólogo, con `r4` = estado (actor+`0x268`), `r5` = base de Sec10, `r7` = objeto
del actor:

```c
estado->f0E = 0;
estado->f10 = 0;
cursor = base_Sec10 + estado->f00;     /* local [r15+52] */
estado->f15 = *cursor++;               /* read_pc 0x8C082DB6 de run03 */
estado->f0E |= (*cursor++ << 8) & mascara;
/* ... bytes consecutivos hacia estado->f16 .. estado->f1F */
```

## El despacho

En `0x8C083328`:

```
mov.b @(r0,r1),r3     ; r1 = 24: byte de opcode dentro del objeto
shll2 r3              ; x4
mov.l 0x8c083350,r0   ; = 0x8C12A850   base de la tabla
mov.l @(r0,r3),r0     ; handler = tabla[opcode]
mov  #0,r6            ; modo
mov.l @(24,r15),r5    ; r5 = objeto
add  #24,r5           ; r5 = registro destino
mov.l @(52,r15),r4    ; r4 = cursor
jsr  @r0
add  r0,r3            ; cursor += retorno  -> el handler devuelve bytes consumidos
```

La tabla de `0x8C12A850` tiene **exactamente 26 entradas** (`0x00..0x19`); desde
`0x1A` el contenido deja de ser punteros y pasa a datos empaquetados por bytes
(`0x02010007`, `0x06050403`, …). Las 26 son **dos copias del mismo bloque de 13**:
el índice `i` y el `i+13` comparten handler, así que el byte codifica
`(modo, operación)` con 13 operaciones en dos variantes.

## Contrato común

```c
int handler(const uint8_t *cursor, Registro *rec, uint8_t modo);
/* devuelve los bytes consumidos del stream; el llamador hace cursor += retorno */
```

Marco de pila de 12 o 16 bytes; los argumentos se vuelcan siempre a
`[r15+F-4]` (cursor), `[r15+F-8]` (registro) y `[r15+F-9]` (modo), con `F` el
tamaño del marco. Casi todos abren con `if ((uint8_t)modo == 1)`.

## Los 13

`b01` recibe siempre una constante inmediata: es la **etiqueta de tipo** del
registro. El retorno es el **ancho de operandos**.

| # | Dirección | Cuerpo | Marco | Consume | Tipo | Campos escritos |
|---:|---|---:|---:|---:|---:|---|
| 0 | `0x8C084E7C` | 20 | 12 | 0 | — | ninguno (no-op) — **verified** |
| 1 | `0x8C084E96` | 82 | 12 | 0 | 0 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 2 | `0x8C084EF0` | 82 | 12 | 0 | 1 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 3 | `0x8C084F4A` | 82 | 12 | 0 | 2 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 4 | `0x8C084FA4` | 82 | 12 | 0 | 3 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 5 | `0x8C085000` | 100 | 12 | 2 | 1 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 6 | `0x8C08506C` | 94 | 12 | 2 | 2 | 1b 2b 3b 4b 6w 8w 10w 12w  *(sin 14w)* — **verified** |
| 7 | `0x8C0850D0` | 138 | 16 | 4 | 3 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 8 | `0x8C085160` | 190 | 12 | 4 | 1 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 9 | `0x8C085234` | 104 | 12 | 4 | 2 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 10 | `0x8C0852A2` | 278 | 12 | 6 | 1 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 11 | `0x8C0853D6` | 112 | 12 | 6 | 2 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |
| 12 | `0x8C08544C` | 142 | 16 | 6 | 3 | 1b 2b 3b 4b 6w 8w 10w 12w 14w — **verified** |

Es una rejilla de tipo × ancho, no una lista suelta:

| Ancho | Tipo 0 | Tipo 1 | Tipo 2 | Tipo 3 |
|---|---|---|---|---|
| 0 B | #1 | #2 | #3 | #4 |
| 2 B | — | #5 | #6 | — |
| 4 B | — | #8 | #9 | #7 |
| 6 B | — | #10 | #11 | #12 |

Los tipos 1 y 2 tienen la escalera completa 0/2/4/6; el tipo 3 tiene 0/4/6 y le
falta el de 2 bytes; el tipo 0 solo aparece con ancho 0 (`#1`), más el no-op
`#0`. El único outlier de campos es `#6`, que no toca `14w`.

El registro queda en 16 bytes: cuatro bytes en `1..4` y cinco words en
`6,8,10,12,14`.

### Dos leídos en detalle

**#1 `0x8C084E96`** — resetea cuando `modo == 1`: `b01=0`, `b02=b03=b04=0xFF`
(literal de pool en `0x8C084EEE`, valor `0x00FF`), y `w06=w08=w0A=w0C=w0E=0`.
Devuelve 0.

**#7 `0x8C0850D0`** — con `modo == 1` lee dos u16 del cursor y reparte:
`b01=3`, `b02 = a>>8`, `b03 = a & 0xFF`, `w0E=0`, `w06 = b`. Devuelve 4.

## Corrección: A028 no se despacha aquí

El índice de esta tabla es un byte de 0..25. **No puede ser un opcode `A0xx`.**
Comprobado directamente: la entrada `0x28` vale `0x00000605`, que no es un
puntero de código, y el run contiguo de punteros termina en `0x19`.

`0x8C082D78` interpreta **Sec10**, con su propio opcode pequeño de 13
operaciones. **A028 es un opcode de Sec4** (aridad 0, 10 484 apariciones según
[el censo](uni-auxiliary-opcodes.md)), y entra por el resolvedor
`0x8C096016`/`0x8C097E7C`. Encaja con la cadena ya documentada
`Sec4[60] → A001(anim80) → Sec10 anim80`: A0xx vive antes, `0x8C082D78` empieza
cuando ya se resolvió a anim80. Perseguir A028 desde aquí no lleva a nada.

## Límites

- Solo `#0`, `#1` y `#4` están levantados y verificados (ver § Levantados).
  Los otros diez son `analyzed`: leídos, no levantados ni comprobados.
- No verifiqué a qué estructura pertenece el `+24` del despacho (`local[24]`,
  distinto de `param0`), aunque se parezca a los campos `0x15..0x1F`.
- Los campos de la tabla salen de un rastreo automático de registros sobre el
  desensamblado; **#1, #2, #4, #5, #7, #8, #10 y #12** son los leídos
  instrucción a instrucción. Conviene releer a mano cada handler antes de levantarlo.
  El rastreo ya falló dos veces: dio "sin campos" para #7 y #12 por asumir un
  marco de 12 bytes cuando los dos usan 16, y dio a #12 una fila entera
  equivocada (tipo 0, retorno `{0,6}`, un campo `5b`) por analizarlo sobre un
  final inventado. Ninguno de esos tres datos sobrevivió al límite real.
- Los nombres de tipo (0..3) son etiquetas numéricas observadas, sin semántica
  de gameplay asignada.

## Levantados

Los trece, en `decomp/kofxi/src/uni.c`, nombrados
`uni_sec10_record_type{T}_w{N}` por etiqueta de tipo y ancho de operandos, más
`uni_sec10_record_nop` para `#0`.

**La escalera del tipo 1.** Cada palabra de operando aporta campos y el patrón
es regular: la primera se parte en los bytes `+2` y `+3`; la segunda da dos
campos de 8 bits en `+6` y `+8`; la tercera, dos más en `+10` y `+12`. Cada
campo se coloca desplazado, se enmascara y se **extiende de signo desde su
propio bit alto**, releyendo lo que acaba de almacenar:

| Palabra | Campos | Máscara | Bit de signo | Extensión |
|---|---|---|---|---|
| 2.ª | `+6` = `b>>5`, `+8` = `b<<3` | `0x7F80` | `0x400` | `0xFC00` |
| 3.ª | `+10` = `c>>6`, `+12` = `c<<2` | `0x3FC0` | `0x200` | `0xFE00` |

**El tipo 2 hace lo contrario:** guarda sus palabras de operando **tal cual**,
sin máscara ni extensión de signo, en `+6` y `+10`. Y sus tres variantes con
operandos comparten un detalle propio: ponen el byte **bajo** de la primera
palabra en `+2` *y* en `+3` — no el alto en `+2` como el resto — y después
**releen `+3` del registro** para llenar `+4`. Está en
`uni_sec10_record_type2_bytes()`.

**El tipo 3 con operandos** (`#7`, `#12`) también guarda las palabras tal cual,
pero elige `+4` al final: `cmp/pz` sobre `w6` extendido de signo copia `+2` si
es no negativo y `+3` si es negativo (`uni_sec10_record_type3_limit()`). `#7`
es además el único de los trece que lee **las dos palabras antes** de tocar el
registro; `#12` las intercala con las escrituras.

Eso está factorizado en `uni_sec10_store_field()`, que reproduce la secuencia
del original: escribir 0, escribir el valor enmascarado, releer para el test de
signo y, si procede, releer otra vez para el OR. Son dos lecturas del campo
cuando la rama se toma y una cuando no; el arnés compara ese orden.

`kofxi_verify_uni_resolvers` pasa de 9.672 a **11.076** comparaciones contra el
SH-4 original en el intérprete: retorno, orden/ancho/valor de cada lectura y
escritura externas, y estado final del objeto. El bloque son 1.404 casos =
13 funciones x 6 modos x 6 patrones de operandos x 3 rellenos iniciales del
registro. Los patrones se eligieron para cruzar los dos lados de cada test de
signo: `+6`/`+10` dependen del bit 15 de su palabra y `+8`/`+12` del bit 7.

Dos detalles que el ASM impone y que un levantamiento ingenuo pierde:

- **El orden de escritura no es el de los campos:** el word 14 se almacena
  antes que los words 6..12. El arnés compara orden, así que invertirlo falla.
- **El modo viaja en `r6` pero el original guarda solo su byte bajo**
  (`mov.b r6,@r3`) antes de comparar con 1. Por eso `r6 = 0x101` actúa igual
  que `1`, y hay un caso dedicado a ese borde.

El tipo 3 de `#4` usa constantes de pool: `0x00C0` en `0x8C084FFC` y `0xF600`
en `0x8C084FFE`. `mov.w` extiende con signo a `0xFFFFF600` en `r0`, pero el
almacenamiento `mov.w` conserva la mitad baja, así que el valor grabado es
`0xF600`.

## Contraste con Ghidra

Ghidra 12.1.4 headless (JDK 21 en `~/opt`, proyecto en `~/ghidra-projects/kofxi`),
importando `recomp/games/kofxi/extracted/kofxi_payload.bin` con
`-processor SuperH4:LE:32:default -loader BinaryLoader -loader-baseAddr 0x8C010000`.
Como el payload es la imagen cargable, las direcciones del proyecto coinciden
con las guest sin aritmética de offsets. 3.387 funciones detectadas.

Dos resultados:

- **Confirma** la función contenedora y su final, de forma independiente.
- **Los 13 handlers no existían**: `getFunctionContaining` devuelve nulo para
  los trece. Solo se alcanzan por la tabla de punteros de `0x8C12A850`, que es
  dato, así que el análisis automático nunca los ve. Es exactamente el punto 2
  de [las lecciones de método](../../archive/COMO_RETOMAR.md): las tablas de
  punteros son el punto ciego sistemático. `MakeSec10Handlers.java` los crea y
  los nombra `uni_sec10_record_h0..h12`; ya están en el proyecto.

Los tamaños de la tabla de arriba son los cuerpos que da Ghidra. Los que se
calcularon a mano como distancia al siguiente handler eran cotas superiores:
incluían literales de pool y epílogos muertos.

## Siguiente paso

La familia está cerrada: los trece handlers son C99 equivalente al original.
Lo que **no** está resuelto es la semántica. Las etiquetas 0..3 y los campos
`+1..+4` y `6,8,10,12,14` siguen siendo estructura sin significado de gameplay
asignado, y no se verificó a qué estructura pertenece el `+24` del despacho.

El siguiente eslabón natural es hacia arriba: el resto de
`0x8C082D78` (2.948 bytes, de los que estos handlers son hojas) y el consumidor
de hitboxes `0x8C0B28DC` → `0x8C0B4768` que ya documenta
[el plan de secciones](../../plans/plan-uni-secciones-abiertas.md). En paralelo
sigue abierto A028, por el lado Sec4.
