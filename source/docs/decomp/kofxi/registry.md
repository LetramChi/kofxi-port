# registry — servicio compartido de registro de handlers (id → lista ordenada)

> Tablero: `../README.md` · Tracker: `progress.md` · Convenciones: `../../../decomp/CONVENTIONS.md`

Estado: `registry_register_handler` y `registry_dispatch_category`
levantadas en `decomp/kofxi/src/registry.c`; `irq_dispatch_trampoline`
también levantada (2026-09-21, § Levantamiento de `irq_dispatch_trampoline`). Ver § Levantamiento de `registry_register_handler` al final:
**corrige el paso 6 del algoritmo** (bit de máscara de los grupos A y B).

Confianza: **A** alta (bytes, asm, xrefs), **M** media, **B** baja.

## Origen de esta nota

`cart_io.md` (§ Sesión de runtime) identificó `0x8C0390FC` como la función de
mayor apalancamiento sin analizar: **~30 call sites** repartidos por medio
binario (`0x8C01Axx`, `0x8C01Dxx`, `0x8C023xx`, `0x8C02Exx`, `0x8C039xx`,
`0x8C03Axx`, `0x8C03Exx` — `cart_io_init` con `id=0x900` —, `0x8C042xx` — un
cluster de 14 llamadas seguidas —, `0x8C04Fxx`). La hipótesis de trabajo era
"registra un subsistema/driver: `r4`=id, `r5`=puntero a función, `r6`=tamaño".

**Se confirma la hipótesis general (registro por id) y se corrige/amplía en
varios puntos importantes**, todos verificados leyendo el ASM crudo y los
literales de pool con `read_memory`/`disassemble_bytes` (no el decompilado —
sigue siendo poco fiable para este Sleigh SH-4).

## `0x8C0390FC` → `registry_register_handler` — confianza A

```c
int registry_register_handler(short id, void *pfn_handler, uchar priority, void *p_user_data);
```

ABI estándar SH (`r4`/`r5`/`r6`/`r7` → `r0`). **Corrección importante**: tiene
**4 argumentos, no 3** — `r7` existe y se usa (se guarda en el nuevo campo
`RegistryEntry.p_user_data`). La observación de runtime de `cart_io_init`
(`r4=0x900, r5=0x8C03E69A, r6=0x50`) solo capturó 3 porque no se inspeccionó
`r7` en esa sesión; no hay contradicción, es información incompleta.

### Algoritmo

1. Guarda `IMASK` y lo fuerza a `0xF` (sección crítica), igual patrón que
   `cart_io_set_irq_mask` pero inline.
2. **Alias de id (hallazgo nuevo, confianza A en el mecanismo, M en el
   propósito)**: si `id` es uno de `{0x900,0x910,0x920,0x930,0x940,0x950}`,
   lo **intercambia por pares** antes de usarlo: `0x900↔0x930`,
   `0x910↔0x940`, `0x920↔0x950`. El id que queda grabado en la entrada es el
   ya intercambiado. Esto significa que **`cart_io_init` llama con
   `id=0x900` pero termina registrado bajo la categoría `0x930`** — el
   dispatcher de `cart_io` no vive donde el caller "cree" que lo puso.
   Confirmado con los 6 literales de pool en `0x8c039184-0x8c03918e`
   (`0x0900,0x0910,0x0920,0x0930,0x0940,0x0950`, exactos). No se determinó
   el propósito del swap (¿dos bancos/fases, ej. init vs shutdown, o
   primario/alias de un mismo recurso?) — queda abierto.
3. `category = id >> 4`. Recorre la lista enlazada de esa categoría
   (`g_registry_category_heads[category]`), **ordenada ascendente por
   `priority`**, hasta el primer nodo cuyo `priority >= priority` pedido (o
   el final de la lista).
4. Busca en `g_registry_entry_pool` (256 × 16 bytes, índices 1..255; el 0 se
   salta) el primer slot con `in_use == 0`. Si no hay ninguno → `return 0`
   (tabla llena). El límite `256` es un literal de pool
   (`0x8c03925a = 0x0100`), confirmado con `read_memory`.
5. Rellena el slot: `pfn_handler=r5`, `p_user_data=r7`, `priority=(uint8)r6`,
   `in_use=1`, `id` = el ya remapeado por el paso 2. Lo inserta **antes**
   del nodo encontrado en el paso 3 (o como cabeza si la lista estaba vacía
   o el nodo encontrado era la cabeza).
