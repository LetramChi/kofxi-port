# ¿Qué tan lejos estamos de la meta?

> Medición al 2026-09-20. Tablero de decompilación: `../decomp/README.md`.
> Plan que define la meta: `../plans/plan_port_multiplataforma.md`.

Documento consolidado: pone números duros sobre cuánto falta, y separa los
ejes que suelen confundirse. Todo lo de aquí está medido sobre la imagen, el
repo o Ghidra; donde hay estimación, se dice.

## La meta, tal como está escrita

> Que el C que sale de `decomp/kofxi/` corra en **Windows, Linux, macOS,
> Nintendo Switch y PlayStation 4**.

Es importante notar lo que esa frase **no** dice: no dice "decompilar el 100 %
del binario". Dice que el juego corra. Son cosas distintas, y la diferencia
resulta ser el factor más importante de todo este documento (ver § El eje sin
medir, ahora medido a medias).

## Tres ejes independientes

El error más fácil aquí es mirar solo el porcentaje de decompilación. La meta
depende de tres cosas que avanzan por separado, y **ninguna sustituye a otra**:

| Eje | Qué es | Estado |
|---|---|---|
| **A. Decompilación** | traducir el SH-4 a C portable | **0,62 %** por bytes (0,71 % sobre el código vivo) |
| **B. Capa de plataforma (HAL)** | que ese C tenga dónde ejecutarse | **3 de 4 interfaces** (falta `hal_rom`, que es de la BIOS) |
| **C. Subsistemas de hardware** | PVR2 (gráficos), AICA (audio), input | **0 %** |

Se puede tener el eje A al 100 % y seguir sin ver un píxel. Eso no es una
crítica al plan — el plan lo sabe y por eso existe la HAL — pero sí significa
que "porcentaje decompilado" es una métrica incompleta para "distancia a la
meta".

## Eje A: decompilación, con dos métricas que no coinciden

> **Corrección (misma fecha).** La primera versión de este documento daba
> 0,31 % de cobertura por bytes, sobre un total de 1247 KiB. Ese total estaba
> mal: se derivó de los `.asm` exportados midiendo de la primera a la última
> dirección de cada función, lo que **incluye los pools de literales** que van
> entre funciones. El tamaño real de los cuerpos, medido con
> `getBody()` en Ghidra, es **550 KiB**. Las cifras de abajo son las
> corregidas, y las proyecciones cambian a la mitad. Se deja constancia
> porque el número equivocado ya estaba publicado.

Medido con `scripts/ghidra/analyze_reachability.py` y con suma directa de
cuerpos de función:

| Medida | Valor |
|---|---:|
| Funciones que Ghidra reconoce | 3 583 |
| Bytes de cuerpos de función | 563 153 (550 KiB) |
| Bytes levantados y en el tracker | 3 464 (3,4 KiB) |
| **Cobertura por bytes** | **0,62 %** |
| **Cobertura por bytes, sobre el código vivo** (ver § el eje sin medir) | **0,71 %** |
| Cobertura por conteo de funciones | 1,06 % (38 de 3 583) |

**Las métricas siguen sin coincidir, y la razón sigue siendo la misma:** se han
atacado hojas. Las 38 funciones hechas promedian **91 bytes**; la función media
del binario son **157 bytes**. Es decir, hemos elegido sistemáticamente lo
pequeño — estrategia correcta, porque las hojas no arrastran dependencias y se
pueden verificar con rigor — pero implica que **lo que queda es más caro por
función que lo ya hecho**. La brecha es de ~1,7×, no de 3× como decía la
versión anterior.

### Ritmo

Esta sesión cerró ~3,5 KiB de código verificado. A ese ritmo:

- sobre todo el código reconocido: **~163 sesiones**
- sobre el código vivo (473 KiB): **~140 sesiones**

Sigue siendo optimista, porque las funciones grandes no son solo más largas:
tienen más ramas, más estado compartido y más dependencias que las hojas de
`libc`. El coordinador `0x8C05AA44`, el dispatcher de menús o la lógica de
combate no se verifican con la facilidad de `memmove`.

**Conclusión del eje A: es trabajo de años a este ritmo, pero el orden de
magnitud es "cientos de sesiones", no "miles".**

## Eje B: la capa de plataforma

