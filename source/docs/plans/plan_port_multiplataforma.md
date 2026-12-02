# Plan: portabilidad del recompilado de KOF XI

> Contratos técnicos de base. La fuente de verdad para estado, prioridades y
> aceptación por plataforma es el [plan maestro](plan-maestro-decomp-port.md).
> Seguirlo y actualizarlo al cerrar lotes o cambiar decisiones; los pasos y
> cifras históricos de este documento no son el backlog vigente.

> Tablero y punto de entrada: `../decomp/README.md`.

Objetivo: que el C que sale de `decomp/kofxi/` corra en **Windows, Linux,
macOS, Nintendo Switch y PlayStation 4** sin rehacer decisiones de base.

Este documento cubre solo las decisiones que son **caras de revertir**: la
forma de la API de memoria y el despacho de direcciones guest. El trabajo por
plataforma (renderer, audio, input) es otra cosa y va al final.

Confianza: **A** alta (medido sobre la imagen o el ASM), **M** media,
**B** baja (hipótesis).

Estado al 2026-09-19: **pasos 1 a 4 hechos y verificados**. Queda el paso 5
(el resto de `libc`).

## 0. Por qué ahora

El módulo `startup` ya está levantado y verificado (`docs/decomp/kofxi/`), y
dejó dos deudas que no son locales a ese módulo:

- `hal_mem.h` define los accesos a memoria del guest como funciones `extern`.
  Hoy lo usa un módulo; cuando lo usen cincuenta, cambiar la forma de esa API
  toca todos los archivos.
- Las tablas de init/fini quedaron con `TODO(indirect)`: falta resolver
  "dirección guest → algo invocable". Aparece en todo el juego.

Las dos se deciden mejor con 13 funciones levantadas que con 500.

## 1. Lo que se midió (confianza A)

Sobre `decrypted/ax3201p01.fmem1.dec`, cruzando
`docs/decomp/kofxi/ghidra_symbols.json` con un escaneo de la imagen:

| Medida | Valor |
|---|---:|
| `jsr @rN` en la imagen | 12 440 |
| `bsr` (llamada directa corta) | 4 985 |
| `jmp @rN` | 510 |
| `braf` / `bsrf` | 651 |
| Funciones que Ghidra reconoce | 3 582 |
| Funciones con su entry guardado como dato en algún sitio | 2 421 (67,6 %) |
| Funciones que aparecen en tablas de punteros (rachas ≥ 4) | 971 |
| Direcciones de código referenciadas que **no** son entry conocido | 1 637 |
| …de ésas, precedidas por `rts`/`rte` + delay slot (entry probable) | 701 |
| …el resto (salto interno, tabla de switch, o dato mal leído) | 936 |

Lecturas importantes de esos números:

- **`jsr @rN` superando a `bsr` 2,5:1 no significa que el juego sea todo
  despacho dinámico.** En SH-4 `bsr` solo alcanza ±4 KB, así que casi toda
  llamada directa a una función lejana se compila como
  `mov.l <literal>,rN` + `jsr @rN`. Esas son estáticamente resolubles y Ghidra
  ya las resolvió; por eso el call graph funciona.
- **Los 3 582 son un subconteo.** Verificado: `0x8C010C74` y `0x8C010C8A` son
  funciones completas (prólogo, `jsr @r14` a un puntero global, epílogo) que
  Ghidra no identificó, alcanzables solo por tabla. Escanear las tablas de
  punteros es un método concreto para descubrir las que faltan.
- **Cota superior del conjunto invocable por dirección: ~4 283 + 3 stubs.**
  Una tabla ordenada de ese tamaño son 34–69 KiB y una búsqueda binaria de 13
  comparaciones. El costo no es un argumento en esta decisión.

## 2. Restricciones por plataforma

