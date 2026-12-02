# R05 · Frente C: `0x8C03C6E4` y `0x8C022EE8` son la conmutación de contexto del kernel — 27-oct-2026

## Resultado

Se recuperaron por completo las dos rutinas calientes y se midió su frecuencia real
en el replay. Ambas son el camino de **conmutación de contexto y despacho de tareas
del kernel guest**:

- `0x8C03C6E4` guarda/restaura el contexto completo (registros, banco, FPU) y
  termina en `rte`; se ejecuta tras cada `0x8C03C6A4` (o `0x8C03C6D4`) mediante
  salto de cola.
- `0x8C022EE8` es el despachador de tareas: recorre 16 entradas de la tabla
  `0x8C13D48C`, llama a cada handler no nulo y acumula ORs.

Se midió **≈3 318 entradas/frame** de cada una (16,28 M en 4 906 frames), siempre
desde un único PC llamante dentro del scheduler (`0x8C023086` y `0x8C02326C`).
El muestreo de host reparte las muestras por cientos de offsets de x86 sin
concentración: es trabajo de línea recta, **no un bucle de espera**.

**Decisión: frente C cerrado con contrato documentado y sin sobrescribir
ejecución.** No existe contrato dirigido: un cuerpo en C tendría que reproducir
exactamente las escrituras ordenadas del contexto, la pila guest, las llamadas
indirectas, los **ciclos** y la semántica de `rte`/retorno no local, es decir, el
mismo trabajo; y la ruta redundante de RTE ya está optimizada por la corrección
`0023`. No se suprime ni sustituye nada. R05 sigue abierto.

## Receta e identidad

Conteo (solo conteos; no es una corrida de tiempos):

```powershell
$env:KOFXI_UNI_PROBE_DIR = "<probe>/uni-probe"   # sec1..19 + window.txt "0 5199"
$env:KOFXI_UNI_TRACE_CALLS = "8c03c6a4,8c022ee8"
python scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261027T040623.410322Z `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --max-frames 5200 --present-mode immediate --scale 1 --allow-binary-mismatch `
  --out artifacts/performance/r05-kernel-calltrace-20261027/run
```

- Ejecutable SHA-256: `8155dbefcdffd135149a4efc4c0ccdeddcb27323df5433c77117dad0e4569a2c`
  (con los diagnósticos 0054/0055, inertes).
- Sonda: `recomp/devices/uni_probe.cpp` (`KOFXI_UNI_TRACE_CALLS` engancha
  `call_guest_direct`/`call_guest_indirect`). No se añadió parche: la sonda ya
  existía. La traza cruda (~5,86 GB) se resumió y se retiró; queda el resumen
  `artifacts/performance/r05-kernel-calltrace-20261027/summary.json`.
- Recuperación estática desde el código emitido en
  `build/recomp-win-window/games/kofxi/gen/kofxi_part_01.cpp` y `kofxi_part_02.cpp`.
- Perfil de host de contexto: `artifacts/performance/r05-profile-20261027`
  (sesión de 632 frames, build `2b914ad8…`).

## Contrato recuperado

### `0x8C03C6E4` — restauración de contexto + `rte` (`0x8C03C6E4..0x8C03C880`)

Cuerpo (una sola pasada, sin ramas hacia atrás salvo el copiado acotado):

1. `mov.l @r15+,r0` → `mov.l r0,@(20,gbr)`: recupera el `r0` salvado y lo deja en
   el bloque de contexto en GBR.
2. `ocbi`/`pref` sobre `gbr+12` y `gbr+8` (pistas de caché; en host no-op /
   `sq_flush`): patrón de streaming, no espera.
3. `movca.l` sobre 8 palabras de 32 bytes: escrituras al área de store queue.
4. Guarda FPUL, FPSCR, PR, MACL, MACH, GBR, SPC, SSR, r15..r1 y r0_bank..r7_bank,
   y `fr0..fr15` **dos veces** (con FPSCR togglando `SZ`/`DN`) en el área de
   contexto `*(gbr+4)`; ciclo de 16 palabras.
5. Si `*(0x8C1351D0) != 0`: `jsr` indirecto con `r4=*(0x8C116C0C)`,
   `r5=*(0x8C03C910)` y escritura de vuelta `*(0x8C116C0C)=r4`.
6. `jsr 0x8C02239C`.
7. Recorre `movca`/copia de 16 palabras (`bt 0x8C03C7DA`, **única rama atrás**,
   acotada a 16 iteraciones) y **restaura** todos los registros (incluidos bancos
   y FPU) desde el contexto.
8. `rte` (`0x8C03C87C`).

Ciclos emitidos: 105/77 en los saltos/RTE, más los incrementos por bloque. Las
escrituras tienen orden observable y el desenlace es un retorno de excepción.

Se alcanza por salto de cola desde `0x8C03C6A4` (entrada de excepción: guarda SR,
fija SPC/SSR, guarda `r4`) y desde `0x8C03C6D4` (restaura SSR/SPC y salta aquí).

### `0x8C022EE8` — despachador de tareas (`0x8C022EE8..0x8C022F3E`)

1. `sts.l pr,@-r15`, reserva 12 bytes, acumulador `0` en `r15+0`, índice `0` en
   `r15+4`.
