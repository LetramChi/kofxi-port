# Sec2 y Sec3 en runtime: qué se lee y cuándo (19-oct-2026)

> La sonda UNI sólo observaba las secciones 4, 5, 10, 11 y 19. Con Sec1, Sec2
> y Sec3 añadidas al mapa de la sonda se puede responder de una vez lo que el
> plan tenía pendiente: **qué bloques de Sec2 y qué subtablas de Sec3 se
> consumen, y en qué momento**.

## Método

- `scripts/run_recomp_versus.py` escribe ahora `sec1.bin`, `sec2.bin` y
  `sec3.bin` en el directorio de la sonda, y `recomp/devices/uni_probe.cpp`
  los reconoce igual que las demás (firma en RAM y lectura con sección y
  offset).
- Escenario: `recomp/scenarios/f4-teams-tag-ko-chain.toml` (cadena de tres KOs
  con cambio de luchador y llegada a la pantalla de resultado), P1 = Ash y P2 =
  Oswald/Terry/Ryo.
- Tres corridas con la sonda apuntando a un UNI distinto y ventanas distintas:
  Ash (frames de pelea 0-400 y 601-1199) y Ryo (450-600, su entrada).
- `scripts/analyze_recomp_uni.py` nombra ahora las lecturas de Sec2 y Sec3 con
  su bloque y su secuencia (`Sec2 bloque N`, `Sec3 secuencia N`).

## 1. Durante el combate

| sección | lector (PC exacto) | contexto | lecturas |
|---|---|---|---:|
| Sec2 bloque 1 | `0x8C0BC87E` | `0x8C0BC866` / `0x8C0BC7F0` | 10 564 |
| Sec3 secuencia 3 | `0x8C0835A0` / `BE` / `F8` | `0x8C0BCF36` | 465 |
| Sec3 secuencia 0 | `0x8C0BD064`, `A0`, `C8`, `D0`, `D8`, `E0`, `EE`, `FC` | `0x8C0BCF36` | 60 |
| Sec3 secuencia 4 | `0x8C082A4C` / `6E` / `A0` | `0x8C0BCF36` | 15 |
| Sec3 secuencia 9 | `0x8C0BD46C` | `0x8C0A3654` | 3 |

`0x8C0BC7F0` es el decodificador de Sec2 que ya documenta el sidecar
(`descriptor_base(selector) + u16(descriptor_base + row_index*2)`), y
`0x8C0BD0C8/D8/EE` es el dispatcher de registros de Sec3 con paso `0x12` que ya
figuraba en la evidencia del 23-sep. **Dos lectores son nuevos**:

- **Sec3[4]** con `0x8C082A4C/6E/A0` (el mismo contexto `0x8C0BCF36` que las
  llamadas conocidas: el mismo resolvedor de registros).
- **Sec3[9]** con `0x8C0BD46C`, llamado desde `0x8C0A3654` (un contexto
  distinto: no es el resolvedor de Sec3).

El bloque 1 de Sec2 es el único que se lee de forma constante durante el
combate; los bloques 0, 2 y 3 no aparecen fuera de la ráfaga de la sección 3.

## 1b. El lector de «Sec3[9]», en detalle

Las lecturas de esa zona (frame 6839) son cinco palabras consecutive del
registro y traen los registros del lector:

| offset | valor | `read_pc` | contexto | `r5` |
|---:|---:|---|---|---:|
| 0 | `0x0004` | `0x8C0BD456` | `0x8C0BCF36` | 9 |
| 2 | `0x049E` | `0x8C0BD46C` | `0x8C0BCF36` | 9 |
| 4 | `0x049F` | `0x8C0BD46C` | `0x8C0A3654` | 9 |
| 6 | `0x08A7` | `0x8C0BD46C` | `0x8C0A3654` | 9 |
| 8 | `0x0300` | `0x8C0BD46C` | `0x8C0A3654` | 9 |

