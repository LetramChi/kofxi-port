# Superficie de API juego → plataforma (2026-09-28)

> Paso 1 del camino a la meta de `2026-09-28-handoff-ps2.md` § 6: clasificar
> las funciones de plataforma que la lógica del juego llama directamente,
> para decidir si el eje C se resuelve reimplementando esa API (HLE) o
> emulando el hardware.
>
> Datos: `docs/decomp/kofxi/api_surface.json`, generado por
> `scripts/kofxi/classify_api_surface.py` (~1 s; tests en
> `test_classify_api_surface.py`, validados por mutación: 7/7).

## Respuesta corta

**La evidencia favorece HLE, pero la decisión todavía no está cerrada.**

1. **El código del juego casi no toca hardware.** De las 1 950 funciones de
   la banda de juego, solo 30 cargan algo con forma de dirección de
   hardware. Leídos uno por uno, son casi todos patrones de bits
   (`0xFF0000FF`, `0xFFDFFFFF`, `0xA5A5F00F`, `0x10000000`). La única huella
   con pinta de real son direcciones de AICA RAM (`0xA0800080`,
   `0xA0880000`, `0xA0900000`) en ~11 funciones de `0x8C06Fxxx`.
   Probablemente son destinos de bancos de sonido que se pasan al driver.
2. **Toda la plataforma que el juego usa está en ~80 KiB contiguos,
   `0x8C010000–0x8C023FFF`,** y es de alto nivel: setters de estado,
   despachos por vtable, matemática y envoltorios de CRI. El juego no llama
   a los drivers de bajo nivel (`gfx_*` en `0x8C025F00+`/`0x8C040000+`,
   `cart_io`), sino a esta capa: ninguna función con nombre `gfx_*` ni de
   `cart_io` aparece entre las llamadas directas.
3. **Solo 3 de las 163 tienen gemela en PS2,** que es lo esperable si SNK
   reemplazó justamente esta capa al portar el juego.
4. Lo que falta para cerrar la decisión: un tercio de la superficie (55
   funciones, el 45 % de las llamadas) no tiene evidencia automática. Las 15
   más llamadas concentran 213 de esas 271 llamadas y ya están leídas abajo;
   hay que confirmarlas en Ghidra.

## Método

Para cada función fuera de la banda de juego llamada desde dentro (230:
163 de plataforma y 67 de runtime), el script combina estas señales, en
orden de fuerza:

| Señal | Qué mide | Confianza |
|---|---|---|
| `direct` | la función carga de su pool una dirección de hardware (rangos estrictos, sin máscaras) | fuerte |
| `name` | nombre de módulo en Ghidra, rango documentado (`cart_io`), función documentada (input) o cadenas de CRI | fuerte |
| `fpu` | ≥40 % de instrucciones FPU, o `ftrv`/`fipr` → `math` | fuerte |
| `transitive` | sus callees fuera del juego tocan hardware o tienen etiqueta fuerte (incluye saltos de cola por `jmp`) | media |
| `globals` | comparte globales de RAM con funciones ya etiquetadas (mayoría 2:1; globales con ≤24 usuarios) | media |
| `neighbor` | las funciones etiquetadas vecinas (±4 KiB) coinciden | débil |
| `critical_section` | enmascara interrupciones (`stc/ldc SR`); dice acoplamiento, no dominio | débil |

`math`, `debug` (puerto serie) y `libc` no se heredan: describen a la
función, no el dominio de quien la llama.

Correcciones que salieron de revisar muestras a mano (todas en el script):

- constantes físicas bajas (`0x00800000`), la base P2 exacta (`0xA0000000`)
  y las máscaras de bits altos (`0xFF000000`) daban falsos positivos;
- los pools de literales estaban dentro de los cuerpos de función: una
  palabra de datos con forma de `stc SR` convertía funciones en "system";
- la salida por el SCIF (depuración) contagiaba "system" a todo lo que
  imprime un error;
- `libc` heredaba "storage" por vecindad;
- el contexto global `0x8C13D7CC` (35 funciones: arranque, gfx y audio) se
  descartó a propósito como señal: con el tope de usuarios en 64 votaba
  "audio" hasta para una función que toca TA FIFO y VRAM.

## Resultado: 163 funciones de plataforma, 596 llamadas desde el juego

| Categoría | Funciones | Llamadas | Confianza (fuerte / media / débil) |
|---|---:|---:|---|
| sin evidencia | 55 | 271 | — |
| audio | 30 | 79 | 4 / 18 / 8 |
| system | 31 | 77 | 4 / 11 / 16 |
| storage | 12 | 52 | 0 / 12 / 0 |
| gfx | 15 | 50 | 1 / 13 / 1 |
| math (portable) | 16 | 46 | 16 / 0 / 0 |
| input | 4 | 21 | 1 / 3 / 0 |

24 funciones tienen secciones críticas, que en un port se traducen a un
mutex o se eliminan.

Mapa por región (todas en `0x8C010000–0x8C023FFF`, salvo 5 sueltas en
`0x8C05Bxxx–0x8C05Fxxx`):

