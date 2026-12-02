# Mapa de decompilación de KOF XI

> Tablero y punto de entrada: `../README.md`.

> **Fuente de verdad para seguir y actualizar la investigación:**
> [plan maestro](../../plans/plan-maestro-decomp-port.md). Leerlo al retomar y
> actualizarlo con evidencia al cerrar lotes o cambiar prioridades. Las cifras
> de este mapa son históricas; el [resumen generado](function_manifest_summary.md)
> aporta las cifras actuales por función.

Estado al 2026-09-20: **30 funciones `verified`**, 4 `lifted` y 15 `analyzed`
— ver `progress.md`. Cubren `startup`, `libc`, `cart_io`, y tres módulos que
aparecieron siguiendo la cadena de interrupciones: `timer` (la base de tiempo
del juego), `registry` (el registro de handlers) y `gfx` (el driver de
gráficos). El resto del binario sigue mapeado pero sin levantar. Ghidra
reconoce 3589 funciones, y
casi todas conservan el nombre
`FUN_8c...`. Ese número es un subconteo: hay funciones alcanzables solo por
tablas de punteros que el análisis no detectó (ver § Portabilidad).

Confianza usada en este documento: **A** alta (bytes, asm, xrefs o runtime),
**M** media (estructura y callers coherentes), **B** baja (hipótesis de trabajo).

## Imagen cargada y direcciones

`decrypted/ax3201p01.fmem1.dec` mide 8 MiB. Sus primeros `0x100` bytes son la
cabecera `SYSTEM_X_APP`; el payload que ejecuta el SH-4 empieza en el offset de
archivo `0x100`.

| Campo de cabecera | Valor |
|---|---:|
| offset EPR de origen | `0x00000100` |
| destino | `0x8C010000` |
| longitud | `0x00122820` |
| entry | `0x8C010000` |

El rango cargado es `0x8C010000–0x8C13281F`. Las dos formas correctas de
importarlo son:

- archivo completo: base `0x8C00FF00`, de modo que `file+0x100` sea
  `0x8C010000`;
- payload extraído desde `file+0x100`: base `0x8C010000`.

Los exports actuales usan direcciones runtime `0x8C...`. La relación para el
archivo completo es `runtime = 0x8C00FF00 + offset_de_archivo`.

## Inventario disponible

- `disasm/ax3201p01_full.txt`: desensamblado lineal de toda la imagen.
- `decomp/_ghidra_export/kofxi/`: un par `.asm`/`.c` por función, desde
  `0x8C0102A0` hasta `0x8C108B48`. Es un artefacto local ignorado por git.
- `docs/architecture/executable/`: cabecera, boot y menús ya investigados.
- `docs/research/rom/pk-lz-pal.md`: cart/G1 DMA, recursos y PVR, con evidencia
  estática y runtime.

Funciones reconocidas por cada ventana de 64 KiB:

| Ventana | Funciones | Ventana | Funciones |
|---|---:|---|---:|
| `0x8C010000` | 389 | `0x8C090000` | 150 |
| `0x8C020000` | 377 | `0x8C0A0000` | 183 |
| `0x8C030000` | 436 | `0x8C0B0000` | 169 |
| `0x8C040000` | 291 | `0x8C0C0000` | 90 |
| `0x8C050000` | 322 | `0x8C0D0000` | 149 |
| `0x8C060000` | 75 | `0x8C0E0000` | 139 |
| `0x8C070000` | 154 | `0x8C0F0000` | 271 |
| `0x8C080000` | 169 | `0x8C100000` | 134 |

La cantidad de funciones es un resultado del análisis actual, no una medida de
cobertura: puede haber datos interpretados como código, y está **confirmado**
que faltan funciones alcanzables solo mediante tablas de punteros
(`0x8C010C74` y `0x8C010C8A` son dos ejemplos verificados; ya se sabe qué
son: **callbacks de fase de frame** de las fases 0 y 5, alcanzados por la
tabla de `gfx_frame_phase_dispatch` — ver `gfx.md`).

## Regiones y subsistemas ya sustentados

