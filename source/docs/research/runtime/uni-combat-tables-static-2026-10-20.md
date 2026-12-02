# Dos tablas de combate que viven **en el UNI** (20-oct-2026)

> Hallazgo: el motor no construye estas tablas al arrancar, **las copia desde el
> propio UNI**. Se pueden extraer de forma estática para los 40 personajes, sin
> necesidad de runtime ni de la máquina con display.
>
> Herramienta: `scripts/uni_combat_tables.py`.

## 1. La tabla de clases por acción (la que gobierna las cancelaciones)

`uni_action_classification` (`0x8C0B6388`, `decomp/kofxi/src/uni.c:344`) hace:

```c
row    = read8(0x8C35B058 + selector);        // clasificador charID -> fila
base   = read32(0x8C35B1FC + row*0x98);        // bloque de metadatos del personaje
offset = read16(base + (variant & 0xFF)*2);    // una entrada por variante (actor+0xF7)
if (offset == 0xFFFF) offset = read16(base);
base  += offset;
base  += read16(base);
raw    = read8(base + 80 + (action & 0xFFFF)); // <- el byte de clase de la acción
raw    = read8(0x8C111630 + (raw >> 4));       // nibble alto -> clase de contexto
```

El **bloque de metadatos** (`0x8C35B1FC`) es una **copia byte a byte del bloque
de configuración del UNI** (la sección 0, la que empieza en `config_offset`).
El doble indirección es exactamente el puntero a offset + el offset a offset
que el runtime resuelve dentro de ese bloque.

Y el byte de clase de la acción está en:

```text
config_offset
  + u16(config_offset)                                   // 16 en Ash
  + u16(config_offset + 16)                              // 4 en Ash
  + 80 + acción
```

Es decir: **dentro del propio UNI, en su bloque de configuración, hay una tabla
de un byte por acción** (642 acciones en Ash) cuyo nibble alto indexa la tabla
global `0x8C111630`.

### Verificación

Extraído estáticamente del UNI de Ash y contrastado con las clases ya
confirmadas en runtime (nota SEM-01,
`docs/research/runtime/sem01-clases-accion-2026-10-19.md`):

| acción | clase runtime | clase leída del UNI |
|---:|---:|---:|
| 0, 1, 4, 5, 6, 87 | 0x00 | 0x00 ✓ |
| 29, 30, 308 | 0x10 | 0x10 ✓ |
| 89, 91, 92, 94, 95, 98, 176 | 0x20 | 0x20 ✓ |
| 186 | 0x30 | 0x30 ✓ |
| 188 | 0x40 | 0x40 ✓ |
| 195 | 0x60 | 0x60 ✓ |

Y con **Shen Woo** (otro personaje, `0008_0002.UNI`), 24 acciones de las
confirmadas en runtime: **24/24 coinciden**, incluidas las dos de clase `0x50`
(216 y 217) y la `0x30` (184).

Además, la comparación con una imagen de RAM del runtime
(`artifacts/uni-decomp/ash-versus/f3-ash-b-block-manual-c-2026-10-09/capture-90-ash-b-block-attempt.ram`)
da **copia idéntica** del bloque de configuración y **tabla de clases idéntica**
byte a byte (`scripts/uni_combat_tables.py --verify-ram`).

### Variantes

La tabla depende de la **variante** (`actor+0xF7`). Ash tiene **dos**
variantes: la 0 usa el offset `u16(config)` = 16 y la 1 el offset 1916; el resto
del roster tiene una sola. La variante 1 de Ash difiere de la 0 en algunas
acciones (por ejemplo la 188), lo que explica la discrepancia que la nota de
cancelaciones ya sospechaba.

## 2. La tabla de parámetros de 18 bytes (la que lee el daño)

`uni_read_external_combat_parameter` (`0x8C0BCFEE`, `uni.c:4218`) hace:

```c
base  = uni_resolve_external_parameter(selector, 0);  // tabla + u16(tabla)
base += record * 18;                                  // registros de 18 bytes
valor = read8(base + (campo ^ 1));                    // bytes cruzados
```