| Interfaz | Declaraciones | Implementación real |
|---|---:|---|
| `hal_mem.h` | acceso a SDRAM del guest | ✅ `hal_mem.c` |
| `hal_mmio.h` | 6 | ✅ `host/hal_host.c` |
| `hal_sh4.h` | 9 | ✅ `host/hal_host.c` |
| `hal_rom.h` | 4 | ❌ ninguna |

Lo único que existe hoy además de `hal_mem` es `decomp/hal/stub/hal_stub.c`
(51 funciones), que es **para tests, no para ejecutar el juego**: registra
accesos y devuelve valores fijos.

**Hecho.** `decomp/hal/host/` implementa `hal_mmio` y `hal_sh4` con estado
real: TMU TCNT0 descontando, el ack de interrupciones de Holly (escribir un
bit lo limpia), las máscaras, y el IMASK del `SR` decidiendo la entrega. Todo
lo no modelado cae en una tabla dispersa que **cuenta accesos**, así que el
propio juego genera la lista de qué hardware falta, ordenada por frecuencia.

La capa SDL2 (`decomp/hal/sdl2/`) va encima y es fina a propósito: ventana,
reloj de pared que alimenta el TMU, y V-blank sintético. `host/` no depende de
SDL, así que su test corre headless — y para Switch y PS4, que no usan SDL2,
habrá que reescribir solo la capa de plataforma.

Queda `hal_rom`, que es de la BIOS (lectura de `bios0.ic23`) y no hace falta
para kofxi.

## Eje C: los subsistemas de hardware

Cero avance, y es deliberado: son el trabajo más grande de los tres y no tiene
sentido empezarlo antes.

- **PVR2** (GPU del Dreamcast/Atomiswave): listas de display, tiles,
  compresión de texturas. Un reimplementador realista aquí es o bien portar la
  lógica desde flycast, o bien traducir a un backend gráfico moderno.
  **Avance:** el driver de gráficos del juego ya está localizado — es el
  módulo de `0x8C042xxx`, identificado por sus 14 fuentes de interrupción
  (fin de render, fin de cada lista de display, desbordes del Tile
  Accelerator, vblank y hblank). Ver `../decomp/kofxi/registry.md`
  § `gfx_irq_handler`. Saber *dónde* está no es haberlo portado, pero deja de
  ser un eje sin ningún punto de entrada. La frontera HLE ya tiene evidencia
  de lotes de vértices de 28 bytes enviados a `0x8C0135F0`, además de recursos
  por handles (`../plans/plan-eje-c-graficos.md`), y el lector de
  assets ya está conectado desde `DEMO_BEHIND_READ` hasta las lecturas del
  backend por sectores de 0x800 B. Todavía falta identificar el procesamiento
  posterior y auditar todos los escritores DMA. Una ruta de pelea ya está
  correlacionada en runtime: `0x8C0941BC → 0x8C0135F0 → node.list[0][2]`
  (puntero `0xE0FBF000`, longitud `0x5080`) → submitter de ch2-DMA. Falta
  tipar los siete campos y cubrir los otros productores/listas. Además,
  `0x8C0932D8` tiene una rama alternativa por `0x8C0156EC`: activada
  temporalmente en Flycast, emitió cuatro registros mediante `pref` en
  `0xE0FC0520–0xE0FC05A0`, dentro de `node.list[0][2]` (`0xE0FBF000`, longitud
  `0x5300`) de esa ejecución. El selector global es `0x8C12B080`; el código lo
  conmuta al detectar el código lógico `0xC8` en el bit `0x100` del word de
  `0x8C1892B4`. La rutina de entrada construye ese bitset desde seis códigos
  por registro de puerto; falta mapear `0xC8` a una entrada física.
  El boot frío trazó además el alta de dos handles HUD: el juego escribe
  valores iniciales `12`/`14` en `entry+8`, y la plataforma los sustituye por
  punteros a records de recurso de 0x18 bytes (índices 13/15). La fórmula de
  ambos words está decodificada desde campos del objeto; `0x8C02486E` y
  `0x8C040EC0` conectan el bloque asignado con la región `0xA4000000+offset`.
  En otro arranque frío, GDB confirmó una copia real de `0x800` bytes desde
  `0x8CF82760` a `0xA42C07E0`; sus primeros 48 bytes coinciden exactamente con
  `rom_samples/graficos/0581_Fix.pvp` (`PVPL`). El payload está en
  `base+0x20C0` de una región temporal inicializada por `FUN_8c022b78`. Falta
  remontar el lookup que carga ese PVP y explicar un flag del descriptor.
  En otro arranque frío, el loader programó una ventana MPR de `0x800` bytes
  con `param_3=0x0C6DD000`, banco 1. Flycast convierte ese parámetro a
  `MPR_FILE_OFFSET=0x0636E800` y resuelve el DMA combinándolo con el offset del
  record inicial, `mpr_offset` y el banco. Para el record 3 del banco 1, su
  `FILE_ABS_OFFSET=0x11000` en MROM4 produce DMA físico `0x0E6EE000`,
  equivalente al offset secuencial `0x0A6EE000`: queda `0x11000` después del
  inicio de `0581_Fix.pvp` (`0x0A6DD000`). Esa ventana no es la lectura directa
  del inicio del PVP. El callsite usa contexto
  `0x8C148160` y buffer base `0x8CF82760`; al completar el callback, esa base
  y base+`0x800` no contenían PVPL, incluso al leer aliases cached, uncached y
  físico. Falta encontrar qué otra solicitud llena la región temporal con
  PVPL y seguirla hasta la transferencia gráfica; detalle en
  `../research/2026-09-28-gfx-question.md`.
