# Call hook en versus: la cadena de confirmación se comparte; el lado sigue sin aislarse

Fecha: 2026-10-17. Continúa `f4-ai-match-plan-2026-10-11.md` §2.2 y el
handoff del 15 de octubre. No es una celda de aceptación de F4.

## Qué se arregló antes de medir

`scripts/run_recomp_versus.py` filtraba las variables `KOFXI_*` y descartaba
`KOFXI_UNI_TRACE_CALLS`, aunque el enganche ya existía en `uni_probe.cpp` y el
runner de arcade sí lo preservaba. El resultado era un trace vacío sin aviso.
El runner ahora preserva `KOFXI_UNI_TRACE_CALLS`, `KOFXI_UNI_WATCH_WORDS` y
`KOFXI_UNI_READ_RANGE`; el arreglo se verificó con los traces de abajo (44 y 72
eventos `guest_call`, no cero).

## Diseño

Dos escenarios de versus con los mismos equipos, seed, flash y ventana
(60..479), cambiando solo qué lado es CPU:

| escenario | P1 | P2 | inputs |
|---|---|---|---|
| A [`recomp/scenarios/f4-ai-symmetric-p2cpu.toml`](../../../recomp/scenarios/f4-ai-symmetric-p2cpu.toml) | humano activo | CPU desde el frame 60 | P1: x/a, b, x/a, b |
| B [`recomp/scenarios/f4-ai-symmetric-p1cpu.toml`](../../../recomp/scenarios/f4-ai-symmetric-p1cpu.toml) | CPU desde el frame 60 | humano activo | P2: los mismos inputs |

Los TOML quedan versionados con seed, duración, frames de cada acción y
ventana de la sonda. Los inputs son los mismos en los dos casos, pero aplicados
al lado humano. El objetivo es comparar la cadena de llamadas, no separar
limpiamente “lado CPU” de “tipo de acción”: al invertir los papeles también
cambian los personajes (Ash contra Oswald) y las acciones que la IA elige.

## Resultado

Con `KOFXI_C_FUNCS=none` y el enganche en
`0x8C080E40,0x8C079176,0x8C06E3A8`, contando solo frames de pelea (≥5957):

| escenario | lado | `0x8C06E3A8` (caller `0x8C075B40`) | `0x8C079176` (caller `0x8C06E768`) | `0x8C080E40` |
|---|---|---:|---:|---|
| A | P1 humano | 11 | 11 | 0 |
| A | P2 CPU | 10 | 10 | **5** (4 desde `0x8C0802B6`, 1 desde `0x8C0780AC`) |
| B | P1 CPU | 6 | 6 | 0 |
| B | P2 humano | 9 | 9 | 0 |

Lo observado y lo que queda como hipótesis:

1. **Observado en esta ventana:** los dos lados entran a `0x8C06E3A8` por el
   **mismo** llamante `0x8C075B40`, y a `0x8C079176` por el **mismo**
   `0x8C06E768`. No se observó un camino distinto en esos cuerpos, pero esto no
   demuestra que no exista una rama CPU fuera de la ventana o en otros estados.
2. **Hipótesis, no hecho:** que `0x8C080E40` dependa de la acción/estado y no
   del lado. En A aparece solo en el CPU; en B, al invertir los papeles, no
   aparece en ninguno. Eso **refuta** “todo CPU llama siempre a
   `0x8C080E40`”, pero no separa acción de lado: al invertir también cambian los
   personajes, las posiciones y las acciones efectivamente elegidas. El conteo
   4/1 de la nota anterior sigue siendo compatible con una diferencia de acción
   **o** con una rama CPU no observada.
3. **Hipótesis, no hecho:** que la decisión esté aguas arriba, en qué candidato
   del selector devuelve acción y en quién alimenta sus banderas. Es
   consistente con §2.2.9 del plan, pero el hook no observa el retorno del
   selector ni las llamadas indirectas de su tabla.

## Trace del selector: qué candidato gana por lado

Con `KOFXI_UNI_ACTION_SELECTOR_TRACE=1` el probe registra
`action_selector_entry` y `action_candidate_result`. **El índice solo no
identifica el destino**: la tabla puede ser de 21, 8 o 6 entradas. Cada
resultado se empareja con su entry por **actor, orden de invocación y
stored_index**. Reglas: una sola entry pendiente por actor; el result debe
coincidir en actor, frame e índice; una segunda entry sin su result es error.
Un result sin entry solo se admite como inicial y se reporta; cualquier otro es
error. Cada traza deja además 1 entry sin result al final (ventana truncada),
también reportada. Agregando solo status distinto de `0xFFFF`:

| escenario | lado | tabla 21 (`0x8C12B3DC`) | tabla 6 (`0x8C12B450`) |
|---|---|---|---|
| A | P1 humano | **12 → 92, 95, 92, 94**; 19 → 0; 0 → 305 | 0 → 305; 4 → 0 |
| A | P2 CPU | 18 → 1, 0, 1, 0, 8; 4 → 204; 5 → 208; 16 → 11; 0 → 305 | 4 → 0 |
| B | P1 CPU | 4 → 189; 13 → 35; 18 → 4; 19 → 0, 5, 0 | — |
| B | P2 humano | **12 → 92, 95, 92, 95**; 19 → 0; 0 → 305 | 4 → 0 |
| C | P1 humano | **4 → 188**; 18 → 4; 19 → 5; 0 → 305, 304 | 4 → 0, 0 |
| C | P2 CPU | **12 → 94, 93, 93, 93**; 18 → 1/0/6...; 19 → 0, 5, 5 | — |