La **tabla** (`0x8C35B21C`) es, en RAM, una copia de la **Sec3 del UNI**: el
directorio de u16 de Sec3 está al principio de la tabla y los datos de las doce
secuencias van a continuación. Confirmado byte a byte:

```text
u16 en la tabla en RAM : [26, 1178, 1202, 1208, 1256, 1352, 1360, 1376, 1388, 1396, 1406, 1410, 65535]
directorio de Sec3     : [26, 1178, 1202, 1208, 1256, 1352, 1360, 1376, 1388, 1396, 1406, 1410, 65535]  ✓ idénticos
```

La **Sec3 secuencia 0** son **64 registros de 18 bytes** (1152 bytes exactos) y
es la tabla que usa el daño: el campo 2 de cada registro es el **daño base**
con `category = 0`.

El registro 1 es el que lee el receptor (`parameter_byte`) y es la **Sec3
secuencia 1** del personaje (18 bytes + 6 de cola): confirmado con los siete
personajes de la nota de daño
(`docs/research/runtime/damage-parameter-table-study-2026-10-19.md`).

### Verificación contra el daño medido

Las trazas de `KOFXI_C_DAMAGE_TRACE=1` dan el `base` y el `record_index` de
cada golpe:

| golpe | `record_index` | `base` runtime | campo 2 del registro en el UNI |
|---|---:|---:|---:|
| acción 88 (close LP) | 0 | 4 | **4** ✓ |
| acción 91 (close LK) | 6 | 7 | **7** ✓ |
| acción 91 vs Benimaru | 6 | 7 | **7** ✓ |
| acción 91 vs Gato | 6 | 7 | **7** ✓ |
| acción 91 vs Oswald | 6 | 7 | **7** ✓ |

### Qué son los 64 registros

Los 64 registros de Ash se agrupan de seis en seis (los 12 slots de acción) y
el **campo 0** es una familia de movimiento:

| registros | campo 0 | daño base (campo 2) |
|---|---:|---|
| 0-5 | 0 | 4, 7, 7, 7, 7, 4 |
| 6-11 | 4 | 7, 8, 7, 7, 7, 4 |
| 12-17 | 1 | 12, 13, 12, 12, 13, 12 |
| 18-23 | 5 | 12, 14, 12, 12, 13, 13 |
| 24-29 | 0/4/1 | 6, 6, 11, 11, 14, 12 |
| 30-35 | 1/5 | 11, 5, 16, 11, 11, 10 |
| 36-44 | 5/2/6 | 9, 11, 10, 8, 10, 10, 6, 10, 8 |
| 45-63 | varios | proyectiles, agarres y finales |

El **campo 3** es siempre el campo 2 + 1 (el valor de la categoría 1), y los
campos 10-11 son el campo 2 con un offset por personaje (ya se veía en la tabla
de la nota de daño: campo 10-11 = 100/102/103/105 según el personaje).

Esto da, **estáticamente**, el daño base por acción de los 40 personajes sin
tirar ni un solo golpe.

## 3. El mapeo acción → registro: está en **Sec17**

El `record_index` que el motor pasa a `uni_combat_compute_damage_effect` (el
`sp+8` de la llamada, ver `uni_manual.cpp:238`) **no** es el actionID: la
acción 91 usa el registro 6 y la acción 88 el registro 0.

La tabla que lo codifica es la **segunda tabla de Sec17**, un byte por acción:

| personaje | Sec17 | 1ª tabla | 2ª tabla (registro de daño) |
|---|---:|---|---|
| Ash | 2656 B | 24..1323 | **1340..2639** |
| Shen Woo | 1344 B | 24..669 | **686..1331** |
| Kula | 1376 B | 24..685 | **702..1363** |

En Ash, la 2ª tabla empieza tras un relleno de `0xFF` y va hasta el `0xFF`
final: 1299 entradas, una por actionID.

### Cómo se encontró

