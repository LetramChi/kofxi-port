# Formato UNI — Sistema de Animaciones: estado estructural y runtime

> **Este documento reemplaza el modelo de animación de los docs anteriores**
> (`analisis_UNI.md` §Sección 10, `analisis_animaciones_critico.md`,
> `hallazgo_animaciones_reales.md`). El modelo aquí descrito fue verificado
> **históricamente end-to-end contra runtime real**: **142/142 episodios** de
> acción del framecap de 4800 frames (Ash, Oswald, Shen Woo) reprodujeron
> exactamente los frames que el juego mostró. El framecap no está disponible
> en este checkout, así que esa cifra no es una verificación local reproducible
> hoy. Ver §8 (metodología) y los scripts en `scripts/`.
>
> **Actualización 2 (misma fecha):** se localizó la tabla de despacho
> actionID→Sec4 (es la **Sección 5**, ver §3.5), se refinó la firma de
> registro (§2.1), se identificó el bloque extra del flag 0x8000 (§2.3) y se
> mapeó la estructura de la Sección 18 (§4.5). Resultado histórico: 142/142.

## 1. Resumen ejecutivo

Las animaciones **SÍ existen como entidades discretas en el archivo UNI** —
del orden de **500-600 por personaje** (Oswald: 557 con datos, 637 offsets
únicos). El modelo anterior ("pool de frames sueltos que el engine combina
dinámicamente") era incorrecto.

La cadena completa de ejecución es:

```
actionID (u16, player+0x0EC)
   │
   ├──> Sección 19: tabla actionID -> lista de categorías (state_type)
   │       animDataPtr (+0x200) = sec19 + 0x10 + u16[sec19 + 0x12 + act*2]
   │
   ├──> Sección 18 (sub-tabla 6): pista de "cues" por acción (¿SFX/voz?)
   │       player+0x208 recorre estos registros durante la acción
   │
   └──> Sección 5: TABLA DE DESPACHO actionID -> entrada de Sección 4
           │  entry = u16[sec5 + 0x16 + actionID*4]   (§3.5)
           ▼
        entrada de Sección 4 (script de acción, bytecode 0xA0xx)
           │  player+0x3F8 apunta a la entrada activa
           │  opcode 01 A0 <animID u16> = "reproducir animación animID"
           ▼
        Sección 10: tabla[animID + 1] -> ANIMACIÓN
           │  = secuencia de registros de 20 bytes (uno por frame visual)
           ▼
        registro de frame: duración, tile/sprite, frame_id, hitboxes,
                           velocidad de movimiento, flags de fin/loop
```

`animFrameIndex` (player+0x2A4, **u16**, no u8) NO es un índice a la tabla:
es el **frame_id global** copiado del campo +16 del registro actual.

## 2. Sección 10 — Tabla de animaciones (corregido)

```
Offset    Contenido
0x0000    u32 = 0x400 (1024) — capacidad habitual de la tabla; algunas UNI
          de sistema usan capacidades menores (p.ej. 64)
0x0004    u32 tabla[1]   = offset de la ANIMACIÓN 0   (siempre 0x1004)
0x0008    u32 tabla[2]   = offset de la ANIMACIÓN 1
...
0x1000    u32 tabla[1024]= offset de la ANIMACIÓN 1023
0x1004    datos de animaciones (hasta el fin de la sección)
```

- **Animación k está en `tabla[k+1]`** (offsets relativos al inicio de la sección).
  La tabla ocupa `4 + capacidad*4` bytes; no se debe fijar el límite en 0x1004.
- Tamaño de la animación = `tabla[k+2] - tabla[k+1]` (offsets monótonos; las
  entradas no usadas son alias del mismo offset → ~550 animaciones reales).
- **Errores históricos**: ni "1027 frames", ni "tabla desde byte 4". El fix
  de abril ("offset table starts at byte 4") estaba **equivocado** y desfasaba
  todo en 1. La verificación previa de `tabla[animFrame]` era circular
  (comparaba el archivo contra valores derivados del propio archivo).

### 2.1 Registro de frame (20 bytes + bloques variables)

Cada animación es una secuencia de registros. **Un registro = un frame
visual** de la animación:

```
Offset  Tipo  Campo            Descripción
+0      u8    duration         Duración en ticks (~60fps)
+1      u8    flags            0x20 = primer frame/keyframe (típico)
                               0x80 = ÚLTIMO frame de la animación
                               0x40, 0xA0 = combinaciones vistas
+2      u8    state            0, 1, 2 (el viejo "state_type"; significado fino TBD)
+3      u8    ?                casi siempre 0
+4      u16   flags2           byte bajo ∈ {0x07, 0x0F, 0x47, 0x87, 0x8F}:
                               bits 0-2 SIEMPRE = 1, bits 4-5 SIEMPRE = 0
                               (firma de registro; bits 3/6/7 = flags).
                               Byte alto = más flags (0x10, 0x30, 0x80, 0x84…)
+6      u8    ?
+7      u8    hb_extra         relacionado con hitboxes (0x00/0x0F/0x10/0x1F/0x3F…)
+8      u8    hitbox_mask      bitmask de slots de hitbox DEFINIDOS en este registro.
                               Tras el registro siguen 6 bytes × popcount(mask)
+9      u8    hitbox_active    bitmask de slots ACTIVOS (== hitboxesActive del
                               runtime, player+0x39E; idle = 0x0C ✓)
+10     u16   flags3           0x0100 común; 0x0140, 0x8100, 0xC900…
+12     u16   draw_x           OFFSET X DE DIBUJO del sprite: entero de 10 bits
                               con signo (valor & 0x3FF, bit 0x200 = negativo);
                               los bits 10-15 no son parte del offset y el runtime
                               los ignora (`uni.c:3943-3950`, que escribe
                               word & 0x3FF en slot+0x0C y lo sign-extiende).
                               El sprite nativo (arte mirando a la IZQUIERDA) se
                               dibuja con su borde izquierdo en pivote + draw_x;
                               el borde DELANTERO del personaje queda en -draw_x.
                               RESUELTO 2026-07: coincide con spriteOffsetX del
                               runtime PS2 (+2A8h, rango -101..-9). Validado por
                               silueta contra 1042 attack boxes de 6 personajes:
                               cobertura media 0.84, 0% sin contacto (j.B de
                               King: patada de 144 px con x_off=-81 → pie en
                               +81, caja hasta +72 ✓ wiki hardedge). Los únicos
                               desalineados (~2%) incluyen los slots comunes
                               586/711 (ver §3.5.2); no deben atribuirse a un
                               super concreto de Shen Woo.
                               CORREGIDO 2026-10-19: la lectura con sesgo
                               «valor - 1024» sólo coincide con la del runtime
                               mientras el valor crudo caiga en 0x0200..0x05FF;
                               fuera de ese tramo se salía de [-512, 511] y el
                               ETL descartaba el offset (7.750 registros, 4,5%
                               del corpus). Ver
                               ../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md.
+14     u16   draw_y           OFFSET Y DE DIBUJO: top del sprite sobre el
                               pivote (drawY = pies - draw_y). En poses de pie
                               == alto del sprite (idle: 112 = 64x112 ✓); en
                               aéreos > alto (j.B: 104 con sprite de 80 → pies
                               del sprite 24 px sobre el suelo). Coincide con
                               spriteOffsetY del runtime (+2AAh, -158..-51).
                               También es un entero de 10 bits con signo
                               (`uni.c:3951-3955`); el runtime guarda su negado
                               en slot+0x0E porque su motor dibuja con +y hacia
                               abajo. Aquí (y en el ETL) se usa el signo del
                               visor, por eso 59 registros del corpus con este
                               campo entre 941 y 1023 son offsets negativos
                               pequeños (-83..-1) y no alturas de +900 px.
+16     u16   frame_id+flags   bits 0-9: frame_id (el runtime escribe
                               word & 0x3FF en animFrameIndex +0x2A4) que es A LA
                               VEZ el ÍNDICE DEL SPRITE (Tile Descriptor,
                               Sec11). En los registros normales: TD[frame_id].wu/hu
                               == animPropertyA/B del runtime (Oswald idle:
                               TD[0]=11×17 = 11/17 ✓). bits 10-11: dos flags que
                               el runtime copia a slot+0x15 (`uni.c:3956-3959`).
                               bits 12-15: descriptor_index en la tabla primaria
                               de descriptores, que el runtime escribe en
                               slot+0x18. El «frame_id global > pool de Sec11» y
                               el «bit 12 = primer registro» que describía este
                               documento eran artefactos del parser heurístico
                               (2026-10-19): con la frontera del runtime ningún
                               frame_id sale del pool y el bit 12 sólo aparece
                               en 759 registros (142 de ellos primeros de su
                               animación).
+18     u16   xflags           presencia de bloques extra (ver 2.3)
```

### 2.2 Bloque de hitboxes (inmediatamente tras el registro)

`6 bytes × popcount(hitbox_mask)`, formato confirmado (idéntico al ya
documentado en `analisis_hitbox_mapping.md`):

```
+0  u8  visual_param   (63 = 0x3F típico)
+1  u8  box_id         tipo (boxtypes.lua: 0x01-0x0D vuln, 0x20+ attack…)
+2  u8  y_center       posY runtime = y_center × 2
+3  s8  x_center       posX runtime (con facing)
+4  u8  collision_half_h
+5  u8  collision_half_w
```

Ejemplo verificado byte a byte (Oswald idle): registro con mask 0x0C → 2 cajas
`3F 01 30 00 0C 0C` y `3F 02 17 00 2E 18` = exactamente los hitboxes
(boxID=1, posY=96, 12×12) y (boxID=2, posY=46, 46×24) del runtime.

**Los hitboxes son por-frame y por-animación** (no "2 por frame fijos"): los
frames sin cambios no redefinen cajas (mask=0) y el runtime conserva las
anteriores (comportamiento "sticky" confirmado).

**`collision_half_w=0` con `box_id=0` = caja deliberadamente inactiva**
(confirmado 2026-08-25, `plan_debugging_runtime.md` §19.5, caso Germinal de
Ash). Las cifras del barrido — `box_id=0` con `collision_half_w=0` en
**77.8%** de sus apariciones (3655/4698), contra 2.5%/0.9%/0.5% de
`box_id` 1/2/3 — son de la **tabla de cajas del motor** capturada en
runtime: un slot desactivado se lee `box_id=0` + `half_w=0`, y es el motor
(no el fichero) quien lo apaga durante el frame puntual.

> **Nota (19 octubre 2026).** Con la frontera de registro del runtime el
> barrido del **fichero** da 48342 cajas y ninguna con `box_id=0` ni
> `collision_half_w=0`: el `.UNI` sólo codifica cajas definidas, y el estado
> «apagada» que mide esa estadística es del motor. Además, 49 cajas (de 48342)
> de los slots 0-1 llevan `box_id ≥ 128` en el byte crudo; el runtime lee ese
> campo con `(word >> 8) & 0x7F` en las cajas 0-3 (`uni.c:3968`) y con el byte
> completo en las 4-5 (`uni.c:3986`), así que el parser aplica la misma máscara.
> Las capturas del motor no muestran ningún id ≥ 0x80 en los slots 0-5 (el
> `0xFF` de un slot sin escribir y el `0x9C` de la caja de colisión, que tiene
> otro layout, no cuentan). Ver
> [`sec10-box-id-mask-2026-10-19.md`](../../research/animation/sec10-box-id-mask-2026-10-19.md).

**Gotcha de nombres de campo, no del formato**: la clase `HitboxRect` en
`src/pal_uni_parser.py` tiene nombres de atributo **legacy que NO
corresponden al orden real de bytes** de la tabla de arriba —
`half_width`→en realidad `visual_param` (byte 0), `half_height`→`y_center`
(byte 2), `y_offset`→`x_center` (byte 3). El half-width/half-height REALES
son `extra1`/`extra2` (bytes 4/5). Usar las `@property` corregidas
(`.visual_param`, `.y_center`) o los nombres `extra1`/`extra2` directamente,
nunca asumir que `.half_width`/`.half_height` del dataclass son las cajas
de colisión reales.

### 2.3 Bloques extra (tras los hitboxes)

Tamaño variable indicado por `xflags` (+18). Identificados hasta ahora:

| bit/valor | Tamaño | Contenido |
|-----------|--------|-----------|
| 0x0020    | 2-4 B  | **Velocidad de movimiento** (s16). **Convención de signo RESUELTA 2026-08-22**: positivo = adelante (según facing), negativo = atrás — confirmado en Ash (`animID=1` walk fwd `+789`, `animID=2` walk back `−789`) y en Oswald (`animID=1` walk fwd `+708`, `animID=2` walk back `−708`), cruzado contra la corrección de `act 1`/`act 2` de `plan_debugging_runtime.md` §8.14 (verificada en runtime con el personaje teletransportado al lado opuesto de la pantalla). El ejemplo de Oswald que estaba antes acá (`walk back=+708, walk fwd=−708`) tenía las etiquetas invertidas — mismo tipo de error que el de Sección 19, ya corregido. Ver `plan_debugging_runtime.md` §8.26 para el barrido completo de qué animaciones tienen velocidad. |
| 0x8000    | 4 B    | 4 bytes tipo `05 05 00 40` (¿timing/efecto?). **Confirmado**: saltarlo es necesario para no perder el registro siguiente |
| 0x0077    | relación parcial | el lector `0x8C082D78` despacha dos handlers de nibble 7 × 2 B, pero todavía no está probado que esos 4 B comiencen exactamente en `r.extra` del modelo lógico actual (ver abajo) |
| otros (0x13xx…) | var | aún sin decodificar (proyectiles/spawns en supers) |

#### Lectura runtime confirmada del `xflags` (segundo lector)

El PC `0x8C082F3C` (función `0x8C082D78`) lee una secuencia móvil de
palabras little-endian empezando en el `u16` de `registro+18`. En cada una de
hasta tres iteraciones consume un `u16` y lo reparte en campos de una
estructura temporal; después `0x8C08304C` consume otro `u16` con el mismo
cursor. El contador no es fijo: la primera iteración siempre se intenta y las
siguientes dependen de los bits `0x10`/`0x20` del byte de flags generado en el
preámbulo. Por tanto, `xflags` no es necesariamente el inicio de `r.extra`:
para `0x03A7` (Shen, anim169/seq16) los words observables son
`03A7 007F 0173 8000 ...`, donde los dos siguientes son los 6 bytes de la
caja y el `8000` ya pertenece al bloque extra. Esto confirma el consumo en
runtime, pero **no** asigna todavía semántica de juego a cada nibble de
`xflags` ni determina qué iteraciones se ejecutan para cada valor.

**Registros compactos de continuación (8 bytes):** algunas animaciones
contienen unidades de 8 bytes tras un registro normal, con formato
`tile|0x400 (u16), u16, frame_id (u16, mismos 12 bits), u16 flags` — p. ej.
Oswald anim 85, frame 195: `A4 17 57 00 C3 90 00 80` (tile 0x3A4|0x400,
fid 0xC3=195). Parecen frames que solo cambian el sprite (variante
espejada/flip por el bit 0x400). El parser actual los deja en `extra`.

La segmentación robusta usa la firma: `(byte[+4] & 7) == 7` **y**
`(byte[+4] & 0x30) == 0` (rechaza relleno 0xFF), con nibble alto de
`u16[+16]` ∈ {0,1}, más el salto del bloque 0x8000. El resultado histórico
fue 142/142 episodios; esa cifra se conserva como evidencia de una captura
anterior, pero la captura `framecap_20260408_201428` no está en este checkout
(`frame_base.bin` falta), por lo que `scripts/verify_full_chain.py` no es hoy
una verificación reproducible local.

**Ruta de código de `xflags=0x0077` encontrada (2026-08-25):** el
lector real de Sec10 es la función SH-4 `0x8C082D78`; la lectura del u16
`xflags` ocurre en `0x8C08304C`. El motor separa los nibbles del campo y los
despacha mediante tablas de handlers. Para el nibble `7`, el handler
`0x8C083CF2` lee 2 bytes y retorna tamaño 2; los dos nibbles `7` suman 4 B
en el cursor interno de esa función.

**Advertencia importante:** un experimento que trasladó literalmente esa
regla a `r.extra` y amplió `frame_id` a 12 bits completos fue rechazado por
regresión: Germinal cayó de 59/20 frames (anims 185/186, verificados en vivo)
a 12/3. Esto demuestra que el cursor interno de `0x8C082D78` no coincide de
forma trivial con `20 + 6*popcount(hitbox_mask)` del parser. Las 1027 formas
de 24 bytes siguen siendo evidencia estructural útil, pero no son registros
principales: el mínimo del runtime es 12 B de cabecera + 6 B por descriptor
activo + 2 B de `xflags` (20 B con un solo descriptor activo), sin ninguna
forma canónica de 24 B.

**RESUELTO 2026-10-19:** la frontera de registro dejó de ser una firma. El
parser camina el registro igual que `uni_decode_animation` (`uni.c:3912-4093`:
2 + 10 B, 1-3 descriptores de 6 B, `xflags`, cajas, `second_extras`, handlers
de nibble alto/bajo y cadenas `0x4000`/`0x8000`) y `frame_id` son 10 bits. El
corpus mapeado pasa de 20744 a 23858 animaciones y de 134244 a 174015
registros, todos cerrando exacto en el fin de tabla y con 0 registros fantasma:
las 1027 «formas de 24 B» y los `frame_id` fuera del pool de Sec11 eran
desalineaciones del barrido heurístico. Ver
[sec10-segmentacion-parser-vs-runtime-2026-10-19.md](../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).

**Límite de la segmentación actual:** la firma anterior fue validada contra los
episodios de runtime de Ash/Oswald/Shen; con la frontera del runtime el barrido
del corpus es reproducible registro a registro (0 pérdidas, 0 fantasma, 0 colas
de payload sin atribuir). Lo que sigue abierto es la **semántica** de esos
payloads: las cajas que sólo se deducen de un handler todavía no verificado en
runtime deben marcarse como de confianza baja.

## 3. Sección 4 — Scripts de acción (estructura y bytecode parcial)

```
+0   u16  count            (Ash 213, Oswald 212, Shen 209)
+2   u16  offset[count]    RELATIVOS AL FIN DE LA TABLA (base = 2 + count*2)
base+offset[i] = script de la entrada i
```

Bytecode de opcodes u16 con byte alto `0xA0`:

| Opcode | Args | Significado |
|--------|------|-------------|
| `01 A0` | u16 animID | **Confirmado en la cadena primaria:** referencia a Sec10 tabla[animID+1] |
| `15 A0` / `10 A0` | — | presencia y aridad confirmadas; semántica pendiente |
| `29 A0`, `28 A0` | — | presencia y aridad confirmadas; semántica pendiente |
| `5C A0` | — | terminación estructural confirmada; efecto del intérprete pendiente |
| `1A A0` | u16,u16 | aridad confirmada; condicional/branch todavía no probado |
| `1C A0` | u16×3 | aridad y uso en specials confirmados; campos pendientes |
| `2C A0` | u16,u16 | aridad y uso en multi-fase confirmados; campos pendientes |

Ejemplo (Oswald): idle = `01 A0 00 00 15 A0 29 A0 28 A0 5C A0` ("play anim 0").
act107 tiene 2 fases: `01 A0 07 00 … 2C A0 FF FF 00 00 … 01 A0 08 00 …`
(anim 7, luego anim 8).

**Mapeo actionID → entrada de Sec4**: ver §3.5 — es la **Sección 5**.

## 3.5 Sección 5 — Tabla primaria de despacho de acciones (estructura confirmada)

Localizada por búsqueda anclada con los 142 pares (act → entrada) extraídos
del framecap (`player+0x3F8`): coincidencia histórica **142/142 en los 3
personajes**; el framecap requerido no está disponible en este checkout.

```
+0x00  u16   0x0010 (base, mismo esquema que Sec18/Sec19)
+0x02  14 B  relleno 0xFF
+0x10  u16   0x0283 = 643 (capacidad de acciones)
+0x12  u16   0x0000
+0x14  u16   0x0001
+0x16  registros de 4 bytes indexados por actionID (642 registros):
       +0  u16  índice de entrada en la Sección 4  ← LA TABLA DE DESPACHO
       +2  u8   tipo: 0 = acción nula (entry 0), 1 = acción del personaje,
                2 = acciones altas (sistema/striker, acts ~290+), 4 = (×1)
       +3  u8   ID de slot secuencial (1,2,3…) para acciones tipo 1
                (posible índice a otra tabla; 0 si tipo 0)
```

Ejemplos (idénticos en Ash/Oswald/Shen para acts bajos, lo que confirma la
máquina de estados compartida): act 17→entry 13, act 20→10, act 26→107,
act 27→42, act 87→104. Varias acciones comparten entrada (act 12 y 21→11;
act 15 y 18→14): son versiones ligera/fuerte del mismo movimiento.

Con esto, la cadena estática acción→animación→frames es derivable para las
entradas que pasan por `Sec5 → Sec4 → A001`. Las capturas runtime confirman
una muestra concreta de esa ruta, pero todavía no prueban la semántica de todos
los `A0xx`, ni el alcance de las 59 entradas Sec4 sin enlace detectadas en Ash.
Los dos matices encontrados en 2026-08-23 (`plan_debugging_runtime.md`
§12.12-§12.13/§13) siguen siendo relevantes:

### 3.5.1 Matiz chico — registros `tipo=0` con `entry` real ("fases ocultas")

**Corrección a lo que se creía originalmente** (que `tipo=0` = "sin datos
en el archivo"): un registro `tipo=0` puede tener un `entry` **real y
válido** (no cero) que apunta a un script de Sección 4 con su propio
animID — el `tipo=0` sólo le dice al motor "no despaches este actionID
por input directo", no "no hay datos". Confirmado con Ash: `177`
(Brumaire HK) tiene `entry=127`→animID `128`, que resulta ser el
**mismo** animID que usa `176` (Brumaire HP, `entry=108`→animID `128`)
— HP y HK son visualmente idénticos, sólo cambian propiedades (daño),
así que el archivo no necesita 2 animaciones distintas, sólo 2 entradas
de Sección 4 (probablemente por las propiedades de daño/hitstun
distintas) que casualmente citan la misma animación. Pero `209`
(Germinal, fase de conexión) tiene `entry=135`→animID `186`, **una
animación propia y distinta** de la `185` que usa `208` (arranque) — un
caso genuino de "fase 2 de un movimiento con datos completos en el
archivo (20 frames reales, verificado), pero sin ninguna entrada de
Sección 5 visible que la conecte a un actionID". El motor la alcanza en
runtime saltando directo por código, no por una búsqueda fresca en
Sección 5.

**Barrido de los 40 personajes (`fs_extracted/`, script ad-hoc, no
commiteado — reproducible con `parse_sec5_dispatch`+`parse_sec4_animids`
sobre cada `.UNI`)**: el patrón es **general al roster**, no un caso
aislado de Ash — **394 actionID** con `tipo=0` y `entry≠0` en total.
De esos, **~8 son universales** (mismo actionID en los 40 personajes:
`6, 31, 54, 62, 77, 147, 167, 273` — probablemente mecánicas de sistema
compartidas, sin identificar en vivo todavía) y cada personaje tiene
además **1-3 propios**, casi siempre en el rango de sus especiales/
supers (ej. Shen Woo `224`→animID `183`, con boxes sólo `vulnerable`,
sin hitbox de ataque — parece una fase de aterrizaje/recuperación, no
un golpe extra).

**Implicación práctica para el visor/API**: el ETL
(`webapp/kofxi_web/etl/extractors.py`, `if typ == 0: continue`) salta
estos actionID al construir la tabla `actions` — la animación en sí
**sigue estando completa en la tabla `animations`** (se puede ver
directo pidiendo `/api/characters/{id}/animations/{anim_id}/frames`),
sólo no hay forma de *navegar* hasta ella desde la lista de acciones del
personaje. Es una limitación real del ETL (fácil de arreglar si hace
falta: extender la condición a `if typ == 0 and entry == 0: continue`,
o directamente sacar el filtro), no un problema de datos faltantes.

### 3.5.2 Matiz grande, sin resolver — la mayoría de las animaciones de cada personaje no son alcanzables desde NINGÚN actionID

Investigando el matiz chico (pregunta del usuario: "¿el patrón es
general? ¿la caja larga de un super de Shen Woo tiene que ver?") se
encontró algo bastante más grande: contando cuántos animID de Sección
10 son referenciados desde **cualquier** entrada de Sección 5 (visible
o `tipo=0`), la mayoría **no lo son, para todo el roster probado**:

| Personaje | Animaciones totales (Sec10) | Alcanzables desde Sec5/Sec4 | Huérfanas |
|---|---|---|---|
| Ash Crimson | 504 | 164 | 340 (67%) |
| Oswald | 560 | 196 | 364 (65%) |
| Shen Woo | 507 | 168 | 339 (67%) |
| Elisabeth | 501 | 155 | 346 (69%) |
| Duo Lon | 493 | 149 | 344 (70%) |
| Benimaru | 521 | 159 | 362 (69%) |

**~65-70% de las animaciones de cada personaje no tienen NINGÚN
actionID que las referencie** (ni siquiera una entrada `tipo=0` con
`entry` real como las del matiz chico) — muy por encima de lo que
explicarían las ~394 fases ocultas de arriba. La sospecha inicial se apoyó
en que, para Shen Woo, dos de las cajas de ataque más grandes estaban en
este grupo: animID `711` (`half_w=120, half_h=94`) y `586`
(`half_w=118, half_h=78`). **Corrección 2026-08-25:** no son evidencia
específica del super de Shen. El barrido de los 40 personajes jugables
encuentra exactamente las mismas geometrías en los mismos animID en los 40
(`586` frame 0 y `711` frame 6; también se repiten otros slots comunes
651/712/897). El payload completo varía por personaje, pero esos registros
son claramente parte de una plantilla o banco común. Siguen sin estar
conectados a Sección 5 y falta saber qué mecanismo los usa, pero la etiqueta
anterior de "caja larga del super de Shen" queda descartada.

**Hipótesis sin confirmar** sobre qué son estas ~65-70% de animaciones
huérfanas: animaciones de escenas/win-poses/intro no cubiertas por el
dispatch de combate, variantes de paleta/vestuario, sub-entidades
(proyectiles/asistentes) referenciadas por un mecanismo separado de
Sección 4, o — la más consistente con el resto de este documento —
resueltas a través de las **Secciones 1, 3 y 17**, que son justo las
secciones que quedan pendientes desde siempre en este proyecto.
**Actualización 2026-08-23 (§3.6)**: se desensambló el ejecutable y se
encontró el mecanismo de acceso a estas 3 secciones — sigue sin
decodificarse la semántica completa, pero ya no es una caja
completamente negra.

### 3.6 La Character Descriptor Table encontrada por código, y el mecanismo real de acceso a Sec1/Sec3/Sec17 (2026-08-23)

Primer uso real en este proyecto de desensamblado del ejecutable SH-4
(`docs/plans/plan_debugging_runtime.md` §14/§15 tiene la infraestructura
completa: `scripts/sh4_disasm.py`, `disasm/ax3201p01_full.txt`
gitignored). Método: watchpoint de lectura real (parche de §9.10) sobre
las direcciones RAM en vivo de Sec1/Sec3/Sec17 de Ash (derivadas con
`scripts/locate_uni_sections_live.py`), disparando una variedad de
acciones — **sí hay lecturas reales**, una sola dirección de PC domina
absolutamente todas (`0x8C0BCE94`), sin importar la acción.

**Corrección a la primera lectura del hallazgo** (hecha en caliente
antes de seguir el rastro completo): la interpretación inicial de
`arg1`/`arg2` estaba invertida. La real, confirmada bajando 3 niveles
más de funciones hermanas:

- **`arg1` (u16, truncado a byte) es un selector de "qué personaje/slot
  activo"**, no un índice de frame. Se convierte a un "slot físico" vía
  un array de remapeo de 1 byte por entrada (dirección fija por boot,
  `0x8C35B058` esta sesión: `[02,03,04,ff,ff,ff,05,ff,ff,...]` — sólo
  hay ~4 slots activos casi siempre, el resto es `0xFF` = inválido/no
  cargado).
- Ese slot físico indexa un **array de registros de 152 bytes, uno por
  personaje activo/cargado** (no sólo los 2 en pantalla — también
  compañeros de equipo benqueados, confirma que el motor mantiene la
  data de los hasta 3 miembros de cada equipo resuelta en memoria todo
  el tiempo, no sólo mientras están en pantalla).
- **Cada registro de 152 bytes es, byte a byte, la "Character
  Descriptor Table" ya documentada en `uni_ram_analysis.md` §10 /
  `plan_debugging_runtime.md` §9.9** (la de la firma `0xABE0,0x500,8,8`)
  — **confirmado por primera vez con el layout completo de campos, en
  vivo, cruzando cada puntero contra las direcciones ya conocidas de
  Ash** (`scripts/locate_uni_sections_live.py`):

  ```
  +0x00  Sec1      +0x1C  Sec9      +0x34  Sec15
  +0x04  ?          +0x20  Sec2      +0x38  Sec17   <-- acá vive
  +0x08  Sec4       +0x24  Sec3      +0x3C  Sec18
  +0x0C  Sec5       +0x28  Sec14     +0x40  ?
  +0x10  Sec6       +0x2C  Sec16     +0x44  ?
  +0x14  Sec7       +0x30  Sec13     +0x48  0 (sin usar)
  +0x18  Sec8
  +0x4C-0x50  0xABE00001, valor variable (¿checksum/versión?)
  +0x7C-0x88  firma ya documentada: 0xABE0, 0x500, 8, 8
  +0x8C+   más punteros (no matchean las secciones de ESTE personaje -
           hipótesis sin confirmar: punteros cacheados al oponente)
  ```

  **Sec10, Sec11 y Sec12 NO están en esta tabla** — consistente con
  Sec12 nunca haber sido leída por CPU en ningún watch anterior
  (§9.10-9.12) y con Sec10/11 (animaciones/tiles, las más grandes) muy
  probablemente resueltas por otro camino (vía Sec4/animID directo, no
  por esta tabla genérica).
- **Dirección base confirmada esta sesión**: `0x8C35B1F8` + `slot*152`
  = dirección del campo Sec1 de ese slot; sumando `+0x24` da Sec3,
  `+0x38` da Sec17. Para Ash (slot físico 2 esta sesión): registro
  completo en `0x8C35B328` — cerca pero no igual al `~0x8C35B308` de
  §9.9 (esperado, la dirección absoluta cambia por boot, sólo el
  offset relativo es estable).

**Con esto, `0x8C0BCE94` queda re-descifrada correctamente**: recibe
`(slot_selector: byte, índice: byte 0-3)`. Llama a un "base-getter"
(`0x8C0BCE5C`, hardcodeado para siempre leer el campo `Sec1` del slot)
con `slot_selector` → obtiene la dirección viva de Sec1 del personaje
de ese slot. Con esa base, calcula `Sec1_base + índice*2`, **lee un u16
ahí** (la lectura que dispara el watchpoint), y devuelve
`Sec1_base + ese_u16` — **el mismo algoritmo de dos niveles ya conocido
de Sección 19** (§4), aplicado acá a una tabla de offsets **dentro de
Sec1 misma**, con sólo 4 entradas válidas (`índice` 0-3) vistas hasta
ahora en juego real.

**La función envoltorio `0x8C07D494`** hace
`switch(índice 0-3) { llamar 0x8C0BCE94(slot_selector, case) }` — es
decir, sólo fija qué `índice` (0,1,2 o 3) usar dentro de Sec1, un
detalle de implementación del *caller*, no una selección entre
secciones distintas como se pensó al principio.

**Función hermana `0x8C0BCEE8`** (idéntica en forma a `0x8C0BCE5C`,
mismo array de remapeo `0x8C35B058`, mismo stride 152, pero lee el
campo **Sec3** en vez de Sec1 — literales `0x8C35B21C` en vez de
`0x8C35B1F8`) — usada por la cadena histórica `0x8C0BD30E` → `0x8C0BCF20`
(las "2 funciones hermanas" mencionadas originalmente). Esta cadena
además tiene chequeo de centinela `0xFFFF` (mismo valor "vacío" que ya
se conocía de Sec18/19) antes de tratar el u16 leído como offset válido,
y multiplica el resultado final por 6 (`arg3*6`, un tercer parámetro
propio de esta cadena) — sugiere records de 6 bytes dentro de Sec3, sin
decodificar todavía.

**Lo que sigue faltando** (parcialmente resuelto más abajo): (a) qué
significan los 4 valores de `índice` dentro de Sec1; (b) nombrar los
registros internos de Sec17 y explicar sus variantes de tamaño; (c) los campos sin
identificar (`+0x04`, `+0x40`, `+0x44`, `+0x4C-0x50`, `+0x8C+`); (d)
**qué hace el código con la dirección final calculada — ver §3.7,
resuelto**; (e) los otros 2 hits del watchpoint (`0x8C0FC228`,
`0x8C0320C0`, sólo una vez al arrancar) sin investigar.

El inventario reproducible de Sec17 separa 41 archivos presentes de 2 ausentes.
En Ash los cuatro spans externos miden `1302/14/1302/30`; en `0080_0026.UNI`
la variante mide `1945/23/1945/47`. Los archivos estándar mantienen dos spans
principales de `659` bytes, mientras que los bloques cortos cambian de tamaño.
La captura de Ash lee `Sec17_base+8`, el inicio del primer span. Ver [la
auditoría de Sec17](../../research/animation/uni-sec17-corpus.md).

### 3.7 Qué hace el código con el resultado — Sec1 codifica propiedades extendidas de golpe/efecto (2026-08-23, misma sesión)

**Revisión estructural 2026-09-21:** el mapa de esta sección quedó ampliado
con el desensamblado completo de `0x8C07D114`. La rutina consume los words
`0..9` del registro de 22 bytes, los transforma en offsets de la estructura de
salida y deja `word[10]` (`record+0x14`) sin leer en esta ruta. Los destinos y
las instrucciones fuente están tabulados en [la auditoría reproducible de
consumidores de Sec1](../../research/animation/uni-sec1-consumers.md). La
tabla parcial histórica que sigue se conserva como contexto de la investigación
de agosto; no debe usarse como inventario actual de campos.

La captura runtime existente sigue sin demostrar que esta salida sea una
propiedad de golpe: mostró el mismo ciclo entre idle y un ataque. Por ello el
mapa de lecturas es evidencia de formato y consumo, no una asignación de
semántica de gameplay.

El filtro previo también tiene fuentes confirmadas: el caller lee `player+0xEA`
como selector de slot y `player+0xF7` como desplazamiento para construir
`0x80 >> player+0xF7` antes de probar Sec1[0]. La función de esos campos sigue
sin nombre funcional.

El barrido estático de la imagen descifrada encuentra 67 lecturas y 14
escrituras directas del literal `0x00F7`. La escritura `0x8C07966C` está en la
rutina `0x8C07961E`, que inicializa el mismo objeto en offsets vecinos como
`+0xEA` y `+0xF6` y deja `+0xF7` en cero. Además, diez rutinas del grupo
`0x8C0DCC7A–0x8C0DDEC6` alternan ese campo entre cero y uno y actualizan un
campo común en `+0x498`; son candidatos de actualización de estado, pero aún
falta cruzar sus callers con un player struct. El dispatcher `0x8C0DCAA8`
recibe el objeto en `r4`, limpia bits en `object+0xF8` y despacha la tabla
`0x8C131BA8`, que contiene varios handlers de esta familia. Esto refuerza que
`+0xF7/+0xF8` forman parte de un grupo de estado contiguo, pero no demuestra
por sí solo que el objeto sea el jugador. La pareja `0x8C0DC65A` activa bits en
el mismo campo mediante `0x8C131AA8`, cerrando el ciclo estático de alta y baja.
Ver [la auditoría de accesos a F7](../../research/animation/uni-player-f7-access.md).

El enlace con el registro de descriptores quedó acotado: `0x8C0CAD06` pasa a
`0x8C07961E` el payload tomado de `0x8C27CC0C + 0x1F8*g + 4*s`. Ese inicializador
escribe `+0xDC` y, en el mismo payload, inicializa `+0xEA`, `+0xEC`, `+0xF6` y
`+0xF7` junto con otros campos. Por tanto, `+0xF7` ya está vinculado
estáticamente al Character Descriptor del slot; aún falta observar en runtime
qué instancia concreta usa la ruta de Sec1 durante una acción.

Rastreado el único llamador del wrapper `0x8C07D494` (`bsr` directo
desde `0x8C07CE38`, un solo call site en todo el ejecutable). Cadena
completa, con offsets del struct del personaje encontrados en el
camino (ninguno documentado antes en este proyecto):

1. **`arg1` del wrapper sale de `player+0xEA`** (u16) — no es el
   actionID (`+0xEC`, 2 bytes después), es un campo nuevo, sin
   identificar más allá de "alimenta el slot-selector de la Character
   Descriptor Table" (§3.6).
2. Con el puntero resuelto (`índice`=0, vía el wrapper), el caller lee
   el u16 ahí y lo compara contra el centinela `0xFFFF` (ya conocido) —
   si no es centinela, entra a un **loop que escanea entradas de 2
   bytes** (avanzando de a `+2`) filtrando cada una contra un bitmask:
   `mask = 0x0080 >> player[+0xF7]` (byte nuevo, sin identificar — el
   código hace `neg` + `shad`, equivalente a un shift dinámico de
   0-7 posiciones), y sigue escaneando mientras `(entrada & mask) == 0`
   — **selecciona la primera entrada cuyo bit correspondiente a
   `player+0xF7` esté prendido**. Huele a filtro por facing/dirección o
   por un sub-estado de 3 bits.
3. **De la entrada encontrada, se toma el BYTE ALTO** (`entrada >> 8`)
   como índice, y se llama **de nuevo a `0x8C0BCE94`, esta vez con
   `índice=4` fijo** (no 0-3 como el wrapper) — confirma que Sec1 tiene
   **al menos 5 sub-tablas internas** (`índice` 0-4), no sólo 4.
4. Ese quinto sub-índice resuelve un **array con header de conteo**
   (`u16` = cantidad de registros) seguido de **registros de 22 bytes
   cada uno (11 campos u16)**, indexado por el byte-alto del paso 3
   (`índice_registro * 22`, con chequeo de límites contra el conteo).
5. **El registro completo se desempaqueta campo a campo, con
   extracción de sub-bits, en una struct de salida** (probablemente
   una "propiedad de golpe/efecto" en memoria del motor, no en
   ninguna sección del archivo):

   ```
   campo[0] (u16)  -> sin usar directo (sólo avanza el puntero)
   campo[1] (u16)  -> byte bajo -> output+0x04
   campo[2] (u16)  -> byte alto -> output+0x0A
                   -> bits [5:4] (>>4 & 0xF) -> output+0x24 (36)
                   -> bits [3:2] (>>2 & 0x3) -> output+0x0C
                   -> byte bajo & 0x3        -> output+0x21 (33)
   campo[3] (u16)  -> bit 0x4000 -> si prendido, OR 0x0100 en output+0x0E (flags)
                   -> bits [6:5] (>>5 & 0x1F) -> output+0x22 (34)
                   -> bit 0x2000 -> (visto pero no seguido más allá, mismo patrón que 0x4000)
   ```

   (los campos 4-10 del registro de 22B no se terminaron de rastrear —
   el patrón ya es inequívoco a esta altura).

**Conclusión preliminar (revisar lo de abajo antes de confiar en
esto)**: el registro de 22 bytes / 11 campos tiene la forma clásica de
una tabla de propiedades empaquetadas en bits — pero la captura en
vivo (§3.8) **complica esta hipótesis**, no la confirma.

### 3.8 Captura en vivo (2026-08-23, mismo día) — el patrón NO cambia con el personaje ni con el ataque, hipótesis de "hit-properties" en duda

Con `scripts/capture_sec1_shen2.py` (breakpoint en `0x8C07CE98`, justo
después de que retorna `0x8C07D114` — la struct de salida es
literalmente `r15` del caller en ese momento) se capturaron valores
reales dos veces: Ash en idle, y **Shen Woo** (traído al campo con el
truco de tag del usuario — ver §3.9) en idle y golpeando `LP` real
(confirmado con `pad.py`, `actionID` pasó a `89` de verdad).

**Resultado, honesto**: la secuencia de valores capturados es **idéntica
byte a byte entre Ash-idle, Shen-idle y Shen-golpeando-LP** — un ciclo
que se repite con período ~21 capturas (`86,86,54,54,48,48,38,38,38,
39,39,39,39,4,4,4,4,4,4,8,8,86,...`), sin importar personaje ni acción.
Esto **no es lo que se esperaría de una tabla de propiedades de golpe**
(debería cambiar al menos entre idle y atacando) — más bien tiene pinta
de un **timer/ciclo genérico de sistema** (efecto visual de fondo,
parpadeo, algo no ligado a combate) que pasa a estar en el camino de
`player+0xEA`/`+0xF7` por una coincidencia de implementación, no porque
sea realmente "por personaje".

**Conclusión revisada, más honesta que la de §3.7**: el MECANISMO de
acceso (Character Descriptor Table, dos niveles de offset-table dentro
de Sec1, records de 22 bytes) está sólidamente confirmado y es real.
Pero la HIPÓTESIS de que este dato específico sea "propiedades
extendidas de golpe/hitbox" **no se sostiene con la evidencia en vivo
recolectada** — puede ser: (a) que este `PC`/call-site específico
(`0x8C07CE38`→wrapper→índice 0) sea un uso genérico no relacionado a
combate, y la conexión real con hitboxes esté en **otro call site
distinto de `0x8C0BCE94`** que no se enumeró (sólo se buscó **un**
lugar que llama al wrapper `0x8C07D494` — `0x8C0BCE94` en sí puede
tener más llamadores directos, sin buscar); o (b) que la sospecha
original de "extra hitbox" simplemente no viva en Sec1 vía este
camino. **No se resolvió cuál de las dos.**

### 3.9 Truco del usuario para traer a Shen Woo al campo sin character select — dato clave para reusar

No hay ningún savestate con Shen Woo cargado (`kofxi.state`/`_1`/`_2`/`_3`
son char select, leader select, Ash/Oswald y Malin/Benimaru). El
usuario aportó la solución sin necesidad de navegar character select a
ciegas (§12.9, abandonado): **en `kofxi_2.state`, el equipo de Ash
tiene a Shen Woo en la 3ª posición, y el equipo de Oswald lo tiene en
la 2ª** — así que un **Tag Out** normal (ver §12.10/`COMMON_ACTION_LABELS`,
input `AC`/`BD` = `LP+HP`/`LK+HK`) trae a Shen directo:

- **Del lado de Ash**: `B+D` (`LK+HK`, botones `BTN_SOUTH`+`BTN_EAST`)
  trae a Shen Woo (posición 3) directo — confirmado en vivo esta
  sesión, secuencia `66→67→87` completa (~40-60 frames reales vía
  `wait_frames`), con Shen apareciendo en un **slot nuevo del
  `playerTablePtr`** (`0x8C198944` esta sesión, **no** en la dirección
  fija de Ash `0x8C196D3C` — esa queda marcada "en banca" `facing=0x3e`
  para siempre; hay que re-escanear `playerTablePtr` completo después
  del tag para encontrar el slot nuevo, mismo método que
  `find_active_players.py`).
- **Del lado de Oswald**: `A+C` (`LP+HP`) trae a Shen Woo (posición 2)
  — dato del usuario, no probado en vivo todavía esta sesión.
- **Técnica de input que sí funcionó**: los dos botones en **un solo
  mensaje de socket** a `pad_seq.py` (`p.send(f'{LK}:1\n{HK}:1')`,
  simultaneidad real) — un intento previo con "acorde creciente"
  (`LK` primero, `HK` unos frames después) sólo dio el `LK` suelto
  (`92`, Standing LK), el mismo problema de "primer botón gana" ya
  documentado en §12.7/§12.12 para Sans-Culottes.

**Reusable para la próxima**: este truco destraba probar CUALQUIER cosa
con Shen Woo (o, cambiando qué posición ocupa cada personaje al armar
el equipo, con cualquier otro miembro del roster) sin tener que
resolver la navegación a ciegas de character select.

## 4. Sección 19 — Tabla de categorías por acción (estructura confirmada)

```
+0    u16  base (= 0x10)
+2    u16  ? (0x49E en Ash, 0xFFFF en Oswald)
+0x10 u16  0x0100 (¿capacidad 256?)
+0x12 u16  tabla[actionID]  → offset relativo a base (0x10)
registro = sec19[0x10 + tabla[act]] : lista de bytes terminada en 0xFF
```

Verificado 45/45 acciones: `animDataPtr (+0x200) = sec19 + 0x10 + tabla[act]`.

El registro contiene la(s) **categoría(s) de la acción** (lo que el runtime
PS2 llamaba actionCategory/state_type), una por fase:

```
act 0 → [00]        idle          act 90 → [49 7A]  = 73,122 (special B + EX)
act 1 → [01]        walk fwd      act 93 → [4B 7A]  = 75,122 (special D + EX)
act 2 → [02]        walk back     act 186→ [39 7A]  = 57,122 (cinemática + EX)
act 8 → [20]        attack 32     act 107→ [61 79 66 79] multi-fase
```

> **Corrección 2026-08-22**: la fila de `act 1`/`act 2` estaba invertida.
> Confirmado en runtime sosteniendo sólo una dirección (sin botón) y
> repitiendo la prueba con el personaje teletransportado al lado opuesto
> de la pantalla (facing invertido): la dirección que apunta hacia el
> oponente siempre da `actionID=1` (walk fwd) y la contraria siempre da
> `actionID=2` (walk back) — es relativo al facing, no a la pantalla. Ver
> `plan_debugging_runtime.md` §8.14.

(0x79/0x7A = 121/122 funcionan como modificador EX/super de la fase anterior.)

## 4.5 Sección 18 — Estructura general y pista de cues por acción

La Sección 18 (~12 KB) usa el mismo header `10 00` y contiene **6 sub-tablas**
cuyos offsets (relativos a base 0x10) están en `+0x10`:

```
u16[6] @ +0x10:  0x000C, 0x0B4C, 0x0B7C, 0x0BFC, 0x23FE, 0x2BF8
→ sub-tablas absolutas en 0x1C, 0xB5C, 0xB8C, 0xC0C, 0x240E, 0x2C08 (Oswald)
```

- **Sub-tabla 1** (0x1C, ~2.8 KB): registros de 6 bytes; el patrón por defecto
  se repite (`2C 5A A0 E6 00 00` en Oswald, `2C 48 A0 F0 00 00` en Ash) —
  semántica pendiente (¿dimensiones/offsets de sprite por defecto?).
- **Sub-tabla 6** (0x2C08, ~1.1 KB): otra tabla estilo Sec19
  (u16 capacidad=0x100 + offsets u16) que apunta a **registros delimitados
  por 0xFF** (1-4 bytes: pares tipo `00 50`, `10 4A 00`, valores sueltos).
  El puntero runtime `player+0x208` **recorre estos registros durante la
  acción** (cursor avanza ~1 byte/frame). Hipótesis: pista de cues
  (efectos de sonido/voz/efectos visuales) por acción. También aparecen
  secuencias de bytes altos (0x88-0x9E) que podrían ser texto codificado.
- `player+0x250` apunta a otra zona fija de la sub-tabla 6 (casi constante).

## 5. animFrameIndex y el espacio global de frame_id

- `+0x2A4` es **u16** (los docs viejos lo leían como u8 — por eso los
  "frames 235-242 OUT OF RANGE" y los rangos truncados en 255).
- Los frame_id son globales por personaje (Oswald llega a ~513; 12 bits).
- Sirve como "número de frame" del personaje completo; probablemente indexa
  tablas por-frame en otras secciones (Sec1: 360 entradas ×4 en Oswald,
  Sec5, Sec18 — pendiente §9).

## 6. Punteros runtime del player struct (framecap Flycast)

| Offset | Apunta a | Comportamiento |
|--------|----------|----------------|
| +0x200 | Sec19    | registro de categoría de la acción actual (avanza por fase) |
| +0x208 | Sec18    | datos extendidos (durante specials/strikers) |
| +0x250 | Sec18    | ídem, casi constante |
| +0x3F8 | Sec4     | **inicio de la entrada de script activa** |
| +0x3FC | Sec4     | posición actual dentro del script (cursor) |
| +0x478 | Sec4     | constante por personaje (¿entrada por defecto?) |
| +0x29C | (u16, sin sección) | **frame timer de estado** (no de sprite-frame): frames transcurridos desde que empezó la acción actual (`actionID` de +0xEC). Sube monótono mientras dure la acción, sin resetear entre cambios de `animFrameIndex` ni entre vueltas de loop de animación; sólo resetea (a un valor bajo) cuando cambia `actionID`. Confirmado en runtime 2026-08-22, ver `plan_debugging_runtime.md` §8.12. |
| +0x000 | (u16, sin sección) | **posición X absoluta** en el escenario (no confundir con `spriteOffsetX` de +0x2A8, que es el anclaje de *dibujo* del sprite). Espejada en +0x00A/+0x00E/+0x012/+0x03C. Confirmado por teletransporte visual, `plan_debugging_runtime.md` §8.10.2. |
| +0x002 | (u16, sin sección) | **posición Y absoluta**, convención pantalla (menor = más arriba). Mismo cluster de mirrors que X, 2 bytes después de cada uno: +0x00C/+0x010/+0x014/+0x03E. Confirmado en runtime 2026-08-22 con la parábola de un salto (baseline en el piso, mínimo en el pico, vuelve exacto al aterrizar), `plan_debugging_runtime.md` §8.15. |
| +0x01E | (s16, sin sección) | **velocidad vertical** (no posición): positiva al iniciar un salto, cruza cero en el pico del arco, negativa cayendo, resetea a 0 al aterrizar. `plan_debugging_runtime.md` §8.15. |

actionID en +0x0EC es **u16** (se observaron acts 257-382).

## 7. Qué significa esto para el viewer

> **Implementado:** existe un viewer v2 funcional en `/anims` del editor web
> (`python src/uni_editor.py rom_samples` → http://127.0.0.1:8272/anims).
> Cómo probarlo y plan de fases: `docs/plans/plan_viewer_animaciones_v2.md`.

1. **Lista de animaciones**: iterar `tabla[k+1]` de Sec10 (k = 0..1023,
   saltando alias). Cada una es una animación seleccionable (580 en Ash y
   23858 en los 43 ficheros con la frontera del runtime; antes ~500 «reales»).
2. **Frames**: registros de tamaño variable (`2 + 10 B` + 6 B por descriptor
   activo + `xflags` + cajas + handlers); sprite = `frame_id` (`+16`, bits 0-9) →
   Tile Descriptor de Sec11 (pipeline de sprites ya funciona al 100%). `+12`/`+14`
   son los offsets de dibujo x/y.
3. **Timing**: `duration` por registro; reproducir a 60fps.
4. **Hitboxes**: bloque tras cada registro (mask +8); persistencia con
   mask +9. Posicionamiento con las fórmulas ya confirmadas (×2, facing).
5. **Nombres/acciones**: actionID → Sec5[0x16+act*4] → entrada Sec4 →
   animIDs es derivable estáticamente para la cadena primaria. Las categorías
   humanas (idle, walk, attack, special A-D, super…) salen de Sec19. Esto
   permite un selector de animaciones agrupado por acción con etiquetas, pero
   no cierra las entradas Sec4 sin enlace ni la semántica de todos sus opcodes.
6. El viejo `parse_frame_table()` debe reemplazarse: index base equivocado,
   sub-entries malinterpretadas (eran frames, no capas), hitboxes fijos en
   +20..31 (en realidad bloque variable tras cada registro).

## 8. Metodología y evidencia

| Evidencia | Fuente | Resultado |
|-----------|--------|-----------|
| Fórmula Sec19 | framecap 4800 frames (animDataPtr de 6 slots) | 45/45 acciones ✓ |
| Bytecode Sec4 | dumps + punteros +0x3F8/+0x3FC | offsets relativos confirmados (idle = base+0x02 = +0x1AE ✓) |
| **Tabla de despacho Sec5** | búsqueda anclada con 142 pares act→entry del framecap | resultado histórico: **142/142 en los 3 personajes**; captura no disponible localmente |
| Modelo Sec10 | cadena completa act→Sec5→Sec4→animID→frames vs animFrame runtime | resultado histórico: **142/142 episodios**; requiere recuperar el framecap para reproducirlo |
| Hitboxes | anim_log.ndjson (300 frames Oswald, 7 slots/frame) | bytes exactos localizados en registros ✓ |
| Velocidad | registros walk back/fwd | ±708 simétrico ✓ |
| Sec18 sub-tabla 6 | targets de +0x208 del framecap | estructura identificada; cursor recorre registros 0xFF-delimitados ✓ |

Scripts reproducibles (en `scripts/`):

- `research_uni_format.py` — primeras hipótesis H1/H2
- `trace_framecap_anim.py` — traza animDataPtr/actionID/animFrame del framecap
- `probe_sec19_animids.py` — decodificación y verificación de Sec19
- `dump_sec4.py` — dump de scripts de Sec4
- `scan_player_ptrs.py` — escaneo de punteros del player struct al UNI
- `dump_sec10_frames.py`, `dump_anim_raw.py` — dumps crudos de Sec10
- `derive_extra_rule.py` — correlación de tamaños de bloques extra
- `verify_full_chain.py` — verificación end-to-end histórica (142/142); requiere
  `memorysnapshots/sessions/framecap_20260408_201428/frame_base.bin` y sus deltas
- `extract_runtime_maps.py` — extrae mapeos empíricos del framecap a JSON
  (`runtime_maps.json`: act→entrada Sec4, act→targets Sec18/Sec19)
- `hunt_act_dispatch2.py` — búsqueda anclada que localizó la tabla en Sec5

## 9. Pendientes

Experimentos offline posteriores sobre los 43 UNI: ver
[resultados estructurales](../../research/animation/uni-experiment-findings.md).
Incluyen cabeceras sin entrada de configuración, capacidad Sec10 de 64 en
`0083_0028.UNI`, tablas candidatas de scripts Sec6/Sec8 y cobertura de spans.
La descripción de capacidad 1024 de §2 corresponde al roster habitual, no a
todas las variantes de archivo UNI.

1. ~~Tabla actionID → entrada Sec4~~ → **RESUELTO: Sección 5** (§3.5).
2. ~~Falsos positivos de segmentación (4/142)~~ → **RESUELTO**: firma
   refinada `(b&7)==7 && (b&0x30)==0` + salto del bloque 0x8000 (resultado
   histórico 142/142; requiere recuperar el framecap para reproducirse).
3. **Registros compactos de 8 bytes** (§2.3): decodificar formalmente
   (tile|0x400 + frame_id); hoy quedan en `extra` y son raros.
4. **Semántica fina**: +14 u16 del registro, byte +2 (state 0/1/2), flags2/
   flags3, opcode args de Sec4 (1A/1C/2C), byte b3 de Sec5 (¿índice de cue?).
5. **Sec18**: semántica de las sub-tablas 1-5 y del contenido de los cues
   de la sub-tabla 6 (¿IDs de SFX/voz? ¿texto codificado en bytes 0x88-0x9E?).
6. **Secciones 1, 3, 17**: **parcialmente resuelto 2026-08-23, ver
   §3.6** — desensamblando + watchpoint en vivo se confirmó que se
   accede vía la ya-conocida Character Descriptor Table (registro de
   152 bytes por personaje activo, layout completo de campos ahora
   mapeado: Sec1 en +0x00, Sec3 en +0x24, Sec17 en +0x38, junto con
   Sec2/4-9/13-16/18 — Sec10/11/12 NO están en esta tabla) usando el
   mismo algoritmo de dos niveles que Sec19 (`base + tabla_offsets[
   índice]`) para leer un sub-índice DENTRO de Sec1 (0-3 visto en
   juego real). Sin decodificar todavía: qué significan esos 4
   sub-índices, y si Sec3/Sec17 se leen con el mismo mecanismo (se
   encontró una función hermana con la forma exacta pero apuntando a
   Sec3, sin confirmar en vivo que se ejecute).
7. ~~Sentido del signo de la velocidad (+708 en walk back) vs facing~~ →
   **RESUELTO 2026-08-22**: positivo=adelante, negativo=atrás (§2.3).
8. **~65-70% de las animaciones de Sección 10 de cada personaje no son
   alcanzables desde ningún actionID de Sección 5** (§3.5.2, encontrado
   2026-08-23) — probablemente relacionado con las Secciones 1/3/17 del
   ítem 6 (§3.6) — mecanismo de acceso ya encontrado, semántica todavía
   no.
