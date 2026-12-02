# Menú de debug de desarrollo de KOF XI

Hallado el 2026-09-20 levantando `0x8C05D0D0`, el único constructor de la
tabla de init del CRT. **El binario retail incluye el menú de debug de
desarrollo completo**, con 63 opciones.

Confianza: **A** en el mecanismo, las direcciones, los bits y los nombres
(leído byte a byte, confirmado contra `dbgmenu_build_ui` y **validado en
runtime** contra el juego corriendo). **B** en lo que hace cada opción, salvo
las dos que se probaron en vivo — ver § Probado en runtime.

## Cómo se inicializa

`dbgmenu_init_labels` (`0x8C05D0D0`) escribe el puntero al nombre en el campo
`+0x8` de las 63 entradas. Corre una vez en el arranque, porque es la única
entrada de la tabla de init 1 del CRT (`*0x8C132800 = 0x8C05D0D0`).

Nota de honestidad: en la primera pasada interpreté el campo `+0x0` como un
on/off y concluí que varias opciones venían activadas. **Estaba mal.** Es un
índice de grupo, y el estado vive en otro array que arranca en cero. Lo
corrigió leer `dbgmenu_build_ui`.

Dato interesante: **Ghidra no reconocía esa función**. Se encontró porque el
recompilado la necesitaba: es el primer despacho indirecto real que intenta el
port. Ver `docs/plans/plan_port_multiplataforma.md`.

## Cómo funciona, verificado

`dbgmenu_build_ui` (`0x8C05C9C4`) es la que define el modelo. Contiene el
string `"Debug Menu"` y, por cada entrada, pone el estado del widget con:

```c
estado = g_dbgmenu_flags[ entries[i].group ] & entries[i].bit
```

| Símbolo | Dirección | Qué es |
|---|---|---|
| `g_dbgmenu_entry_count` | `0x8C10FF4C` | `63` |
| `g_dbgmenu_entries` | `0x8C126DF8` | 63 × `DbgMenuEntry` de 16 bytes |
| `g_dbgmenu_name_strings` | `0x8C10FF50` | buffers de nombre, paso `0x10` |
| `g_dbgmenu_flags` | `0x8C35AB38` | **las words de estado**, una por grupo |
| setter del widget | `0x8C018EDE` | — |

`DbgMenuEntry`, 16 bytes:

| Offset | Campo | Notas |
|---|---|---|
| `+0x00` | `group` | **índice de grupo**, no un on/off. Selecciona la word de `g_dbgmenu_flags` |
| `+0x04` | `bit` | potencia de dos: el bit dentro de esa word |
| `+0x08` | `name` | lo instala `dbgmenu_init_labels`; en la imagen está en `0` en las 63 |
| `+0x0C` | `unk_0xC` | `-1` en las 63. Sin determinar |

**`g_dbgmenu_flags` está en la BSS** que `crt_init_sections` pone a cero
(`0x8C15EA80–0x8C38DC60`), así que en un arranque limpio **todas las opciones
están apagadas**.

### Para encender una opción

Escribir su bit en `0x8C35AB38 + group * 4`. Por ejemplo:

| Opción | Dirección | Valor a poner con OR |
|---|---|---|
| `Rect` | `0x8C35AB38` | `0x00000800` |
| `Stage Select` | `0x8C35AB38` | `0x00100000` |
| `MEM VIEW` | `0x8C35AB3C` | `0x02000000` |
| `COMMAND DISP` | `0x8C35AB40` | `0x00008000` |

## Tabla completa de las 63 opciones