| Dirección/rango | Contenido | Conf. | Evidencia principal |
|---|---|---:|---|
| `0x8C010000–0x8C01049B` | entry, cache/SR, vectores, CRT, inicialización de secciones y arrays de init/fini | A | asm y pools de literales; `startup.md` |
| `0x8C010268` | entrada del CRT; termina llamando a `0x8C05AA44` | A | llamadas directas |
| `0x8C05AA44` | coordinador principal llamado por el CRT | A/M | caller directo y gran bucle de inicialización/ejecución |
| `0x8C01BAE0`, `0x8C0F91BC` | lectura/dispatch de input usados por menús | M | análisis previo de menús |
| `0x8C022638` | handler principal de Game Settings | M | flujo y strings del menú |
| `0x8C031F78`, `0x8C032510`, `0x8C0336A8` | init, render y cleanup del sistema de menús | M | callers desde menús |
| `0x8C04BCC0–0x8C04C648` | navegación, selección, Time Release y render de opciones | M | switch y tablas de páginas |
| `0x8C02071A`, `0x8C020A20` | drivers genéricos que desembocan en el dispatcher de I/O | A/M | cadena de xrefs |
| `0x8C03E410–0x8C03FBF9` | capa cart/G1: dispatch EPR/MPR y DMA con timeout. 26 funciones, mapeadas en `cart_io.md` | A | registros AW, xrefs y breakpoints runtime |
| `0x8C024208`, `0x8C0248E2` | postproceso de recursos; el segundo es parser TLV | A | magics y flujo revisado |
| `0x8C040640`, `0x8C046900–0x8C047500`, `0x8C053000` | preparación de texturas y commits a VRAM | A | registros PVR, estructuras y runtime |
| `0x8C0FBBD8`, `0x8C0FBC5E`, `0x8C105354` | acceso a flash/backup | A/M | análisis de saves de Atomiswave |
| `0x8C0FC8A0` | `libc_memset`, levantado | A | loop byte a byte, ABI r4/r5/r6 |
| `0x8C0FC4F4–0x8C0FC55C` | `libc_movmem_words`, levantado: helper de copia con ABI no estándar, escalera + tabla de saltos | A | escalera y tabla leídas byte a byte |
| `0x8C108B68–0x8C108CBB` | punteros de linker/CRT y datos de startup | A | literales consumidos por `0x8C0102A0–0x8C0103D8` |
| `0x8C1137D9–0x8C115D49` | strings de versión de 25 módulos `sx_*` | A | literales ASCII con versión/fecha |

Las firmas `sx_*` prueban que existen módulos de SRAM, coin, input,
interrupciones, sistema, crédito, menús, backup, output, reloj y tests. No
prueban por sí solas los límites de sus funciones; esos límites se obtendrán
siguiendo xrefs desde cada string y sus tablas.

## Orden de trabajo

1. ~~**`startup`**: crear en Ghidra las unidades de `0x8C010000`, `0x8C0100E4`,
   `0x8C0100F0`, `0x8C010200` y `0x8C010268`; verificar las seis funciones CRT
   ya detectadas hasta `0x8C0103D8`.~~ **Hecho**: las once funciones están
   creadas, nombradas y levantadas a C, con build y tests host. Ver
   `startup.md` y `progress.md`.
2. **`libc`**: identificar y levantar hojas en `0x8C0FC000–0x8C0FD000`.
   `libc_memset` (`0x8C0FC8A0`) y `libc_movmem_words` (`0x8C0FC4F4`) ya están
   hechos; sigue el resto de la ventana. Nota de mapeo: la ventana **no termina
   en `0x8C0FD000`** — hay funciones del mismo estilo en `0x8C0FD058`,
   `0x8C0FD07A` y `0x8C0FD088`; falta delimitar dónde acaba. Y dos bloques de
   dentro **no son libc**: `0x8C0FC0E8` son cinco inits perezosas de `cart_io`
   serializadas por un candado de ese módulo (acquire `0x8C03F000` / release
   `0x8C03F04C`, ver `cart_io.md` § Lote 1) y `0x8C0FCACE–0x8C0FCFBC` es un
   módulo propio de buffer/streaming con un único punto de entrada externo
   (`0x8C0FCFBC`).
   Al revés también pasa: **`0x8C03F05C` es `libc_strncasecmp`**, una hoja de
   `libc` que vive físicamente dentro del rango de `cart_io`, junto a su mayor
   consumidor. La cercanía de direcciones no implica módulo.
3. **`cart_io`**: `0x8C03E410–0x8C03FBF9` (frontera corregida), porque está bien
   delimitado y tiene evidencia runtime. Mapa completo con inventario, call
   graph, lotes y dudas abiertas: `cart_io.md`.
4. **`pvr_resource`**: commits a VRAM y parsers ya mapeados.
5. **`sx_core`**: interrupciones, sistema, input, coin, SRAM/backup y tests.
6. **`menus`**: sistema común, Game Settings y Time Release.
7. **juego**: secuencias, actores, animación, colisión, combate, UI y audio,
   trabajando de hojas hacia coordinadores.