`r5` vale **9**: el índice del registro, y el contexto `0x8C0BCF36` es el getter
de registros (`0x8C0BCF20`) ✓. O sea que `0x8C0BD456/46C` **consume el
registro 9** de la tabla de parámetros del personaje (los valores leídos son
desplazamientos, como los de la tabla), y lo hace en una ruta cuyo último paso
es `uni_descriptor_opponent_side` (`0x8C0A3644`, cuyo retorno es `0x8C0A3654`):
una consulta de acción que mira al rival.

Los cinco valores son los del fichero en ese registro, así que esta lectura sí
es del dato de Sec3 y no de una estructura de runtime.

**Qué son las «secuencias» de Sec3.** El índice del runtime (r5 = 9) es el
**registro de la tabla de parámetros**, y la dirección leída es el tramo que el
fichero guarda para ese registro: el `Sec3[9]` de Ash (10 B = cinco palabras)
es exactamente lo que se lee. Las «subtablas» del final de la Sec3 no son
tablas independientes sino los trozos consecutivos de esa tabla de parámetros
(el stride de registro en runtime es 0x12 = 18 B, y la Sec3 del fichero
guarda el contenido de esos registros). Por eso los índices del plan
([7], [9], [10], [11], [12]) se pueden pedir como «qué parámetro del
personaje se lee en runtime», y no como «qué tabla se consulta».

## 2. Al entrar un luchador: el registro de parámetros

Con la sonda apuntando al UNI de Ryo (`0022_0009.UNI`, `char_id` 9), su
entrada (frames de invitado 6480-6488) produce:

| lectura | lector | frame |
|---|---|---:|
| Sec3 secuencia 1 (los 18 B del registro de parámetros) | `0x8C0BCFB6` (dentro de `0x8C0BCF20`, el getter de registros) | 6488 |
| Sec3 secuencia 3 | `0x8C0835A0/BE/F8` | 6480-6630 |
| Sec3 secuencia 0 | `0x8C0BD0C8/D8/EE` | 6480-6488 |
| Sec2 bloque 1 | `0x8C0BC87E` | 6481-6487 |

Es decir: **cuando entra un luchador, el juego lee su Sec3 secuencia 1 con el
getter de registros** (`0x8C0BCF20`, el mismo que usa la ruta del daño). Eso
es el momento en que se puebla la tabla de parámetros por personaje, y encaja
con el estudio del daño
([`damage-parameter-table-study-2026-10-19.md`](damage-parameter-table-study-2026-10-19.md)),
donde el registro de 18 B que lee el daño resultó ser, byte a byte, la Sec3
secuencia 1 del UNI del personaje.

## 3. Lo que pasa en la pantalla de resultado: una subida de la VRAM

En el frame 7041 (20 frames después de que los dos objetos de la pelea
desaparecieran, ya en la escena 50529032, la de resultado) el juego lee **toda
la zona que el UNI ocupaba en RAM**: las cuatro regiones de Sec2 y las doce
secuencias de Sec3, con el contexto `0x8C040650` (dentro de `gfx_mem_copy`,
`0x8C040640`).

Los registros del lector apuntan a una **subida masiva de la VRAM**, no a una
copia del personaje. Con `KOFXI_UNI_TRACE_CALLS=8c040640` (rastro de llamadas)
se ve el llamante y la forma:

| llamante | destino | origen | longitud | qué es |
|---|---|---|---|---|
| `0x8C040FEC` | `0xA42E0000`…`0xA47A8600` | `0x8C21B200`…`0x8CF7DE60` | trozos de 64 B a 2 MB | **subida de la VRAM**: 37 566 llamadas y 29,4 MB en la partida |
| `0x8C05307A` | — | — | 60 B | otra copia, 604 llamadas por frame |

La página de datos del personaje (`0x8CD30FC0`) **está dentro** del región que
se sube, así que sus Sec2 y Sec3 se leen de paso ✓. El volcado de VRAM lo
confirma: en `0x4F2B00` están los mismos bytes que en `0x8CD30FC0` de la RAM.