| # | Opción | Grupo | Bit | Dirección de la word |
|---:|---|---:|---|---|
| 0 | `MUTEKI` | 0 | `0x00000001` | `0x8C35AB38` |
| 1 | `No Life` | 0 | `0x00000002` | `0x8C35AB38` |
| 2 | `Death` | 0 | `0x00000004` | `0x8C35AB38` |
| 3 | `Undead` | 0 | `0x00000008` | `0x8C35AB38` |
| 4 | `Time Stop` | 0 | `0x00000010` | `0x8C35AB38` |
| 5 | `Time Down` | 0 | `0x00000020` | `0x8C35AB38` |
| 6 | `Time Over` | 0 | `0x00000040` | `0x8C35AB38` |
| 7 | `Wait` | 0 | `0x00000080` | `0x8C35AB38` |
| 8 | `Pause` | 0 | `0x00000100` | `0x8C35AB38` |
| 9 | `Still` | 0 | `0x00000200` | `0x8C35AB38` |
| 10 | `CP` | 0 | `0x00000400` | `0x8C35AB38` |
| 11 | `Rect` | 0 | `0x00000800` | `0x8C35AB38` |
| 12 | `P Recovery` | 0 | `0x00001000` | `0x8C35AB38` |
| 13 | `P Max` | 0 | `0x00002000` | `0x8C35AB38` |
| 14 | `S Max` | 0 | `0x00004000` | `0x8C35AB38` |
| 15 | `Seq Stop` | 0 | `0x00008000` | `0x8C35AB38` |
| 16 | `Watch` | 0 | `0x00010000` | `0x8C35AB38` |
| 17 | `Soft Reset` | 0 | `0x00020000` | `0x8C35AB38` |
| 18 | `Vs Reset` | 0 | `0x00040000` | `0x8C35AB38` |
| 19 | `Cpu Select` | 0 | `0x00080000` | `0x8C35AB38` |
| 20 | `Stage Select` | 0 | `0x00100000` | `0x8C35AB38` |
| 21 | `Sound Test` | 0 | `0x00200000` | `0x8C35AB38` |
| 22 | `Hori` | 0 | `0x00400000` | `0x8C35AB38` |
| 23 | `Status` | 0 | `0x00800000` | `0x8C35AB38` |
| 24 | `COMMAND BUFF` | 0 | `0x02000000` | `0x8C35AB38` |
| 25 | `Debug Disp0` | 0 | `0x80000000` | `0x8C35AB38` |
| 26 | `F PARA Disp` | 0 | `0x04000000` | `0x8C35AB38` |
| 27 | `ACTION TOOL` | 1 | `0x00000001` | `0x8C35AB3C` |
| 28 | `CONVERSION` | 1 | `0x00000002` | `0x8C35AB3C` |
| 29 | `COKPIT OFF` | 1 | `0x00000004` | `0x8C35AB3C` |
| 30 | `DIST ON` | 1 | `0x00000008` | `0x8C35AB3C` |
| 31 | `TASK ON` | 1 | `0x00000010` | `0x8C35AB3C` |
| 32 | `SEQ DISP` | 1 | `0x00000020` | `0x8C35AB3C` |
| 33 | `SEQ TOOL` | 1 | `0x00000040` | `0x8C35AB3C` |
| 34 | `PAL TOOL` | 1 | `0x00000080` | `0x8C35AB3C` |
| 35 | `FRONT DISP` | 1 | `0x00000100` | `0x8C35AB3C` |
| 36 | `SHUTTER OFF` | 1 | `0x00000200` | `0x8C35AB3C` |
| 37 | `SURVIVAL` | 1 | `0x00800000` | `0x8C35AB3C` |
| 38 | `SHADOW` | 1 | `0x01000000` | `0x8C35AB3C` |
| 39 | `MEM VIEW` | 1 | `0x02000000` | `0x8C35AB3C` |
| 40 | `QUICK FREE` | 1 | `0x04000000` | `0x8C35AB3C` |
| 41 | `SAVING FREE` | 1 | `0x08000000` | `0x8C35AB3C` |
| 42 | `NET ST DISP` | 1 | `0x10000000` | `0x8C35AB3C` |
| 43 | `L CMD FREE` | 1 | `0x20000000` | `0x8C35AB3C` |
| 44 | `MODE TIMEOFF` | 1 | `0x40000000` | `0x8C35AB3C` |
| 45 | `DIR SPRITE` | 1 | `0x80000000` | `0x8C35AB3C` |
| 46 | `PS GAI` | 2 | `0x00000001` | `0x8C35AB40` |
| 47 | `PS HAYATE` | 2 | `0x00000002` | `0x8C35AB40` |
| 48 | `PS ADELHIDE` | 2 | `0x00000004` | `0x8C35AB40` |
| 49 | `PS SILBER` | 2 | `0x00000008` | `0x8C35AB40` |
| 50 | `PS JAZU` | 2 | `0x00000010` | `0x8C35AB40` |
| 51 | `PS SHION` | 2 | `0x00000020` | `0x8C35AB40` |
| 52 | `PS MAGAKI` | 2 | `0x00000040` | `0x8C35AB40` |
| 53 | `PS SAME` | 2 | `0x00000080` | `0x8C35AB40` |
| 54 | `DAMAGE` | 2 | `0x00000100` | `0x8C35AB40` |
| 55 | `BILINAER 1P` | 2 | `0x00000200` | `0x8C35AB40` |
| 56 | `BILINAER 2P` | 2 | `0x00000400` | `0x8C35AB40` |
| 57 | `BEAR REVISE` | 2 | `0x00000800` | `0x8C35AB40` |
| 58 | `PIYO MUTEKI` | 2 | `0x00001000` | `0x8C35AB40` |
| 59 | `GRAD MUTEKI` | 2 | `0x00002000` | `0x8C35AB40` |
| 60 | `FIX OFF` | 2 | `0x00004000` | `0x8C35AB40` |
| 61 | `COMMAND DISP` | 2 | `0x00008000` | `0x8C35AB40` |
| 62 | `COMMAND LIST` | 2 | `0x00010000` | `0x8C35AB40` |

