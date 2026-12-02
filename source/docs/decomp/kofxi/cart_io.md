# cart_io — mapa del módulo

> Tablero: `../README.md` · Tracker: `progress.md` · Convenciones: `../../../decomp/CONVENTIONS.md`

Estado: **mapeado; lote 1 `verified` (5 funciones, incluida la hoja prestada
de libc), lote 2 `lifted` (4 funciones).** Es el paso 3 del orden de trabajo
de `README.md`.

El cuerpo de este documento es el mapa previo al análisis; las secciones
finales **§ Lote 1 — análisis** y **§ Lote 2 — análisis** son la nota de
análisis real y **mandan sobre el mapa** donde se contradigan. Las
correcciones de los lotes 1 y 2 **ya están integradas** en el cuerpo
(registros de `F364`/`F374`, candado de `0x8C0FC0E8`, duda abierta #1
cerrada, hardware real de `F12A`, tamaño real de `EFE2`).

Confianza: **A** alta (bytes, asm, xrefs o runtime), **M** media (estructura y
callers coherentes), **B** baja (hipótesis de trabajo).

## Relación con lo ya documentado

`docs/research/rom/pk-lz-pal.md` (§ "Búsqueda de la rutina de descompresión" y
siguientes) ya cubre el terreno funcional de este módulo **con evidencia de
runtime** (breakpoints y watchpoints en flycast-gdb). De ahí vienen, y **no se
re-derivan aquí**: la identidad de `0x8C03F218` como loader MPR_FILE, el rol de
`0x8C03E69A` como dispatcher de modo, `0x8C03F406` (EPR, modo 1), `0x8C03F92A`
(modo 4), `0x8C03E410` (init/registro), la fórmula de offset MPR
(`file_abs_offset + 2*mpr_file_offset`) y el hecho de que **no hay
descompresión en este módulo**.

Lo de abajo es lo que añade este mapeo: el inventario tabular, la frontera real
del módulo y cuatro hallazgos nuevos.

## Frontera real: el módulo no termina en 0x8C03FA40

El rango nominal que usaba `README.md` era `0x8C03E410–0x8C03FA40`. Es corto:

- `FUN_8c03f92a` tiene `Body: 8c03f92a - 8c03fbb5`, o sea **cruza 373 bytes más
  allá** del límite nominal. **Verificado** con `get_function_by_address`. (A)
- `0x8C03FBD4` (38 bytes, `8c03fbd4-8c03fbf9`) queda fuera del rango nominal
  pero es del módulo: lo llaman **tres** funciones de dentro. **Verificado**
  con `get_xrefs_to`: `0x8C03F12A` y `0x8C03F218` con `UNCONDITIONAL_CALL`, y
  `0x8C03E410` con `COMPUTED_CALL` desde `0x8C03E470`. (A)
- La salida sí es real justo después: `0x8C03FC10` sólo lo llama
  `FUN_8c0249e0`, que vive en el post-proceso de texturas (parser TLV/PVR ya
  mapeado). (M)

**Frontera corregida: `0x8C03E410–0x8C03FBF9`, 26 funciones.**

## Inventario

Tamaños aproximados salvo donde se confirmó el `Body:` exacto (marcado *). Cada
función lleva un pool de literales inline después del cuerpo, así que el delta a
la siguiente función sobreestima.

| addr | tam | callers | callees directos | hoja | hw | lote |
|---|---:|---|---|:-:|:-:|:-:|
| `0x8C03E410` | 565* | computed desde `0x8C01FF2C` + DATA `0x8C01FF84` | `F12A`, `F364`, `F374`, `FBD4` + 14 `jsr @rN` | no | — | 6 |
| `0x8C03E678` | ~34 | `FUN_8c020144` | `F364` + 1 `jsr @r` | no | — | 5 |
| `0x8C03E69A` | 268* | `FUN_8c020152`, `FUN_8c02071a`, `FUN_8c020a20` | `F406`, `F664`, `jsr @r3` | no | dispatcher | 5 |
| `0x8C03E7A6` | 282 | **ninguno** (0 xrefs, verificado) | `F0FA`, `F3A6` + 1 `jsr @r` | no | — | 4 |
| `0x8C03E8C0` | 148 | `FUN_8c020168`, `FUN_8c020334` | `F3A6` | sí | — | 3 |
| `0x8C03E954` | 48 | `FUN_8c020450` | 1 `jsr @r` | sí | — | 3 |
| `0x8C03E984` | 212 | `FUN_8c02071a`, `FUN_8c02084c`, `FUN_8c020a20` | 2 `jsr @r` | sí | — | 3 |
| `0x8C03EA58` | 440 | `FUN_8c02071a` | `EC10`, `F0FA` | no | — | 3 |
| `0x8C03EC10` | 388 | `FUN_8c0209a0`, `0x8C03EA58` | `F0FA` | no | — | 3 |
| `0x8C03ED94` | 104 | `FUN_8c020a20` | — | sí | — | 3 |
| `0x8C03EDFC` | 234 | `FUN_8c0208b8` | — | sí | — (tabla de handles) | 2 ✓ |
| `0x8C03EF54` | 142 | ninguno directo | `F12A`, `F364`, `F374` + 4 `jsr @r` | no | — | 6 |
| `0x8C03EFE2` | **8** | 3 computed + 3 DATA (entrada de vtable) | — | sí | vtable reader | 2 ✓ |
| `0x8C03F000` | 76 | `FUN_8c0fc0e8` ×5 computed (verificado) | `F0FA` | no | — | 3 |
| `0x8C03F04C` | 16 | `FUN_8c0fc0e8` ×5 computed (verificado) | — | sí | — | 1 |
| `0x8C03F05C` | 158 | `FUN_8c020168`, `FUN_8c02059e`, `F406` | — | sí | — | 1 |
| `0x8C03F0FA` | 48 | `E7A6`, `EA58`, `EC10`, `F000` | — | sí | — | 1 |
| `0x8C03F12A` | 238 | `E410`, `EF54`, `F406` | `FBD4` + 1 `jsr @r` | no | **MPR_RECORD_INDEX + GD-DMA completo** | 2 ✓ |
| `0x8C03F218` | 332* | `F664`, `F92A` | `FBD4` + 1 `jsr @r` | no | **MPR_FIRST_FILE_INDEX, FILE_OFFSETL/H** | 4 |
| `0x8C03F364` | 16 | 6 callers internos | — | sí | **`SB_GDEN`** | 1 ✓ |
| `0x8C03F374` | 50 | 5 callers internos | — | sí | **`SB_GDST`+`SB_GDEN`** | 1 ✓ |
| `0x8C03F3A6` | 96 | `E7A6`, `E8C0` | — | sí | — | 1 |
| `0x8C03F406` | 581* | `E69A` | `F05C`, `F12A`, `F364`, `F374` + 7 `jsr @r` | no | EPR_OFFSETL/H (B) | 5 |
| `0x8C03F664` | 651* | `E69A` | `F218`, `F364`, `F374` + 7 `jsr @r` | no | vía callee | 4 |
| `0x8C03F92A` | 619* | `E69A` | `F218`, `F364`, `F374` + 6 `jsr @r` | no | vía callee | 6 |
| `0x8C03FBD4` | 38* | `E410`, `F12A`, `F218` | — | sí | **EPR_OFFSETL/H + PIO_DATA** (selección de banco) | 2 ✓ |