6. **Caso especial cuando `priority == 0x10` exactamente** (sentinela de
   "esto es una instalación de IRQ real de hardware", no una prioridad de
   orden): además de insertar en la lista,
   - decodifica `(id>>8)` contra `{9,0xA,0xB,0xC}` y setea un bit en un
     registro real del System Bus de Holly (confirmado por dirección real,
     grep en `~/Coding/flycast/core/hw/holly/sb.h`):
     - grupo `9` → `SB_IML6NRM` (`0xA05F6930`), con `+7` de shift si
       `id >= 0x9C0`
     - grupo `0xA` → `SB_IML4NRM` (`0xA05F6920`)
     - grupo `0xB` → `SB_IML4EXT` (`0xA05F6924`) — máscara de interrupción EXTERNA de nivel 4, no de error
     - grupo `0xC` → `SB_IML6ERR` (`0xA05F6938`)
     bit = `(id>>4)&0xF` (+7 en el caso 9 con `id>=0x9C0`) **sólo para los
     grupos 9 y C**; para A y B es otra fórmula, ver § Levantamiento. Direcciones
     confianza A, el detalle exacto del "+7" B (no se cruzó contra un caso
     real donde se ejecute).
   - instala una dirección de **trampolín compartido** (`0x8C039342`,
     constante — no el handler real) en una tabla relativa a `VBR`
     (`stc VBR,r3; mov.l cte,@(offset,r3)`). El handler real se alcanza
     indirectamente cuando ese trampolín (sin analizar en profundidad, ver
     abajo) dispare y llame a `registry_dispatch_category`.
   Es decir: **`priority=0x10` es un sentinela de tipo de registro** (IRQ de
   hardware real), no un valor de orden — cualquier otro valor de
   `priority` es un registro "lógico" puro (caso `cart_io_init`, con
   `priority=0x50`).
7. Restaura `IMASK` y retorna.

### Retorno — corrección sobre la hipótesis previa

**No devuelve un puntero.** Devuelve el **índice del slot** en
`g_registry_entry_pool` (`1..255`), o **`0`** si la tabla está llena. Se ve
directamente en el ASM: el camino de éxito hace `r4=r13` (r13 es el índice
del bucle de búsqueda de slot libre, un entero pequeño, no una dirección) y
el camino de fallo hace `r4=0`; el epílogo hace `r0=r4`.

### Companero: `0x8C03931C` → `registry_dispatch_category` — confianza A

```c
void registry_dispatch_category(short id);
```

Encontrado por accidente mientras se seguía la referencia a la constante del
trampolín — resultó ser la función inmediatamente siguiente en memoria
(`registry_register_handler` termina en `0x8C03931B`, esta empieza en
`0x8C03931C`, sin hueco).

```c
category = id >> 4;
node = g_registry_category_heads[category];
while (node) {
    node->pfn_handler(node->p_user_data);
    node = node->p_next;
}
```

Es el **broadcast/lectura** de todo lo que `registry_register_handler`
guardó bajo una categoría: llama, en el orden de la lista (que queda
ordenada por `priority` ascendente), a cada handler registrado con su
`p_user_data` guardado. Esto **confirma sin ambigüedad** la semántica de
`RegistryEntry` (offset `0x00`=handler, `0x04`=next, `0x08`=userdata) porque
es exactamente el layout que este lector consume.

No se determinó quién llama a `registry_dispatch_category` ni con qué ids —
fuera del alcance de esta sesión.

## Struct `RegistryEntry` (0x10 = 16 bytes) — confianza A

```c
struct RegistryEntry {          // 16 bytes exactos, sin relleno
    void          *pfn_handler;  // +0x00
    RegistryEntry *p_next;       // +0x04
    void          *p_user_data;  // +0x08  (antes no documentado: 4to argumento)
    uint8_t        priority;     // +0x0c  (0x10 = sentinela IRQ; si no, orden de lista)
    uint8_t        in_use;       // +0x0d  (0 = libre, 1 = ocupado)
    uint16_t       id;           // +0x0e  (el id YA remapeado si caía en 0x900-0x950)
};
```

## Globals nuevos

| addr | nombre Ghidra (húngaro) | canónico | tipo | notas |
|---|---|---|---|---|
| `0x8C146238` | `g_abRegistryEntryPool` | `g_registry_entry_pool` | `RegistryEntry[256]` | Pool compartido, stride 0x10 = 0x1000 bytes totales. Termina justo donde empieza `g_registry_category_heads` (confirmado por resta de direcciones). Confianza A. |
| `0x8C147238` | `g_pRegistryCategoryHeads` | `g_registry_category_heads` | `RegistryEntry *` | Array de cabezas de lista, indexado por `category=id>>4`. Solo se tipó el primer elemento (categoría 0); el resto se accede por aritmética `category*4 + base` en el código original — el tamaño real del array no se confirmó (categorías vistas en uso: `0x90`-`0xC3`). Confianza A en base/rol, B en tamaño exacto. |

## La tabla de destino (lo pedido explícitamente)

