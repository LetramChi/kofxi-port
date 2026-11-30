# libc — división y copia de bloques (0x8C0FC000–0x8C0FD000)

> Tablero y punto de entrada: `../README.md`. Ver también `startup.md` para el
> resto de las hojas de `libc` ya verificadas (`libc_memset`, `libc_rand`,
> `libc_srand`, `libc_strlen`, `libc_strncmp`, `libc_strncpy`,
> `libc_movmem_words`).

Lote analizado: 6 funciones hoja (sin llamadas salientes) más el global
compartido `0x8C38DC58`. Todas están en Ghidra con nombre, comentario de
cabecera y, cuando el ABI es estándar, firma tipada. Ninguna tiene C todavía
(`analyzed`, no `lifted`).

## Resumen

| addr | nombre | ABI | firma real | confianza |
|---|---|---|---|:-:|
| 0x8C0FC218 | `libc_sdiv` | no estándar | `int32_t (r0=divisor, r1=dividendo) -> r0=cociente` | A |
| 0x8C0FC2CC | `libc_udiv` | no estándar | `uint32_t (r0=divisor, r1=dividendo) -> r0=cociente` | A |
| 0x8C0FC374 | `libc_smod` | no estándar | `int32_t (r0=divisor, r1=dividendo) -> r0=resto; r1 **no es cociente utilizable**` | A |
| 0x8C0FC43C | `libc_umod` | no estándar | `uint32_t (r0=divisor, r1=dividendo) -> r0=resto; r1 **no es cociente utilizable**` | A |
| 0x8C0FC658 | `libc_movmem_bytes` | no estándar | `void (r0=len, r1=dst, r2=src)` | A |
| 0x8C0FC7E0 | `libc_memmove` | **estándar SH** | `void* (r4=dst, r5=src, r6=len) -> r0=dst` | A |
| 0x8C03F05C | `libc_strncasecmp` | **estándar SH** | `int (r4=s1, r5=s2, r6=n) -> r0` (solo 0 o -1) | A |

Las cuatro rutinas de división comparten el algoritmo bit-serial clásico de
SH-4 (`div0s`/`div0u` + 32× `div1`) y **todas** usan la misma convención de
entrada no estándar: **r0 = divisor, r1 = dividendo**, con el resultado en
r0. No hay `mov r4,rX` de copia al principio (a diferencia del `__sdivsi3` de
libgcc de referencia), así que el compilador coloca los operandos
directamente en r0/r1 antes del `jsr`, igual que con `libc_movmem_words`.

## `libc_sdiv` (0x8C0FC218) — división con signo, confianza A

Equivalente exacto al `__sdivsi3` de libgcc para SH (sin el prólogo
`mov r4,r1 / mov r5,r0`). Algoritmo:

```
div0s r2,r1          ; r2=0; extrae el signo del dividendo (r1) en T
subc r3,r3           ; r3 = -T (sign-extend del flag)
subc r2,r1           ; combina con r1
div0s r0,r3          ; extrae el signo relativo divisor/dividendo
32 × (rotcl r1; div1 r0,r3)
addc r2,r1           ; cierra el último bit de cociente
mov r1,r0             ; retorno
```

- **División por cero** (`tst r0,r0` al entrar, `bt` al bloque final): no
  ejecuta ningún `div1`; escribe `0x0000044E` en `*0x8C38DC58`
  (`g_dwLibcLastError` en Ghidra) y retorna `r0 = 0`. No hay trampa de CPU.
- **`INT_MIN / -1`**: sin caso especial en el código (no hay comparación
  contra `0x80000000` ni `-1`). Al ser un algoritmo puramente bit-serial
  sobre 32 bits, el resultado matemático `2^31` se trunca por wraparound de
  complemento a 2 a `0x80000000` (= `INT_MIN`), igual que en el resto de
  arquitecturas sin trampa de overflow en división entera. **No verificado
  en runtime** — sería la hipótesis más barata de confirmar con flycast si
  hiciera falta (breakpoint en `0x8C0FC218` con r0=-1, r1=0x80000000).
- **Resto**: no lo calcula ni lo devuelve; solo cociente.
- Callers: ~300 según el mapeo previo. No se revisó ninguno en detalle
  (rutina de división pura, sin ambigüedad de contrato).

## `libc_udiv` (0x8C0FC2CC) — división sin signo, confianza A

Igual estructura con `div0u` en vez de `div0s` (no hay signo que extraer) y
acumulando en `r2` en vez de `r3`. Sin el paso `addc` final: el cociente
completo sale de los 32 `rotcl r1`, y el último paso es `mov r1,r0`.