La distinción importa: **tabla21 índice 4 = `0x8C07CC98`**, pero **tabla6
índice 4 = `0x8C07794C`**. El resumen anterior mezclaba ambos y atribuía a
`0x8C07CC98` un `0` que en realidad venía de `0x8C07794C`. Los dos casos
medidos: f6258 P2 → tabla21[4] status 204 (`0x8C07CC98`); f6355 P2 →
tabla6[4] status 0 (`0x8C07794C`).

Entradas relevantes:

| tabla | tamaño | índice | destino |
|---|---|---:|---|
| `0x8C12B3DC` | 21 | 12 | `0x8C077D12` |
| `0x8C12B3DC` | 21 | 4 | `0x8C07CC98` |
| `0x8C12B3DC` | 21 | 18 | `0x8C078868` |
| `0x8C12B3DC` | 21 | 13 | `0x8C077DE4` |
| `0x8C12B3DC` | 21 | 5 | `0x8C09DF02` |
| `0x8C12B3DC` | 21 | 16 | `0x8C077FDC` |
| `0x8C12B3DC` | 21 | 19 | `0x8C07794C` |
| `0x8C12B450` | 6 | 4 | `0x8C07794C` |

En el código emitido, los dos candidatos de tabla21 comparten el guard inicial
(`actor+0x49C & 0x08000100` y `actor+0x494 & 1`) y difieren después:

- **tabla21[12]** (`0x8C077D12`): llama a `0x8C080034` (la familia de
  decodificación de input) y devuelve su status; si es `0xFFFF`, sigue con -1.
- **tabla21[4]** (`0x8C07CC98`): limpia `actor+648`, comprueba
  `actor+0x490 & 0x2000`, llama a `0x8C07CD44` y devuelve su resultado.

El control **C**
([`f4-ai-human-special.toml`](../../../recomp/scenarios/f4-ai-human-special.toml))
separa acción de lado: el humano ejecuta el cargado de Ash (down+left 60f,
right+a), que produce la **acción 188**, y gana por **tabla21[4]**. En la misma
corrida, el CPU ejecuta acciones normales 93/94 y gana por **tabla21[12]**,
igual que el humano cuando hace 92/95/94.

| acción observada | lado | candidato |
|---|---|---|
| 92, 94, 95 (normal) | humano (A/B) | tabla21[12] |
| 94 (normal) | CPU (C) | tabla21[12] |
| 188 (cargado de Ash) | humano (C) | tabla21[4] |
| 1/0/8, 35, 208, 11, 204/189 | CPU (A/B/C) | tabla21[18/13/5/16/4] |

Conclusión acotada: **el candidato sigue a la acción**. La misma acción 94 usa
tabla21[12] en los dos lados; el cargado 188 usa tabla21[4]. La tabla de 21
candidatos es compartida y la cadena de confirmación
(`fn_8c06e3a8`/`fn_8c079176`/`fn_8c080E40`) también. La diferencia humano/CPU
que queda es **qué acción se elige** (input frente a IA), no el mapeo
acción→candidato.

Esto no demuestra que no exista una rama de lado en otros estados: C cubre una
acción humana y acciones normales del CPU, en un solo par de equipos y 480
frames.

Evidencia: [`f4-ai-selector-symmetric-2026-10-17.json`](f4-ai-selector-symmetric-2026-10-17.json).

## Watch-word: quién escribe los bits que lee `0x8C080034`

Con `KOFXI_UNI_WATCH_WORDS` sobre `actor+0x48C` y `actor+0x490` de los dos
actores en el escenario A (480 frames, solo cambios):

| lado | campo | PC | función | old → new | veces |
|---|---|---|---:|---|---:|
| P1 humano | +0x490 | `0x8C06E6AA` | `fn_8c06e3a8` | 0 → 1 | 4 |
| P1 humano | +0x490 | `0x8C06E71A` | `fn_8c06e3a8` | 1 → 3 | 4 |
| P1 humano | +0x490 | `0x8C06F0C8` | `fn_8c06ef54` | 3 → 0 | 4 |
| P2 CPU | +0x48C | `0x8C06F2BA` | `fn_8c06f288` | 0 → `0x20000002` | 2 |
| P2 CPU | +0x48C | `0x8C06F190` | `fn_8c06f170` | `0x20000002` → 0 | 2 |
| P2 CPU | +0x48C | `0x8C06F64C` | `fn_8c06f61c` | 0 → `0x20` | 1 |
| P2 CPU | +0x48C | `0x8C06F818` | `fn_8c06f7f8` | `0x20` → 0 | 1 |
| P2 CPU | +0x48C | `0x8C06F828` | `fn_8c06f7f8` | 0 → `0x80` | 1 |
| P2 CPU | +0x490 | `0x8C06E6AA/71A` | `fn_8c06e3a8` | 0 → 1 → 3 | 1+1 |
| P2 CPU | +0x490 | `0x8C084924/952` | `fn_8c0848a2` | 0/0x2000 → `0x2000`/`0x3000` | 1+1 |
| P2 CPU | +0x490 | `0x8C0AF346` | `fn_8c0af238` | 3 → 0 | 1 |

Lectura acotada: el humano y el CPU comparten `fn_8c06e3a8` para `+0x490`, pero
el CPU escribe además `+0x48C`. El bit `+0x48C & 0x20`, escrito por
`0x8C06F64C` (`fn_8c06f61c`), es exactamente la rama de `0x8C080034` que llama
a `0x8C08026C` y desde ahí a `0x8C080E40`. Eso enlaza el estado del CPU con la
cadena de confirmación que ya se había medido.

