# R03 — consumidores estáticos de los extras de `0x8C12A7E0` (10-nov-2026)

**Alcance:** mapear, sin ejecutar el juego, quién lee los campos que escriben los
slots 8/A/B/E/F/C/D y proponer una señal observable por slot. **Resultado:** 8
tiene dos lectores (`0x8C08E75E` y `0x8C090758`); A/B son consumidos por
`0x8C084142` (incluidos `+0x58/+0x5A/+0x5C/+0x60`, que los informes previos
daban por huérfanos); E/F **no tienen lector identificado** y escriben sobre
campos del actor (`+8..+0x14`) que no son un vector consumido; C es no-op y D
solo tiene contrato FPU. **Los slots 8/A/B/E/F no aparecen en ningún `xflags` de los 43 UNI; este mapa describe qué harían si se forzara el despacho, no una ruta natural.** No se ejecutó nada: todas las aristas son estáticas
sobre `uni.c`, los lifts `uni_a029_*` y el recomp generado.

## 0. Correcciones al enunciado de partida

1. El destino de los handlers **no es un registro opaco**: es el actor. El
   parser `0x8C082D78` recibe `r7 = actor` (primer `extras`) y despacha con
   `r5 = extras`; ver §1.
2. `0x8C084142` no solo lee `+0x18/+0x1C/+0x20/+0x24/+0x28/+0x2C/+0x30/+0x31/
   +0x34`: también lee `+0x38`, `+0x48`, `+0x4C`, `+0x50`, `+0x54`,
   `+0x58`, `+0x5A`, `+0x5C`, `+0x60`, `+0x68`, `+0x6C`, `+0x70`, `+0x74`.
   De los campos que escriben los extras, `+0x58/+0x5A/+0x5C/+0x60` **sí**
   tienen lector (la rama Y de A/B). El "sin lector" previo era incompleto.
3. `+0x40/+0x44` **sí** tienen lectores: `0x8C08E75E` (integración de posición
   por cola, flag 8) y `0x8C090758` (predicción de caja/posición, alcanzabilidad
   no probada). No estaban en los informes previos porque la traza de lecturas
   del 21-oct solo cubrió `actor+0x18..+0x38`.
4. Solo `+8/+0xC/+0x10/+0x14` (E/D y parte de F) quedan **sin lector**; además
   esos offsets colisionan con words que el propio motor escribe
   (`+0x0A/+0x0C/+0x0E/+0x10/+0x12/+0x14`, ver §5).
5. Con `state+8 & 0x4800 != 0` el parser entrega **mode 0**: los handlers leen
   operandos pero no escriben destino (excepto E, que sí ejecuta su helper FPU).
   Un `guest_call` a C/D en calls-only, por sí solo, no prueba efecto.

## 1. Destino: `first_extras` es el actor

Cadena estática y runtime:

- `A029` (`uni.c:2997`) llama `0x8C082616(object, …)`; `0x8C082616` guarda
  `r4 = object` y llama `0x8C0829AC` con `r4 = actor`
  (`uni_a029_082616_regs.c:22,64`).
- `0x8C0829AC` construye la llamada a `0x8C082D78` con
  `r4 = actor+0x268` (state), `r5 = row`, `r6 = actor+0x29C` (descriptors),
  `r7 = actor`, y en pila `actor+0x314` (boxes), `context`, `actor`
  (`uni_a029_0829ac_regs.c:14-18,184-196`).
- `0x8C082D78` despacha los nibbles con
  `CALL(target, cursor, first_extras, mode, 0)` y `first_extras` sale del
  registro `r7`/primer argumento de pila (`uni.c:4540-4549`). En el recomp,
  `0x8C083406`/`0x8C083422` cargan `r5` desde el mismo slot que `r7`
  (`kofxi_part_07.cpp:34196-34265`).
- Corroboración runtime (artefacto de otro agente, solo lectura):
  `decoder_args` en `artifacts/r03-slot8-2026-11-10/probe-sec10/events.ndjson`
  da `object=0x8C19711C`, `state=0x8C197384` (=object+0x268),
  `descriptors=0x8C1973B8` (=object+0x29C), `boxes=0x8C197430`
  (=object+0x314) y un `arg4=0x8C19711C`; la doc del 21-oct ya midió
  `r5 = 0x8C199B6C` (actor P2) al entrar al nibble 6.