- **AICA** (audio): DSP propio, ADPCM.
- **Alternativa medida el 2026-09-28:** la versión PS2 muestra que el juego
  toca la plataforma a través de ~163 funciones (§ La frontera
  juego/plataforma). Si son una API de alto nivel, el eje C se resuelve
  reimplementándolas en vez de emular PVR2/AICA.
- **Input / JVS**, flash de guardado, timers.

El repo ya tiene ventaja parcial: `docs/research/rom/pk-lz-pal.md` y el trabajo
de formatos/animaciones cubren buena parte de cómo el juego *usa* estos
subsistemas, aunque no los implementen.

## El eje sin medir, ahora medido

> **Segunda corrección del día.** La primera pasada de esta medición daba
> 27,9 % de código "sin ninguna referencia". Estaba mal, y el error era del
> script: `analyze_reachability.py` hacía el cierre de llamadas solo desde la
> raíz, y trataba las funciones address-taken como un conjunto aparte **sin
> propagar desde ellas**. Así, una función llamada con `bsr` desde otra que
> solo se alcanza por tabla salía clasificada como huérfana. Lo destapó
> revisar el conjunto a mano: `0x8C01229C` figuraba como huérfana y la llama
> `FUN_8c011e4c`, que es address-taken. Con el cierre correcto, el código sin
> referencias baja de **27,9 % a 14,0 %**.

La pregunta era: **¿cuántas funciones hacen falta de verdad?** Medido con
`scripts/ghidra/analyze_reachability.py` desde el entry real (`0x8C010000`):

| conjunto | funciones | bytes | % |
|---|---:|---:|---:|
| alcanzable por llamada directa | 1 247 | 178 KiB | 32,4 % |
| vivo solo vía puntero/tabla | 1 841 | 295 KiB | 53,6 % |
| **VIVO (unión)** | **3 088** | **473 KiB** | **86,0 %** |
| huérfano: ni llamado ni referenciado | 495 | 77 KiB | 14,0 % |

**El resultado va en dirección contraria a la esperanza inicial.** No hay un
28 % de código muerto que descontar: hay un **14 %**, y ni siquiera ése está
probado muerto. Dicho de otro modo, **el 86 % del código reconocido está
vivo** según el criterio más estricto que se puede aplicar estáticamente.

Nótese además que el grueso del código vivo — **53,6 %, más que el alcanzable
por llamada directa** — solo se alcanza por puntero o tabla. Eso confirma con
números la decisión de la tabla de despacho estática del plan de portabilidad:
sin ella, más de la mitad del juego es inalcanzable desde el C.

### Qué es el 14 % restante

Una revisión de una muestra de ese conjunto no encontró **ni un solo caso** con
evidencia positiva de ser debug, test o feature descartada. Lo que sí apareció:

- **islas call-conectadas**: bloques de 3 a 16 funciones contiguas que se
  llaman entre sí pero cuya *cabeza* no tiene referencia externa. Hay ~110
  bloques así. No parecen features apagadas sino módulos cuyo puente de
  entrada sigue sin resolverse.