`fn_8c06f170`/`fn_8c06f288` enmascaran `+0x48C` con `0x80800000`/`0xA0800002`,
limpian `+0x4FE`/`+0x500` y llaman a `0x8C0A3644`; son **setters de estado**,
no se atribuyen todavía como el productor de la decisión de IA. El watch solo
registra cambios: una reescritura con el mismo valor no aparece, así que la
tabla no enumera todos los escritores.

Los cuatro setters son entradas de una tabla de despacho en `0x8C12950C`.
El índice es un **byte** (`mov.b` + `shll2`), así que el dominio es 0..255. Se
inspeccionaron las 256 palabras: **144 apuntan a código**. No son 24: el trace
de estado observa índices **67 y 69**, y ambos son entradas válidas
(67 → `0x8C073704`, 69 → `0x8C0AF238`). El borde lógico exacto sigue pendiente;
24 era solo el primer muestreo.

El trace de índice de estado (`0x8C06E498`, 21 escrituras en A) da:

| lado | índices observados |
|---|---|
| P1 humano | 0 (×5), 67 (×4), 69 (×2) |
| P2 CPU | 0 (×3), 1 (×2), 7 (×1), 10 (×1), 67 (×2), 69 (×1) |

La selección `sp+42` se lee de `word(selection_base+240)`, con
`selection_base = read32(record+16)` y `record = 0x8C0A377A(actor+220)`. Es el
**action ID**. El mapeo acción → índice de estado observado en A:

| action ID | índice de estado |
|---:|---:|
| 0 | 0 |
| 1 | 1 |
| 8 | 7 |
| 11 | 10 |
| 92, 94, 95, 204, 208 | 67 |
| 305 | 69 |

El CPU ejecutó 1/8/11 y por eso usó 1/7/10; el humano ejecutó 92/94/95/305 y
usó 67/69. La diferencia de índice es la diferencia de acción, no una firma de
lado.

El trace de escrituras al action ID muestra que **los dos lados usan el mismo
productor**. En A hubo **58 filas antes de deduplicar**; 16 eran el mismo store
repetido por slots alias del mismo `selection_base`. Quedan **42 stores
únicos** (los aliases se conservan en el campo `aliases`):

| PC | Función | Efecto |
|---|---|---|
| `0x8C075B3A` | `uni_8c075a2c` | `0xFFFF → action ID` (`context+240`) |
| `0x8C06E540` | `fn_8c06e3a8` | action ID → `0xFFFF` |

Lo que cambia es el **valor** que devuelve el selector, no el escritor. La
cadena `action ID → state index → handler` es compartida; la diferencia
humano/CPU queda en la selección de la acción, que ya se midió por candidato.

El trace de los subcuerpos de `0x8C080034` (hook, **toda la corrida**) confirma
la separación por estado:

| Lado | Llamadas | `0x8C080764` (fallback) | `0x8C080120` (`+0x490 & 0x2000`) | `0x8C08026C` (`+0x48C & 0x20`) |
|---|---:|---:|---:|---:|
| P1 humano | 462 | **462** | 0 | 0 |
| P2 CPU | 473 | 433 | **36** | **4** |

El humano normal usa solo el fallback; el CPU añade las ramas de sus banderas
de estado. No es un escritor distinto: es el mismo `0x8C080034` tomando ramas
según la acción.

El fallback `0x8C080764` no es un stub: llama a `0x8C07A3E2`, `0x8C07F67E`,
`0x8C07FEDA` y al matcher `0x8C07F724` (`r4=actor`, `r7=0`) por **tres rutas**:

| PC | Condición | r5 | r6 |
|---|---|---|---|
| `0x8C080798` | `tst #1` (bit 0) de `sp+6` | `0x8C12A470[index]` | `0x8C12A4AC[index]` |
| `0x8C0807E4` | `tst #2` (bit 1) de `sp+6` | `0x8C129888` | 5 |
| `0x8C0807F8` | resto | `0x8C129798` | 10 |

No siempre usa A4AC/A470, y en la ruta del bit 1 el orden es r5=A470,
r6=A4AC.

Dentro del matcher, `0x8C07F870..888` lee `byte[record+18]`; si no es cero,
llama `fn_8c07e3ec(slot, valor, 0)`. Ese es el dispatcher que aplica el corte
35: `<35` → `fn_8c07e01e`; `>=35` → `fn_8c07e470(slot, valor-35)`, que
consulta la lista `0451_cmndlist.cib`.

El registro mide **24 bytes**: `sp+28 = r5` al entrar (`0x8C07F7C4`), se lee
`byte[+18]` y se avanza `+24` (`0x8C07F890`). Las tablas que llegan en `r5`
son `0x8C129798` (fallback), `0x8C129888` (ruta bit 1) y los arrays
`0x8C12A470`/`0x8C12A4AC` (ruta bit 0). El valor de comando sale de esas
tablas de personaje, no de la lista de comandos.

La selección está en `fn_8c080688`: obtiene `valor` con
`fn_8c07feda(fn_8c07f67e(slot))`. `fn_8c07feda` devuelve **1** si el bit 3
está puesto, **2** si el bit 2, y **0** si no; por tanto
`(valor & 9) == 9` **no ocurre** en esta ruta y los arrays
`0x8C12A470`/`0x8C12A4AC` no se usan aquí. Las tablas efectivas son
`0x8C129888` (count 5) para `valor=2` y `0x8C129798` (count 10) para 0/1.

`r6` **no es una máscara**: es el número de registros de 24 bytes que recorre
`fn_8c07f724`. El bucle exterior usa `sp+36` y lo compara con `sp+52 = r6`
(`0x8C07FE30..3C`); por eso `r6=10`/`5` son conteos de tabla.