Conclusión: **todos los offsets `+N` de los handlers son offsets del actor**
(cuando la ruta es `xflags`). El buffer `0x8C1906A0` que aparece como
`second_extras` en `decoder_args` es otra cosa: la cola de las unidades altas
`0x4000/0x8000`.

## 2. Escrituras por slot (modo 1 = nibble alto; modo 2 = nibble bajo)

`mode` solo actúa si vale 1 o 2; con 0 no hay stores. Las direcciones son PCs
de store del lift de registros.

### Slot 8 — `0x8C083D80` (`uni.c:4777`)

| modo | campo | valor | PC store |
|---:|---|---|---|
| 1 | `+0x28` | 0 | `0x8C083DAC` |
| 1 | `+0x18` | 0 | `0x8C083DB2` |
| 1 | `+0x20` | 0 | `0x8C083DB8` |
| 1 | `+0x40` | s16 del stream (sign-extend a 32) | `0x8C083DC0` |
| 1 | `+0x34` | 0 | `0x8C083DC6` |
| 1 | `+0x30` (byte) | 8 | `0x8C083DCE` |
| 2 | `+0x2C` | 0 | `0x8C083DD8` |
| 2 | `+0x1C` | 0 | `0x8C083DDE` |
| 2 | `+0x24` | 0 | `0x8C083DE4` |
| 2 | `+0x44` | s16 del stream | `0x8C083DEC` |
| 2 | `+0x38` | 0 | `0x8C083DF2` |
| 2 | `+0x31` (byte) | 8 | `0x8C083DFA` |

El ancho de payload es 2 B en ambos modos; el operando se lee antes de mirar
`mode`.

### Slot A — `0x8C083EA4` (`uni.c:4810`)

Dos s16: `first`, `second`.

| modo | campo | valor | PC store |
|---:|---|---|---|
| 1 | `+0x28` | 0 | `0x8C083ED6` |
| 1 | `+0x18` | `first << 8` (32 bits) | `0x8C083EDE` |
| 1 | `+0x20` | 0 | `0x8C083EE4` |
| 1 | `+0x40` | 0 | `0x8C083EEC` |
| 1 | `+0x34` | 0 | `0x8C083EF2` |
| 1 | `+0x30` (byte) | 16 | `0x8C083EFA` |
| 1 | `+0x58` (u16) | `(u16)(second >> 8 aritmético)` | `0x8C083F06` |
| 1 | `+0x5C` | 0 | `0x8C083F0E` |
| 2 | `+0x2C` | 0 | `0x8C083F18` |
| 2 | `+0x1C` | `first << 8` | `0x8C083F20` |
| 2 | `+0x24` | 0 | `0x8C083F26` |
| 2 | `+0x44` | 0 | `0x8C083F2E` |
| 2 | `+0x38` | 0 | `0x8C083F34` |
| 2 | `+0x31` (byte) | 16 | `0x8C083F3C` |
| 2 | `+0x5A` (u16) | `(u16)(second >> 8 aritmético)` | `0x8C083F48` |
| 2 | `+0x60` | 0 | `0x8C083F50` |

### Slot B — `0x8C083F64` (`uni.c:4829`)

Tres s16: `first`, `second`, `third`.

| modo | campo | valor | PC store |
|---:|---|---|---|
| 1 | `+0x28` | 0 | `0x8C083FA2` |
| 1 | `+0x18` | `first << 8` | `0x8C083FAA` |
| 1 | `+0x20` | `second << 4` | `0x8C083FB4` |
| 1 | `+0x40` | 0 | `0x8C083FBC` |
| 1 | `+0x34` | 0 | `0x8C083FC2` |
| 1 | `+0x30` (byte) | 16 | `0x8C083FCA` |
| 1 | `+0x58` (u16) | `(u16)(third >> 8 aritmético)` | `0x8C083FD6` |
| 1 | `+0x5C` | 0 | `0x8C083FDE` |
| 2 | `+0x2C` | 0 | `0x8C083FE8` |
| 2 | `+0x1C` | `first << 8` | `0x8C083FF0` |
| 2 | `+0x24` | `second << 4` | `0x8C083FFA` |
| 2 | `+0x44` | 0 | `0x8C084002` |
| 2 | `+0x38` | 0 | `0x8C084008` |
| 2 | `+0x31` (byte) | 16 | `0x8C084010` |
| 2 | `+0x5A` (u16) | `(u16)(third >> 8 aritmético)` | `0x8C08401C` |
| 2 | `+0x60` | 0 | `0x8C084024` |