Los nombres en la imagen vienen rellenados a 12 caracteres y terminados en
`:` (por ejemplo `"Rect        :"`); acá se muestran recortados.

Huecos de bits: el grupo 0 no usa el bit 24 ni los 27-30, y el grupo 1 no usa
los bits 10-22. O sea que hubo más opciones en algún momento, o están
reservadas.

## Probado en runtime (2026-09-20)

Sesión con `flycast-gdb` + savestate, escribiendo los bits con `memtool.py` y
capturando con `focus_flycast.py` + `spectacle -a`.

### Validación del modelo

Leído del juego vivo, la entrada 0 de `g_dbgmenu_entries`:

```
00000000 | 01000000 | 50ff108c | ffffffff
group=0    bit=1      name=0x8C10FF50   -1
```

El puntero al nombre **está instalado** (en la imagen estática es `0`), el
contador es `63` y las tres words de flags están en cero. El modelo completo
queda confirmado contra el hardware emulado, no solo contra el binario.

### `Debug Disp0` NO son cajas de colisión: son los quads de sprite

**Corrección de una conclusión previa mía, que estaba mal.** En la primera
pasada dije que `Debug Disp0` dibujaba cajas de colisión, y lo "confirmé"
argumentando que un proyectil tenía su propia caja. **Ese argumento no vale
nada**: un proyectil es un sprite aparte, así que un visor de quads de sprite
también lo encajaría. El usuario lo señaló al ver que los rectángulos parecían
bounding boxes de partes del sprite, y tenía razón.

Queda probado **en el código**. `FUN_8c08db72` es el renderer de quads de
sprite: arma 4 vértices desde la posición y tamaño del sprite (`+0x1c`/`+0x1e`,
con flags de flip H/V en `+0x30`), fija las UV (`+0xc`/`+0x10`) y los envía.
El flag entra así, en dos sitios (`0x8C08DEA0` y `0x8C08E3B8`):

```c
if ((g_dbgmenu_flags[0] & 0x80000000) == 0) {
    submit_quad(vtx, 4, textura, 0);   /* normal */
} else {
    submit_quad(vtx, 4, 0, 0);         /* textura = 0 */
}
```

O sea: `Debug Disp0` hace que los quads se envíen **sin textura**, y salen
como rectángulos planos grises. Es un visor de **geometría de sprite**, no de
colisión. Sigue siendo útil —muestra la posición y el tamaño de cada parte del
sprite, que se relaciona con el trabajo de offsets del UNI— pero no sirve para
validar hitboxes.

### `CP` es una cruz magenta (marcador de posición)

`g_dbgmenu_flags[0] |= 0x400` (grupo 0, bit 10) dibuja una **cruz magenta**.
Aislado por barrido automático: es el único flag que produce píxeles magenta
(823 contra 0 en el control y en todos los demás). El nombre sugiere "Center
Point"; encaja con un marcador de origen del personaje.