Buscando en todo el UNI la huella de los `record_index` medidos en runtime
(`88→0, 89→1, 90→5, 91→6, 92→7, 93→11, 94→12, 95→13, 96→17, 97→18, 98→19,
99→23`) **sólo hay dos candidatos** en el fichero, y los dos están en Sec17
(offsets 1340 y 1983); el resto de secciones no tiene ninguno.

### Verificación

Las 12 normales de Ash medidas en runtime (`KOFXI_C_DAMAGE_TRACE=1`) dan un
`record_index` que **coincide exactamente** con la tabla, y el `base` medido
coincide con el campo 2 del registro:

| acción | registro (Sec17) | `base` runtime | campo 2 del registro |
|---:|---:|---:|---:|
| 88 close LP | 0 | 4 | **4** ✓ |
| 89 LP lejos | 1 | — | 7 |
| 90 crouch LP | 5 | — | 4 |
| 91 close LK | 6 | 7 | **7** ✓ |
| 92 LK lejos | 7 | — | 8 |
| 93 crouch LK | 11 | — | 4 |
| 94 close HP | 12 | 12 | **12** ✓ |
| 95 HP lejos | 13 | — | 13 |
| 96 crouch HP | 17 | — | 12 |
| 97 close HK | 18 | 12 | **12** ✓ |
| 98 HK lejos | 19 | — | 14 |
| 99 crouch HK | 23 | — | 13 |

El mismo `record_index` se mide en **otros personajes** (Shen Woo: 89→1,
92→7, 95→13, 98→19; Kula: 97→18; Kyo: 94→12), o sea que la tabla de Sec17 es
**compartida por el roster** (los actionID bajos son los slots comunes) mientras
que los registros de 18 bytes son **por personaje**.

### Consecuencia: el daño base se lee estáticamente

Con las tres piezas —la tabla de Sec17 (acción → registro), la Sec3 seq0 del
personaje (registro → valores) y el contrato de bytes cruzados— el **daño base
de cualquier acción se puede calcular leyendo sólo el UNI**, sin runtime:

```text
daño_base(acción) = campo_2( registro[ Sec17_2ª_tabla[acción] ] )
```

Para Ash: 88→4, 89→7, 90→4, 91→7, 92→8, 93→4, 94→12, 95→13, 96→12,
97→12, 98→14, 99→13. Para Shen Woo: 88→5, 91→5, 94→13, 97→13.

El `parameter_byte` del receptor y las escalas (`receiver_scale`,
`bucket_scale`) siguen viniendo del estado de la partida, así que el **daño
final** necesita runtime; pero el **daño base del personaje** ya no.

### El mapeo acción → registro, medido completo

La tabla de Sec17 no es una conjetura: para las **12 normales de Ash** el
`record_index` que el motor pasa a la fórmula de daño coincide con el byte de la
tabla, y el `base` medido coincide con el campo 2 del registro.

| acción | movimiento | `record_index` medido | byte de la tabla | `base` medido | campo 2 |
|---:|---|---:|---:|---:|---:|
| 88 | close LP | 0 | 0 | 4 | **4** |
| 89 | LP lejos | 1 | 1 | 7 | **7** |
| 90 | crouch LP | 5 | 5 | 4 | **4** |
| 91 | close LK | 6 | 6 | 7 | **7** |
| 92 | LK lejos | 7 | 7 | 8 | **8** |
| 93 | crouch LK | 11 | 11 | 4 | **4** |
| 94 | close HP | 12 | 12 | 12 | **12** |
| 95 | HP lejos | 13 | 13 | 13 | **13** |
| 96 | crouch HP | 17 | 17 | 12 | **12** |
| 97 | close HK | 18 | 18 | 12 | **12** |
| 98 | HK lejos | 19 | 19 | 14 | **14** |
| 99 | crouch HK | 23 | 23 | 13 | **13** |

**12/12** coinciden las dos cosas: el registro elegido y el valor. La tabla de
Sec17 es la tabla de parámetros de combate por acción, y el `record_index` que el
guest pasa es su índice.