### Slot E — `0x8C084C86` (FPU; `uni.c:6641`)

Lee un s16 y llama `0x8C095110` (u8.8 → float) **antes** de mirar `mode`.
En modo 1/2 escribe tres dwords: `[+0/+4]`, `[+8/+12]`, `[+0x10/+0x14]`; el
valor float va al primer dword y los otros dos se ponen a 0.

| modo | dwords | PCs |
|---:|---|---|
| 1 | `+0x00 = float`, `+0x08 = 0`, `+0x10 = 0` | `0x8C084CC0`, `0x8C084CC6`, `0x8C084CCC` |
| 2 | `+0x04 = float`, `+0x0C = 0`, `+0x14 = 0` | `0x8C084CD8`, `0x8C084CDE`, `0x8C084CE4` |

Con `mode == 0` no hay writes, pero el helper FPU ya se ejecutó (efecto sobre
FR/FPUL).

### Slot F — `0x8C084D02` (`uni.c:6117`)

Dos s16, ambos leídos antes de mirar `mode`; escribe solo dos dwords.

| modo | campos | PCs |
|---:|---|---|
| 1 | `+0x08 = first << 2`, `+0x10 = second << 2` | `0x8C084D36`, `0x8C084D3E` |
| 2 | `+0x0C = first << 2`, `+0x14 = second << 2` | `0x8C084D4A`, `0x8C084D52` |

### Slot C — `0x8C084C14`

Sin escrituras externas; solo spills de stack (`uni.c:4857`). Sin lector
posible.

### Slot D — `0x8C084C2E` (`uni.c:6727`)

En modo 1/2 escribe `1.0f` en `+0/+4` y ceros en los otros dos dwords:

| modo | dwords | PCs |
|---:|---|---|
| 1 | `+0x00 = 0x3F800000`, `+0x08 = 0`, `+0x10 = 0` | `0x8C084C4E`, `0x8C084C54`, `0x8C084C5A` |
| 2 | `+0x04 = 0x3F800000`, `+0x0C = 0`, `+0x14 = 0` | `0x8C084C66`, `0x8C084C6C`, `0x8C084C72` |

## 3. Lector 1: `0x8C084142` (A/B y canales 1/2)

`0x8C084142` se llama desde `0x8C0844FC` (que a su vez llama `A029`) con
`r4 = actor` cuando `(actor+8 & 0x92400) == 0`
(`uni.c:3009-3011`, `uni_a029_motion_regs.c:39-100`). Dos ramas independientes
según los bytes de flag:

- **X** si `actor+0x30 & 0x10` (`0x8C084174`).
- **Y** si `actor+0x31 & 0x10` (`0x8C084316`).

Eso empareja exactamente con A/B (flag 16 en `+0x30` para modo 1 y en `+0x31`
para modo 2). Campos y PCs de lectura (los stores van en la misma zona):

| campo | rama | PCs de lectura | uso mecánico |
|---|---|---|---|
| `+0x18` | X | `0x8C0841B2`, `0x8C0841C8`, `0x8C084228` (rama flag 16); `0x8C0842B6`, `0x8C0842D4` (rama sin flag 16) | se suma al acumulador 16.16 y a `+0x5C`; `+0x20` se le suma antes |
| `+0x1C` | Y | `0x8C084358`, `0x8C084386`, `0x8C084428`, `0x8C084438`, `0x8C084478`, `0x8C08445A` | idem eje Y (acumulador `+0x4C`, `+0x60`) |
| `+0x20` | X | `0x8C084226` (rama flag 16); `0x8C0842D2` (rama sin flag 16) | se suma a `+0x18` (`0x8C08422C`/`0x8C0842D8`) |
| `+0x24` | Y | `0x8C0843CC` (rama flag 16); `0x8C084476` (rama sin flag 16) | se suma a `+0x1C` (`0x8C0843D2`/`0x8C08447C`) |
| `+0x28` | X | `0x8C084244`, `0x8C084256` | rama sin flag 16: se suma a `actor+0` y se limpia (`0x8C084264`) |
| `+0x2C` | Y | `0x8C0843E8`, `0x8C0843FA` | idem para `actor+2`; se limpia (`0x8C084408`) |
| `+0x30` | X | `0x8C084174`, `0x8C0842A2`, `0x8C0842C6` | gates bit 4, bit 1 y bit 0 |
| `+0x31` | Y | `0x8C084316`, `0x8C084446`, `0x8C08446A` | gates bit 4, bit 1 y bit 0 |
| `+0x34` | X | `0x8C0842B2` | factor 16.16 del transform (bit 1) |
| `+0x38` | Y | `0x8C084456` | factor 16.16 del transform (bit 1) |
| `+0x58` | X | `0x8C084194`, `0x8C0841F0`, `0x8C08421A` | límite de magnitud; se niega en `0x8C084220` |
| `+0x5A` | Y | `0x8C084336`, `0x8C084396`, `0x8C0843C0` | límite de magnitud; se niega en `0x8C0843C6` |
| `+0x5C` | X | `0x8C0841E6`, `0x8C0841FC` | acumulador de muelle; se escribe en `0x8C0841EA` |
| `+0x60` | Y | `0x8C08438C`, `0x8C0843A2` | acumulador de muelle; se escribe en `0x8C084390` |