- **contenido que no parece muerto**: una de las cabezas gestiona slots de
  librerías y lleva la cadena `syMng_too_many_libarary` (con el typo del
  original); otra, de 1464 bytes, sondea hasta 4 dispositivos por puntero a
  función — tiene pinta de probe de periférico JVS/Maple, no de stub.
- **16 de las huérfanas sí aparecen** como puntero de 4 bytes alineado en la
  imagen, según el escaneo ya existente de `scripts/kofxi/scan_call_targets.py`.
  Ésas son reclasificables hoy mismo.

Conclusión: **el 14 % no se puede descontar del trabajo pendiente**, al menos
no sin más evidencia. Lo más probable es que mezcle código realmente muerto
con módulos alcanzables por construcciones de dirección que ni Ghidra ni el
escaneo de punteros de 4 bytes alineados capturan (`mova`+`add`, tablas con
paso distinto de 4, o `jsr @rN` sin resolver por dataflow).

### Lo que sigue sin estar medido

La alcanzabilidad **estática** es una cota superior, no la medida definitiva:
una función viva puede no ejecutarse jamás en una partida. El menú de debug es
alcanzable y no hace falta para jugar; lo mismo las rutinas de test de
hardware y el loader EPR modo 1 (`0x8C03F406`), que lleva sesiones sin verse
disparar.

Para el número real hace falta **traza de ejecución**: registrar qué entradas
de función se ejecutan durante un arranque y una partida completa, e
intersectar con el inventario. El flycast parcheado de `tools/flycast/` ya
instrumenta los wrappers de memoria del intérprete, pero **no tiene traza de
PC**: añadirla requiere parchear y recompilar. Sigue siendo la medición
pendiente de mayor valor, y con los pads virtuales la partida se puede
scriptear.

### La frontera juego/plataforma, medida con la versión PS2 (2026-09-28)

El ejecutable PS2 (`../plans/plan-port-ps2-uni.md`) no cambia el tamaño del
eje A: lo que hay que decompilar sigue siendo el SH-4. Pero emparejando
funciones SH-4 ↔ MIPS (260 pares, validados; detalle en
`../research/2026-09-28-handoff-ps2.md`) **la frontera se mide, y es
espacial**:

| Banda | Bytes | Con gemela PS2 |
|---|---:|---:|
| plataforma y middleware `0x8C010000–0x8C05FFFF` | 320 KiB | 1,4 % |
| **lógica del juego `0x8C060000–0x8C0DFFFF`** | **512 KiB** | **19,5 %** |
| runtime y libc `0x8C0E0000–fin` | 162 KiB | 1,2 % |

(Bytes medidos sobre todo el rango de código, pools incluidos; es
aproximado.) El juego llama directo a **163 funciones de plataforma** y 67
de runtime. Es la línea de corte candidata para el eje C: si esas funciones
forman la API de dibujo, sonido e input, se reimplementan en C nativo en vez
de emular el hardware.

Así, "cuánto hay que decompilar para que el juego corra" se separa en dos
partes:

- **~512 KiB de lógica del juego**, que hay que decompilar sí o sí (con
  gemela PS2 para leer).
- **~320 KiB de plataforma**, que se decompila **o se reemplaza** según lo
  que diga el análisis de las 163 funciones. Si gana el reemplazo, el eje A
  efectivo baja cerca de un tercio y el eje C deja de ser un emulador.
- **Un ritmo posiblemente mejor en la lógica del juego**, donde el SH-4 es más
  caro de leer. Es una expectativa, no una medida: se comprobará con el
  piloto (la cadena de selección de personajes, empezando por
  CharaDirector `0x8C0669EE`) antes de cambiar las proyecciones de § Ritmo.

## Lo que sí está sólido

Conviene decirlo, porque los porcentajes de arriba no lo reflejan:

- **La BIOS está cerrada.** 15 funciones, boot completo, y validada contra una
  traza MMIO real de flycast: **1072/1072 transiciones idénticas**. Eso
  demuestra que el método (levantar a C + HAL + verificar contra hardware)
  **funciona de extremo a extremo**. No es teoría.
- **El rigor de verificación es alto.** Equivalencia instrucción por
  instrucción contra el ASM, cobertura por mutación en cada lote, y en las
  rutinas de división una simulación bit-exacta del algoritmo `div1` validada
  contra el test unitario del propio flycast y corrida sobre 3 millones de
  pares. Lo levantado es confiable.