**Huecos de código:** ninguno real. Los gaps entre funciones son pools de
literales inline, no código perdido. (A)

## Call graph

```
0x8C03E410  (init: registra el reader, 14 jsr @rN de setup)
   ├──> 0x8C03F12A ──> 0x8C03FBD4
   ├──> 0x8C03F364, 0x8C03F374   (helpers HW compartidos)
   └──> 0x8C03FBD4

[FUN_8c020152 / 8c02071a / 8c020a20]
   └──> 0x8C03E69A   DISPATCHER por global "modo" (0x8C03E740: 1/2/4)
           ├─ modo 1 ──> 0x8C03F406            (loader EPR)
           ├─ modo 2 ──> 0x8C03F664 ──┐        (kick-off MPR_FILE)
           └─ modo 4 ──> jsr @(0x8C03E744) ──> 0x8C03F92A
                                      │              │
                                      └──> 0x8C03F218 <┘   (loader MPR_FILE)
                                              └──> 0x8C03FBD4  (selecciona banco MPR)
```

El dispatcher **no recibe un struct de request**: opera sobre globals sueltas —
flag `0x8C03E738`, contador `0x8C03E73C`, modo `0x8C03E740`, puntero de función
de modo 4 `0x8C03E744`. (A)

## Hardware

| Función | Registro | Dirección | ¿En `hal_regs.h`? |
|---|---|---|---|
| `0x8C03F12A` | `AW_MPR_RECORD_INDEX` | `0xA05F700C` | sí |
| `0x8C03F218` | `AW_MPR_FIRST_FILE_INDEX` | `0xA05F7010` | sí (añadido en el lote 1) |
| `0x8C03F218` | `AW_MPR_FILE_OFFSETL/H` | `0xA05F7014/18` | sí (añadidos en el lote 1) |
| `0x8C03F364` | `SB_GDEN` | `0xA05F7414` | sí |
| `0x8C03F374` | `SB_GDST` (lectura) + `SB_GDEN` | `0xA05F7418/7414` | sí |
| `0x8C03F406` | `AW_EPR_OFFSETL/H` (B, por patrón) | `0xA05F7000/04` | sí |
| `0x8C03FBD4` | `AW_EPR_OFFSETL/H` (centinela `0x007FFFFF`) + `AW_PIO_DATA` | `0xA05F7000/04/80` | sí |
| `0x8C03F12A` | `SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST` (GD-DMA) | `0xA05F74xx` | sí |

Nada de PVR ni AICA aparece aquí: `cart_io` es sólo transporte cart/G1.

**Corrección del lote 1:** `F364`/`F374` no tocan registros propios de
Atomiswave (bloque `0xA05F70xx`) como suponía este mapa, sino **`SB_GDEN` y
`SB_GDST` del System Bus de Holly** (GD-DMA). Confirmado con grep en
`~/Coding/flycast/core/hw/holly/sb.h`: `SB_GDEN_addr 0x005F7414`,
`SB_GDST_addr 0x005F7418`. Ya estaban en `hal_regs.h`.

`hal_regs.h` ya tiene `AW_MPR_FIRST_FILE_INDEX` y `AW_MPR_FILE_OFFSETL/H`
(añadidos en el lote 1; suite de la BIOS re-verificada 19/19 tras el cambio,
porque el header lo comparten los dos targets).

## Hallazgos nuevos de este mapeo

1. **La frontera real llega a `0x8C03FBF9`**, no a `0x8C03FA40` (ver arriba). (A)
2. **`0x8C03FBD4` selecciona el banco de mask-ROM**, no es un "kick" genérico
   como suponía este mapa. Resuelto en el lote 2 y **verificado contra la
   fuente de flycast** (`core/hw/naomi/awcartridge.cpp`): escribe
   `AW_EPR_OFFSETL = 0xFFFF` y `AW_EPR_OFFSETH = 0x7F`, que componen el
   centinela documentado `0x007FFFFF` — *"Type 2 ROM BD have MPR_BANK register
   at AW_EPR_OFFSET 007fffff, which selects 1 of 4 mask ROM banks"* (línea 92)
   — y con ese centinela activo el write siguiente a `AW_PIO_DATA` es
   interpretado como selección de banco (`if (epr_offset == 0x7fffff)
   mpr_bank = data & 3;`, línea 239). O sea: **el cart de KOF XI es una placa
   Type 2 con mask-ROM bancada**. (A)
3. **Acoplamiento `libc → cart_io`**: `FUN_8c0fc0e8` (ventana `libc`) llama a
   `0x8C03F000` y `0x8C03F04C`, **cinco sitios `COMPUTED_CALL` cada uno**.
   Verificado con `get_xrefs_to`. (A)
   Esto corrobora, desde el otro lado, lo que el mapeo de `libc` vio en
   `0x8C0FC0E8`: cinco repeticiones del patrón
   "guard == -1 → espera → init → guardar". Los dos mapeos convergieron por
   caminos independientes, así que **`0x8C0FC0E8` pertenece al dominio
   `cart_io`, no a libc**.
   **Matizado por el lote 1**: el mecanismo no son cinco inicializadores
   distintos, sino **un único candado global** `acquire`/`release` que serializa
   las cinco inits — `0x8C03F000` es el acquire y `0x8C03F04C` el release, y los
   cinco bloques comparten los mismos dos punteros. Ver § Lote 1.
4. **`0x8C03E7A6` no tiene ningún xref** (ni computed ni DATA). Verificado.
   Candidata a código muerto — o alcanzable sólo por una tabla que Ghidra no
   resolvió, caso que ya está confirmado que ocurre en este binario
   (`0x8C010C74` y `0x8C010C8A`). (A el dato, B la interpretación)

## Lotes propuestos

Hojas primero, cada lote ≤8 funciones según `README.md`.

1. **Hojas puras sin dependencias** (5): `F04C`, `F05C` (strcasecmp-like, ya
   identificada), `F0FA`, `F364`, `F374`. Las dos últimas son las más reusadas
   del módulo (5-6 callers), así que levantarlas desbloquea al resto.
2. **Hojas con hardware** (4): `F12A`, `FBD4`, `EFE2`, `EDFC`. Cierra los
   registros que faltan en `hal_regs.h`.
3. **Capa de armado sobre las hojas** (4): `E984`, `EA58`, `EC10`, `ED94`.
4. **Loader MPR_FILE** (3): `F218`, `F664`, `E7A6` (para resolver si es muerta).
5. **Loader EPR + dispatcher** (3): `F406`, `E69A`, `E678`. Aquí se decide el
   tipo de las globals de estado.
6. **Modo 4 + init** (3): `F92A`, `E410`, `EF54`. Al final porque `E410` tiene
   14 `jsr @rN` sin resolver.

## Dudas abiertas

1. ~~`0x8C03FBD4`: qué registros escribe exactamente.~~ **CERRADA en el lote 2**
   (`cart_io_select_mpr_bank`): `AW_EPR_OFFSETL/H` componen el centinela
   `0x007FFFFF` y el write siguiente a `AW_PIO_DATA` selecciona uno de los 4
   bancos de mask-ROM. Verificado contra `awcartridge.cpp` líneas 92 y 239.
   Ver § Hallazgos, punto 2, y § Lote 2 — análisis. (A)
   Nota de proceso: el informe del **lote 1** también dijo haber cerrado esta
   duda, pero lo que resolvió entonces fueron los registros de `F364`/`F374`
   (`SB_GDEN`/`SB_GDST`), que eran otra cosa. Quien retome: comprobar qué se
   cerró de verdad antes de darlo por hecho.