Mecánica (traducida, sin nombres de juego inventados):

1. `accX = S16(actor+0) << 16 + R32(actor+0x48) + 2·S16(actor+0x18)`
   (y el equivalente Y con `+2/+0x4C/+0x1C`).
2. El bit 1 del descriptor `(actor+0x8C & 3) ^ ((actor+0x8C >> 6) & 3)` elige
   suma o resta. El acumulador de posición recibe `±2·(+0x18)` (shift izquierdo
   de 1 sobre el producto, `0x8C0841B2`/`0x8C084358`), mientras que
   `+0x5C`/`+0x60` recibe `±1·(+0x18)` sin shift (`0x8C0841E0`/`0x8C08438C`).
3. Si `|+0x5C| > |+0x58|` (resp. `|+0x60| > |+0x5A|`), se niega el límite
   `+0x58`/`+0x5A` (`0x8C084206-0x8C084220`, `0x8C0843AC-0x8C0843C6`).
4. `actor+0` se escribe con la parte alta del acumulador (`0x8C084310`);
   `actor+2` en `0x8C0844B4`. `+0x48`/`+0x4C` se reescriben
   (`0x8C0842FE`/`0x8C0844A2`); `+0x50`/`+0x54` se limpian
   (`0x8C0842E0`/`0x8C084484`).

Con flag 16 (A/B) la rama X/Y es la de `0x10`: `+0x18/+0x1C` se integran y
`+0x58/+0x5A/+0x5C/+0x60` gobiernan la reversión. `+0x34/+0x38` (limpiados por
A/B) solo se usan en la rama sin flag 16 (nibble 6), donde el gate bit 1 sí
está puesto.

## 4. Lector 2: `0x8C08E75E` (slot 8)

Cadena: `0x8C05B450` → `0x8C08D900` (drena la cola `0x8C217FD0`, contador
`0x8C217FCC`) → `0x8C08E75E(object)` (`kofxi_part_04.cpp:85613`,
`kofxi_part_08.cpp:9295-9526,9414-9428`). `A029` encola el actor con
`uni_8c08d898(object)` (`uni.c:3027`), así que el valor escrito por el extra se
aplica en el siguiente drenaje de la cola (por frame; el orden exacto
despacho-vs-drenaje dentro de la frame no está medido).

`0x8C08E75E` toma `r4 = actor` y hace, por eje (la aplicación ocurre en el
siguiente drenaje de la cola; el orden exacto dentro de la frame no se midió):

| paso | PCs | efecto |
|---|---|---|
| gate X | `0x8C08E7AE` | lee `actor+0x30`; si `& 8` entra |
| signo X | `0x8C08E7BA` | `actor+0x8C & 2` elige suma/resta |
| valor X | `0x8C08E7CA`, `0x8C08E7FC` | `R32(actor+0x40)` → float |
| escala X | `0x8C08E786` (`actor+0x90`), usada en `0x8C08E7D2` | `fmov` de `actor+0x90` |
| suma X | `0x8C08E7C4-0x8C08E7E2`, `0x8C08E7F6-0x8C08E814` | `S16(actor+0) += trunc(float(actor+0x40) * actor+0x90)` |
| gate Y | `0x8C08E81C` | lee `actor+0x31`; si `& 8` entra |
| signo Y | `0x8C08E82A` | `actor+0x8C & 1` elige suma/resta |
| valor Y | `0x8C08E836`, `0x8C08E85A` | `R32(actor+0x44)` → float |
| escala Y | `0x8C08E792` (`actor+0x94`), usada en `0x8C08E840`/`0x8C08E864` | `fmov` de `actor+0x94` |
| suma Y | `0x8C08E832-0x8C08E874`, `0x8C08E856-0x8C08E874` | `S16(actor+2) += trunc(float(actor+0x44) * actor+0x94)` |
| fallback Y | `0x8C08E8B4` (+0x600 con +0x90), `0x8C08E90E` (+0x604 con +0x94) | solo si el flag 8 de `+0x31` no está: suma/resta un valor alternativo a `S16(actor+2)` |