Las tablas `0x8C129798` (ROM `0x119898`) y `0x8C129888` (ROM `0x119988`) son
patrones de dirección: sus primeros 10/5 registros tienen `byte+18=0` y
`word3` 1/2/4/8/16 con flags `0x400/0x800`. No despachan comandos; los valores
`>=35` salen de otros registros/tablas.

`fn_8c080e08` usa `0x8C12A308` (ROM `0x11A408`, count 2): sus registros son
`[cmd35, cmd36]`, es decir índices **0/1**. Esa es la fuente de las dos
llamadas por frame al dispatcher.

`fn_8c07e3a6` es el **handler #3** de `0x8C12A440` (ROM `0x11A540`);
`fn_8c07dd38` recorre esa tabla de punteros y llama al primer handler que
devuelve distinto de cero. Sus comandos `54` y `39/40/47/58/131/150` explican
los índices 19 y 4/5/12/23/96/115. La cadena que alimenta el registro es
`fn_8c07cd44 -> fn_8c07d114` (selector `word[actor+234]` + byte de input)
`-> fn_8c07dd38`; por eso el comando sale del input del actor.

El trace del matcher (`0x8C07F724`, 4780 llamadas del hook en **toda la
corrida**) confirma las rutas:

| Lado | Caller `0x8C080802` (r5=`0x8C129798`, r6=10) | Callers compartidos `0x8C080CE4/DE4/E1C` |
|---|---:|---:|
| P1 humano | 462 | 462/462/458 |
| P2 CPU | 432 | 473/473/473 |

La ruta final del fallback la usan los dos lados. El CPU añade dos rutas de
estado: `0x8C08020C` (dentro de `fn_8c080120`, `+0x490 & 0x2000`, 36 llamadas)
y `0x8C080374` (dentro de `fn_8c08026c`, `+0x48C & 0x20`, 4 llamadas), ambas con
r5=`0x8C129A68`, r6=5. El matcher es compartido; la diferencia sigue siendo qué
rama de estado se toma.

El trace de banderas del fallback (**1374 stores = 687 llamadas** en A) usa
`tst #1` (bit 0) y `tst #2` (bit 1), no 0x2/0x4:

| Lado | `sp+6` observado | `sp+3` | Ruta |
|---|---|---|---|
| P1 humano | 0 (352), 0x100/0x200/0x400 (2 cada uno) | 0 | final |
| P2 CPU | 0 (300), 0x8 (28), **0x1 (1)** | 0 (301), 1 (28) | final, y **bit0 una vez** |

La única fila con `0x1` toma la ruta `0x8C080798` (`tst #1`), y el matcher lo
confirma con caller `0x8C0807B6` (r5=`0x8C129900`, r6=5). El bit `0x2` no se
activa, así que la ruta `0x8C0807E4` (`tst #2`) queda **sin ejercitar**. Las
otras **686 de 687 llamadas** usan la ruta final `0x8C0807F8`.

**Ventanas:** los conteos del `guest_call` hook (`462/433` en input-branch,
`4780` en el matcher) son de **toda la corrida**, porque el hook no filtra
`first/last`. Los de `on_ram_write` (flags `358/329`, action ID `42`, índice de
estado `21`) son de la ventana **60..479**. No se comparan directamente entre
sí; cada tabla declara su alcance.

### El lookup es por slot, no por actor

El fallback no pasa el puntero del actor a `0x8C07A47E`: pasa `actor+0xDC` a
`0x8C07A3E2`, que devuelve un **slot 0..7**:

```text
slot = (descriptor & 3) + ((descriptor & 0x200) ? 4 : 0)
```

La tabla es `0x8C21408C + slot*558`; para selector 1 lee `+4`. En A:

| slot | frames | llamadas | atribución |
|---:|---|---:|---|
| 0 | 5910..6436 | 462 | P1, continuo |
| 1 | 5910..6016 | 104 | **P2 antes de la activación CPU** (por frame) |
| 5 | 6017..6400 | 333 | **P2 CPU** (`1 + 4` por `0x200`) |

El cambio slot 1 → 5 ocurre exactamente en 6016/6017, la frontera de activación
CPU. El hook solo identifica slot, no actor: **slot 1 no se atribuye a otro
objeto**; la identidad es por correlación temporal.

La función matcher es compartida, pero **la tabla que lee es por slot**: el bit
`0x200` del descriptor desplaza al CPU a los slots 4-7. Eso sí es una
separación por lado en los datos de entrada, no una rama del matcher.

### Productores de input por slot

El watch de 32 bits cubre **dos campos de 16**: selector 1 (`+4`, low16) y
selector 2 (`+6`, high16). Separados por `store_address`:

| slot | campo | PC | función |
|---:|---|---|---|
| 0 (P1) | selector 1 (`+4`) | `0x8C07B81C` | `fn_8c07b0f2` |
| 0 (P1) | selector 2 (`+6`) | `0x8C07B840` | `fn_8c07b0f2` |
| 5 (CPU) | selector 1 (`+4`) | `0x8C07BD9C` | `fn_8c07bc1c` |
| 5 (CPU) | selector 2 (`+6`) | `0x8C07BDB4` | `fn_8c07bc1c` |

El CPU tiene además limpiezas desde `fn_8c07b0f2` (`0x8C07B81C/B840`).

Valores separados: P1 selector1 `0x200/0x300/0x100/0x400/0x0`, selector2
`0x200/0x100/0x400/0x0`; CPU selector1 y selector2 `0x1/0x8/0x100/0x0`. El
`0x80008` anterior eran **dos** campos `0x8`, no un único valor.