2. `0x8C03E7A6`: ¿muerta, o alcanzada por tabla sin resolver?
3. Cómo arma `0x8C03F664` los cuatro parámetros de `0x8C03F218` a partir del
   único que recibe del dispatcher. Decide si existe un struct intermedio.
   `0x8C03F92A` accede a `@(0x10,r4)` y `@(0x10,r5)`, único indicio de puntero a
   algo con campos: no tipar el struct hasta levantar esas dos.
4. ~~Los 14 `jsr @rN` de `0x8C03E410`.~~ **CERRADA con runtime**: los 14
   resueltos con breakpoints en un boot instrumentado; ver § Sesión de runtime.
   Y los 20 de los tres loaders (`F406`, `F664`, `F92A`) también: resueltos
   con `get_xrefs_from` sobre el sitio del `jsr`, **sin runtime**. La premisa
   de que "no se resuelven estáticamente" era falsa; ver § Los `jsr @rN` de
   los tres loaders. **Duda cerrada por completo.**
5. `0x8C03F406` (EPR, modo 1) **no tiene confirmación de runtime**: el camino
   EPR nunca se vio disparar en las sesiones de flycast-gdb hechas hasta ahora.

## Lote 1 — análisis

Las 5 hojas puras. Todas contrastadas ASM↔literales de pool (`read_memory`
sobre las direcciones de constante, no solo el decompilado — el decompilador
de Ghidra para este Sleigh SH-4 es poco fiable, ver `CONVENTIONS.md`).

### `0x8C03F04C` → `cart_io_release_init_lock` — confianza A

`void cart_io_release_init_lock(void)`. Un único store:
`g_dwCartIoOpBusy (0x8C148154) = 0`. ABI estándar SH, sin parámetros.

**Corrige el hallazgo #3 del mapeo**: esta función *no* inicializa un
recurso — es el "release" compartido de un candado `acquire/release` que
serializa las 5 inicializaciones perezosas de `FUN_8c0fc0e8`. El "acquire"
es `FUN_8c03f000` (fuera de este lote, lote 3): baja `IMASK` a `0xF` vía
`cart_io_set_irq_mask`, si `g_dwCartIoDmaActive (0x8C148150) == 0` marca
`g_dwCartIoOpBusy = 1` y devuelve 1 (adquirido), si no devuelve 0.
Verificado con `get_xrefs_to` + lectura de los punteros de función de
`FUN_8c0fc0e8`: los 5 bloques usan el **mismo** puntero de "espera"
(`0x8c0fc170` y `0x8c0fc208` apuntan ambos a `0x8C03F000`) y el **mismo**
puntero de "done" (`0x8c0fc178` y `0x8c0fc200` apuntan ambos a
`0x8C03F04C`). Esto **confirma con más precisión** la conclusión de que
`FUN_8c0fc0e8` pertenece al dominio `cart_io` (toca sus globals), pero el
mecanismo es "un lock global compartido", no "un init distinto por
llamada a F04C" como sugería la redacción anterior del hallazgo #3.

Sin callees, hoja.

### `0x8C03F05C` → `libc_strncasecmp` — confianza A (algoritmo), M (módulo)

`int libc_strncasecmp(char *s1, char *s2, unsigned int n)`. ABI estándar SH
(r4/r5/r6 → r0). Confirma exactamente lo que ya decía `pk-lz-pal.md`: recorre
`s1`/`s2` hasta `n` bytes, convierte a-z→A-Z (`add #-0x20` si está en
`['a','z']`) y compara. Si alguno de los dos bytes es `0` compara sin
uppercasing: iguales (ambos 0) → `return 0`; distintos → `return -1`. Si
agota `n` sin diferencias → `return 0`. **No** devuelve el signo de la
diferencia como el `strcasecmp` estándar — solo `0`/`-1`.

**Duda de módulo (pedida explícitamente)**: no toca ningún global ni
hardware, es una rutina de cadenas 100% genérica. La usa `0x8C03F406` (EPR,
propio de `cart_io`) pero también dos funciones **fuera** del módulo:
`FUN_8c020168` y `FUN_8c02059e` (no exploradas en este lote). Conclusión:
es una hoja de `libc` reubicada espacialmente junto a su mayor consumidor
(patrón ya visto en este binario con otras funciones), no una función propia
de `cart_io`. Se le puso el nombre con prefijo `libc_` (mismo estilo que
`libc_strncmp`/`libc_strlen` ya verificadas) pero **queda pendiente que el
agente de `libc` la incorpore a su inventario** (`docs/decomp/kofxi/libc.md`)
citando esta dirección real `0x8C03F05C`; en `cart_io` debería listarse como
"prestada de libc", no como propia del módulo.

Sin callees, hoja.

### `0x8C03F0FA` → `cart_io_set_irq_mask` — confianza A

`unsigned int cart_io_set_irq_mask(unsigned int new_mask)`. ABI estándar SH
(r4 → r0). Primitiva de CPU pura sobre `SR` del SH-4:
`old = (SR>>4)&0xF; SR = (SR & ~0xF0) | ((new_mask&0xF)<<4); return old;`
— fija el campo IMASK (I3-I0, prioridad de interrupción) y devuelve el
anterior. No toca ningún global ni hardware fuera del propio SH-4.