| Región | Contenido dominante |
|---|---|
| `0x8C010xxx–0x8C013xxx` | gfx: contexto de objetos/texturas (tabla de entradas de 12 B en `*0x8C13D7CC + 0x28`) y **matemática 3D** (pila de matrices sobre GBR, `ftrv`, sin/cos con ángulo de 16 bits) |
| `0x8C014xxx–0x8C015xxx` | audio (interfaz del driver de sonido) y más matemática |
| `0x8C01Bxxx–0x8C01Dxxx` | mezcla de audio, input (`0x8C01BAE0`) y system, con muchas secciones críticas: drivers atendidos por interrupción |
| `0x8C01Exxx–0x8C01Fxxx` | CRI ADX (audio en streaming) |
| `0x8C020xxx` | archivos: búsqueda por nombre en un directorio de entradas de 0x38 B, apertura/cierre y lectura sobre `cart_io` |
| `0x8C021xxx–0x8C023xxx` | system: timer, servicios por vtable (`*0x8C021ACC`), secciones críticas y rellenos/copias de memoria |

Runtime (67 funciones, 294 llamadas): `libc` y los helpers de compilador (6
funciones, 89 llamadas), 25 de storage (lectura en segundo plano,
`BEHINDREAD_TASK`, y guardado) y 23 sin evidencia.

## Cola de revisión: las 15 sin evidencia más llamadas

Concentran 213 de las 271 llamadas sin clasificar. Lectura de las
decompilaciones exportadas (`decomp/_ghidra_export/kofxi/`), **sin
confirmar**:

| Función | Llamadas | Lectura | Categoría probable |
|---|---:|---|---|
| `0x8C010978` | 39 | tiene gemela PS2; escribe en su marco de pila con offsets calculados (varargs) | software portable |
| `0x8C01306A` | 31 | `(*0x8C13D7CC)->+0x28 = r4`: instala la tabla de objetos del contexto | gfx (misma tabla que `0x8C012730`, que toca TA/VRAM) |
| `0x8C021A08` | 21 | llama a `vtbl[1]` del objeto `*0x8C021ACC` | system (servicio por vtable) |
| `0x8C0129C0` | 20 | inicializa 3 campos de una estructura | utilidad (¿vector/rect?) |
| `0x8C02193A` | 19 | llama a `vtbl[0]` del mismo objeto | system |
| `0x8C01307C` | 17 | modifica los 6 bits bajos de `tabla[i].+8` | gfx (familia de `0x8C01306A`) |
| `0x8C022BE0` | 14 | bucle de relleno; tiene gemela PS2 | software portable (memset) |
| `0x8C01401C` | 11 | — | revisar |
| `0x8C010516` | 9 | `ctx+8 = (ctx+8 & máscara) \| p` sobre `*0x8C13D7CC` | contexto de sistema |
| `0x8C0129B4` | 9 | inicializa campos de una estructura | utilidad |
| `0x8C0131B8` | 8 | push de la pila de matrices (35 % FPU, bajo el umbral) | math |
| `0x8C022B34`, `0x8C022BC8` | 7 | copia/relleno | software portable |
| `0x8C01D66C`, `0x8C01D23C` | 8 | región de drivers con secciones críticas | revisar |

Si la lectura se confirma, casi todo lo "sin evidencia" es **software
portable** (utilidades, matemática, varargs) **o estado del contexto de
gfx/sistema**. Nada apunta a acceso directo al hardware.

## Qué implica para el eje C

- **HLE es viable en principio.** Las ~90 funciones de plataforma con
  dominio asignado (audio 30, system 31, storage 12, gfx 15, input 4), más
  las de la cola que resulten ser estado de contexto, forman una capa de
  ~80 KiB: un trabajo acotado. La matemática (16) y las utilidades que se
  confirmen se decompilan igual que el juego.
- **El punto delicado era gfx; ahora hay un productor de vértices identificado.**
  El juego llama a una API por handles y contexto (`*0x8C13D7CC`) y, por una
  ruta de callback, transforma registros de 28 bytes y los entrega a
  `0x8C0135F0`. Ese helper de plataforma añade una palabra de control por
  vértice y los copia al buffer activo. El recorrido de frame y la emisión
  final también están en plataforma: `0x8C0275E0` emite por store queue y
  `0x8C02894A` prepara nodos para ch2-DMA; Flycast confirmó la traducción
  `0xE1000000 → 0x10000000` durante una pelea. Esto favorece un HLE que
  implemente tanto recursos como lotes de vértices. Aún falta tipar los siete
  campos, conectar todas las listas y auditar los buffers DMA.
- **Audio va por CRI ADX y un driver con secciones críticas.** Es razonable
  reemplazarlo por un decodificador ADX y un mezclador; los datos (ADX) ya se
  extraen.
- **El input está incompleto en este análisis:** el driver de Maple se
  alcanza por una tabla de registros (`0x8C10ACA8`) y llamadas indirectas.
  Solo aparecen las funciones que la documentación ya identificó.

## Siguiente paso

1. **Confirmar la cola de revisión en Ghidra** (solo lectura; sirve el
   agente `re-mapper`), sobre todo la familia `0x8C13D7CC` y la vtable
   `0x8C021ACC`.
2. **Tipar los siete campos** del lote ya confirmado desde `0x8C0941BC` a
   `0x8C0135F0 → node.list[0][2]`. Después repetir el trazado para el caller
   `0x8C0932D8` y demás productores.
3. **Auditar los buffers DMA** restantes y determinar si hay rutas
   adicionales que escriban datos TA. El seguimiento está en
   `2026-09-28-gfx-question.md` y el plan en `docs/plans/plan-eje-c-graficos.md`.