La distinción por lado no es la función escritora —`fn_8c07b0f2` es un updater
genérico por slot— sino la **cadena de llamada**:

| ruta | llamante | escritor | slot | argumentos |
|---|---|---|---|---|
| pad | `fn_8c07ab78` (`0x8C07AECA`) | `fn_8c07b0f2` | 0/1 | `r5=0x05000000/0xA02000E0`, `r6=0x8C14A2FC` |
| wrapper | `fn_8c07af22` (`0x8C07AF40`) | `fn_8c07b0f2` | 5 | `r5` actor/botones, `r6` action ID |
| CPU | `fn_8c08111c` (`0x8C0811DA`) | `fn_8c07bc1c` | 5 | `r5=0/1/8/256`, `r6=1/16` |

`fn_8c07b0f2` no es exclusiva de P1: también escribe el slot 5 por
`fn_8c07af22`. La ruta CPU-específica es
`fn_8c08104c -> fn_8c08111c -> fn_8c07bc1c`. `fn_8c08104c` tiene **dos modos**:

- `r5 < 35`: `fn_8c08111c(slot, r5, mask, mode)` directo, sin script.
- `r5 >= 35`: `índice = r5 - 35`; `fn_8c0bc664` devuelve
  `*(uint32_t*)0x8C35BD54`; si `word[script] > índice`, elige la palabra en
  `script + 2 + 2*índice` (byte offset; índice de palabra `1+índice`) como
  offset del sub-script (lo alinea a par).
  `fn_8c0811f8` decodifica el sub-script y `fn_8c08111c` aplica la máscara
  (`0/256`) y el modo (`1/16`).

El mismo corte está en `fn_8c07e3ec` (`0x8C07E406..40A`): `r5 < 35` llama
`fn_8c07e01e(slot, r5, flag)`; `r5 >= 35` llama
`fn_8c07e470(slot, r5 - 35)`. El rango válido es `35..151` (117 índices,
`word[0]=117`); por encima, `word[script] > índice` falla y no hay comando.

El sub-script usa entradas de 3 palabras: bit 14 rama/fallback, bits 5..11
parámetro y bits 0..7 del tercer word máscara de botón. En el modo script la
lógica está en **los datos**; en el modo directo, en el `r5` que pasa el
llamante. El otro consumidor, `fn_8c07e536`, usa `word2` como máscara del
estado y los bits altos de `word3` como condición; `fn_8c0811f8` **no**
propaga esos bits altos (escribe el código de botón mapeado).

`r5` **no es un umbral de estado**: `fn_8c080e90` lo lee de `word(sp+44)`.
Ese campo lo llena `fn_8c07d114` (escritura en `r6+4`, `0x8C07D180`) al
parsear el registro de comando; antes, `fn_8c080e90` hace seis llamadas a
`fn_8c08111c` con campos del mismo registro. Por eso `r5-35` es un **índice
de comando/script**, no una condición de IA.

En A, `fn_8c08104c` solo se llama con slot 5 y desde cuatro funciones de
estado: `fn_8c0e7690` (28 llamadas, `r5=4`), `fn_8c0e7898` (12, `r5=0/2`),
`fn_8c0e806c` (1, `r5=0`, modo 16) y `fn_8c080e90` (1, `r5=39`, máscara 256).
Las **41 primeras son directas**; solo la última usa el script, con índice 4.

El runner también se usa en los otros escenarios, con el slot del CPU:

| escenario | slot | directas | script (`r5` → índice, máscara) |
|---|---:|---:|---|
| A: P2 CPU | 5 | 41 | `39` → 4, 256 |
| B: P1 CPU | 4 | 40 | `36` → 1, 0; `78` → 43, 1024 |
| CPU-side: P2 CPU | 5 | 35 | `40` → 5, 512; `39` → 4, 512 |

En B las directas usan `r5=6` (39) y `r5=0` (1); en CPU-side, `r5=6` (33) y
`r5=0` (2). El modo script no es exclusivo de A, pero sigue siendo minoritario
y ocurre en frames concretos:

| escenario | frame | llamante | `r5` | índice | máscara |
|---|---:|---|---:|---:|---:|
| A: P2 CPU | 6258 | `fn_8c080e90` | 39 | 4 | 256 |
| B: P1 CPU | 6088 | `fn_8c0e7690` | 36 | 1 | 0 |
| B: P1 CPU | 6197 | `fn_8c080e90` | 78 | 43 | 1024 |
| CPU-side | 6088 | `fn_8c080e90` | 40 | 5 | 512 |
| CPU-side | 6205 | `fn_8c080e90` | 39 | 4 | 512 |

Origen de los comandos observados:

- `fn_8c0e7690` (`0x8C0E7792..7A8`): si `(actor+1164 & 0x400000) == 0`,
  llama `fn_8c08104c(slot, 36, 0, 1)`. Es el índice 1.
- `fn_8c0e806c` (`0x8C0E8138..8148`): llama
  `fn_8c080e90(slot, word(ptr+234), byte(sp+11), ...)`; `fn_8c080e90` parsea
  el registro con `fn_8c07d114` y pasa `word(sp+44)` a `fn_8c08104c`
  (`39/40/78` en A/CPU-side).

El selector y la cadena de estado son compartidos; lo que cambia es quién
llama y con qué argumentos. Esto está observado en A/B/CPU-side y **no cierra
el lote IA ni la partida de F4**.

### Script de input del CPU

`fn_8c08104c` tiene **dos modos**:

- `r5 < 35`: llama `fn_8c08111c(slot, r5, mask, mode)` directo, sin script.
- `r5 >= 35`: resta 35 (`threshold = r5 - 35`), consulta `word[script]`, elige
  la palabra en `script + 2 + 2*threshold` (byte offset; índice `1+threshold`)
  y solo entonces decodifica con `fn_8c0811f8`.