### `Rect` no produce nada visible

Probado solo, y junto a `Debug Disp0`: **cero** diferencia contra el control en
todas las métricas (gris, magenta, rojo, verde, cyan, amarillo). Qué hace
sigue sin saberse. Puede no ser visual, o necesitar un contexto que no se
reprodujo.

### Barrido determinista de los 61 flags — resultado definitivo

Segundo intento, con el método corregido. Herramienta:
`scripts/kofxi/sweep_dbgmenu_flags.py`.

**Lo que arregló el barrido**: el problema era que la ronda terminaba a mitad y
el juego salía de la pantalla de pelea. La solución es fijar **timer, vida y
super en cada iteración**, con las direcciones de `refill.py` (originalmente de
`kofxi_training_lua/kofxi.cht`, ya verificadas contra el juego real). El
"timer infinito" no congela la acción: reescribe `99` en las tres direcciones
del timer (`0x8C131E2C`, `0x8C27CB78`, `0x8C27CB7E`), y con eso la ronda nunca
termina.

Además el barrido **fuerza un ataque con el pad virtual** antes de cada
captura, porque las hitboxes sólo existen durante frames activos: un visor de
cajas no se puede descartar mirando sólo poses de idle.

**El barrido es válido**: el marcador de control (`verde` = 16630, el HUD de
la pelea) quedó con deriva **0** entre el control inicial y el final, o sea que
los 61 flags se midieron en la misma pantalla. El script comprueba esto solo y
avisa si se contamina.

Se validó primero contra los tres casos ya conocidos antes de confiar en él:
reproduce `Debug Disp0` (+67894 gris), `CP` (+600 magenta) y `Rect` (nada).

Resultado, probando los 61 de a uno y con ataque forzado:

| Flag | Efecto |
|---|---|
| `25 Debug Disp0` (g0 b31) | gris **+67480**: quads de sprite sin textura |
| `10 CP` (g0 b10) | magenta **+358**: marcadores anclados al escenario |
| los otros 59 | **ningún cambio visible** |

`32 SEQ DISP` saltó el umbral del detector (amarillo +486, rojo +403) pero
**no se reprodujo** al capturarlo aparte: era el banner de ronda o el texto de
`CREDIT(S)`, no un overlay. Falso positivo.

Aviso de fiabilidad: los índices 12 y 13 (`P Recovery`, `P Max`) dieron todas
las métricas en 0, lo que es imposible (el HUD siempre aporta). La captura
falló ahí, así que esos dos quedan **sin probar**.

### `CP` marca el escenario, no a los personajes

Los marcadores magenta de `CP` **no están sobre los personajes**. Medidas de
la posición del cluster principal en tres capturas sucesivas:

| Captura | Centro del cluster |
|---|---|
| 0 | (21, **551**) |
| 1 | (90, **550**) |
| 2 | sin magenta (se fue de pantalla) |

Se desplaza en horizontal manteniendo la Y, y termina saliendo del cuadro: es
un elemento **anclado al escenario**, que scrollea con la cámara. Un marcador
de personaje cambiaría de Y (saltos, agacharse) y estaría sobre los sprites.
Aparecen además varios clusters sueltos a la vez, consistente con marcadores
sobre objetos del fondo (el escenario tiene NPCs animados: el fotógrafo, los
monos, la gente en el banco).

Qué marca exactamente sigue sin saberse. `CP` podría ser "Camera Point",
"Contact Point" o "Check Point". Confianza **A** en que es del escenario,
**B** en el significado.

### Conclusión: el menú de debug no trae visor de hitboxes

De los 63 flags: 2 no se probaron por destructivos (`Soft Reset`, `Vs Reset`),
2 quedaron sin medir por fallo de captura (`P Recovery`, `P Max`), y de los 59
restantes sólo dos producen algo visible, y **ninguno es un visor de cajas de
colisión**, ni con ataque forzado.

Así que la idea de validar el trabajo de hitboxes con el menú de debug **no
funciona**. Las opciones que quedan son otras: leer las cajas de la RAM
directamente (que es lo que ya hace el trabajo de `docs/research/runtime/`) o
buscar un visor fuera del menú de debug.