- **Las decisiones caras de revertir ya están tomadas** (API de memoria,
  despacho de direcciones guest), y están tomadas con datos, no por intuición.
- **Las 38 funciones no son una muestra aleatoria.** Incluyen las 4 rutinas de
  división software (~650 call sites) y la base de tiempo del juego (~60 call
  sites en ~25 módulos). Por **frecuencia de uso**, la cobertura es mucho
  mayor que ese 0,62 %.

## Resumen honesto

| Pregunta | Respuesta |
|---|---|
| ¿Falta mucho? | Sí. Por bytes falta el 99,4 %, y el 86 % del código está **vivo**: hay poco que descontar. |
| ¿Es inviable? | No, pero el margen es menor de lo que parecía: **~140 sesiones** sobre el código vivo. |
| ¿El método funciona? | Sí, demostrado de extremo a extremo con la BIOS. |
| ¿Qué falta que no es decompilar? | La HAL real (3 de 4 interfaces) y los subsistemas de hardware. Ninguno depende del % decompilado. |
| ¿Qué hacer primero? | Remontar la búsqueda/carga de `0581_Fix.pvp` hasta su transferencia gráfica y explicar el flag del descriptor; en paralelo, obtener la traza de PCs de una partida para fijar el conjunto mínimo de ejecución. |
| ¿La PS2 ayuda? | Sí: separa juego (512 KiB) de plataforma (320 KiB) y da una segunda fuente para el juego. No reduce el SH-4 por decompilar, salvo que la plataforma se reemplace. |

## Siguientes pasos por orden de apalancamiento

1. ~~Medir el conjunto necesario.~~ **Hecho, con el límite de que es
   estático**: 86 % del código está vivo (`analyze_reachability.py`). Falta la
   traza de ejecución para saber qué se ejecuta *en una partida*, que requiere
   añadir registro de PC al flycast parcheado y recompilarlo.
2. **Backend SDL2 de `hal_mmio` / `hal_sh4`**. Independiente del eje A,
   desbloquea el eje C, y no necesita Ghidra ni flycast.
3. **Cerrar recursos y lotes gráficos:** la fórmula de los words de los
   records de handles y la ruta de transferencia hasta `0xA4000000+offset` ya
   están comprobadas estática y dinámicamente. Ya se identificó el payload
   inicial como `0581_Fix.pvp`; remontar su lookup/carga, tipar el flag del
   descriptor y cubrir productores/listas restantes por frecuencia de uso real.
4. ~~**Emparejar SH-4 ↔ MIPS y medir la frontera**~~: hecho, 260 pares y
   frontera por bandas (arriba).
5. ~~**Analizar la superficie de API**~~: hecho
   (`../research/2026-09-28-api-surface.md`). El juego casi no toca
   hardware y la plataforma que usa es una capa de alto nivel de ~80 KiB,
   así que HLE es viable. En gráficos, Flycast confirmó que la plataforma
   emite al TA desde `0x8C0275E0`; Ghidra mostró que `0x8C0932D8` transforma
   lotes de vértices de 28 bytes y los pasa a `0x8C0135F0` para añadir los
   encabezados. Flycast confirmó una llamada de `0x8C0941BC` durante la pelea;
   en la misma ejecución el cursor quedó dentro de `node.list[0][2]`, que el
   submitter consume por ch2-DMA. También se activó temporalmente la rama
   `0x8C0156EC` de `0x8C0932D8` y se confirmó que su salida por `pref` cae en
   la misma lista de nodo (`0xE0FC0520–0xE0FC05A0` dentro de
   `0xE0FBF000–0xE0FC4300`). El plan HLE está en
   `../plans/plan-eje-c-graficos.md`. Falta identificar la entrada normal que
   conmuta el flag, tipar los campos, cubrir los demás productores/listas y
   auditar escritores adicionales. Detalle en
   `../research/2026-09-28-gfx-question.md`.
6. **G7** (soporte R5900 en Ghidra) y el piloto de selección de personajes
   con la gemela al lado.
4. **Revisar la estrategia** cuando exista el número del paso 1. Si el
   conjunto mínimo resulta ser muy grande, vale la pena comparar honestamente
   la decompilación a mano contra una recompilación estática, que es lo que
   usan otros proyectos de port a esta escala.