El corte está en `0x8C081068..106E` (`cmp/ge 35`): el modo directo llama desde
`0x8C081080` y retorna; el modo script resta 35 en `0x8C081090` y sigue por
`0x8C08108E`.

En A, **41 de 42 llamadas son directas** (`r5=0/2/4`); solo la de `r5=39`
desde `fn_8c080e90` entra al script, con índice 4:

| dato | valor observado |
|---|---|
| puntero global | `0x8C35BD54 -> 0x8CF6C620` |
| cabecera | `word[0] = 0x0075` (117) |
| offset índice 4 | `word[5]` (`+0x0A`) `= 0x014E` -> `0x8CF6C76E` |
| sub-script | `word[0] = 3`; entradas desde `+0x2` |

Cada entrada ocupa **3 palabras** (6 bytes). El decodificador usa:

| palabra | campo | uso |
|---:|---|---|
| 1 | bit 14 | rama/fallback (`fn_8c0811f8` recursa con `0x8C12A560` si está puesto) |
| 1 | bits 5..11 | parámetro escrito como `+1` en el array del slot |
| 2 | — | reservado; el decodificador lo lee pero no lo usa para el botón |
| 3 | bits 0..7 | máscara de botón: bit 0→1, 1→2, 2→4, 3→8, 4→5, 5→9, 6→6, 7→10 |

La primera entrada del sub-script (`0x8CF6C770`) es
`[0x0008, 0x00FF, 0x0004]`: botón 4 (bit 2), parámetro 0. El decodificador
escribe dos arrays por slot, `+28` y `+286`, y avanza los contadores
`+26`/`+284` módulo 64.

El trace de `fn_8c0811f8` confirma **una sola llamada**: caller
`0x8C0810EA`, `r4=0x8C214B72` (slot 5), `r5=0x8CF6C76E`, `r6=0`. No hubo
recursión, así que ninguna entrada activó el bit 14.

Sub-scripts observados con la misma base `0x8CF6C620` (entradas crudas
`[word1, word2, word3]`; el botón sale del word3):

| índice | offset | target | count | entradas |
|---:|---|---|---:|---|
| 1 | `0x0106` | `0x8CF6C726` | 4 | `[6,FF,4]`, `[6,FF,0]`, `[6,FF,4]`, `[6,FF,0]` |
| 4 | `0x014E` | `0x8CF6C76E` | 3 | `[8,FF,4]`, `[B,FF,40]`, `[B,FF,2]` |
| 5 | `0x0162` | `0x8CF6C782` | 3 | `[8,FF,80]`, `[B,FF,2]`, `[9,FF,8]` |
| 43 | `0x062E` | `0x8CF6CC4E` | 2 | `[8,FF,8]`, `[512,FF,54]` |

La lista completa está en
[`f4-ai-cmndlist-2026-10-18.md`](f4-ai-cmndlist-2026-10-18.md): 117
sub-scripts, 465 entradas, `0x00EC..0x0C8A` sin huecos. El archivo
`fs_extracted/0451_cmndlist.cib` coincide con la base runtime.

El sub-script en `+0xEC` (`0x8CF6C70C`, count 4) se leyó en la misma corrida
desde `fn_8c07e4xx`; **no** es la ruta de `fn_8c08104c`.

Esto es **solo A/B/CPU-side y solo las ramas ejercitadas**; no se han mapeado
todas las entradas del script ni la condición que elige cada índice.

De los tres setters, **solo el índice 7** escribe `+0x48C |= 0x20`
(`0x8C06F64C`), que es la rama de `0x8C080034`
hacia `0x8C08026C`. El índice 10 escribe `0x80` (y borra `0x20`), pero **su
consumidor sigue pendiente**; el índice 1 escribe `0x20000002`. No se atribuye
la rama `0x8C08026C` a 1 ni a 10.

Los cuerpos 67 y 69 tampoco son decisores de lado:

- **67** (`0x8C073704`): llama a `0x8C06F114`, limpia `actor+624 & 0x600`,
  llama a `0x8C0A3644`, limpia un byte en `0x8C27CBAB + side*504` y llama a
  `0x8C0AB14E`/`0x8C095D36`.
- **69** (`0x8C0AF238`): lee la tabla `0x8C12C070` y `actor+1292`, calcula un
  umbral (`16`), escribe `actor+1296`, y para los estados 293/294 limpia el
  mismo byte de lado y llama a `0x8C0A3644`/`0x8C0A4B6C`.

Son handlers de transición/salida de estado. La pregunta sigue siendo quién
elige el índice, no qué hace el handler.

El índice **no** es `actor+139`: en `0x8C06E4E2..EA` ese byte solo se OR-ea con
`0x3F`. El índice sale de `sp+40` en `0x8C06E4EE/4F0`, escrito en
`0x8C06E498` desde el cursor `sp+36`. Ese cursor viene de `0x8C0BC976`
(`0x8C06E454..458`), avanza con la selección `sp+42` y el byte leído es el
`+2` de la entrada. La selección `sp+42` se escribe en `0x8C06E406` desde
`word(sp+48+240)`, donde `sp+48 = read32(record+16)` y
`record = 0x8C0A377A(actor+220)`. `sp+20` es el análogo en `0x8C06E880`, pero
sus offsets no están mapeados: el trace solo etiqueta `record`/`selection_base`/
`selection` para la ruta `0x8C06E498` (`layout: sp40`). La ruta `0x8C06E854`
(`layout: sp20`) queda con esos campos en cero y `selection_valid=false` hasta
verificarla. Vigilar `actor+0x88` no produjo eventos en 480 frames, consistente
con que no es la fuente.