- **División por cero**: mismo patrón, mismo valor `0x0000044E` en
  `*0x8C38DC58`, retorna `r0 = 0`.
- **Resto**: no lo calcula.
- Callers: ~108 según el mapeo previo.

## `libc_smod` (0x8C0FC374) y `libc_umod` (0x8C0FC43C) — confianza A

> Confianza subida de M a A por la revisión de equivalencia; ver § Hipótesis
> abiertas, punto 1.

Estas dos comparten el mismo prólogo bit-serial que `libc_sdiv`/`libc_udiv`
respectivamente, pero **no** hacen el cierre de cociente estándar
(`addc r2,r1` / `mov r1,r0` final). En su lugar, después del 32º `div1`
aplican una corrección para extraer el **resto** correctamente:

- `libc_smod`: corrige el signo del resto para que coincida con el signo del
  dividendo (semántica C99 de `%` con división truncada hacia cero):
  `div0s r2,r3; movt r2; xor r4,r2; rotcr r2; bf ...; div0s r0,r3; shar r3;
  div1 r0,r3; add r4,r3`, y retorna `r3` en `r0`.
- `libc_umod`: corrige sumando el divisor si el T del último `div1` indica
  que la resta de prueba se pasó de rango (`bf 0x8c0fc4d4; add r3,r0`).

### El punto abierto: ¿qué es r1 al retornar?

El decompilador de Ghidra, siguiendo el flujo de datos real, reconstruye el
**cociente completo** en el registro alto de un retorno de 64 bits
(`CONCAT44`) para ambas funciones — es decir, matemáticamente el cociente
correcto SÍ queda en r1 al salir, como subproducto inevitable del algoritmo
bit-serial compartido (no se puede calcular el resto sin producir también
los bits de cociente).

Pero eso no prueba que algún caller lo use. Se revisaron los call sites
disponibles vía `get_xrefs_to`:

- `libc_smod`: `FUN_8c02144c` (0x8C021490, `r0=6` constante, `r1=índice de
  loop` → patrón `i % 6`) y `FUN_8c0cf628` (0x8C0CFAE6/0x8C0CFB12/0x8C0CFC3A).
  Los cuatro sitios revisados solo hacen `tst r0,r0` / `bf` después del
  `jsr`; ninguno toca r1.
- `libc_umod`: `FUN_8c0f97b4` (0x8C0F984A, `r0=0x14=20` constante,
  `r1=contador de frames` → patrón `contador % 20`). Mismo patrón: solo lee
  r0.

Con 5 call sites revisados de un total de ~168 (`libc_smod`) y ~78
(`libc_umod`) según el mapeo previo, **no se puede afirmar que r1 nunca se
use** — solo que en los casos vistos el resto (r0) es el valor con contrato
real y r1 es, en el peor caso, un artefacto sin consumidor. Por eso quedan en
confianza **M** y sin firma de 64 bits en Ghidra (se documentó en el
comentario de cabecera en vez de tipar un retorno de 2 palabras que
podría no ser real). Si `c-lifter` necesita decidir, la opción segura es
levantar solo el resto (`r0`) y añadir un comentario `TODO(quotient)` por si
aparece un caller que sí lea r1.

- **División/módulo por cero**: mismo patrón que las divisiones puras,
  mismo valor `0x0000044E` en `*0x8C38DC58`; en `r1` queda la dirección del
  global (basura, no un cociente válido) en ese camino.
- **`INT_MIN % -1`**: sin caso especial; el resultado matemático (resto 0)
  sale del wraparound normal de 32 bits.

## `libc_movmem_bytes` (0x8C0FC658) — confianza A

Hermano de `libc_movmem_words` (0x8C0FC4F4, ya `verified`) para longitudes
que no son múltiplo de 4. ABI no estándar: **r0 = len (bytes), r1 = dst,
r2 = src**. Sin retorno útil (r0 termina con el último byte leído, no con
`dst`). Copia hacia adelante, desenrollada ×4, con un chequeo de límite
(`cmp/hi r2,r4` donde `r4 = src+len`) **después de cada byte**, no solo cada
grupo de 4 — así puede cortar a mitad de un grupo cuando `len` no es
múltiplo de 4, justo lo que `libc_movmem_words` no puede hacer.

Callers: ~88 según el mapeo previo (no se identificó ninguno en detalle;
rutina de propósito general sin ambigüedad de contrato).

## `libc_memmove` (0x8C0FC7E0) — confianza A