Lo que sí sirve de esto:

- **`Debug Disp0`** para ver la geometría y posición de cada parte del sprite,
  que se relaciona con los offsets del UNI.
- **El timer infinito** (`refill.py`) como base para cualquier experimento
  largo en runtime: sin él la ronda termina y se pierde el estado.
- **`scripts/kofxi/sweep_dbgmenu_flags.py`** como herramienta reusable, con el
  control de validez incorporado.

### Nota de método

Los flags **persisten**: nada los limpia por frame, así que basta escribirlos
una vez. `FUN_8c05aff8` togglea `Pause` (grupo 0, bit `0x100`) con una
combinación de botones y usa otro bit como gate de avance de frame, lo que
confirma que estos flags se consultan en el bucle de juego.

## Por qué esto importa para el proyecto

Varias opciones apuntan justo a lo que este repo viene reverseando a mano:

- **`Debug Disp0`** — **no** son hitboxes: son los quads de sprite sin
  textura (probado en el código, ver § Probado en runtime). Sirve igual para
  ver geometría y posición de cada parte del sprite, que se relaciona con los
  offsets del UNI, pero **no** para validar cajas de colisión.
- **`CP`** — marcadores magenta **anclados al escenario**, no a los
  personajes (probado midiendo su desplazamiento). No sirve para hitboxes.
- **El menú de debug NO trae visor de hitboxes.** Barrido determinista de los
  61 flags probables, con ataque forzado: sólo `Debug Disp0` y `CP` hacen algo
  visible.
- **`MEM VIEW`** — visor de memoria integrado.
- **`ACTION TOOL`**, **`SEQ TOOL`**, **`PAL TOOL`** — herramientas de autor
  para acciones, secuencias y paletas. `docs/research/rom/pk-lz-pal.md` ya
  investigó el formato de paletas por fuera.
- **`F_PARA Disp`** — "frame parameters"? Encaja con el trabajo de frame data.
- **`COMMAND LIST`** / **`COMMAND BUFF`** / **`COMMAND DISP`** — buffer de
  inputs, que es lo que `docs/plans/backlog.md` § 9 lista como pendiente
  ("localizar buffer de input en RAM").
- **`Cpu Select`** y **`Stage Select`** — útiles para automatizar capturas de
  runtime sin pilotar menús a mano.

## Cómo seguir

El **mecanismo** está verificado (confianza A). Lo que falta es qué hace cada
opción, y ahora es barato averiguarlo porque se sabe exactamente qué escribir.

1. **Runtime, directo.** Poner el bit con flycast-gdb y mirar la pantalla. Para
   `Rect`, la hipótesis más valiosa:

   ```
   # leer, aplicar OR con 0x800, escribir de vuelta en 0x8C35AB38
   ```

   Ojo: falta saber si el menú se dibuja solo o si `dbgmenu_build_ui` se llama
   sólo desde algún camino concreto. Poner el flag directamente saltea el menú,
   que es justo lo que interesa para probar `Rect`.

2. **Estático, para el menú en sí.** Buscar los callers de `dbgmenu_build_ui`
   (`0x8C05C9C4`) para saber cómo se entra al menú, y los lectores de
   `g_dbgmenu_flags` (`0x8C35AB38`) para ver qué consulta cada bit. Eso da el
   significado de cada opción sin tener que probarlas una por una.

Avisos para el camino 1: `docs/plans/plan_debugging_runtime.md` y la memoria
del proyecto advierten que la sesión de flycast se degrada con las horas
(conviene recargar el savestate antes de depurar) y que las corridas
scripteadas necesitan un `XDG_DATA_HOME` temporal para no borrar la SRAM del
save.

## Estado en el port

`dbgmenu_init_labels` está levantada en `decomp/kofxi/src/dbgmenu.c` y el
test `kofxi_startup` comprueba el circuito completo: `crt_run_init_arrays`
lee la tabla de init, despacha `0x8C05D0D0` por `kofxi_call_void` y verifica
que los nombres queden instalados.

`dbgmenu_build_ui` está analizada y nombrada en Ghidra, pero **no levantada**:
su cuerpo depende de un sistema de widgets que todavía no se mapeó.