- **Dirección**: `g_registry_entry_pool` en `0x8C146238` (pool de entradas),
  `g_registry_category_heads` en `0x8C147238` (cabezas de lista por
  categoría), adyacentes sin hueco.
- **Tamaño de entrada**: 16 bytes (`RegistryEntry`).
- **Número de entradas del pool**: 256 (confirmado por el literal de pool
  `0x0100` usado como límite del bucle de búsqueda de slot libre, y por la
  aritmética de direcciones `0x8C147238 - 0x8C146238 = 0x1000 = 256×16`).
- **No se volcaron las 256 entradas en runtime** (no se autorizó ni se
  necesitó: todo lo de arriba es estático). Lo que sí se identificó
  estáticamente son los **ids que distintos call sites registran** (ver
  abajo) — eso ya dice qué subsistema es cada uno mejor que un volcado crudo.

## Los 14 sitios seguidos de `0x8C042C1A`–`0x8C042CEA`

**Confirmado: registran 14 cosas de golpe**, todas dirigidas al mismo
subsistema. Se leyó cada sitio de llamada con `disassemble_bytes` y se
resolvieron los 14 valores `(id, priority, p_user_data)`:

| # | id (`r4`) | priority (`r6`) | p_user_data (`r7`) |
|---|---|---|---|
| 1 | `0x0C10` | `0x10` | `0x1A` |
| 2 | `0x0C20` | `0x10` | `0x1C` |
| 3 | `0x0C30` | `0x10` | `0x1B` |
| 4 | `0x0950` | `0x10` | `0x14` |
| 5 | `0x0960` | `0x10` | `0x13` |
| 6 | `0x0970` | `0x10` | `0x19` |
| 7 | `0x0980` | `0x10` | `0x18` |
| 8 | `0x0990` | `0x10` | `0x17` |
| 9 | `0x09A0` | `0x10` | `0x16` |
| 10 | `0x09B0` | `0x10` | `0x11` |
| 11 | `0x09C0` | `0x10` | `0x12` |
| 12 | `0x09E0` | `0x10` | `0x15` |
| 13 | `0x0900` | `0x10` | `0x1D` |
| 14 | `0x0920` | `0x10` | `0x1E` |

Todos con **`priority=0x10`** — es decir, **las 14 son instalaciones de IRQ
real de hardware** (el sentinela del paso 6 de `registry_register_handler`),
no registros lógicos como el de `cart_io`. Y los 14 `p_user_data` son
exactamente los enteros `0x11..0x1E` (17 a 30 decimal), cada uno usado una
sola vez, en orden desordenado. **Las 14 llamadas comparten el mismo
`pfn_handler`**: `0x8C042AA0` (constante, cargada una vez fuera del loop y
reusada en las 14, ver pool en `0x8C042D6C`).