| Plataforma | Arch | Endian | Codegen en runtime | Notas |
|---|---|---|---|---|
| Linux | x86-64 / aarch64 | LE | sí | referencia de desarrollo |
| Windows | x86-64 | LE | sí | |
| macOS | aarch64 / x86-64 | LE | sí (con entitlements) | |
| Nintendo Switch | aarch64 | LE | **no** | vía devkitPro/libnx |
| PlayStation 4 | x86-64 | LE | **no** | vía OpenOrbis |

Consecuencias:

- **Endianness no es un problema**: las cinco son little-endian, igual que el
  SH-4 de esta placa. Igual se mantiene la regla de las convenciones (helpers
  `rd_u32le` explícitos al leer blobs) y se agrega un `#error` si alguien
  compila en big-endian.
- **Alineación tampoco**: aarch64 tolera accesos no alineados en memoria
  normal, y de todos modos los accesos pasan por la capa de memoria.
- **Sin codegen en runtime en Switch ni PS4**: esto **elimina** trampolines y
  JIT como forma de resolver el despacho indirecto. No es una preferencia, es
  un requisito duro que decide el paso 2.
- Los SDKs oficiales de Switch y PS4 están bajo NDA. El camino realista es
  homebrew, que son toolchains de C estándar: el enfoque de C99 portable
  sirve, y confirman la restricción de no-JIT. Ningún header de SDK de consola
  debe entrar al árbol compartido; todo va detrás de la HAL.

## 3. Decisión 1 — `hal_mem` inline sobre un puntero base

**Problema.** Hoy:

```c
uint32_t hal_mem_read32(uint32_t addr);   /* extern */
```

Cada acceso a una global del juego es una llamada a función que no se puede
inlinear entre unidades de traducción.

**Decisión.** Pasar los seis accesores a `static inline` en el header, sobre un
puntero base a los 16 MiB de SDRAM:

```c
extern uint8_t *g_hal_mem_ram;            /* 16 MiB, lo instala la plataforma */

static inline uint32_t hal_mem_read32(uint32_t addr)
{
    uint32_t v;
    memcpy(&v, g_hal_mem_ram + (addr & 0x00FFFFFFu), sizeof v);
    return v;   /* host LE == guest LE; ver el #error de arriba */
}
```

Puntos del diseño:

- **La API pública no cambia**: sigue siendo `uint32_t addr` y nunca un
  puntero del host. La regla de `docs/decomp/PROMPT_kofxi.md` ("no reutilizar
  punteros host para direcciones guest de 32 bits") se mantiene: el puntero
  base es un detalle de la implementación, no algo que toque la lógica.
- `memcpy` en vez de un cast: evita romper strict aliasing y la alineación, y
  todos los compiladores lo colapsan a una sola instrucción de carga.
- La máscara `& 0x00FFFFFF` colapsa los alias P0/P1/P2/P3 al mismo
  almacenamiento, igual que el hardware, que es lo que ya hace la stub.
- En build de debug, una comprobación de rango; en release, solo la máscara.

**Por qué ahora y no después.** No es una optimización especulativa: no tengo
medido que la versión `extern` sea demasiado lenta (el original corre en un
SH-4 a 200 MHz, así que probablemente aguante incluso en Switch en portátil).
Es que **la forma de la API es lo caro**: cambiarla con un módulo escrito es
trivial y con cincuenta es un refactor masivo. Se hace ahora como seguro
barato.

### Resultado (hecho, confianza A)

Implementado en `decomp/hal/hal_mem.h` + `hal_mem.c`. Verificado en aarch64
con `-O2` que un acceso compila a la máscara más una carga indexada, sin
llamada ni `memcpy` residual:

```
probe_read:
    adrp  x1, g_hal_mem_ram
    and   x0, x0, #0xffffff
    ldr   x1, [x1]
    ldr   w0, [x0, x1]
    ret
```

Comprobado además que los alias P0/P1/P2 ven el mismo almacenamiento, y que
con `-DHAL_MEM_CHECKED` un acceso fuera de la SDRAM aborta con mensaje (probado
con `0xA05F8044`).

### Dos cosas que este cambio obligó a resolver

Valen para cualquier módulo que se instrumente de aquí en adelante:

1. **Los tests medían interponiendo en los accesores.** Las comprobaciones de
   volumen de escrituras y de orden de fases de `test_startup` funcionaban
   porque la stub implementaba `hal_mem_write32`. Al pasar a `inline` eso
   desaparece, así que el header ahora tiene un hook opt-in
   (`-DHAL_MEM_TRACE` → `hal_mem_trace_read` / `hal_mem_trace_write`) que se
   compila completamente fuera en release. Misma idea que la traza MMIO de la
   BIOS.
2. **El flag hay que aplicarlo a la unidad de traducción que hace el acceso,
   no al test.** Como los accesores son `static inline`, el hook se expande
   donde está el acceso. Si los tests enlazaran la biblioteca `kofxi` normal,
   las lecturas y escrituras de `startup.c` y `libc.c` no pasarían por el hook
   y las aserciones de volumen **pasarían midiendo cero**: un test verde y
   mudo, que es peor que un test rojo. Por eso el `CMakeLists.txt` compila los
   mismos fuentes dos veces: `kofxi` (release, sin instrumentar) y
   `kofxi_traced` (OBJECT, con `HAL_MEM_TRACE` y `HAL_MEM_CHECKED`), y los
   tests usan el segundo.

Regresión comprobada: las dos suites siguen verdes (19/19 bios, 1/1 kofxi) y
la batería de mutación sigue detectando **11/11**, así que el refactor no
debilitó la cobertura.

## 4. Decisión 2 — despachador estático generado

**Decisión.** Una tabla **generada**, ordenada por dirección guest, de
`{uint32_t addr, void (*fn)(void)}`, con búsqueda binaria. Sin JIT, sin
trampolines, sin código generado en runtime: C99 puro que compila en las cinco
plataformas.

El generador sale de `ghidra_symbols.json` más el escaneo de tablas de
punteros, así que **no se escribe ni se mantiene a mano**.

### El despachador tiene que cubrir más que funciones levantadas

Esto es lo que hace que la decisión no sea trivial, y está verificado
(confianza **A**):

`*0x8C1164C8 = 0x8C000000` en la imagen. Es el valor inicial de un puntero
global a función, y apunta al **stub de halt que `startup_install_vectors`
escribe en RAM baja**. `FUN_8c010cee` llama a través de él (`jsr @r2` en
`0x8C010D08`). Es el patrón "vector por defecto = colgarse".

Es decir: el juego guarda como puntero a función una dirección que **no es
ninguna función del binario**, sino código SH-4 que él mismo escribió en RAM.
Un despachador que solo mapee funciones lifted se rompe en el primer arranque.

Las tres direcciones de este módulo, con su equivalente en C:

| Dirección guest | Código SH-4 original | Función C del port |
|---|---|---|
| `0x8C000000` | `nop; nop; nop; sleep; bra .-6` | `stub_halt()` |
| `0x8C000010` | `nop; nop; rte; nop` | `stub_rte()` (no-op) |
| `0x8C000018` | `nop; nop; rts; nop` | `stub_rts()` (no-op) |

Y la rama del monitor de depuración de `startup_install_vectors` reescribe dos
de esos slots con hooks basados en `brk`. Está demostrada muerta en Atomiswave
retail (ver `docs/decomp/kofxi/startup.md`), así que el port **no** necesita
resolverlas; se deja anotado y el despachador falla ruidosamente si alguna vez
se pide una de ellas.

### Resultado (hecho, confianza A)

`decomp/kofxi/include/dispatch.h` + `src/dispatch.c`, con la tabla generada en
`src/dispatch_table.c` (commiteada; el test `kofxi_dispatch_table_al_dia`
falla si se desfasa de los headers).

Al conectarlo, el primer despacho indirecto del port **cayó justo en la
categoría que el escaneo había predicho**, lo que valida el análisis completo:
la única entrada de la tabla de init 1 es `0x8C05D0D0`, que Ghidra no reconoce.
Verificado que es una función real: empieza justo después de un `rts` + `nop` y
escribe punteros en `+0x8` de varios structs, o sea un instalador de vtables
(un constructor estático de C++).

Por eso el estado no es de tres valores sino de cuatro
(`KofxiDispatchStatus`), y la diferencia es la que ahorra tiempo:

| Estado | Qué significa | Qué hacer |
|---|---|---|
| `OK` | levantada | se llama |
| `KNOWN_UNLIFTED` | Ghidra la reconoce, falta levantarla | trabajo de port normal |
| `PROBABLE_UNMAPPED` | el escaneo la detectó, Ghidra no | crearla en Ghidra y levantar |
| `UNKNOWN` | nada conocido | puntero corrupto, o el análisis la perdió |

Tabla actual: 11 funciones `void(void)` + 3 stubs, 2 413 conocidas sin
levantar y 701 candidatas sin mapear. `libc_memset` y `libc_movmem_words`
quedan fuera por tener otra firma, como manda el tipado por tabla.

### Contrato del despachador

- `kofxi_call(uint32_t addr, args...)` resuelve y llama.
- Una dirección no registrada es un **error ruidoso** (abort en debug, log +
  halt en release), nunca un no-op silencioso. Un despacho fallido silencioso
  en un juego de pelea se manifiesta como un bug de gameplay imposible de
  rastrear.
- El problema de las firmas: las llamadas indirectas del SH-4 pasan argumentos
  en `r4..r7` sin que el sitio de llamada sepa la firma. Para la fase
  funcional, cada tabla de callbacks tiene una firma homogénea conocida por su
  uso (las de init/fini son `void(void)`), así que el despachador se tipa
  **por tabla**, no globalmente. Una tabla `void(*)(void)` y otra
  `void(*)(int)` son dos tablas distintas. Confianza **M**: vale para las
  tablas vistas hasta ahora; puede hacer falta revisarlo al llegar a los
  actores.

## 5. Decisión 3 — lo que NO pasa por el despachador

Importante para no sobredimensionar el problema. De los 1 637 destinos de
código que no son entry conocido, ~936 no parecen entradas de función: son
saltos internos y **tablas de switch**.

Esos **no** van al despachador. Se resuelven *dentro* de cada función
levantada, como un `switch` de C, que es lo que Ghidra ya produce al
decompilar. Un `braf`/`bsrf` con su tabla es control de flujo local, no
despacho dinámico.

La separación entonces es:

| Caso | Cómo se resuelve |
|---|---|
| `jsr @rN` con `rN` de un literal cercano | llamada directa en C (ya funciona) |
| `jsr @rN` con `rN` de una tabla o global | despachador tipado por tabla |
| `braf`/`bsrf` con tabla de saltos | `switch` dentro de la función |
| Llamada a un stub de RAM baja | entrada del despachador a mano (3 casos) |

## 6. No-problemas confirmados

Para no gastar esfuerzo donde no hace falta:

- **Endianness**: las cinco plataformas son LE. Solo hace falta el `#error`.
- **Alineación**: cubierta por la capa de memoria.
- **Tamaño de `long` / punteros**: las convenciones ya obligan a tipos de
  ancho fijo.
- **Layout de structs**: las convenciones ya obligan a `_Static_assert` de
  `sizeof`/`offsetof`.

## 7. Riesgos abiertos

- **Precisión de FPU** (confianza A en el problema, B en el impacto). El
  arranque fija `FPSCR = 0x00040000`, o sea `PR = 1`: doble precisión. Y el
  SH-4 tiene `fsca`/`fsrra`, que son *aproximaciones* con error propio. Si el
  juego las usa para física o posiciones de hitbox, reproducir el
  comportamiento exige implementarlas en software con el mismo error. Es un
  problema de **fidelidad**, idéntico en las cinco plataformas, no de
  portabilidad. Se marca `TODO(precision)` como ya manda la convención y se
  decide cuando aparezca el primer uso en el código de combate.
- **Funciones sin descubrir** (confianza A): ~701 entradas probables que
  Ghidra no tiene. El generador del despachador las necesita, así que el
  escaneo de tablas pasa a ser parte del pipeline, no un análisis puntual.
- **Código automodificable: buscado, hay un segundo caso y es tratable.**
  (Era confianza B "sin buscar"; ahora hay un hallazgo concreto.)

  `FUN_8c039780` (`0x8C039780–0x8C039955`) instala **trampolines de excepción
  en el área de `VBR`**. Copia cuatro plantillas de código a `VBR + offset`
  (en runtime `VBR = 0x8C00F400`, así que caen en la RAM baja bajo la imagen),
  hace `ocbp` cada 0x20 bytes sobre lo escrito y después escribe
  `CCR |= 0x0800`. Confianza **A**: la word `0x0800` (bit ICI, invalidar la
  I-cache) está en `0x8C0397EE` y `0xFF00001C` (CCR) en `0x8C0397F0`, leídos
  byte a byte. `ocbp` + `ICI` es el idiom exacto de "escribí bytes y ahora
  quiero que el fetch de instrucciones los vea": es instalación de código, no
  datos.

  Se ejecuta **una vez en el arranque**, no en el loop de juego: el caller es
  `FUN_8c021d10`, alcanzada desde `FUN_8c05a8fc`, vecina del coordinador
  principal (misma función que llama a `crt_run_init_arrays`).

  **Por qué no rompe el port**: las plantillas **no se generan, se copian**, y
  están en la imagen como código estático. Verificado (confianza A) que la de
  `0x8C0399E8` es un prólogo de handler normal: salva `PR`/`r0`/`r4`/`r5`,
  carga tres literales y hace `jsr @r0` al handler real. Así que no hay
  generación de código en runtime y la restricción de Switch/PS4 sigue
  satisfecha. El plan de acción es:

  1. levantar las cuatro plantillas como funciones C normales (son código de
     la imagen, se tratan como cualquier otra función);
  2. reemplazar la *instalación* por un registro de handlers en la HAL, en vez
     de copiar bytes a `VBR + offset`;
  3. en el port no hay excepciones del SH-4, así que las interrupciones
     (vsync, etc.) las tiene que originar la HAL de la plataforma.

  Pendiente (confianza M en el detalle): decodificar las otras plantillas
  (`0x8C0399EC`, `0x8C039A1C`, y las de `0x8C03998C`/`0x8C039B54`/`0x8C039CC4`
  /`0x8C039CCC` que aparecen en el pool) y averiguar qué vector concreto
  instala cada una. Los offsets de `VBR` esperables son `+0x100` (excepción
  general), `+0x400` (TLB miss) y `+0x600` (interrupción).

### El modelo de interrupciones, ya mapeado (confianza A)

Esto salió de cerrar la búsqueda y es lo que el port necesita para reemplazar
la copia de bytes por algo portable. El esquema tiene **dos mitades**:

1. **El trampolín fijo**, que `FUN_8c039780` instala en `VBR + offset` (lo de
   arriba).
2. **Una tabla de punteros a handler en `VBR + 0x200`** (= `0x8C00F600` con
   `VBR = 0x8C00F400`), que el trampolín lee y llama.

La plantilla de `0x8C039A9A` es el lector de esa tabla. Verificado
instrucción por instrucción:

```
stc  VBR,r14                ; r14 = VBR
mov.l @r4,r4                ; base de configuración
add  r3,r2                  ; r3 = código de interrupción
mov  #2,r0 ; shll8 r0       ; r0 = 0x200  <- offset de la tabla
shar r2 (x3)                ; índice = (base + código) >> 3
add  r2,r14
mov.l @(r0,r14),r14         ; handler = *(VBR + 0x200 + índice)
tst  r14,r14 ; bt salta     ; si es nulo, no llama
jsr  @r14                   ; llama al handler registrado
```

Y la otra mitad: **siete funciones registran y desregistran punteros en esa
tabla** — `FUN_8c021e5c`, `FUN_8c02ff24`, `FUN_8c030ed4` (guarda los 11
viejos antes de escribir 11 nuevos, o sea soporta restaurar),
`FUN_8c031050`, `FUN_8c0390fc`, `FUN_8c0394b4`, `FUN_8c0396a0`. Lo que
escriben son **punteros a código estático, no instrucciones**, y ninguna va
acompañada de `ocbp`/`ocbwb`, coherente con que escriben datos.

**Para el port esto se traduce limpio**: un sistema de interrupciones en la
HAL con una tabla de callbacks indexada por canal. Las siete funciones de
registro se levantan como C normal escribiendo en esa tabla, el trampolín
desaparece (no hay excepciones del SH-4 en el host), y la HAL de cada
plataforma origina los eventos (vsync, timers, audio).

### Cobertura de la búsqueda: qué quedó fuera

Dos barridos independientes, y conviene ser preciso sobre su alcance:

- **`icbi` no aparece ni una vez en toda la imagen** (confianza A, verificado
  con `grep` sobre el desensamblado lineal completo, donde un cero es fiable
  porque los pools solo podrían añadir falsos positivos). O sea: la
  visibilidad de código recién escrito **siempre** se resuelve con el bit
  global `CCR.ICI`, nunca invalidando líneas de I-cache. Eso hace que buscar
  escrituras a `CCR` con `ICI` sea un filtro casi completo, y solo aparecen
  las dos conocidas.
- **El hueco de cobertura quedó cerrado** con un segundo barrido, esta vez
  sobre los **bytes crudos** de toda la imagen:
  `scripts/kofxi/scan_code_write_markers.py`. Existe porque
  `search_instructions` de Ghidra solo ve instrucciones **definidas**, y hay
  código sin mapear (~701 candidatas más bloques sin límites de función). El
  escaneo de bytes ve todo el rango, definido o no.

  Se validó comprobando que encuentra los sitios ya conocidos, y **cada hit
  fuera de lo explicado se confirmó a mano desensamblando su contexto**:

  | Hit | Veredicto |
  |---|---|
  | `icbi` en `0x8C044244` | falso positivo: pool de una escalera `mov.w @(d,PC),r4` + `bra` |
  | `icbi` en `0x8C0B8082` | falso positivo: pool tras un `bra`, junto a un epílogo |
  | `ocbp` en `0x8C0AB830` | falso positivo: pool que salta el `bra` de `0x8C0AB824` |
  | `ocbi` en `0x8C055338` | falso positivo: pool que salta el `bra` de `0x8C05532E` |
  | `ocbi` en `0x8C0F15AA/AE` | falso positivo: región de datos definida |
  | `ocbwb` en `0x8C0406FA` | **real**: hoja `ocbwb @r4` + `rts` en la zona de texturas/VRAM. Coherencia de datos para el PVR, no código: es write-back solo, sin `CCR.ICI` cerca |
  | `ocbi` en `0x8C03C6EA/EE` | **real**: `ocbi` + `pref` GBR-relativo en `FUN_8c03c6a4`. Patrón de streaming (invalidar el bloque usado, prefetchear el siguiente) |

  Resultado: **ningún tercer caso de escritura de código**. Y en particular
  `icbi` **no existe como instrucción en toda la imagen**: sus dos apariciones
  son datos. Eso confirma que la visibilidad de código recién escrito siempre
  pasa por el bit global `CCR.ICI`, lo que hace del filtro de escrituras a
  `CCR` un método casi completo.

  El barrido quedó como test (`kofxi_sin_codigo_automodificable`): si algún
  día aparece un hit que no esté en las tablas del script, falla. Así que esto
  no se puede volver a romper en silencio.

Falsa pista aclarada: hay una familia de rutinas genéricas de mantenimiento
de caché por rango — `FUN_8c035dc2` (`ocbi`), `FUN_8c04edf6` (`ocbp`),
`FUN_8c04f046` (`ocbwb`), cada una con variantes desenrolladas por alias
P0/P1/P2. Sus callers son el decodificador de audio ADX (`FUN_8c03ea58`,
strings `"ADXF_Read"` y `"buf isn't 32byte aligned"`) y un hilo de I/O
(`FUN_8c058714`), y purgan **buffers de datos** de DMA. Nunca hay un
`jsr`/`jmp` al rango purgado ni una escritura de `CCR.ICI` cerca. No es
instalación de código.

- **Lo que la búsqueda NO descarta** (importante para no dar esto por
  cerrado). El barrido se hizo sobre **literales de pool fijos**, así que no
  ve destinos calculados en runtime. Y el propio hallazgo de `FUN_8c039780`
  demuestra que ese punto ciego es real: su destino es `VBR + offset`,
  calculado, y no apareció en el barrido de literales — se encontró por el
  atajo de buscar escrituras a CCR. Conclusión honesta: **no hay evidencia de
  que el juego se reescriba a sí mismo** (ninguna escritura al rango
  `0x8C010000–0x8C108B68`), pero eso está establecido con un método de
  cobertura parcial, no con un barrido exhaustivo de xrefs.

  Falsa pista ya descartada, para que nadie la reinvestigue: hay 10
  escrituras más a `CCR` en el binario (`0x8C035D98`, `0x8C04EA90` y gemelos)
  que hacen `CCR = (CCR & 0xFFFFFFF7) | 8`, o sea fuerzan sólo el bit **OCE**
  (caché de operandos), **no** ICI. Es el patrón de "salir de sección
  crítica", sin copia de código asociada.

- **Overlays de código desde el cartucho**: no se encontró evidencia
  (confianza M). La capa `cart_io` (`0x8C03E410–0x8C03FA40`) ya está
  investigada en `docs/research/rom/pk-lz-pal.md` y sus destinos de DMA son
  buffers de texturas y datos de escena. `FUN_8c04eb9a`, llamada desde
  `cart_io`, invalida caché de **operandos** (`ocbi`, no la de instrucciones)
  sobre el buffer recién llegado: coherente con leerlo como datos, no con
  ejecutarlo.

## 8. Orden de implementación

1. ~~**`hal_mem` a `static inline`** sobre puntero base, con `#error` de
   endianness y comprobación de rango en debug.~~ **Hecho**, ver § Decisión 1.
2. ~~**Escaneo de tablas de punteros** como script versionado.~~ **Hecho**:
   `scripts/kofxi/scan_call_targets.py` → `docs/decomp/kofxi/call_targets.json`.
3. ~~**Generador del despachador**.~~ **Hecho**:
   `scripts/kofxi/gen_dispatch.py` → `decomp/kofxi/src/dispatch_table.c`.
4. ~~**Cerrar el `TODO(indirect)`**.~~ **Hecho**: las cuatro funciones
   init/fini usan `kofxi_call_void`, y los tres stubs de RAM baja están
   implementados.
5. **`libc`**: el resto de `0x8C0FC000–0x8C0FD000` (paso 2 del orden de
   trabajo de `docs/decomp/kofxi/README.md`). ← siguiente

El trabajo por plataforma (PVR2 → renderer, AICA → audio, JVS → input) no
entra en este plan: son implementaciones de la HAL y se abordan cuando haya
suficiente lógica levantada para que arranque algo visible.