`+0x40/+0x44` **no se limpian** tras leerse: el desplazamiento se aplica cada
frame mientras el flag 8 siga en `+0x30/+0x31`. La escala por defecto es
`0x40000000` (2.0f) en `actor+0x90/0x94` (init `0x8C0B0CCC`).

## 5. Lector 3 (secundario): `0x8C090758`

`0x8C090758` guarda `r4` (actor) en `stack+176` (`0x8C090764`) y también lee
`+0x40/+0x44`:

| campo | PCs | uso |
|---|---|---|
| `+0x40` | `0x8C091330-0x8C091332`, `0x8C09135A-0x8C09135C`, `0x8C0913B6-0x8C0913B8` | test de no-cero y `float * actor+0x90` sumado a `S16(actor+0)` |
| `+0x44` | `0x8C09133C-0x8C09133E`, `0x8C0913E4-0x8C0913E6` | idem con `actor+0x94` para `S16(actor+2)` |
| `+0x90/+0x94` | `0x8C091366`, `0x8C091398`, `0x8C0913C4`, `0x8C0913F2`, … | escalas float |
| `+0x314` | `0x8C091136`, `0x8C09116E` | recorre las 6 cajas (`actor+0x314 + i*10`) |
| `+0x8C` | `0x8C09134E`, `0x8C0913D8` | signos por eje |

Es un cálculo de posición/caja con la misma fórmula que `0x8C08E75E`, pero más
elíptico (usa el registro de cajas). **Certeza media:** el código y la
procedencia de `r4` son claros, pero no se encontró arista estática de entrada
a `0x8C090758` (ni `jsr/bsr`, ni palabra en ROM, ni entrada en las tablas de
despacho). Puede ser código muerto o alcanzarse por un puntero calculado en
runtime. No se le atribuye aceptación.

## 6. Lectores de copia/espejo (no consumo)

`+0x40/+0x44` también se leen para copiar el estado del actor:

- `0x8C0B7212`/`0x8C0B721E`: copia `source+0x40/+0x44` → `dest+0x40/+0x44`
  (función `0x8C0B6E54`, copia de bloque con `0x8C08D170`).
- `0x8C0AB6B6`/`0x8C0AB6C2`: lee `+0x40/+0x44`, **niega `+0x44`**, escribe en
  el destino y después limpia ambos (`0x8C0AB6D0`/`0x8C0AB6E2`). Es un
  espejo/traslado de lado, no un consumidor de gameplay.

Esto confirma que `+0x40/+0x44` forman un par de desplazamiento que el motor
traslada y espeja, pero no añade semántica.

## 7. E/F/D y `+8..+0x14`: sin lector identificado

Búsqueda sobre las 16 particiones del recomp (426.541 instrucciones): no hay
ninguna función que lea tres o más de `{+8,+0xC,+0x10,+0x14}` desde la misma
base, ni lecturas float de esos offsets, ni lectura de `actor+8/+0xC/+0x10/
+0x14` en funciones que también lean `actor+0x8C/+0x90`. Resultado explícito:
**no se identificó lector para los campos de E, F ni para el `1.0f`/ceros de
D cuando el destino es el actor.**

Además, esos offsets no son un vector libre del actor:

- `0x8C0844FC` escribe words en `actor+0x0A` (`0x8C084514`), `+0x0C`
  (`0x8C08451C`), `+0x0E` (`0x8C08453A`), `+0x10` (`0x8C084542`), `+0x12`
  (`0x8C08458C`, condicional) y `+0x14` (`0x8C0845A0`, condicional).