El índice ya está atribuido a una cadena concreta: **action ID → entry de
`0x8C0BC976` → byte+2 → índice de estado**. Lo que falta es quién escribe el
action ID en `selection_base+240`, con
`selection_base = read32(record+16)` y `record = 0x8C0A377A(actor+220)`, no el
handler. Instrumentar `record+240` mediría otro campo.

Evidencia: [`f4-ai-state-writers-2026-10-17.json`](f4-ai-state-writers-2026-10-17.json).

## Trazo de decisión: lo que no sirvió

Se trazaron `0x8C09DF02`, `0x8C076870`, `0x8C07A3E2` y `0x8C07FE74`. El
resultado útil es negativo: `0x8C09DF02` y `0x8C076870` se llaman **una vez por
objeto y frame** (480/480 en cuatro objetos), y `0x8C07A3E2` genera ~189.000
eventos en 420 frames. Son resolución de dirección/estado por frame, no la
decisión de lado. El enganche de llamadas directas no basta para atribuir el
productor de la decisión; hace falta instrumentar el **retorno** del selector o
las llamadas indirectas de su tabla (`0x8C12B3DC`).

## Confusores del A/B

- Al invertir CPU/humano cambian los personajes (Ash contra Oswald), sus
  posiciones y sus estados iniciales.
- Los mismos frames de input producen acciones distintas: la IA elige su propia
  acción y el humano puede quedar en hitstun, guardia o whiff.
- Las cinco llamadas de A y las cero de B no separan “lado” de “acción”; solo
  refutan una regla universal “todo CPU llama siempre”.
- El hook de llamadas no ve el retorno del selector ni las llamadas indirectas;
  el trace del selector sí registra índice y status, pero no las banderas que
  leyó cada candidato. Una rama CPU dentro de los cuerpos observados no queda
  excluida.
- El alcance es una ventana de 480 frames y un solo par de equipos.

## Límites

- 480 frames de un solo par de equipos (Ash/Oswald/Shen vs Oswald/Terry/Ryo).
- El hook solo ve `call_guest_direct`; no ve las llamadas indirectas del
  selector.
- Registra entrada, no retorno ni valores leídos; no atribuye por sí solo la
  causa de una acción.
- No declara equivalencia de CPU, RAM global, IRQ, ciclos ni de la IA.
- Los TOML están versionados; la corrida sigue dependiendo de `/tmp` para los
  artefactos y de la ventana 60..479 elegida en esta sesión.

## Siguiente paso concreto

1. Los guards ya están leídos: tabla21[12] (`0x8C077D12`) llama a `0x8C080034`
   (input) y tabla21[4] (`0x8C07CC98`) llama a `0x8C07CD44` tras comprobar
   `actor+0x490 & 0x2000`.
2. El trace de índice de estado ya capturó `sp+40`/`sp+20`: P1 humano usa
   0/67/69; P2 CPU usa 0/1/7/10/67/69. Los índices 67 (`0x8C073704`) y 69
   (`0x8C0AF238`) son entradas válidas; 1/7/10 escriben `+0x48C`, pero solo el
   **7** escribe `0x20` y enlaza con `0x8C08026C`. El **10** escribe `0x80` y su
   consumidor sigue pendiente; el 1 escribe `0x20000002`. Los cuerpos 67/69 ya
   están leídos: son handlers de transición/salida, no decisores. La selección
   ya está atribuida: es el action ID leído de `word(selection_base+240)`, con
   `selection_base = read32(record+16)` y `record = 0x8C0A377A(actor+220)`; el
   mapeo observado es 0→0, 1→1, 8→7, 11→10, 92/94/95/204/208→67, 305→69.
   El productor del action ID también está atribuido: `0x8C075B3A`
   (`uni_8c075a2c`) lo escribe y `0x8C06E540` lo limpia, en los dos lados. Las
   ramas de `0x8C080034` también: el humano normal usa el fallback
   `0x8C080764`; el CPU añade `0x8C080120`/`0x8C08026C` según su estado.
   El matcher `0x8C07F724` y las banderas del fallback ya están trazados: en A
   el bit 0 de `sp+6` se activa una vez (ruta `0x8C080798`), el bit 1 no se
   activa (ruta `0x8C0807E4` sin ejercitar) y el resto usa la ruta final
   `0x8C0807F8`. El lookup es por slot: P1 slot 0, P2 CPU slot 5 (bit `0x200`),
   tabla `0x8C21408C + slot*558`. Las cadenas de input ya están atribuidas: pad
   `fn_8c07ab78 -> fn_8c07b0f2`; wrapper `fn_8c07af22 -> fn_8c07b0f2` (slot 5);
   CPU `fn_8c08104c -> fn_8c08111c -> fn_8c07bc1c`. Siguiente: validar los bits
   0..4 de `word1` y el parámetro en `fn_8c07e536`, y la condición que elige cada
   índice. La lista completa ya está parseada en `f4-ai-cmndlist-2026-10-18.md`;
   el consumidor de condiciones es `fn_8c07e536`, no el runner. La cadena de
   estado, el action ID, el matcher y la cadena de input están atribuidos; en el
   modo script la lógica sigue en los datos.
3. Mantener el control C como regresión: si un cambio hace que la acción 188
   deje de ganar por tabla21[4] o que un ataque normal deje de ganar por
   tabla21[12], la separación acción/lado se rompió.

## Reproducción