Con esto la cadena de daño queda cerrada de punta a punta y **todo** el frame
data de un personaje es legible en su propio UNI:

```text
acción → Sec17 → registro → campo 2   = daño base
                  → campo 6 - 1         = hitstun
```

### Lo que sigue abierto

- La **1ª tabla de Sec17** (24..1323 en Ash) es un índice por acción con
  valores {0, 4, 8, 16, 40, 41, 71, 72, 80, 136, 168, 169, 200}: parece un
  índice de animación o de entrada de Sec4, no la tabla de clases. Falta
  nombrarla.
  **Avance (21-oct-2026):** es un **byte por acción** (1299 entradas, una por
  actionID, como la 2ª) que **agrupa las acciones**: 12 valores para 1299
  acciones. Las acciones del mismo grupo comparten un mismo script de Sec4 y
  de animación. Ejemplos en Ash: 88/89/90 (los tres LP) → grupo 8;
  91/92/93 (los tres LK) → grupo 136; 94 y 96 (close HP y crouch HP) → grupo
  41; 97 y 99 → grupo 169. 543 acciones tienen grupo 0 (las que no tienen
  script propio) y 99 tienen grupo propio.
  El **3.er bloque** de la cabecera de la Sec17 (16..659, 643 B) es el
  directorio de esos grupos: sus entradas apuntan a datos de la **Sec10**
  (offsets 1028, 10280, 43048…), o sea a bloques de animación compartidos.
  Falta el nombre exacto del concepto, pero la estructura ya está: es el
  **índice de animación compartida por acción**.
- La razón por la que el original daba 6/4/5 donde el recomp da 7.

### El `category` de la fórmula de daño: es el MODO del golpe (21-oct-2026)

El `category` que la fórmula de daño usa para elegir el campo del registro
**no** es la categoría de Sec19 del visor, sino el **modo** con el que el
resolvedor (`0x8C0AD8AE`) despacha el golpe. El guest mapea el modo al campo
así (`0x8C0A500C`, `build/recomp/games/kofxi/gen/kofxi_part_09.cpp`):

```text
0x8c0a5020: cmp/eq #0,r0   -> categoria 0 -> r6 = 2   (campo 2)
0x8c0a5026: cmp/eq #1,r0   -> categoria 1 -> r6 = 3   (campo 3)
0x8c0a502a: cmp/eq #2,r0   -> categoria 2 -> r6 = 8   (campo 8)
0x8c0a502e: cmp/eq #3,r0   -> categoria 3 -> r6 = 8   (campo 8)
```

y los tres modos del resolvedor son:

| modo | rama | campo | qué es |
|---:|---|---:|---|
| 0 | golpe normal | 2 | el daño base (el que ya se mide y publica) |
| 1 | **rama guardada** | 3 | el daño del bloqueo |
| 2 | rama alternativa | 8 | (no se ha medido) |

O sea: **el "campo 3 para category=1 y campo 8 para category=2|3" de la nota
anterior no es una propiedad por acción, es el modo del golpe**, y por eso no
se puede leer de la Sec17. La Sec19 (las categorías del visor) es otra cosa:
son 49, 53, 73, 75, 122, 146, 164… y no intervienen en la fórmula de daño.

**Consecuencia para el bloqueo**: el daño de bloqueo sale del campo 2 (byte 3
del registro) con la escala del receptor, y el blockstun del campo 6 (byte 7).
Verificado 3/3 en
[`block-damage-blockstun-2026-10-21.md`](block-damage-blockstun-2026-10-21.md).

## Receta

```bash
# una tabla de un personaje
python3 scripts/uni_combat_tables.py ash --json /tmp/ash.json

# el roster entero
python3 scripts/uni_combat_tables.py --all --out-dir artifacts/uni-tables

# contraste contra una imagen de RAM del runtime
python3 scripts/uni_combat_tables.py ash --verify-ram captura.ram
```