**ABI estándar SH**: `r4 = dst, r5 = src, r6 = len`, retorna `r0 = dst`. Es
la única de las seis con la convención de llamada normal del compilador, así
que Ghidra la tipa sola sin necesitar comentario adicional para el ABI
(`undefined4* libc_memmove(undefined4* dst, undefined4* src, uint len)` —
el decompilado ya refleja el algoritmo completo, contrastado contra el ASM
byte a byte de 0x8C0FC7E0 a 0x8C0FC89D).

Comportamiento:

- `dst == src` o `len == 0` → retorna sin tocar memoria.
- Dirección de copia según `dst >= src` (unsigned, `cmp/hs`): si
  `dst >= src`, copia de atrás hacia adelante (predecremento) para no pisar
  `src` antes de leerlo cuando las regiones se solapan; si `dst < src`,
  copia de adelante hacia atrás (normal).
- En cada dirección, clasifica la alineación combinada de `dst | src | len`
  y elige uno de tres bucles: doble palabra (4 bytes, alineado), palabra
  (2 bytes) o byte — el patrón estándar de un `memmove` de libc de host.

Callers: ~98 según el mapeo previo.

## `libc_strncasecmp` (0x8C03F05C) — confianza A (algoritmo), M (módulo)

**Ojo con la dirección: no está en la ventana `0x8C0FC000–0x8C0FD000`.** Vive
dentro del rango físico de `cart_io` (`0x8C03E410–0x8C03FBF9`), pegada a su
mayor consumidor (`0x8C03F406`, el loader EPR). Se clasifica como `libc`
porque no toca ningún global ni ningún registro de hardware, y porque tiene
callers fuera de `cart_io` (`FUN_8c020168`, `FUN_8c02059e`). **La cercanía de
direcciones no implica módulo**; este binario mezcla.

`int libc_strncasecmp(char *s1, char *s2, unsigned int n)`, ABI estándar SH
(r4/r5/r6 → r0). Recorre hasta `n` bytes pasando a-z→A-Z (`add #-0x20` cuando
el byte cae en `['a','z']`) y compara. Si alguno de los dos bytes es `0`,
compara **sin** pasar a mayúsculas: ambos `0` → devuelve 0; distintos →
devuelve -1. Si agota `n` sin encontrar diferencia → devuelve 0.

**No es el `strcasecmp` de POSIX**: devuelve únicamente `0` o `-1`, nunca el
signo de la diferencia. Al levantarlo a C hay que replicar eso tal cual, no
"arreglarlo" — lo manda `CONVENTIONS.md`.

Analizada en el lote 1 de `cart_io`; el detalle completo está en
`cart_io.md` § Lote 1.

## El global `0x8C38DC58` — confirmado como status/error compartido

**Hipótesis del mapeo previo confirmada.** `0x8C38DC58` es un `uint32_t`
escrito por múltiples rutinas de runtime (división Y punto flotante) con
códigos de error pequeños, todos en el rango `0x044C`–`0x04B8`. Nombrado en
Ghidra `g_dwLibcLastError` (el linter de nombres del MCP exige un prefijo
Hungarian tras `g_`; en la documentación y en el C que escriba `c-lifter` el
nombre canónico según `CONVENTIONS.md` es **`g_libc_last_error`**).

Vive justo antes del guard de BSS `0x8C38DC60–0x8C38DC80` ya documentado en
`startup.md`.

Escritores confirmados (mismo patrón `mov.l`/`mov.w` inmediato +
`mov.l r2,@r1`):

| Función | Condición | Valor escrito |
|---|---|---|
| `libc_sdiv`, `libc_udiv`, `libc_smod`, `libc_umod` | división/módulo por cero | `0x0000044E` |
| `FUN_8c0fc6a0`, `FUN_8c0fc6f0`, `FUN_8c0fc740` (wrappers FPU, no analizados) | resultado clasificado como `Inf` (exponente `0x7F800000`, mantisa `0x007FFFFF` == 0) | `0x0000044D` |
| ídem | resultado clasificado como `NaN` (mantisa != 0) | `0x0000044C` |
| `FUN_8c107e26` (rutina FPU con `jsr` indirecto, no analizada) | `r0 == 1` tras la llamada indirecta | `0x000004B8` |
| ídem | `r0 == 2` | `0x0000044C` |

Se leyeron los cuatro bytes de cada pool de literales para confirmar que las
cuatro divisiones apuntan al **mismo** global con el **mismo** valor
(`58 dc 38 8c 4e 04 00 00` en los cuatro pools de 0x8C0FC2C4/0x8C0FC36C/
0x8C0FC434/0x8C0FC4EC), y que los wrappers FPU de 0x8C0FC6A0 comparten el
puntero (`58 dc 38 8c` en 0x8C0FC6EC).