- `actor+8` es un byte de orientación (`0x8C0B0CCC`: byte `+8 = 1` o `9`, y se
  relee para calcular `actor+4`).
- Un store de 32 bits en `actor+8/+12/+16/+20` pisa esos bytes y words.

Por tanto E/F/D solo son coherentes con un **registro de 3 dwords** distinto
del actor (`x` en `+0/+4`, `y` en `+8/+12`, `z` en `+0x10/+0x14`). La ruta
`xflags` siempre pasa el actor, y la otra ruta conocida de la misma tabla
(`0x8C084038`) solo indexa los nibbles 3/4 (sus dos llamadores ponen
`r5 = 3` y `r5 = 4`, `kofxi_part_06.cpp:59086-59190`). No hay evidencia de un
destino vectorial real para E/F/D en este corte.

Consecuencia práctica: forzar E/F en un actor vivo **no es un test semántico
válido**; forzar D en modo 1/2 escribiría `x=0, y=0x3F80` (`0x3F800000` en el
word `+0`) y corrompería la posición. C es no-op.

## 8. Tabla resumen slot/campo/lector/certeza/observable

| slot | campo(s) | lector | certeza | observable propuesto |
|---|---|---|---|---|
| 8 | `+0x40`/`+0x44` (s16) | `0x8C08E75E` (`0x8C08E7CA/7FC/836/85A`) | **alta** (cadena A029→08D898→08D900→08E75E completa) | `x`/`y` del actor cambian por frame en `trunc(valor * actor[0x90/0x94])` con signo de `actor+0x8C`; el valor no se limpia |
| 8 | `+0x40`/`+0x44` | `0x8C090758` (`0x8C091332/33E/35C/3E6`) | media (código claro; sin arista de entrada) | misma fórmula aplicada a posición/cajas; test de no-cero |
| 8 | `+0x40`/`+0x44` | copia/espejo `0x8C0B6E54`, `0x8C0AB180` | alta como lectura, no consumo | par trasladado/espejado (`+0x44` negado) |
| 8 | `+0x18/+0x1C/+0x20/+0x24/+0x28/+0x2C/+0x34/+0x38` = 0 | `0x8C084142` | alta | solo ceros; sin señal propia |
| A | `+0x18`/`+0x1C` (`first<<8`) | `0x8C084142` | **alta** | integración de posición por frame; `+0x48/+0x4C` acumulan |
| A | `+0x58`/`+0x5A` (`second>>8`) | `0x8C084142` (`0x8C084194/1F0/21A/336/396/3C0`) | **alta** | límite de magnitud: se niega cuando `|+0x5C|>|+0x58|` (X) o `|+0x60|>|+0x5A|` (Y) |
| A | `+0x5C`/`+0x60` = 0 | `0x8C084142` (`0x8C0841E6/1FC/38C/3A2`) | **alta** | acumuladores de muelle; crecen con `±1·+0x18/+0x1C` por frame |
| A | `+0x40/+0x44/+0x28/+0x2C/+0x34/+0x38` = 0 | `0x8C08E75E`/`0x8C084142` | alta | sin señal propia (ceros) |
| B | igual que A, más `+0x20`/`+0x24` (`second<<4`) | `0x8C084142` (`0x8C084226/3CC`) | **alta** | el desplazamiento de posición por frame es `2·(first<<8 + second<<4)` |
| E | `+0/+0x8/+0x10` (modo 1) o `+4/+0xC/+0x14` (modo 2) | **ninguno** | **sin lector** | solo entrada al handler y contexto FPU; no hay efecto de memoria aguas abajo |
| F | `+8/+0x10` (modo 1) o `+0xC/+0x14` (modo 2) | **ninguno** | **sin lector** | solo los stores; no hay efecto aguas abajo |
| C | — | — | **sin efecto** | ninguno |
| D | `+0/+0x8/+0x10` o `+4/+0xC/+0x14` | **ninguno** semántico | **sin lector**; destructivo sobre el actor | solo contrato FPU dirigido (`kofxi_verify_uni_aux_fpu`); no usar en partida |

## 9. Experimentos headless mínimos

Ninguno requiere ventana ni audio. `KOFXI_UNI_READ_RANGE` y
`KOFXI_UNI_OBJECT_TRACE_OFFSET` sí pasan el filtro de `run_recomp_versus.py`;
`KOFXI_RAM_POKE`/`KOFXI_RAM_WATCH` **no** (el runner los borra), así que los
forzados se lanzan con `--dry-run` y después invocando `kofxi_boot` a mano con
el mismo `scenario.native`, o con un poke de host equivalente.