2. Bucle (`bf 0x8C022EF8`, **única rama atrás**, 16 vueltas): `ptr = 0x8C13D48C +
   idx*8`; si `*ptr != 0`, `jsr` indirecto al handler con el segundo word como
   argumento y `acc |= r0`.
3. Devuelve el acumulador en `r0` (`rts`).

### Semántica que impide un contrato dirigido

- **Ciclos**: los bloques suman ciclos concretos (p. ej. 105/77 en `rte`, 6 en
  `jsr`) y el plan prohíbe omitirlos (precedente A033).
- **Accesos ordenados**: el guardado/restauración escribe el bloque de contexto y
  el store queue en un orden observable.
- **Pila guest e indirectas**: `jsr`/`rts` usan la pila y PR guest; el despacho es
  una llamada indirecta a un handler que el guest puede cambiar.
- **`rte`/retorno no local**: el desenlace es un retorno de excepción con
  `spc`/`ssr`; ya lo cubre la corrección `0023` (reconoce el caso "restaura la
  misma llamada activa" sin abandonar la pila nativa). El 6,74 % que queda es el
  guardado/restauración real, no la ruta de excepción redundante.

## ¿Lógica o espera?

Lógica acotada, no espera:

- Un solo salto hacia atrás por rutina, con contador acotado a 16 iteraciones
  (copiado y tabla de 16 handlers); ningún sondeo de registro de hardware.
- El perfil de host reparte las muestras por cientos de offsets distintos sin
  instrucción caliente:

| Símbolo | Muestras | % | Offsets distintos | Máx. en un offset | Bytes del símbolo |
|---|---:|---:|---:|---:|---:|
| `fn_8c03c6e4__resume` | 402 | 6,74 | 295 | 13 | 14 704 |
| `fn_8c022ee8__resume` | 217 | 3,64 | 85 | 13 | 1 712 |

Un bucle de espera concentraría las muestras en una o dos direcciones; aquí se
reparten como trabajo de línea recta (guardado/restauración y recorrido de tabla).

## Callers y estructura del scheduler

- `0x8C03C6A4` se llama desde `fn_8c023040` (`0x8C023086`) con `r4 = *(0x8C135228
  + idx*4)`, tras `timer_get_ticks` y escribir la marca de tiempo: es el
  **switch/yield del kernel** hacia el contexto de una tarea.
- `0x8C022EE8` se llama desde `fn_8c023240` (`0x8C02326C`, slot 4): el
  **despachador por slot** que además marca/desmarca la tabla `0x8C13D264` y, para
  el estado 1, hace `jsr 0x8C03C6A4` con la pila del slot.
- El bucle de `fn_8c023240` tiene su backedge con `deliver_irq`, es decir, el
  scheduler comprueba IRQ en cada iteración.

## Frecuencia medida

La sonda engancha las llamadas directas/indirectas; `0x8C03C6E4` se cuenta en su
llamante `0x8C03C6A4` (cada entrada termina en el salto de cola a `0x8C03C6E4`;
también se entra por `0x8C03C6D4`).

| Destino | Llamadas | Frames con llamadas | Rango | Llamadas/frame | Llamantes |
|---|---:|---:|---|---:|---|
| `0x8C03C6A4` → `0x8C03C6E4` | 16 281 050 | 4 906 | 15–5198 | 3 318,6 | `0x8C023086` (todos) |
| `0x8C022EE8` | 16 271 238 | 4 906 | 15–5198 | 3 316,6 | `0x8C02326C` (todos) |

Una llamada al despachador por cada switch: ~3,32 mil conmutaciones por frame en
este tramo libre. Es la estructura del kernel guest, no actividad de host.

## Verificación de equivalencia

- La corrida con la sonda conserva `events.ndjson`, `console-flash-final.bin` y
  `replay-audio.wav` byte a byte frente al control sin sonda del frente B
  (`r05-texture-stats-off-20261027`):
  - `events.ndjson` `5bbbb58037edef138b55483fc511c46ae55aaf4cdf81638c898e28a591143676`,
  - `console-flash-final.bin` `4f3d39563cc3eb1ea515777251782dd880d1b0882e989d42303103c3db50e63a`,
  - `replay-audio.wav` `2f71a8df5a5a57ba14d4bc825cbcb80144735a87f0b4c32c054caacc00b15fa3`.
- `git diff --check`: limpio. No se añadió parche ni se tocó el submódulo.
- El conteo es de una corrida instrumentada; sirve para frecuencia, no para
  tiempos. No se presenta como equivalencia SH-4 independiente.

## Límites

- Un tramo libre de 5 200 frames (menú → combate temprano), no una sesión
  completa. La tasa de conmutaciones puede variar por escena.
- El conteo resuelve por PC llamante; no separa tareas concretas ni mide ciclos
  guest dedicados. El perfil de host no es tiempo exclusivo y resuelve por símbolo
  del enlazador.
- La sonda añade una rama por llamada guest; no altera el estado guest observado.

## Decisión y siguiente

Frente C **cerrado con contrato documentado y sin sobrescribir ejecución**: las dos
rutinas son el callejón de conmutación de contexto y despacho del kernel; no
procede un cuerpo en C. Se registra, no aceptado, que cualquier intento futuro en
esta línea debería empezar por reducir el *número* de conmutaciones preservando la
semántica, no por reescribir el guardado/restauración. Sigue el frente D
(`Arm7::step` y mixer/DSP): espera ocupada observable del guest o costo del host.