**Interpretación (confianza M para el rol general, no se identificó el
subsistema)**: un único módulo instala 14 fuentes de interrupción/evento
(ids `0x900-0x9E0` más `0xC10-0xC30`) que comparten un despachador común
(`0x8C042AA0`), el cual casi seguro hace `switch(p_user_data)` internamente
para llegar a 14 rutinas reales. Nota: el id `0x900` (entrada #13) es el
**mismo id "público"** con el que llama `cart_io_init`, pero por el swap del
paso 2 de `registry_register_handler`, la entrada #13 de este cluster keda
bajo categoría `0x930`, no bajo `0x900` — **no hay colisión real** entre
`cart_io` y este cluster de 14, a pesar de compartir el id superficial.

**No se identificó qué módulo es** (dirección de la función contenedora sin
resolver — Ghidra no tiene límites de función definidos alrededor de
`0x8C042B18`/`0x8C042BF0`, y el `pfn_handler` compartido `0x8C042AA0` queda
sin analizar). Es un buen candidato para la próxima sesión: parece ser **el
instalador central de manejadores de interrupción del juego** (o de un
subsistema grande que agrupa 14 fuentes), separado tanto de `cart_io` como
del módulo de excepciones (`0x8C039342`).

Se dejó un comentario en Ghidra en `0x8C042AA0` documentando este hallazgo,
sin renombrar (confianza insuficiente para un nombre).

## El trampolín de excepción `0x8C039342` — sin analizar, confianza B

> **SUPERADO.** Esta sección es el estado anterior. El trampolín ya está
> analizado con confianza A: ver **§ `irq_dispatch_trampoline`
> (0x8C039342) — el otro extremo del circuito**, al final del documento.
> Se conserva lo de abajo solo como registro de lo que se sabía antes.

Es la dirección que `registry_register_handler` instala en la tabla
relativa a `VBR` para los grupos `9/A/B/C`. Su cuerpo:

```
exts.w r4,r0
shad -4,r0          ; r0 = r4 >> 4 (mismo cálculo de "categoría")
cmp/eq #0x32,r0 ; bt/s ...
cmp/eq #0x36,r0 ; bt ...
cmp/eq #0x3a,r0 ; bf ...
```

`0x32`, `0x36`, `0x3A` son consistentes con **códigos de excepción `INTEVT`
del SH-4 dividido por 0x10** (p. ej. `0x320`, `0x360`, `0x3A0`), lo que
sugiere que `r4` en la entrada de este trampolín es el código de excepción
real entregado por el hardware, y que la función lo traduce a una categoría
del registro para terminar llamando a `registry_dispatch_category`. **No
confirmado** — no se seiguió más allá por estar fuera del alcance pedido
(el objetivo era `0x8C0390FC`). Se dejó un comentario en Ghidra en esa
dirección con esta hipótesis.

## Otros call sites muestreados (para el patrón de ids)

Para responder "¿hay un rango o patrón?", se muestrearon otros clusters
además del de 14:

- `FUN_8c023308` (llamadas en `0x8C02341C/2E/3440`): `priority` = `0x70` y
  un valor de pool (no `0x10`) — **registro lógico**, no IRQ.
- `FUN_8c03ac44` (llamadas en `0x8C03AC58/6E/84`): `p_user_data=0` siempre,
  `pfn_handler` leído de un puntero global (`*(@r6)`) — patrón de "registro
  simple" parecido a `cart_io`.
- `FUN_8c04f83c` (llamadas en `0x8C04F968/82/9C/A06`): **`priority=0x10` en
  las 4** — otro cluster de instalación de IRQ real, con `p_user_data`
  siendo punteros a sub-structs (`r14+offset`) en vez de enteros pequeños —
  confirma que `p_user_data` es genérico (a veces entero, a veces puntero),
  no un campo de tipo fijo.

**Conclusión sobre el patrón de ids**: no hay un único rango — se ven ids en
`0x900-0x9E0`, `0xC10-0xC30`, y con seguridad otros fuera de lo muestreado
(no se agotaron los ~30 call sites por presupuesto). Lo que sí es un patrón
claro y reutilizable: **`priority==0x10` identifica sin ambigüedad los
call sites que instalan IRQs de hardware real**, separándolos de los que
solo usan el registro como una lista de callbacks lógica.

## Cambios aplicados en Ghidra

- Rename: `FUN_8c0390fc` → `registry_register_handler`,
  `FUN_8c03931c` (antes reportado como `FUN_8c0390fc`'s vecino, cuerpo real
  `0x8C03931C-0x8C039341`) → `registry_dispatch_category`.
- Prototipos aplicados a ambas (ver firmas arriba).
- Plate comments extensos con algoritmo/hallazgos/confianza en ambas.
- Struct `RegistryEntry` creado (16 bytes, 6 campos, ver arriba).
- Globals nuevos: `g_abRegistryEntryPool` (`0x8C146238`, `RegistryEntry[256]`),
  `g_pRegistryCategoryHeads` (`0x8C147238`, `RegistryEntry *`).
- Comentarios (sin rename, confianza insuficiente) en `0x8C039342`
  (trampolín de excepción) y `0x8C042AA0` (handler compartido del cluster de
  14).
- `save_program` + `export_annotations.py kofxi` corridos al cerrar la
  sesión.

## Qué queda abierto

1. ~~**Semántica del swap de ids**~~ **CERRADA**: el swap es lo que hace que
   los ids de registro cuadren con los bits de hardware — cuadran 14 de 14 al
   cruzarlo con las fuentes del cluster. Ver § `gfx_irq_handler`. Sigue sin
   saberse *por qué* se eligió esa numeración, pero el mecanismo está probado.

2. ~~**Identidad del módulo del cluster de 14**~~ **CERRADA**: es el **driver
   de gráficos**. Las 14 fuentes identificadas una a una (12 son PVR/TA, 2 son
   vblank/hblank). Ver § `gfx_irq_handler`.
3. ~~**El trampolín `0x8C039342`**~~ **CERRADA**: es el manejador central de
   interrupciones del binario, y cierra el circuito con este registro. Ver
   § `irq_dispatch_trampoline` al final. De paso confirmó el "+7" del paso 6
   y probó que el grupo B es `SB_IML4EXT`.
4. **Tamaño exacto de `g_registry_category_heads`** (cuántas categorías
   soporta realmente el array).
5. Barrer el resto de los ~30 call sites (solo se muestrearon 5 de los ~9
   clusters) para tener el catálogo completo de ids y decidir si hay más
   pares con el mismo tipo de alias que `0x900-0x950`.
6. Confirmar en runtime el detalle "+7" del shift en el grupo `9` de
   `SB_IML6NRM` (no se vio ningún caso real disparar esa rama en esta
   sesión, que fue 100% estática).

## Hipótesis para confirmar en runtime (flycast)

1. Breakpoint en `registry_register_handler` con inspección de `r4` para
   capturar el catálogo completo de ids usados en un boot real (confirmaría
   o ampliaría la tabla de arriba sin tener que leer cada caller a mano).
2. Watchpoint de escritura sobre `SB_IML6NRM`/`SB_IML4NRM`/`SB_IML4EXT`/
   `SB_IML6ERR` para confirmar que las 14 instalaciones del cluster
   efectivamente habilitan interrupciones reales (y no una rama muerta).
3. Breakpoint en el trampolín `0x8C039342` para confirmar si alguna vez se
   ejecuta como manejador de excepción real (validaría la hipótesis
   `INTEVT>>4`).
4. Breakpoint en `registry_dispatch_category` con inspección de `id` para
   ver qué categorías se despachan en la práctica durante una partida.

## `irq_dispatch_trampoline` (0x8C039342) — el otro extremo del circuito

El trampolín que `registry_register_handler` instala en la tabla de `VBR`
cuando `priority == 0x10` estaba marcado como "sin analizar" y como duda
abierta #3. **Ya está analizado, y es el manejador central de interrupciones
del binario.** Confianza A.

Ghidra no tenía límites de función ahí: `0x8C039342` solo existía como
referencia de **dato** desde `registry_register_handler` (la dirección que
instala en la tabla). Se desensambló la imagen a mano con
`scripts/sh4_disasm.py` y se creó la función.

`int irq_dispatch_trampoline(short exception_code)`, ABI estándar SH.

### Qué hace

Calcula `code = (int16)r4 >> 4` y despacha por nivel de interrupción:

| `code` | INTEVT | IMASK que fija | estado & máscara | categorías |
|---|---|---:|---|---|
| `0x32` | `0x320` | 6 | `SB_ISTERR` & `SB_IML6ERR` | `0x0C00 + bit*16`, bits 0-7 |
| `0x32` | `0x320` | 6 | `SB_ISTNRM` & `SB_IML6NRM` | `0x0900 + bit*16`, bits 0-11 y 19-22 |
| `0x36` | `0x360` | 4 | `SB_ISTNRM` & `SB_IML4NRM` | `0x0A00 + (bit-12)*32`, bits 12-18 (**corregido**, antes `bit*16`) |
| `0x36` | `0x360` | 4 | `SB_ISTEXT` & `SB_IML4EXT` | `0x0B00 + bit*32`, bits 0-3, sólo si la parte NRM dio 0 (**corregido**) |
| `0x3A` | `0x3A0` | — | rama vacía en esta imagen | — |

Para cada bit pendiente llama a `registry_dispatch_category(base + bit*16)`,
que recorre la lista de esa categoría llamando a cada `pfn_handler`.

**Ahí se cierra el circuito**: `registry_register_handler` pone el bit en la
máscara de Holly y encola el handler; esta función lee el estado pendiente y
lo despacha. Las bases de categoría son literales de pool (`0x8C03945E` =
`0x0C00`, `0x8C039460` = `0x0900`, `0x8C039462` = `0x0A00`).

### Cierra dos dudas abiertas de esta misma nota

**1. El grupo B es `SB_IML4EXT`, no `SB_IML4ERR`** — y ahora hay prueba
estructural, no solo el grep. Cada máscara aparece emparejada con su registro
de estado: `ISTNRM`↔`IML6NRM`/`IML4NRM`, `ISTEXT`↔`IML4EXT`,
`ISTERR`↔`IML6ERR`. Si el grupo B fuera `IML4ERR` le tocaría `ISTERR`, que ya
lo consume el grupo C en nivel 6. La simetría no deja alternativa.

**2. El "+7" queda confirmado.** `registry_register_handler` sumaba 7 al
desplazamiento para los ids `>= 0x9C0`, y eso estaba en confianza B. Aquí
aparece su inverso exacto: los bits 19-22 de `SB_ISTNRM` se despachan con
`(bit-7)*16`, continuando la numeración de categoría justo después del bit 11.
Confirmado desde el otro lado.

### Lo que esto significa para el port

El modelo de interrupciones del juego queda descrito de punta a punta:
registro → máscara de Holly → excepción → trampolín → despacho por categoría
→ handlers. Para la HAL, esto es lo que hay que emular: no hace falta
reproducir el trampolín instruccion por instruccion, sino ofrecer un
equivalente que, cuando la plataforma anfitriona señale un evento, invoque
`registry_dispatch_category` con la categoría correcta.

### Lo que sigue abierto

- La rama `0x3A` está vacía **en esta imagen**. No se ha comprobado si es
  código muerto o si otra build la usa.
- El handler compartido del cluster de 14 (`0x8C042AA0`) sigue sin analizar:
  es el `pfn_handler` que reciben las 14 IRQs, presumiblemente con un
  `switch (p_user_data)` interno sobre los valores `0x11..0x1E`.
- El mapeo bit → dispositivo (qué es el bit 3 de `ISTNRM`, etc.) está en
  `flycast/core/hw/holly/sb.h` y no se ha cruzado todavía.

## `gfx_irq_handler` (0x8C042AA0) — el cluster de 14 es el driver de gráficos

Era la duda abierta #2. **Cerrada.** Confianza A.

Igual que el trampolín, Ghidra no tenía límites de función aquí: `0x8C042AA0`
solo existía como referencia `PARAM` desde las 14 llamadas a
`registry_register_handler`. Se desensambló la imagen y se creó la función.

`gfx_irq_handler(source_id)` es el **tercer nivel** del despacho:

```
irq_dispatch_trampoline (0x8C039342)   tabla de VBR, elige el nivel
  └─> registry_dispatch_category (0x8C03931C)   lista por categoría
        └─> gfx_irq_handler (0x8C042AA0)        ack de hardware + callback
```

Qué hace: marca "en interrupción" en `g_gfx_irq_state`, entra con
`idx = source_id - 0x10` en una tabla de ACK en `0x8C121E84` (entradas de 8
bytes `{ uint32_t *reg; uint32_t bits; }`) y hace `*reg = bits`, que **limpia
el bit de la interrupción** en `SB_ISTNRM` o `SB_ISTERR`. Después llama al
callback registrado para esa fuente. Con `source_id == 0x12` además apaga los
bits `DE`/`TE` de `CHCR2` (`0xFFA0002C`), el canal 2 del DMAC del SH-4 — que
es justo el que acaba de terminar.

### Las 14 fuentes

Bits cruzados contra `flycast/core/hw/holly/holly_intc.h`:

| userdata | registro | bit | dispositivo |
|---|---|---:|---|
| `0x11` | ISTNRM | 11 | PVR-DMA |
| `0x12` | ISTNRM | 19 | ch2-DMA (+ apaga `CHCR2` del SH-4) |
| `0x13` | ISTNRM | 6 | YUV DMA |
| `0x14` | ISTNRM | 0\|1\|2 | End of Render (Video + ISP + TSP), los tres juntos |
| `0x15` | ISTNRM | 21 | Punch Through List |
| `0x16` | ISTNRM | 10 | Translucent Modifier Volume List |
| `0x17` | ISTNRM | 9 | Translucent List |
| `0x18` | ISTNRM | 8 | Opaque Modifier Volume List |
| `0x19` | ISTNRM | 7 | Opaque List |
| `0x1A` | ISTERR | 1 | RENDER: Hazard Processing of Strip Buffer |
| `0x1B` | ISTERR | 3 | TA: Object List Pointer Overflow |
| `0x1C` | ISTERR | 2 | TA: ISP/TSP Parameter Overflow |
| `0x1D` | ISTNRM | 3 | V Blank-in |
| `0x1E` | ISTNRM | 5 | H Blank-in |

**12 de las 14 son PVR/TA**: fin de render, fin de transferencia de cada lista
de display (opaca, translúcida, punch-through, y sus volúmenes de modificador)
y desbordes del Tile Accelerator. Las otras dos son vblank y hblank.

**Conclusión: el módulo de `0x8C042xxx` es el driver de gráficos del juego.**
Eso lo sitúa en el eje C de `../../reports/distancia-a-la-meta.md`
(subsistemas de hardware), que era el único al 0 %.

### Cierra también la duda #1: para qué sirve el swap de ids

El swap `0x900↔0x930` / `0x910↔0x940` / `0x920↔0x950` estaba en confianza M,
sin saber qué hacía. Ahora se explica solo: **es lo que hace que los ids de
registro cuadren con los bits de hardware.**

Cruzando los 14 ids con los que registra el cluster contra las 14 fuentes de
la tabla de ACK, pasando por el swap y por la fórmula de categoría del
trampolín (incluido el `+7`), **cuadran 14 de 14, sin sobras ni faltas**:

| id registrado | tras swap | bit | fuente |
|---|---|---:|---|
| `0x900` | **`0x930`** | NRM 3 | V Blank-in |
| `0x920` | **`0x950`** | NRM 5 | H Blank-in |
| `0x950` | **`0x920`** | NRM 2 | End of Render |
| `0x960`…`0x9B0` | sin cambio | NRM 6…11 | YUV, listas, PVR-DMA |
| `0x9C0` | sin cambio | NRM **19** | ch2-DMA (vía `+7`) |
| `0x9E0` | sin cambio | NRM **21** | Punch Through (vía `+7`) |
| `0xC10`…`0xC30` | sin cambio | ERR 1…3 | errores de render y TA |

Sin el swap, tres de las catorce no tendrían fuente y tres fuentes no
tendrían handler. Con él, la correspondencia es exacta. Y de paso es la
**tercera confirmación independiente** del `+7`.

Lo que sigue sin saberse es *por qué* los autores eligieron esa numeración de
registro en vez de usar el bit directamente. La hipótesis razonable es que los
ids son nombres lógicos estables de una API y el swap absorbe una diferencia
de orden respecto al hardware, pero eso es especulación: el mecanismo está
probado, la intención no.

### Lo que queda

- Los **callbacks por fuente** ya están leídos (ver abajo) y su análisis vive
  en `gfx.md`.
- El resto del módulo `0x8C042xxx`, que ahora se sabe que es gráficos.


### La tabla de callbacks, leída en runtime

La tabla vive en `0x8C148EF4 + 0x30 + source_id*16`, que está **fuera de la
imagen cargada** (`0x8C010000–0x8C13281F`): es BSS, se puebla en el arranque.
Estáticamente no hay nada que leer, así que se leyó con flycast durante un
boot real. Dato observado:

| source_id | fuente | callback |
|---|---|---|
| `0x11` | PVR-DMA | `0x8C052CE0` |
| `0x12` | ch2-DMA | `0x8C052CE0` |
| `0x13` | YUV DMA | `0x8C052CE0` |
| `0x14` | **End of Render** | `0x8C028396` |
| `0x15` | Punch Through List | `0x8C052CE0` |
| `0x16` | Translucent Mod Vol | `0x8C052CE0` |
| `0x17` | Translucent List | `0x8C052CE0` |
| `0x18` | Opaque Mod Vol | `0x8C052CE0` |
| `0x19` | Opaque List | `0x8C052CE0` |
| `0x1A` | ERR Hazard Strip Buffer | `0x8C026FEE` |
| `0x1B` | ERR TA Object List Ovf | `0x8C052F88` |
| `0x1C` | ERR TA Param Ovf | `0x8C052F88` |
| `0x1D` | **V Blank-in** | `0x8C0282C6` |
| `0x1E` | H Blank-in | `0x8C026FE0` |

Seis funciones distintas para catorce fuentes. `0x8C052CE0` cubre **nueve**:
todas las de "fin de transferencia de lista" más las tres DMA. Cada entrada
lleva además un índice propio en el campo `+12` (`0x07`..`0x14`), sin
identificar.

Nota de método: cuatro de las seis (`0x8C052CE0`, `0x8C052F88`, y las de
`0x8C026Fxx`) **no tienen límites de función en Ghidra**, igual que pasó con
el trampolín y con `gfx_irq_handler`. Empieza a ser un patrón en este binario:
las funciones que solo se alcanzan por tabla de punteros en RAM no las
detecta el análisis automático.

El análisis de las seis está en `gfx.md`.

## Levantamiento de `registry_register_handler` (2026-09-21)

`decomp/kofxi/src/registry.c`, test en `decomp/kofxi/tests/test_registry.c`
(contra la stub) y un caso de punta a punta en `test_integration_host.c`
(registro → máscara del backend → IRQ entregada → `registry_dispatch_category`
→ handler, sin plantar nada a mano). Se escribió releyendo el ASM
(`disasm/ax3201p01_full.txt`, 0x8C0390FC–0x8C03931B), no desde esta nota, y
salieron tres cosas que la nota no tenía o tenía mal.

### 1. Corrección: el bit de los grupos A y B no es `(id>>4)&0xF` — confianza A

| grupo | registro | bit | VBR |
|---|---|---|---|
| 9 | `SB_IML6NRM` | `(id>>4)&0xF`, `+7` si `id >= 0x9C0` | `+0x224` |
| C | `SB_IML6ERR` | `(id>>4)&0xF` | `+0x224` |
| A | `SB_IML4NRM` | `((id & 0xFF) >> 5) + 12` | `+0x22C` |
| B | `SB_IML4EXT` | `(id & 0xFF) >> 5` | `+0x22C` |

`extu.b r4,r9` + `shlr2`/`shlr2`/`shlr` en 0x8C0391E4–0x8C0391F2, y
`add #12,r9` sólo en la rama A (0x8C03924A). Los offsets de VBR son literales
(`0x8C03925E` = `0x224`, `0x8C03936E` = `0x22C`).

**Confirmado desde el otro extremo**: la rama de nivel 4 del trampolín hace
`(ISTNRM & IML4NRM) >> 12` y despacha `0x0A00 + bit*32` (0x8C039418–0x8C03943C:
tres `shll` = ×32, no ×16), y para `ISTEXT & IML4EXT` bits 0-3 despacha
`0x0B00 + bit*32` (0x8C039484–0x8C03949E). Son los inversos exactos de las
fórmulas de arriba, así que **los ids de los grupos A y B van de 32 en 32**
(`0xA00`, `0xA20`, …), mientras que los de 9 y C van de 16 en 16. La tabla del
trampolín más arriba decía `bit*16` para los dos grupos de nivel 4; ya está
corregida. De paso: el bucle alto del grupo 9 recorre los bits 19-21 (`r11 =
22` es exclusivo), no 19-22.

Detalle del trampolín que no estaba anotado: en nivel 4 sólo mira
`ISTEXT & IML4EXT` si la parte `ISTNRM & IML4NRM` dio cero.

### 2. Con `priority == 0x10` la entrada va SIEMPRE a la cabeza — confianza A

La condición de 0x8C0391C8–0x8C0391DA es: camino "cabeza" si la lista está
vacía **o** `priority == 0x10`; si no, camino general. En el camino cabeza,
`next = found` (el nodo donde paró la búsqueda). Si había nodos con prioridad
`< 0x10` antes de `found`, quedan fuera de la lista pero con `in_use = 1`. En
el juego real no pasa (las categorías de IRQ sólo reciben registros con
`0x10`), pero el C lo replica y hay un test que lo fija.

### 3. Detalles de fidelidad

- `priority` es el **r6 completo**: la búsqueda compara el byte de la entrada
  contra r6 con `cmp/hs` de 32 bits, y el sentinela es `cmp/eq #16` sobre 32
  bits. Sólo se trunca a 8 bits al guardarlo. Por eso la firma C es
  `uint32_t priority`, no `uint8_t`.
- `prev` arranca en la **cabeza**, no en 0 (0x8C03917C). Con eso "lista vacía"
  se detecta como `found == 0 && prev == 0`. Inicializarlo a 0 sería
  equivalente en todos los caminos (el mutante sobrevive por eso), pero se
  deja como en el ASM.
- El camino general **relee** la cabeza (0x8C0392B6) para decidir si inserta
  delante de ella. Mismo valor, una lectura más; el test la cuenta.
- `SR`: dos lecturas al entrar, una al salir; IMASK guardado como 16 bits.
- Nueva primitiva de HAL: `hal_sh4_read_vbr` (`stc VBR,rN`). El trampolín se
  instala con `hal_mem_write32(VBR + off, 0x8C039342)`: la tabla vive en SDRAM.

Mutation testing: 21 mutaciones, 20 muertas. La relectura de la cabeza
sobrevivía al principio y la mata el test de conteo que se añadió por eso; la
única que sobrevive es `prev = 0`, que es equivalente.

## Levantamiento de `irq_dispatch_trampoline` (2026-09-21)

`decomp/kofxi/src/registry.c`, tests en `test_registry.c`. Con esto **la
cadena de interrupciones entera es código levantado**: en
`test_integration_host.c` el sink del backend llama al trampolín, y un hblank
levantado por la plataforma llega hasta la fase 2 de gráficos sin ningún
paso manual.

Correcciones a lo anotado antes, todas del ASM (0x8C039342–0x8C0394B2):

- **Nivel 4 NRM recorre los bits 12-18, no 12-26.** El límite del bucle es
  el literal `0x8C039464`, que vale `0x0080` (little-endian: bytes `80 00`).
  Ayer lo leí como `0x8000`. Siete bits, categorías `0xA00`–`0xAC0`.
- **Nivel 6 lee NRM siempre**, aunque ERR tuviera algo pendiente: son dos
  bloques seguidos, no alternativos. En cambio, **nivel 4 sólo mira EXT si
  la parte NRM (ya desplazada `>> 12`) dio cero**. Un bit de `ISTNRM`
  por debajo del 12 cuenta como vacío.
- **El trampolín sube IMASK (a 6 o a 4) y no lo baja.** Lo baja el `rte`
  del manejador de excepción al restaurar SSR. En el port, quien invoca el
  trampolín hace de `rte`: `hal_host_pump_irqs` guarda y restaura SR
  alrededor del sink.
- El bucle EXT recorre sus 4 bits sin comprobar antes si el par es cero; los
  de nivel 6 sí lo comprueban.

Arreglos en el backend (`decomp/hal/host/`) que salieron de esto:

- El nivel 4 externo se entregaba mirando `ISTNRM & IML4EXT`; ahora es
  `ISTEXT & IML4EXT`. `ISTEXT` está modelado como sólo lectura (lo baja el
  dispositivo, `hal_host_set_ext_irq`), como en flycast.
- El SR se restaura tras el sink (SSR + `rte`).

Mutation testing: 19 mutaciones (17 del trampolín, 2 de los arreglos del
backend), 19 muertas.