Cada lote tendrá como máximo ocho funciones: análisis y tipos, C portable,
revisión contra asm, prueba significativa, export de anotaciones y commit.

### Bandas del binario (medidas el 2026-09-28)

El emparejamiento con la versión PS2 separa el código en tres bandas
(`../../research/2026-09-28-handoff-ps2.md` § 4):

| Banda | Contenido | Bytes |
|---|---|---:|
| `0x8C010000–0x8C05FFFF` | plataforma y middleware: CRI, `cart_io`, gfx/PVR, menús de operador, `sx_*` | 320 KiB |
| `0x8C060000–0x8C0DFFFF` | **lógica del juego**: directores, tareas, selección, HUD, combate | 512 KiB |
| `0x8C0E0000–fin` | runtime y `libc` | 162 KiB |

Los puntos 3–6 de arriba caen en la banda de plataforma y el 7 en la de
juego. El juego llama directo a 163 funciones de plataforma
(`ps2_pairs.json` → `boundary.api_surface`), y esa superficie decide si la
plataforma se decompila o se reemplaza. Clasificación: `api_surface.json` y
`../../research/2026-09-28-api-surface.md`. Toda la capa que usa el juego
está en `0x8C010000–0x8C023FFF`.

### Carril paralelo: lógica del juego con gemela PS2

Los puntos 3–5 son capa de plataforma, y ahí la versión PS2 no aporta
(el hardware es otro). En cambio, el punto 7 es código del juego, y la PS2
lo tiene compilado para MIPS (`../README.md` § Segunda fuente). Por eso, en
vez de dejarlo para el final, se abre **en paralelo** con la plataforma,
empezando por lo que ya tiene direcciones mapeadas
(`../../research/2026-09-23-handoff-decompilacion.md`):

1. **Piloto: la cadena de selección de personajes.** Cuatro pares
   consecutivos en `ps2_pairs.json`: CharaDirector (`0x8C0669EE` ↔
   `0x00130EE0`), `1P CTRL/FACE/Plate` (`0x8C066F5E` ↔ `0x00131480`,
   confianza A), LEADER SELECT (`0x8C0699BC` ↔ `0x00134850`) y
   OrderDirector (`0x8C06C91C` ↔ `0x00139440`). Está en el camino del plan
   del main loop, y el handoff ya tiene evidencia runtime de
   `0x8C0669EE`/`0x8C0699BC` para contrastar. (Al principio se propuso
   `dbgmenu_build_ui`, pero el menú de debug no existe en PS2.)
2. **Carga de UNI y dispatcher:** `0x8C0CD9C4` y la cadena de registro de
   roster `0x8C0C9FF8 → 0x8C079B32 → 0x8C0CA0C8`.
3. **Intérprete Sec4** (terminador `0xA05C`, despacho de `A0xx`) y
   **lector Sec10/hitboxes**. De paso cierra preguntas abiertas de
   `../../plans/plan-uni-secciones-abiertas.md` y dice si los 14 `A0xx` de
   los personajes solo-PS2 son opcodes reales
   (`../../plans/plan-port-ps2-uni.md` § 2.4).

Condiciones para entrar al carril: G7 hecho (ELF importado con soporte
R5900) y el par registrado en `ps2_pairs.json`. Una función sin gemela
sigue el orden normal.

## Portabilidad

Las decisiones de base para que el C corra en Windows, Linux, macOS, Switch y
PS4 están en `docs/plans/plan_port_multiplataforma.md`: forma de la API de
memoria y despacho de direcciones guest. Se decidieron con el módulo `startup`
levantado (13 funciones) justamente porque son caras de revertir.

Resumen: Switch y PS4 no permiten generación de código en runtime, así que el
despacho indirecto tiene que ser una tabla estática generada. El conjunto
invocable por dirección tiene una cota superior de ~4 283 entradas (~34–69 KiB),
así que el costo no es un factor.

## Límites actuales

- El MCP de Ghidra sí está disponible (se usó para crear los límites del
  `startup`), pero **no expone ninguna acción que borre datos definidos**:
  `clear_flow_and_repair` fuerza `clear_data=false`. Así que "esto está tipado
  como dato y debería ser código" siempre es tarea de GUI. Pasó con el
  `jsr @r2` de `0x8C010394` y `0x8C0103F8`, ya corregido; ver `startup.md`.
- El desensamblado lineal mezcla código y pools de literales. Una dirección solo
  se registra como función cuando el flujo o Ghidra la sustenta.
- Runtime con Flycast-GDB se reserva para calls indirectas o estados que el
  análisis estático no pueda resolver.