```sh
export KOFXI_C_FUNCS=none
export KOFXI_UNI_TRACE_CALLS=8c080e40,8c079176,8c06e3a8
for scenario in f4-ai-symmetric-p2cpu f4-ai-symmetric-p1cpu; do
  python3 scripts/run_recomp_versus.py \
    --scenario "recomp/scenarios/${scenario}.toml" --headless \
    --uni-probe rom_samples/personajes/0004_0000.UNI \
    --uni-first 60 --uni-last 479 --out "/tmp/${scenario}"
done
```

Los eventos `guest_call` quedan en
`/tmp/<escenario>/uni-probe/events.ndjson`.

### Productores de input y runner CPU

Mismo escenario A y ventana 60..479. `/tmp` no es evidencia persistente: los
conteos versionados están en `f4-ai-state-writers-2026-10-17.json`
(`producer_callers`).

```sh
export KOFXI_C_FUNCS=none
for target in 8c07bc1c,8c07b0f2 8c08111c 8c08104c 8c0811f8; do
  export KOFXI_UNI_TRACE_CALLS="$target"
  out="/tmp/prod-${target//,/_}"
  python3 scripts/run_recomp_versus.py \
    --scenario recomp/scenarios/f4-ai-symmetric-p2cpu.toml --headless \
    --uni-probe rom_samples/personajes/0004_0000.UNI \
    --uni-first 60 --uni-last 479 --out "$out"
done
```

Agregación por `(target, caller, r4..r7)`:

```sh
python3 - \
  /tmp/prod-8c07bc1c_8c07b0f2/uni-probe/events.ndjson \
  /tmp/prod-8c08111c/uni-probe/events.ndjson \
  /tmp/prod-8c08104c/uni-probe/events.ndjson \
  /tmp/prod-8c0811f8/uni-probe/events.ndjson <<'PY'
import collections, json, sys
for path in sys.argv[1:]:
    counts = collections.Counter()
    for line in open(path):
        e = json.loads(line)
        if e.get("kind") == "guest_call":
            counts[(hex(e["target"]), hex(e["caller"]),
                    e["r4"], e["r5"], e["r6"], e["r7"])] += 1
    print(path)
    for key, n in counts.most_common():
        print(f"{n:5d}  target={key[0]} caller={key[1]} "
              f"r4={key[2]} r5={key[3]} r6={key[4]} r7={key[5]}")
PY
```

### Script de input

Primero se captura el puntero en A; después, las palabras de cada escenario.
B necesita límite `0x8CF6CD00` porque el índice 43 apunta a `0x8CF6CC4E`.

```sh
export KOFXI_C_FUNCS=none
KOFXI_UNI_READ_RANGE=8c35bd54:8c35bd58 python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-ai-symmetric-p2cpu.toml --headless \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-first 60 --uni-last 479 --out /tmp/script-pointer

for item in \
  "f4-ai-symmetric-p2cpu:8cf6c900" \
  "f4-ai-symmetric-p1cpu:8cf6cd00" \
  "f4-ai-cpu-side:8cf6c900"; do
  scenario="${item%%:*}"
  hi="${item##*:}"
  KOFXI_UNI_READ_RANGE="8cf6c620:${hi}" python3 scripts/run_recomp_versus.py \
    --scenario "recomp/scenarios/${scenario}.toml" --headless \
    --uni-probe rom_samples/personajes/0004_0000.UNI \
    --uni-first 60 --uni-last 479 --out "/tmp/script-${scenario}"
done
```

Reconstrucción parametrizada y comprobación de las dos entradas del índice 43
en B (`0x8CF6CC4E`):

```sh
python3 - <<'PY'
import json
base = 0x8cf6c620
cases = [
    ('/tmp/script-f4-ai-symmetric-p2cpu/uni-probe/events.ndjson', 0x8cf6c900),
    ('/tmp/script-f4-ai-symmetric-p1cpu/uni-probe/events.ndjson', 0x8cf6cd00),
    ('/tmp/script-f4-ai-cpu-side/uni-probe/events.ndjson', 0x8cf6c900),
]
for path, limit in cases:
    words = {}
    for line in open(path):
        e = json.loads(line)
        if (e.get('kind') == 'read_range' and base <= e['address'] < limit
                and e['size'] == 2):
            words[e['address']] = e['value']
    print(path)
    for a in sorted(words):
        print(f'{a:08x} {words[a]:04x}')
    if 'p1cpu' in path:
        got = [words.get(a) for a in range(0x8cf6cc4e, 0x8cf6cc5c, 2)]
        expect = [2, 8, 0xff, 8, 0x512, 0xff, 0x54]
        print('index43', got, 'OK' if got == expect else 'MISMATCH')
PY
```

Para el trace del selector no hace falta `--uni-probe`; el probe usa
`KOFXI_VERSUS_OUT`:

```sh
unset KOFXI_UNI_TRACE_CALLS
export KOFXI_C_FUNCS=none KOFXI_UNI_ACTION_SELECTOR_TRACE=1
for scenario in f4-ai-symmetric-p2cpu f4-ai-symmetric-p1cpu f4-ai-human-special; do
  python3 scripts/run_recomp_versus.py \
    --scenario "recomp/scenarios/${scenario}.toml" --headless --out "/tmp/sel-${scenario}"
done
```

Los resultados quedan en `/tmp/sel-*/action-selector-trace.ndjson`. Para
agregarlos con la tabla correcta:

```sh
python3 scripts/analyze_action_selector_trace.py \
  /tmp/sel-f4-ai-symmetric-p2cpu/action-selector-trace.ndjson \
  --events /tmp/sel-f4-ai-symmetric-p2cpu/events.ndjson
```

El analizador empareja entry y result por actor y `stored_index`; no agrega por
índice suelto.