**Sin confirmar**: no se encontró ninguna lectura del global en los primeros
20 resultados de `get_xrefs_to` (todos `WRITE`); podría haber una lectura
más allá de ese límite, o el valor solo se consulta desde el menú de debug
o un handler de excepción no mapeado todavía. También quedan sin analizar
`FUN_8c107fa4`, `FUN_8c10656c` y `FUN_8c1056d4` (8 sitios de escritura entre
las tres), que no se tocaron en este lote — su análisis podría revelar más
códigos de error o, si alguna los lee, resolver la duda de "solo escritura".

## Cambios aplicados en Ghidra

- Rename: `FUN_8c0fc218` → `libc_sdiv`, `FUN_8c0fc2cc` → `libc_udiv`,
  `FUN_8c0fc374` → `libc_smod`, `FUN_8c0fc43c` → `libc_umod`,
  `FUN_8c0fc658` → `libc_movmem_bytes`, `FUN_8c0fc7e0` → `libc_memmove`.
- Comentario de cabecera (plate comment) en las seis, con propósito,
  algoritmo, ABI exacto, semántica de división por cero / `INT_MIN`, y
  confianza.
- Global `0x8C38DC58`: tipado `uint`, renombrado a `g_dwLibcLastError` (ver
  nota de nombre canónico arriba) y comentario de cabecera con los cinco
  escritores confirmados.
- No se tocó `libc_memmove` más allá del comentario: su firma ya la infiere
  bien el decompilador con el ABI estándar, no hizo falta forzar tipos
  (`uint32_t` no existe como tipo en este proyecto Ghidra — no se importó
  `stdint`; se dejaron los tipos nativos `undefined4*`/`uint` que ya
  reflejan el comportamiento real).
- No se aplicó ningún `set_function_prototype` con storage manual en r0/r1
  para las cuatro divisiones (a diferencia de intentarlo con tipos
  artificiales): se siguió el precedente de `libc_movmem_words`, dejando la
  firma que infiere Ghidra y documentando el ABI real en el comentario, para
  no envenenar el decompilado con una firma que no es la que el compilador
  generó.

## Hipótesis abiertas / pendiente

1. **¿Se usa r1 (cociente) de `libc_smod`/`libc_umod`?** **Resuelto: no.**
   La revisión de equivalencia amplió el muestreo a 24 call sites y en
   ninguno se lee r1. Y encontró evidencia estructural más fuerte que el
   muestreo: `FUN_8c03a02c` (conversión de un contador a días/horas/minutos/
   segundos) llama a `libc_smod`/`libc_umod` y, cuando necesita el cociente,
   hace una **llamada separada** a la rutina de división hermana con los
   mismos operandos, en vez de leer r1. Mismo patrón en `FUN_8c021e0e`
   (punto fijo) y `FUN_8c0f6654` (promedio). O sea: el propio compilador
   nunca trató estas rutinas como si devolvieran 64 bits. Confianza de las
   dos funciones subida de M a A. El `TODO(quotient)` se mantiene en el C
   como red de seguridad, no como duda abierta.
2. **`INT_MIN / -1` y `INT_MIN % -1`**: cerrado por el lado del C y del ASM.
   El ASM no tiene caso especial (no hay ninguna comparación contra
   `0x80000000` ni `-1`), y una simulación bit-exacta del algoritmo
   `div0s`+32×`div1` confirma el wraparound contra 3 millones de pares. El C
   lo replica con aritmética en `uint32_t` y se comprobó con UBSan
   (`-fsanitize=undefined,signed-integer-overflow`) que no incurre en
   comportamiento indefinido. Lo que sigue sin verificarse es el **runtime**. Confirmable con un
   breakpoint en flycast si alguna vez importa (baja prioridad: no hay señal
   de que el juego dependa de ese caso límite).
3. **¿Quién lee `g_libc_last_error`?** No se encontró ningún lector en los
   primeros 20 xrefs. Pendiente de revisar el resto de xrefs o los tres
   escritores no analizados (`FUN_8c107fa4`, `FUN_8c10656c`,
   `FUN_8c1056d4`) para ver si alguno también lee el valor (patrón
   "consultar y limpiar" típico de un errno).
4. Los wrappers FPU (`FUN_8c0fc6a0`, `FUN_8c0fc6f0`, `FUN_8c0fc740`,
   `FUN_8c107e26`) no se analizaron a fondo en este lote — solo se leyeron
   lo suficiente para confirmar el global compartido. Quedan para un lote de
   `libm`/FPU.