Nombrada con prefijo `cart_io_` solo porque **hoy** sus 4 xrefs son
exclusivamente internas al módulo (`FUN_8c03e7a6` ×2, `FUN_8c03f000` ×3,
`FUN_8c03ea58` ×2, `FUN_8c03ec10` ×2 — total 9 sitios, todos dentro de
`cart_io`). Si en otro lote aparecen callers externos convendría
renombrarla a algo genérico tipo `sh4_set_irq_mask`. Coincide con el patrón
que `pk-lz-pal.md` ya documentaba para `FUN_8C020A20` ("guarda SR, fuerza
IMASK=0xF... restaura SR al final") — plausiblemente la misma primitiva,
sin confirmar (otro módulo, fuera de este lote).

Sin callees, hoja.

### `0x8C03F364` → `cart_io_dma_abort` — confianza A

`void cart_io_dma_abort(void)`. Dos stores incondicionales:
`SB_GDEN (0xA05F7414) = 0; g_dwCartIoDmaActive (0x8C148150) = 0;`

### `0x8C03F374` → `cart_io_dma_abort_if_idle` — confianza A

`int cart_io_dma_abort_if_idle(void)`. Igual que `cart_io_dma_abort` pero
condicionado: `if (SB_GDST (0xA05F7418) & 1) return 0;` (DMA ocupado, no
toca nada) `else { SB_GDEN=0; g_dwCartIoDmaActive=0; return 1; }`.

**Responde la duda abierta #1 del mapeo con certeza**: los "2 regs de HW"
que `F364`/`F374` tocan son **`SB_GDEN` y `SB_GDST`**, registros del System
Bus de Holly para GD-DMA (`0xA05F7414`/`0xA05F7418`), confirmados por grep
en `~/Coding/flycast/core/hw/holly/sb.h` — **no** son registros propios de
la placa Atomiswave (bloque `0xA05F70xx`) como sugería la hipótesis previa
("probable reg AW"). Ambos registros **ya estaban** en `hal_regs.h`; no hizo
falta agregar nada para estas dos funciones. `cart_io_dma_abort_if_idle` es
la versión "segura" (no interrumpe un DMA en curso) de
`cart_io_dma_abort`; ambas comparten los mismos dos targets de escritura
(literales de pool idénticos, verificado con `read_memory`).

Sin callees, hojas.

### Globals nuevos

| addr | nombre Ghidra (húngaro) | canónico | tipo | notas |
|---|---|---|---|---|
| `0x8C148150` | `g_dwCartIoDmaActive` | `g_cart_io_dma_active` | `uint32_t` | Reflejo por software de `SB_GDEN`. Escrito a 0 por `F364`/`F374`; leído por `F000` (lock) y por `F12A`/`F218`/`E410` (fuera de este lote, semántica completa sin confirmar ahí — confianza M para el rol general, A para los usos de este lote). |
| `0x8C148154` | `g_dwCartIoOpBusy` | `g_cart_io_op_busy` | `uint32_t` | Flag del candado acquire/release de `FUN_8c0fc0e8`. `F000`=acquire (pone 1), `F04C`=release (pone 0). También tocado por `F12A`/`F218`/`E410` (fuera de este lote). Confianza A para el par F000/F04C. |

### Cambios aplicados en Ghidra

- Rename: `FUN_8c03f04c`→`cart_io_release_init_lock`,
  `FUN_8c03f05c`→`libc_strncasecmp`, `FUN_8c03f0fa`→`cart_io_set_irq_mask`,
  `FUN_8c03f364`→`cart_io_dma_abort`, `FUN_8c03f374`→`cart_io_dma_abort_if_idle`.
- Prototipos aplicados a las 5 (ver firmas arriba).
- Plate comments con propósito/algoritmo/ABI/confianza en las 5.
- Globals nuevos: `g_dwCartIoDmaActive` (0x8C148150) y `g_dwCartIoOpBusy`
  (0x8C148154), tipo `uint32_t`, con plate comment.
- `decomp/hal/hal_regs.h`: agregadas `AW_MPR_FIRST_FILE_INDEX` (0xA05F7010),
  `AW_MPR_FILE_OFFSETL` (0xA05F7014), `AW_MPR_FILE_OFFSETH` (0xA05F7018) —
  confirmadas leyendo los literales de pool de `0x8C03F218` (lote 4, no
  analizada todavía en profundidad, pero se necesitaban las constantes para
  esta tarea). Suite de la BIOS re-verificada: 19/19 `ctest` OK después del
  cambio.

### Contexto de `FUN_8c03f000` (fuera de este lote, lote 3)

Se leyó y desensambló como apoyo para entender `F04C`/`F374` (no se tocó en
Ghidra, pertenece al lote 3). Es el "acquire" del candado:
`IMASK=0xF (vía cart_io_set_irq_mask); if (g_dwCartIoDmaActive==0) { g_dwCartIoOpBusy=1; ret=1; } else ret=0; IMASK=viejo; return ret;`
Candidato fuerte a llamarse `cart_io_try_init_lock` cuando se abra el lote 3
— dejarlo anotado acá para no perder el hallazgo.

### Hipótesis para confirmar en runtime (flycast)

1. `g_dwCartIoDmaActive` (0x8C148150): poner un watchpoint de escritura y
   confirmar que solo cambia junto con `SB_GDEN`, nunca de forma
   independiente — validaría que es puramente un espejo por software.
2. ~~El candado `F000`/`F04C`.~~ **RESPONDIDA**: hay contención real — 300
   impactos muestreados, todos con `g_cart_io_dma_active == 1` (el acquire
   falla y gira), y todos desde `0x8C0FC0FC`, dentro de `FUN_8c0fc0e8`, que
   resulta ser su único cliente. Ver § Sesión de runtime.
3. `libc_strncasecmp` (0x8C03F05C): breakpoint con inspección de `r4`/`r5`
   para capturar un caso real de comparación de nombre de archivo y
   confirmar el uso reportado en `pk-lz-pal.md`.

## Lote 2 — análisis

### Lote 2 — implementación C (2026-09-20)

Las cuatro funciones están en `decomp/kofxi/src/cart_io.c`, con declaraciones
y layout `CartIoHandle` en `include/cart_io.h`. Se contrastaron con el listado
offline y los pools de la imagen, sin abrir Ghidra ni Flycast. Permanecen
`lifted` hasta la revisión de equivalencia del lote.

- `select_mpr_bank`: los cuatro stores son de **16 bits**, incluido el espejo
  en SDRAM; el software no reduce el banco a dos bits.
- `start_mpr_record_dma`: el pool confirma máscara `0xE0000000` y exclusiones
  **P2 y P4**, no solamente P2. Longitud calculada con wrap de 32 bits, sin
  rechazar counts negativos. La llamada a `0x8C04EB9A` se abstrae mediante
  `hal_sh4_dcache_invalidate_range`; el backend debe invalidar sin writeback.
  El stub registra argumentos y orden de la llamada, no modela caché ni copia
  bytes del cart. El helper de caché no se contabiliza como función levantada.
- `handle_seek`: el C recibe **`entry_sp` adicional**, estado guest r15 previo
  al prólogo (no un argumento r7 del original). Modela su frame de 16 bytes
  en SDRAM y conserva las relecturas de tabla. Con `whence` inválido usa el
  contenido previo de `entry_sp - 16`, replicando el bug sin variables C
  indeterminadas. El caller futuro debe mantener y proporcionar ese SP;
  usar el SP inicial del arranque no representa su frame real.
- `get_reader_context`: lectura única del global.

`kofxi_cart_io` corre sin ROM: cubre guards, los ocho segmentos de dirección,
orden y ancho MMIO, wrap/negativos del count, selección de banco sin máscara,
SEEK_END por resta, límites unsigned, overflow, errores y el bug con dos
contenidos previos de pila. La traza comprueba cardinalidad de lecturas de
seek y orden relativo caché → global → MMIO → espejo → DMA.

Validación: build C99 estricto y **4/4 tests KOF XI**, más **19/19 tests BIOS**
(comparaciones con trazas guardadas; no se ejecutó Flycast). Tabla de despacho
regenerada y comprobada, sin cambios: estas firmas no son `void(void)`.

### Análisis original

Las 4 hojas con hardware/estructura pendiente: `F12A`, `FBD4`, `EFE2`, `EDFC`.
Todas contrastadas ASM↔literales de pool (`read_memory` sobre las direcciones
de constante). **Cierra la duda abierta #1** del mapa (`0x8C03FBD4`).

### `0x8C03FBD4` → `cart_io_select_mpr_bank` — confianza A

`void cart_io_select_mpr_bank(uint16_t bank)`. ABI estándar SH (r4 → void).

**Resuelve la duda abierta #1 con certeza, y corrige el marco de la
pregunta.** No son "2 registros de 16 bits + una constante 0x7F" escritos de
forma genérica — son exactamente estos 4 stores, confirmados leyendo los 5
literales de pool (`read_memory` en `0x8c03fbfc`, `0x8c03fc00`, `0x8c03fc04`,
`0x8c03fc08`, `0x8c03fc0c`, no solo el decompilado):

```
AW_EPR_OFFSETL (0xA05F7000) = 0xFFFF   ; constante de pool, no el parámetro
AW_EPR_OFFSETH (0xA05F7004) = 0x7F     ; constante de pool
AW_PIO_DATA    (0xA05F7080) = bank     ; el parámetro real (r4)
g_dwCartIoMprBank (0x8C148140, RAM)  = bank   ; espejo por software
```

Grep en `~/Coding/flycast/core/hw/naomi/awcartridge.cpp` (comentario
original tomado de MAME/Cah4e3 + `WriteMem`) confirma la semántica: al
escribir `AW_EPR_OFFSETL` y luego `AW_EPR_OFFSETH`, `epr_offset` queda en
`(0x7F<<16) | 0xFFFF = 0x007FFFFF` — el valor **centinela documentado**:
*"Type 2 ROM BD have MPR_BANK register at AW_EPR_OFFSET 007fffff, which
selects 1 of 4 mask ROM banks"*. Con `epr_offset == 0x7fffff`, flycast
interpreta el siguiente write a `AW_PIO_DATA` como `mpr_bank = data & 3`
(`AWCartridge::WriteMem`, caso `AW_PIO_DATA_addr`). Es decir: la función real
es **"seleccionar banco de mask-ROM (0-3) para lecturas MPR_FILE bancadas"**,
con el número de banco como único parámetro efectivo; los otros dos writes
son la forma de "armar" el offset sentinela que activa el modo bank-select
en el hardware.

Los 3 registros usados (`AW_EPR_OFFSETL`, `AW_EPR_OFFSETH`, `AW_PIO_DATA`) ya
estaban en `hal_regs.h`. No hizo falta agregar ninguno. `g_dwCartIoMprBank`
(0x8C148140) es un global nuevo de este lote.

Sin callees, hoja. Callers: `cart_io_start_mpr_record_dma` (con `bank=0`,
reset defensivo antes de cada lectura MPR_RECORD), `FUN_8c03f218` (loader
MPR_FILE, con el banco real), `FUN_8c03e410` (init, `COMPUTED_CALL`).

### `0x8C03F12A` → `cart_io_start_mpr_record_dma` — confianza A

`int cart_io_start_mpr_record_dma(void *dest, uint16_t record_index, int record_count)`.
ABI estándar SH (r4/r5/r6 → r0).

**Hallazgo que amplía el mapa**: la función no solo "arma el índice de
record MPR" (como decía la columna `hw` del inventario) — arma y dispara una
transferencia **GD-DMA completa** hacia SDRAM. Algoritmo confirmado con los
literales de pool:

```
if (g_dwCartIoDmaActive || g_dwCartIoOpBusy) return -1;   // ocupado
if (record_count == 0) return 0;                           // no-op
if (dest & 0x1f) return -3;                                 // alineación de 32 bytes
if (dest no está en el rango P2 esperado)
    dcache_purge_range(dest, record_count << 6);   // FUN_8c04eb9a, usa `ocbi`
g_dwCartIoDmaActive = 1;
cart_io_select_mpr_bank(0);
AW_MPR_RECORD_INDEX (0xA05F700C) = record_index;
SB_GDSTAR (0xA05F7404) = dest & 0x1FFFFFE0;
SB_GDLEN  (0xA05F7408) = record_count << 6;   // 64 bytes por record
SB_GDDIR  (0xA05F740C) = 1;
SB_GDEN   (0xA05F7414) = 1;
SB_GDST   (0xA05F7418) = 1;                   // dispara la DMA
return 0;
```

Todos los registros `SB_GD*` y `AW_MPR_RECORD_INDEX` ya estaban en
`hal_regs.h` (los `SB_GD*` vienen de la investigación previa de `F364`/`F374`
del lote 1). **No se agregó ningún registro nuevo para esta función.**

`FUN_8c04eb9a` (llamada condicional cuando `dest` no cae en el rango P2
esperado) es una primitiva genérica de purga de caché del SH-4: usa la
instrucción `ocbi` en un loop sobre el rango `[dest, dest+len)`. Vive fuera
de `cart_io` (no se renombra aquí), pero se deja anotado en el plate comment
porque explica por qué existe ese chequeo de rango antes del DMA (si el
destino es una dirección P1 cacheada, hace falta purgar las líneas de caché
antes de que el GD-DMA escriba memoria física directamente).

Globals: confirma el uso de `g_dwCartIoDmaActive` (0x8C148150) y
`g_dwCartIoOpBusy` (0x8C148154) como candado de exclusión mutua — misma
semántica acquire/release que `F000`/`F04C` del lote 1, aplicada aquí
directamente en línea (no reusa esas dos funciones).

**Sobre `FBD4`**: la llama con `bank=0` justo después de tomar el lock y
antes de escribir `AW_MPR_RECORD_INDEX`. Hipótesis (B, no confirmada en
runtime): el área de records del filesystem MPR no está sujeta a banking
(solo lo estaría el área de datos de archivo, `MPR_FILE`), y este `bank=0`
es un reset defensivo de estado, no algo que el hardware requiera para
`MPR_RECORD` en sí.

Sin callees relevantes de `cart_io` salvo `cart_io_select_mpr_bank`.

### `0x8C03EFE2` → `cart_io_get_reader_context` — confianza A (cuerpo), M (semántica del valor)

`uint32_t cart_io_get_reader_context(void)`. ABI estándar SH (sin
parámetros, r0 = valor de 32 bits). Cuerpo real de **8 bytes**
(`Body: 8c03efe2-8c03efe9`) — el inventario del mapa traía ~30 como tamaño
aproximado, ya avisaba que eran aproximados salvo marca `*`.

Cuerpo: `return g_dwCartIoReaderContext;` (`0x8C148144`). Nada más.

**De qué tabla es entrada, y qué otras entradas tiene (lo pedido
explícitamente)**: no es un array contiguo de descriptores idénticos, sino
un conjunto de **slots de puntero a función independientes**, cada uno
embebido como literal de pool en el sitio de llamada que lo usa. Se siguieron
los 3 `DATA`/`COMPUTED_CALL`:

| slot (dirección del literal) | sitio de llamada (`jsr @rN`) | valor actual |
|---|---|---|
| `0x8c01ff88` | `0x8c01ff48` | `0x8C03EFE2` (esta función) |
| `0x8c01fff4` | `0x8c01ff8e` | `0x8C03EFE2` |
| `0x8c02013c` | `0x8c0200e2` | `0x8C03EFE2` |

Los 3 sitios de llamada viven dentro de una rutina de despacho **mucho más
grande y ajena a `cart_io`** (aprox. `0x8c01fecc`–`0x8c020bd0`), que itera
algo compatible con una tabla de **~14 "tipos de record"** con paso de
`0x40` (64 bytes — el mismo tamaño de `FS_RECORD` ya documentado en
`pk-lz-pal.md`). Esa rutina es dueña del global `0x8C134ADC` (visto con
`get_xrefs_to`: decenas de accesos desde `FUN_8c01fe6c`, `FUN_8c02059e`,
`FUN_8c02071a`, `FUN_8c020168`, `FUN_8c020334`, `FUN_8c0208b8`,
`FUN_8c020660` — ninguna de `cart_io`). Esto **coincide exactamente** con
los "14 `jsr @rN` sin resolver" de `FUN_8c03e410` (init de `cart_io`,
duda abierta #4 del mapa): `cart_io` se registra como una de esas ~14
entradas.

Dato duro (A): el slot inmediatamente anterior a `0x8c01ff88` —
`0x8c01ff84`, 4 bytes antes — contiene el puntero a `FUN_8c03e410` (ya
confirmado por el mapa: "computed desde 0x8C01FF2C + DATA 0x8C01FF84"). Es
decir, **init y reader son dos campos contiguos del mismo descriptor** de
esa tabla externa: `cart_io` se registra ahí con `[init=FUN_8c03e410,
reader=cart_io_get_reader_context, ...]`. No se analizó a fondo esa tabla
externa (pertenece a otro módulo, probablemente el mismo que mapea
`FUN_8c0fc0e8` del lote 1), pero queda anotado porque **desbloquea de golpe**
el sentido de los "14 jsr @rN" de `E410` para el lote 6: no son 14 llamadas
sueltas, son 14 registros de descriptor `[init, reader]` (u otro layout de
campos) en esta tabla compartida.

`g_dwCartIoReaderContext` (0x8C148144, nuevo global de este lote) lo escribe
únicamente `FUN_8c03e410` (dos sitios, `0x8c03e496` con la constante `0`, y
`0x8c03e590` copiando un valor desde `+0x10` de un descriptor externo — leído
vía otro puntero global en `0x8c03e5e8`, fuera del alcance de este lote). No
se pudo confirmar su semántica exacta (¿tamaño del recurso activo?, ¿puntero
a buffer?) — confianza **M**, queda para cuando se analice `E410` (lote 6).
También lo lee directamente `FUN_8c03f406` (loader EPR, fuera de este lote).

Sin callees, hoja.

### `0x8C03EDFC` → `cart_io_handle_seek` — confianza A

`int cart_io_handle_seek(int handle, int offset, int whence)`. ABI estándar
SH (r4/r5/r6 → r0). **234 bytes** (cuerpo `0x8C03EDFC-0x8C03EEE5`, confirmado
con `get_function_by_address`), hoja real (sin callees).

> **Corrección.** La tabla de inventario de arriba y esta línea decían **344**
> bytes, y se daban la razón mutuamente ("coincide con el tamaño del
> inventario") porque salían de la misma lectura. Lo que hay entre
> `0x8C03EEE6` y el final de esos 344 bytes es un bloque muerto sin saltos que
> lo alcancen más la función vecina que empieza después, no parte de esta
> función. Ambos números están corregidos.

Primitiva estilo `lseek(handle, offset, whence)` sobre una tabla de handles
de `cart_io`. Único caller: `FUN_8c0208b8` (ajena al módulo, `COMPUTED_CALL`
— la misma familia de funciones `0x8c0201xx-0x8c0209xx` que aparece también
en el hallazgo de `EFE2`).

**Hallazgo mayor de este lote**: `0x8C148148` — hasta ahora sin nombre — es
el **puntero base de la tabla de handles de todo el módulo `cart_io`**.
`get_xrefs_to` sobre `0x8c148148` da **un solo WRITE** (`FUN_8c03e410`,
`0x8c03e4ac`, el init) y **más de 30 READs** repartidos en casi todas las
funciones ya inventariadas del módulo: `E7A6`, `E8C0`, `E954`, `E984`,
`EA58`, `EC10`, `ED94`, `EDFC`, `EF54`, `F218`(vía `F3A6`), `F406`, `F664`,
`F92A`. Esto confirma que **todas** esas funciones (la mayoría todavía sin
analizar, lotes 3/4/5) indexan la misma tabla de handles — es la estructura
central del módulo.

Se creó el struct `CartIoHandle` (0x40 = 64 bytes, stride confirmado con
`shll2` ×3 sobre `handle-1` en el ASM) y se tipó `g_pCartIoHandleTable` como
`CartIoHandle *`. Campos confirmados en este lote (offsets desde el ASM de
`EDFC`):

| offset | campo | tipo | confianza | notas |
|---|---|---|---|---|
| `0x00` | `unk_0x00` | `uint32_t` | B | debe ser != 0, si no `return -8` |
| `0x04` | `unk_0x04` | `uint32_t` | B | debe ser != 0, si no `return -8` |
| `0x0c` | `last_error` | `int32_t` | A | se le escribe `-0xb` cuando el seek queda fuera de rango |
| `0x18` | `size` | `uint32_t` | A | límite superior del seek (`SEEK_END` resta de acá) |
| `0x1c` | `position` | `uint32_t` | A | posición actual (`SEEK_CUR` suma acá; se actualiza al final) |

El resto del struct (hasta `0x40`) queda sin mapear — pendiente para las
funciones de los lotes 3/4 que también leen `g_pCartIoHandleTable` (`E7A6`,
`EC10`, `ED94`, etc., candidatas naturales para completar el layout).

Algoritmo:

```
h = &g_pCartIoHandleTable[handle - 1];
if (h->unk_0x00 == 0) return -8;
if (h->unk_0x04 == 0) return -8;
switch (whence) {
  case 0: new_pos = offset; break;                 // SEEK_SET
  case 1: new_pos = h->position + offset; break;    // SEEK_CUR
  case 2: new_pos = h->size - offset; break;         // SEEK_END
  default: new_pos = <basura de pila>;               // ver bug
}
if (new_pos > h->size) { h->last_error = -0xb; return -0xb; }
h->position = new_pos;
return 0;
```

**`/* ORIGINAL BUG */` confirmado en ASM** (`0x8c03ee42`-`0x8c03ee4e`): si
`whence` no es 0/1/2, el código salta directo al chequeo final sin haber
escrito nunca el slot de pila que usa como `new_pos` — lee basura de pila.
No es un artefacto del decompilador: se ve en el listado crudo (las 3
comparaciones `cmp/eq` seguidas de `bt`, y el `bra` final del `default` sin
ningún `mov.l r?,@r15` antes). Queda para `c-lifter`: replicar el bug con el
comentario `/* ORIGINAL BUG: whence inválido lee basura de pila (offset+0
del frame nunca se inicializa en ese camino) */`, no "arreglarlo".

### Globals nuevos

| addr | nombre Ghidra (húngaro) | canónico | tipo | notas |
|---|---|---|---|---|
| `0x8C148140` | `g_dwCartIoMprBank` | `g_cart_io_mpr_bank` | `uint16_t` | Espejo por software del banco de mask-ROM (0-3). Escrito por `cart_io_select_mpr_bank`, leído por `FUN_8c03f218` (loader MPR_FILE, fuera de este lote). Confianza A. |
| `0x8C148144` | `g_dwCartIoReaderContext` | `g_cart_io_reader_context` | `uint32_t` | Valor de contexto que `FUN_8c03e410` copia desde un descriptor externo; expuesto de solo lectura por `cart_io_get_reader_context`. Semántica exacta sin confirmar. Confianza M. |
| `0x8C148148` | `g_pCartIoHandleTable` | `g_cart_io_handle_table` | `CartIoHandle *` | Puntero base de la tabla de handles de todo el módulo (stride 0x40). Un solo WRITE (init, `FUN_8c03e410`), decenas de READs en el resto del módulo. Confianza A. |

### Struct nuevo

`CartIoHandle` (0x40 = 64 bytes; solo 5 de los campos están mapeados, el
resto queda como relleno sin nombrar para los próximos lotes):

```
struct CartIoHandle {          // 0x40 bytes total, offsets sin listar = sin mapear
    uint32_t unk_0x00;         // +0x00, guarda: !=0 requerido
    uint32_t unk_0x04;         // +0x04, guarda: !=0 requerido
    // +0x08 sin mapear
    int32_t  last_error;       // +0x0c
    // +0x10..0x14 sin mapear
    uint32_t size;             // +0x18
    uint32_t position;         // +0x1c
    // +0x20..0x3c sin mapear
};
```

### Cambios aplicados en Ghidra

- Rename: `FUN_8c03fbd4`→`cart_io_select_mpr_bank`,
  `FUN_8c03f12a`→`cart_io_start_mpr_record_dma`,
  `FUN_8c03efe2`→`cart_io_get_reader_context`,
  `FUN_8c03edfc`→`cart_io_handle_seek`.
- Prototipos aplicados a las 4 (ver firmas arriba; Ghidra no resolvió los
  typedefs `uint16_t`/`uint32_t` dentro de `set_function_prototype` —se usó
  `ushort`/`uint` nativos de Ghidra en las firmas de función; los globals sí
  aceptaron `uint16_t`/`uint32_t` vía `set_global`).
- Plate comments con propósito/algoritmo/ABI/confianza/hallazgos en las 4.
- Struct `CartIoHandle` creado (0x40 bytes, 5 campos mapeados).
- Globals nuevos: `g_dwCartIoMprBank` (0x8C148140, `uint16_t`),
  `g_dwCartIoReaderContext` (0x8C148144, `uint32_t`),
  `g_pCartIoHandleTable` (0x8C148148, `CartIoHandle *`).
- `decomp/hal/hal_regs.h`: **sin cambios** — los 6 registros usados por este
  lote (`AW_EPR_OFFSETL/H`, `AW_PIO_DATA`, `AW_MPR_RECORD_INDEX`,
  `SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST`) ya estaban documentados. No se corrió
  la suite de la BIOS porque no hubo cambios en el header compartido.

### Hallazgos que corrigen el cuerpo del mapa

1. **Tamaño real de `0x8C03EFE2`**: 8 bytes (`Body: 8c03efe2-8c03efe9`), no
   ~30. El inventario ya avisaba que eran tamaños aproximados salvo `Body:`
   confirmado con `*`; este es un caso donde la aproximación se alejó mucho.
2. **Fila `hw` de `0x8C03F12A`** en la tabla de "Hardware" del cuerpo del mapa
   decía solo `AW_MPR_RECORD_INDEX`. Debería ampliarse a: `AW_MPR_RECORD_INDEX`
   + `SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST` (dispara un GD-DMA completo, no solo
   arma el índice).
3. **Duda abierta #1 cerrada**: ver sección de `0x8C03FBD4` arriba. La tabla
   de "Hardware" del cuerpo del mapa debería actualizar la fila de `FBD4` de
   "sin identificar: 2 regs de 16b + cte 0x7F" a
   "`AW_EPR_OFFSETL/H` (sentinela 0x7FFFFF) + `AW_PIO_DATA` (bank select)".
4. **`0x8C03E7A6` (duda abierta #2, código muerto o alcanzado por tabla)**:
   este lote da evidencia indirecta a favor de la segunda opción — el
   binario sí usa profusamente llamadas a través de slots de puntero a
   función embebidos como literales de pool (ver `EFE2` arriba), así que el
   patrón "alcanzable solo por una tabla que Ghidra no resolvió" es
   plausible y consistente con lo ya confirmado en otras partes del binario.
   Sigue sin confirmarse específicamente para `E7A6` (B).

### Hipótesis para confirmar en runtime (flycast)

1. `g_dwCartIoMprBank` (0x8C148140): watchpoint de escritura + inspección de
   `AW_PIO_DATA`/`epr_offset` en flycast para confirmar que el juego
   efectivamente usa los 4 bancos (no solo 0-1) durante una partida real con
   varios stages/personajes.
2. `cart_io_start_mpr_record_dma` (0x8C03F12A): breakpoint para capturar un
   `dest` que dispare la rama de `dcache_purge_range` (dirección fuera del
   rango P2 esperado) y confirmar que corresponde a un buffer en P1 cacheado.
3. `cart_io_handle_seek` (0x8C03EDFC): breakpoint con inspección de `r6`
   (whence) para ver si el juego alguna vez pasa un valor fuera de {0,1,2}
   (activaría el bug de basura de pila) — improbable pero confirmable.
4. `g_dwCartIoReaderContext` (0x8C148144): watchpoint de escritura durante
   boot para ver qué valor concreto copia `FUN_8c03e410` desde el descriptor
   externo (`+0x10` de la estructura en `0x8c03e5e8`) — ayudaría a resolver
   su semántica antes de llegar al lote 6.

## Sesión de runtime — boot instrumentado (flycast-gdb)

Boot **en frío** (sin savestate), `GDBWaitForConnection=yes` para poner los
breakpoints antes de que corra nada, y `XDG_DATA_HOME` a un temporal para no
pisar la SRAM guardada. Todo lo de abajo es observación directa sobre el
emulador, confianza **A** salvo donde se diga.

### Cierra la duda abierta #4: los 14 `jsr @rN` de `0x8C03E410`

El doc los daba por irresolubles estáticamente (el decompilador falla para
este Sleigh SH-4). Resueltos **los 14** con un breakpoint por sitio, quitando
cada uno al primer impacto y leyendo el registro destino:

| sitio | reg | destino | qué es | r4 en la llamada |
|---|---|---|---|---|
| `0x8C03E470` | r3 | `0x8C03FBD4` | `cart_io_select_mpr_bank` | `0` |
| `0x8C03E48E` | r3 | `0x8C0FC8A0` | **`libc_memset`** | `0x8C148160`, len `0x8C0` |
| `0x8C03E4C0` | r2 | `0x8C0FC8A0` | **`libc_memset`** | `0x8C166A80`, len `0x240` |
| `0x8C03E4D2` | r1 | `0x8C021DFE` | módulo `0x8C02xxxx` | `0` |
| `0x8C03E4DE` | r2 | `0x8C021DFE` | ídem | `0` |
| `0x8C03E4EA` | r3 | `0x8C021E08` | ídem | `0x23D` |
| `0x8C03E4F2` | r2 | `0x8C021E0E` | ídem | `2` |
| `0x8C03E576` | r2 | `0x8C0FC9B4` | **`libc_strncmp`** | `0x8C15EA80` vs `0x8C10BAFC`, n=`0x10` |
| `0x8C03E5A6` | r2 | `0x8C021DFE` | módulo `0x8C02xxxx` | `0` |
| `0x8C03E5B2` | r2 | `0x8C021DFE` | ídem | `0` |
| `0x8C03E5BE` | r3 | `0x8C021E08` | ídem | `0x252` |
| `0x8C03E5C6` | r2 | `0x8C021E0E` | ídem | `2` |
| `0x8C03E61C` | r3 | `0x8C0FC2CC` | **`libc_udiv`** | `100 / 2` |
| `0x8C03E62E` | r3 | `0x8C0390FC` | registro del reader | `(0x900, 0x8C03E69A, 0x50)` |

Cuatro de los catorce son funciones que **ya están levantadas y `verified`**
(`libc_memset`, `libc_strncmp`, `libc_udiv`). Es una validación cruzada útil:
el C que escribimos es literalmente lo que el arranque llama.

`pr` al entrar a `0x8C03E410` vale `0x8C01FF30`, lo que confirma que el caller
es `0x8C01FF2C`, como el mapa había inferido por xrefs.

### `cart_io` se registra por nombre: "G1ROM FILESYSTEM"

`0x8C10BAFC` contiene la magic ASCII de 16 bytes **`G1ROM FILESYSTEM`**, y
`0x8C03E576` hace `libc_strncmp(descriptor, "G1ROM FILESYSTEM", 0x10)`. O sea
la tabla de descriptores externa es un **registro de drivers de filesystem
indexado por nombre**, y `cart_io` es el driver del filesystem de la G1 ROM.
Eso da sentido al `0x8C03E62E`: `0x8C0390FC(0x900, 0x8C03E69A, 0x50)` registra
el dispatcher del módulo con id `0x900` y tamaño `0x50`.

`0x8C0390FC` es una función de servicio **compartida por todo el binario**
(~30 call sites desde `0x8C01A`, `0x8C023`, `0x8C03A`, `0x8C03E`, `0x8C042`,
`0x8C04F`, `0x8C02E`…). Candidata fuerte a "registrar subsistema". Vale la
pena atacarla pronto: desbloquea el patrón de registro de varios módulos a la
vez, no solo de `cart_io`.

### La tabla de handles: 9 entradas de 0x40

`g_cart_io_handle_table` (`0x8C148148`) vale **`0x8C166A80`** en runtime, que
es exactamente el destino del `memset(0x8C166A80, 0, 0x240)` de
`0x8C03E4C0`. Como `CartIoHandle` mide `0x40`, la tabla tiene
**`0x240 / 0x40` = 9 entradas**. El otro `memset` limpia `0x8C148160` con
longitud `0x8C0`: es otra estructura del módulo, justo detrás de los globals,
todavía sin mapear.

Valores de los globals al terminar el init:

| addr | global | valor |
|---|---|---|
| `0x8C148140` | `g_cart_io_mpr_bank` | `0` |
| `0x8C148144` | `g_cart_io_reader_context` | `0x424` |
| `0x8C148148` | `g_cart_io_handle_table` | `0x8C166A80` |
| `0x8C148150` | `g_cart_io_dma_active` | `0` |
| `0x8C148154` | `g_cart_io_op_busy` | `0` |

### El candado SÍ contiende, y su único cliente es `0x8C0FC0E8`

Hipótesis #2 del lote 1 respondida, con un matiz. Breakpoint en `0x8C03F000`
(el acquire), 300 impactos muestreados:

- **los 300 vienen de `pr = 0x8C0FC0FC`**, o sea de dentro de `FUN_8c0fc0e8`.
  Ningún otro caller. Esto **confirma en runtime** lo que el cruce de los dos
  mapeos había deducido estáticamente: `0x8C0FC0E8` pertenece al dominio de
  `cart_io`, no a `libc`.
- **los 300 con `g_cart_io_dma_active == 1`**, o sea el acquire falla y gira.
  No es un boot secuencial sin contención: es una **espera activa real**
  mientras hay un DMA del cart en vuelo.

Matiz metodológico: al ser un spin, el número de impactos no dice nada sobre
la proporción en ejecución normal — solo que la espera existe y que se
prolonga. Y el emulador corre en intérprete con debugger conectado, bastante
más lento que tiempo real, así que la ventana de wall-clock está distorsionada.

### Qué queda para otra sesión de runtime

1. `0x8C021DFE` / `0x8C021E08` / `0x8C021E0E` (módulo `0x8C02xxxx`): aparecen
   6 de las 14 veces. Sin identificar.
2. La estructura de `0x8C148160` (len `0x8C0`) que limpia el init.
3. El banco de mask-ROM realmente usado **en partida** (en boot es 0).
4. El camino EPR modo 1, que sigue sin verse disparar.

## Los `jsr @rN` de los tres loaders — 20/20 resueltos

### Corrección de método: NO hacía falta runtime

Este documento decía que estas llamadas "no se resuelven estáticamente (el
decompilador falla para este Sleigh SH-4)". **Es falso, y la confusión es
instructiva**: que el decompilador no muestre el destino no significa que el
análisis de Ghidra no lo tenga. `get_xrefs_from` **sobre la dirección del
`jsr`** devuelve el `COMPUTED_CALL` ya resuelto, con nombre de función y todo.

Se descubrió de rebote: al listar los xrefs *hacia* `timer_get_ticks`
aparecieron sitios dentro de `FUN_8c03f406` y `FUN_8c03f664`, que eran
justamente dos de los que se estaban cazando con breakpoints.

Los seis de `F92A` se habían resuelto antes en runtime. Se comprobaron después
contra los xrefs estáticos: **coinciden exactamente**. Así que el método
estático es correcto y, además, sale gratis — no requiere arrancar el
emulador ni que el camino llegue a ejecutarse.

Esto importa para lo que queda: hay funciones (como `F406`, el camino EPR)
que **nunca se ven disparar**, así que con breakpoints no se resolverían
jamás. Con xrefs sí.

Regla práctica: para una llamada indirecta, probar **siempre primero**
`get_xrefs_from` sobre el sitio del `jsr`. El runtime queda para lo que
depende de valores, no de destinos.

### Tabla

Los tres loaders tienen **la misma estructura**, lo cual es fuerte evidencia
de que son variantes del mismo algoritmo con distinto backend de transporte:

| | `F406` (EPR, modo 1) | `F664` (MPR_FILE, modo 2) | `F92A` (modo 4) |
|---|---|---|---|
| aritmética | `0x8C03F466` → trampolín `0x8C0FC990`<br>`0x8C03F46E` → **`libc_strlen`** | `0x8C03F758` → **`libc_udiv`**<br>`0x8C03F766` → **`libc_udiv`** | `0x8C03FA10` → **`libc_udiv`**<br>`0x8C03FA1E` → **`libc_udiv`** |
| tick inicial | `0x8C03F4C4` → `timer_get_ticks` | `0x8C03F7EE` → `timer_get_ticks` | `0x8C03FAAC` → `timer_get_ticks` |
| tick final | `0x8C03F51E` → `timer_get_ticks` | `0x8C03F85E` → `timer_get_ticks` | `0x8C03FB32` → `timer_get_ticks` |
| delta | `0x8C03F52C` → `timer_elapsed_ticks` | `0x8C03F86C` → `timer_elapsed_ticks` | `0x8C03FB40` → `timer_elapsed_ticks` |
| escala | `0x8C03F534` → `timer_scale_ticks` | `0x8C03F874` → `timer_scale_ticks` | `0x8C03FB48` → `timer_scale_ticks` |
| copia | `0x8C03F5DE` → **`libc_memmove`** | `0x8C03F8C0` → **`libc_memmove`** | — |

El **cuarteto de timer** (`get` → `get` → `elapsed` → `scale`) aparece
idéntico en los tres. **Ese es el "timeout" del DMA** que este mapa venía
describiendo desde el principio sin saber cómo estaba implementado. Ver
`timer.md`.

De los 20 destinos, **13 son funciones que ya están levantadas y `verified`**
en este repo (`libc_udiv` ×4, `libc_memmove` ×2, `libc_strlen`, y el trío de
timer que sale de ellas). El único sin identificar es el trampolín
`0x8C0FC990`, que el mapeo de `libc` ya tenía marcado con confianza B.