### 9.1 Slot 8 natural (recomendado como control positivo)

```sh
BASE=artifacts/r03-extras-consumers-2026-11-10
KOFXI_UNI_PROBE_DIR=artifacts/r03-slot8-2026-11-10/probe \
KOFXI_UNI_RELATIVE=1 \
KOFXI_UNI_READ_RANGE=19711c:1971a0 \
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/r03-slot8-ash-backdash-natural-2026-11-10.toml \
  --binary build/recomp-docker/games/kofxi/kofxi_boot \
  --out "$BASE/e8-natural"
```

Esperado: filas `read_range` con `read_pc` `0x8C083402`/`0x8C08341E` (tabla),
y en la ventana de la acción 35 (`fight_frame` 90-109) filas en
`0x8C08E7CA`/`0x8C08E7FC` (address `0x8C19715C`) y
`0x8C08E836`/`0x8C08E85A` (address `0x8C197160`). Cruzar con
`events.ndjson` (`sample`): `x` (modo 1) o `y` (modo 2) debe desplazarse
`trunc(valor * 2.0)` por frame mientras el flag 8 esté puesto.

Control de entrada al handler (pasada separada; calls-only y read-range son
mutuamente excluyentes):

```sh
KOFXI_UNI_PROBE_DIR=artifacts/r03-slot8-2026-11-10/probe \
KOFXI_UNI_RELATIVE=1 KOFXI_UNI_CALLS_ONLY=1 \
KOFXI_UNI_TRACE_CALLS=8c083d80 \
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/r03-slot8-ash-backdash-natural-2026-11-10.toml \
  --binary build/recomp-docker/games/kofxi/kofxi_boot \
  --out "$BASE/e8-calls"
```

### 9.2 Forzado de A/B/E/F/C/D (mismo procedimiento)

1. Obtener la dirección del registro en RAM con una pasada **sin**
   `KOFXI_UNI_READ_RANGE` (si el rango cubre la lectura del parser, el
   observador emite `read_range` y no llega a `decoder_args`):
   `KOFXI_UNI_PROBE_DIR=artifacts/r03-slot8-2026-11-10/probe-sec10`.
   El evento `decoder_args` (PC `0x8C082DB6`) trae `section10` y
   `record_address`. En el artefacto existente: `section10=0x8CD33620`,
   `record_address=0x8CD34694` → la palabra `xflags` está en
   `record_address+12 = 0x8CD346A0` (el parser la lee con `R16(cursor)` tras
   copiar 12 B, `uni.c:4455-4462`). Son direcciones de ejemplo de ese
   escenario/recurso: `section10` depende de la carga y `record_address` del
   registro concreto que se vaya a decodificar.
2. Parchear esa palabra en la copia RAM de la sección (no `state+0x10`, que el
   parser reescribe en `0x8C08304E`) con el nibble deseado, manteniendo la
   longitud: p.ej. `0x00A0` (A, modo 1), `0x000A` (A, modo 2), `0x00B0`/`0x000B`,
   `0x00E0`/`0x000E`, `0x00F0`/`0x000F`, `0x00C0`/`0x000C`, `0x00D0`/`0x000D`.
   Como es un dato de la sección, un solo poke antes de que se decodifique el
   registro basta (`KOFXI_RAM_POKE=<0x8CD346A0>:<flags>:16@<frame>`).
3. Pasada calls-only con `KOFXI_UNI_TRACE_CALLS=` el handler del slot
   (`8c083ea4`, `8c083f64`, `8c084c86`, `8c084d02`, `8c084c14`, `8c084c2e`).
4. Pasada con `KOFXI_UNI_READ_RANGE` sobre `actor+0x00..+0x68` y, si se quiere
   atribuir el store, `KOFXI_UNI_OBJECT_TRACE_OFFSET=0x40` (y `0x58`, `0x5C`,
   `0x08`) en pasadas separadas.

Comprobaciones esperadas por slot:

- **A**: `read_range` en `0x8C084192`/`0x8C0841F0`/`0x8C08421A` (X) y
  `0x8C084334`/`0x8C084396`/`0x8C0843C0` (Y); `0x8C0841E6`/`0x8C0841FC`
  (`+0x5C`) y `0x8C08438C`/`0x8C0843A2` (`+0x60`). Señal: `+0x58`/`+0x5A` se
  niegan y `x`/`y` se desplazan.