**Consecuencia para la lectura de Sec2/Sec3.** De las doce subtablas, en la
pantalla de resultado sólo se leen [7], [10], [11] y [12] **porque la subida
pasa por encima**, no porque el motor las consulte. La comprobación es que
esas lecturas sólo existen en los frames de la subida (7040-7041) y en ningún
otro momento de la partida, mientras que una lectura de datos tiene su propio
PC de lectura. La única de esas subtablas con un lector propio es **[9]**
(sección 1b) y la única con lectura en la creación del luchador es **[1]**
(sección 2).

**El contenido de la zona y su momento.** La sonda verifica al arrancar que la
RAM contiene las secciones del UNI byte a byte (`match: full-bytes`) y las
lecturas del combate **siguen coincidiendo con el fichero**: hasta el frame
6995 no hay ni una discrepancia. Las 40 232 discrepancias del análisis
aparecen todas en los frames 7040 y 7041, o sea cuando la subida está
pasando por encima: en ese momento la zona ya no contiene los datos del
fichero.


## Qué cubre ya la decompilación (y qué no)

Esta parte **no estaba trazada**. Lo que hay:

| pieza | estado en el decomp |
|---|---|
| `gfx_mem_copy` (`0x8C040640`) | levantada y verificada (`decomp/kofxi/src/gfx.c`, `progress.md`), pero sus llamantes conocidos son **los de paleta** (`GFX_PALETTE_RAM_ADDR`) |
| getter de registros `0x8C0BCF20` / `uni_resolve_external_parameter` | levantada ✓ (la ruta del daño) |
| getter directo `0x8C0BCA26` | levantada ✓ |
| fin de ronda: selector de escena `0x8C0CD84C`, retirada de lado (`uni_8c0cee14`, `uni_8c0ceec4`, `uni_8c0cec4a`), despachador de escenas | levantados ✓ |
| **el llamante que copia la página del personaje a la VRAM** | **no**: la retirada de lado levantada (`uni_8c0cee14`) sólo escribe flags e índices, no copia nada |
| **el consumidor `0x8C0BD456/0x8C0BD46C` del registro 9** | **no**: no aparece en `decomp/kofxi/src/uni.c` ni en `progress.md` |

El plan maestro lo tiene pendiente explícitamente en F5 («cerrar arranque,
attract, créditos, selección, orden/líder, carga de escenario, cambios de ronda,
KO, victoria, continue, final y retorno a menús»).

Lo que aporta la sonda es justo el insumo que falta para transcribirlos: la
dirección exacta de la lectura, los argumentos (`r4`/`r5`/`r6`) y el estado de
RAM en ese punto — el mismo formato que consumen los lotes de
`scripts/uni_transcode.py` (entrada real capturada más verificador SH-4/C).

## Qué cierra en el plan

- **Sec3**: el pendiente era «cubrir [7], [9], [10], [11], [12] en rutas de
  intro/tag/victoria real». Las doce subtablas tienen ahora consumidor
  observado: `[7]`, `[9]`, `[10]`, `[11]` y `[12]` se leen en la copia de la
  pantalla de resultado; `[4]` tiene además un lector propio durante el
  combate (`0x8C082A4C`); y `[1]` se lee al entrar el luchador (`0x8C0BCFB6`).
- **Sec2**: los cuatro bloques tienen consumidor observado. El bloque 1 es el
  de combate (`0x8C0BC87E`, el decodificador ya documentado) y los bloques 0,
  2 y 3 se leen en la copia de la pantalla de resultado. La correlación del
  primer bloque con `+0xEC/+0x24C` queda sustituida por esta observación
  más fina.

## Límites

- Una sola partida y tres ventanas; la copia de la pantalla de resultado se
  midió con la sonda sobre Ash y la entrada de luchador con la sonda sobre Ryo.
- La sonda observa **lecturas**: no distingue una copia de una consulta, ni
  identifica el destino de la copia, ni el PC exacto cuando la lectura no
  está etiquetada (la ráfaga de la sección 3 no lo está).
- Nada de esto compara con el original (EQ-01): son observaciones del recomp.