- **B**: además, lecturas en `0x8C084226` (`+0x20`) y `0x8C0843CC`
  (`+0x24`); el salto de posición por frame es `2·(first<<8 + second<<4)`.
- **E**: entrada `0x8C084C86` y stores `0x8C084CC0/CC6/CCC` (modo 1) o
  `0x8C084CD8/CDE/CE4` (modo 2). **No** debe aparecer ninguna lectura de
  `actor+8..+0x14` fuera del propio handler; si se fuerza en un fighter,
  comprobar que `x`/`y`/flags no cambian (y que `actor+8` se corrompe: es la
  prueba de que el destino no es válido).
- **F**: entrada `0x8C084D02` y stores `0x8C084D36/D3E` o `0x8C084D4A/D52`;
  sin lectores aguas abajo.
- **C**: entrada `0x8C084C14`, sin stores fuera de pila; sin señal.
- **D**: entrada `0x8C084C2E` y stores `0x8C084C4E/C54/C5A` o
  `0x8C084C66/C6C/C72`. En actor vivo el observable es la corrupción de `x`/`y`
  (`0x3F800000` en `+0` o `+4`); no es aceptación. El contrato válido es el
  verificador dirigido FPU, no un escenario versus.

## 10. Límites

- Todo el mapa es **estático**; no se ejecutó ninguna corrida para este
  informe. La única corroboración runtime citada es un `decoder_args` de otro
  agente y la observación `r5=actor` del 21-oct.
- La alcanzabilidad de `0x8C090758` no está probada (sin arista de entrada en
  la imagen ni en las tablas de despacho). Se clasifica como lector
  secundario, no como consumidor aceptado.
- `0x8C084142` no se ejecuta si `(actor+8 & 0x92400) != 0`; `0x8C08E75E` no se
  ejecuta si el actor no pasó por `0x8C08D898`. Un escenario concreto puede
  saltarse ambas ramas.
- El censo de sidecars sigue sin nibbles 9/A/B/E/F; forzarlos es alcanzar, no
  representar datos originales.
- No se modela FPSCR salvo el contrato ya documentado de D/E; el helper de E
  (`0x8C095110`) y sus efectos FPU no se reinterpretan aquí.
- `+0x40/+0x44` se aplican cada frame sin limpiarse; no se midió si el juego
  espera que otra ruta los limpie (el reset del canal, nibble 1, sí escribe
  ceros).
- La búsqueda de lectores se hizo sobre las 16 particiones del recomp y los
  lifts C; patrones con punteros calculados en runtime o accesos no
  indexados por constante podrían escapar.

## Evidencia

- `decomp/kofxi/src/uni.c:4438-4570` (`uni_decode_animation`), `:4707-4903`
  (handlers 1–F), `:2984-3030` (orden de `A029`).
- `decomp/kofxi/src/uni_a029_082616_regs.c:18-66`;
  `decomp/kofxi/src/uni_a029_0829ac_regs.c:14-18,184-196`;
  `decomp/kofxi/src/uni_a029_motion_regs.c:39-100` (`0844FC`) y
  `:101-348` (`084142`).
- `build/recomp-docker/games/kofxi/gen/kofxi_part_07.cpp:34196-34270`
  (despacho y modos), `:32268-32340` (prólogo de `082D78`), `:37985-38080`
  (`084038`).
- `build/recomp-docker/games/kofxi/gen/kofxi_part_08.cpp:9295-9526`
  (`08D900`), `:13142-13792` (`08E75E`), `:22418-...` (`090758`).
- `build/recomp-docker/games/kofxi/gen/kofxi_part_04.cpp:85613` (llamada a
  `08D900`).
- `build/recomp-docker/games/kofxi/gen/kofxi_part_06.cpp:59086-59190`
  (llamadores de `084038` con `r5=3/4`).
- `artifacts/r03-slot8-2026-11-10/probe-sec10/events.ndjson` (solo lectura):
  `decoder_args` con `object/state/descriptors/boxes` y `record_address`.
- `docs/research/runtime/extras-consumer-runtime-2026-10-21.md` (traza de
  lectores de `084142` y `r5=actor`).
- Tabla máquina-legible: `r03-extras-consumers-2026-11-10.json`.
