# Investigación de Archivos ROM — PK, LZ y PAL

## Resumen

Este documento presenta los resultados de la investigación sobre los archivos
nuevos en `rom_samples/`, enfocándose en los formatos **PK**, **LZ** y **PAL**.
Se incluyen además los formatos auxiliares **PVR** y **PVP** que están
estrechamente relacionados con los archivos LZ.

## Inventario de Archivos Nuevos

| Archivo | Tamaño | Formato | Contenido |
|---------|--------|---------|-----------|
| `0580_FACE.PAL` | 20,480 B | PAL (ARGB1555) | Paletas de retratos faciales |
| `0581_Fix.pvp` | 48 B | PVPL (16 colores) | Paleta escala de grises para Fix |
| `0582_Fix.pvr` | 131,104 B | PVR (GBIX+PVRT) | Textura Fix 512×512 4bpp |
| `0611_meswine.mes` | 66,362 B | MES | Mensajes/textos (victoria) |
| `0661_ps_000.lz` | 626,710 B | LZ→PVR | Player Select textura principal |
| `0668_ps_c_00.lz` | 34,195 B | LZ→PVR | Player Select cursor/mini |
| `0873_rating.lz` | 77,323 B | LZ→MAZ | Pantalla de clasificación (rating) |
| `0905_ST_00_DT.pk` | 9,454 B | PK (archivo pack) | Stage 00 tabla de datos |
| `0906_ST_00_GP.lz` | 1,012,828 B | LZ→multi | Stage 00 gráficos (con PVPL interna) |
| `0929_warning.lz` | 108,130 B | LZ→MAZ | Pantalla de advertencia |
| `0930_win_000.lz` | 176,440 B | LZ→PVR | Victoria textura principal |
| `0931_win_b_00.lz` | 266,692 B | LZ→MAZ | Victoria fondo |
| `0940_win_c_l_00.lz` | 91,705 B | LZ→MAZ | Victoria efecto luz izquierda |
| `0980_win_c_M_00.lz` | 44,077 B | LZ→MAZ | Victoria efecto luz medio |

---

## 1. Formato PK — Archivos Pack/Contenedor

### Archivo analizado: `0905_ST_00_DT.pk` (9,454 bytes)

### Estructura General

```
Offset  Tamaño  Contenido
0x00    4       Cantidad de entradas (u32 LE)
0x04    N×4     Tabla de índice (N entradas de 4 bytes cada una)
var     var     Relleno con 0xFF hasta el primer bloque de datos
var     var     Bloques de datos de cada entrada
```

### Tabla de Índice

Cada entrada del índice tiene 4 bytes:

```
Offset  Tamaño  Contenido
0x00    2       Offset absoluto al bloque de datos (u16 LE)
0x02    2       Identificador de entrada (u16 LE)
```

Los identificadores son secuenciales en incrementos de 256: 0, 256, 512, 768,
1024, 1280, 1536, 1792. Esto sugiere un sistema de categorías o "secciones"
donde cada categoría puede contener hasta 256 sub-elementos.

### Contenido del PK `ST_00_DT` (Stage 00 Data Table)

| Entrada | Offset | ID | Tamaño | Descripción |
|---------|--------|----|--------|-------------|
| 0 | 0x0040 | 0 | 2,560 B | Tabla de offsets + parámetros de escena (colores RGB, coordenadas) |
| 1 | 0x0A40 | 256 | 192 B | Mapeo de índices de animación (0-17 en grupos de 4) |
| 2 | 0x0B00 | 512 | 384 B | Tabla de comandos (sub-offsets + opcodes estilo A0/bytecode) |
| 3 | 0x0C80 | 768 | 32 B | Datos constantes (6 valores, relleno con 0x0200) |
| 4 | 0x0CA0 | 1024 | 1,024 B | 71 entradas de coordenadas/layout (posicionamiento de escenario) |
| 5 | 0x10A0 | 1280 | 4,768 B | Datos de renderizado 640×480 — escena principal |
| 6 | 0x2340 | 1536 | 224 B | Datos de renderizado 640×480 — layer secundaria |
| 7 | 0x2420 | 1792 | 206 B | Datos de renderizado 640×480 — layer terciaria |

### Observaciones del formato PK

- Los **nombres de archivo** sugieren: `ST` = Stage, `00` = índice del stage,
  `DT` = Data Table, `GP` = Graphics Pack
- Las **entradas 5-7** comienzan con `80 02 E0 01` = **640×480** (resolución
  de pantalla del Atomiswave), confirmando que son datos de renderizado
- Los **opcodes A0/C0** en las entradas 2 y 5-7 son consistentes con el
  sistema de bytecodes encontrado en los archivos UNI (ver `analisis_UNI.md`)
- La **entrada 1** contiene valores 0-17 repetidos en grupos de 4, lo que
  podría ser un mapeo de frames de animación por dirección (4 frames × 18 tiles)
- La **entrada 4** con 71 coordenadas sugiere posiciones de sprites individuales
  del escenario (decoraciones, personajes de fondo, etc.)
- El archivo PK complementa al archivo GP.lz del mismo stage: PK contiene la
  lógica/layout mientras GP contiene las texturas gráficas

### Posible uso

El formato PK es una **tabla de datos de escenario** que describe:
1. Cómo componer las capas del fondo del stage
2. Posiciones y animaciones de elementos decorativos
3. Parámetros de renderizado (colores, coordenadas, bytecodes)

Estos datos se combinan con las texturas comprimidas del archivo `.lz`
correspondiente (ej: `0906_ST_00_GP.lz`) para renderizar el escenario completo.

---

## 2. Formato LZ — Texturas Comprimidas LZSS

### Estructura del Header

```
Offset  Tamaño  Contenido
0x00    2       u16 LE — componente bajo del tamaño descomprimido
0x02    2       u16 LE — cantidad de páginas de 64KB
0x04    var     Datos comprimidos LZSS
```

> El tamaño descomprimido se puede interpretar de dos formas equivalentes:
> - Como **u32 LE** directo: `decompressed_size = u32_at(0x00)`
> - Como **fórmula**: `decompressed_size = u16[0] + u16[1] × 65536`
>
> Ambas dan el mismo resultado. La interpretación como u16 pares revela la
> estructura interna: un header de N bytes + M páginas de 64KB de datos de textura.

### Sub-tipos de Archivos LZ

Se identificaron **tres variantes** de archivos LZ basándose en el contenido
descomprimido:

#### Tipo 1: LZ→PVR (GBIX+PVRT)

Archivos que descomprimen a texturas PowerVR estándar con cabeceras GBIX+PVRT.

| Archivo | Comprimido | Descomprimido | Ratio | Contenido probable |
|---------|-----------|---------------|-------|--------------------|
| `0597_HOW_ASH_000.lz` | 29,713 B | 131,104 B | 4.4× | Demo Ash página 1 (512×256 8bpp) |
| `0599_HOW_ASH_001.lz` | 30,127 B | 131,104 B | 4.4× | Demo Ash página 2 |
| `0600_HOW_ASH_002.lz` | 10,786 B | 65,568 B | 6.1× | Demo Ash página 3 (256×256 8bpp) |
| `0661_ps_000.lz` | 626,710 B | 2,097,184 B | 3.3× | Player Select principal (multi-textura) |
| `0668_ps_c_00.lz` | 34,195 B | 65,568 B | 1.9× | Player Select cursor/indicador |
| `0930_win_000.lz` | 176,440 B | 1,048,608 B | 5.9× | Victoria textura principal |

Se identifica por la presencia de `GBIX` en los primeros bytes del stream
comprimido. El header GBIX u16[0] es siempre `0x0020` (32 bytes de cabecera).

#### Tipo 2: LZ→MAZ (Multi-textura)

Archivos que descomprimen a un formato contenedor que empieza con `maz`.

| Archivo | Comprimido | Descomprimido | Ratio | Contenido probable |
|---------|-----------|---------------|-------|--------------------|
| `0873_rating.lz` | 77,323 B | 655,424 B | 8.5× | Pantalla de clasificación |
| `0929_warning.lz` | 108,130 B | 655,424 B | 6.1× | Pantalla de advertencia |
| `0931_win_b_00.lz` | 266,692 B | 589,888 B | 2.2× | Victoria fondo |
| `0940_win_c_l_00.lz` | 91,705 B | 393,280 B | 4.3× | Victoria efecto izquierda |
| `0980_win_c_M_00.lz` | 44,077 B | 196,672 B | 4.5× | Victoria efecto medio |

Se identifica por `maz` en los datos comprimidos cerca del offset 5.
El header u16[0] es `0x0040` (64 bytes de cabecera). El formato "MAZ"
probablemente contenga múltiples texturas empaquetadas con un header propio.

Algunos de estos archivos contienen **nombres embebidos** visibles en los datos
comprimidos: `rating`, `warning`, `Win_Nb`, `Win_c_l`, `win_c_M` — confirmando
su función.

#### Tipo 3: LZ→Multi-recurso

Archivos complejos con múltiples recursos incluyendo paletas embebidas.

| Archivo | Comprimido | Descomprimido | Ratio | Contenido probable |
|---------|-----------|---------------|-------|--------------------|
| `0906_ST_00_GP.lz` | 1,012,828 B | 1,573,634 B | 1.6× | Stage 00 graphics pack |

Este archivo es especial: contiene paletas PVPL embebidas junto con datos de
texturas. Su u16[0] = `0x0302` (770 bytes de header) sugiere un formato
contenedor más complejo con tabla de offsets interna a múltiples texturas de
escenario.

### Algoritmo de Compresión LZSS

Los archivos LZ utilizan compresión **LZSS** con los siguientes parámetros
conocidos:

| Parámetro | Valor |
|-----------|-------|
| Ventana deslizante | 4096 bytes |
| Posición inicial | 0xFEE (estándar arcade) |
| Flag byte | procesado bit a bit |
| Back-reference | 2 bytes: 12-bit offset + 4-bit length |
| Largo mínimo match | 3 bytes (a verificar, podría ser 2) |

```
Back-reference encoding:
  b0 = primer byte
  b1 = segundo byte
  offset = b0 | ((b1 & 0xF0) << 4)    (12 bits, 0-4095)
  length = (b1 & 0x0F) + MIN_MATCH     (3-18 bytes)
```

> **Estado provisional:** el decoder de `src/lz_tool.py` reproduce byte a byte
> los `.dec` históricos disponibles, pero esos `.dec` fueron generados por la
> propia herramienta y por tanto no son una validación independiente del
> algoritmo. La extracción masiva demuestra que el parser no se bloquea, no
> que todos los parámetros (offset del stream, semántica del wrapper o cola de
> padding) sean definitivos. La cabecera de 32 bits parece indicar la capacidad
> lógica del buffer; el stream puede omitir su cola, pero esto debe contrastarse
> con una carga observada en runtime.

> **CORRECCIÓN 2026-08-27 — bit de flag invertido.** El sentido del bit de
> flag en `decompress_lzss`/`compress_lzss` estaba al revés: el código tenía
> `bit=1 → literal`, pero al tracear token por token contra `0929_warning.lz`
> y `0597_HOW_ASH_000.lz` (script ad-hoc, no commiteado), `bit=0 → literal`
> es la única convención que decodifica **"maz" y "GBIX" limpios en la
> posición 0** — firmas de formato externas y conocidas, no derivadas de esta
> investigación. Con la convención vieja, esos primeros bytes salían como una
> cadena de back-references contra una ventana vacía (basura). Se corrigió en
> ambos sentidos (decoder y encoder, incluyendo `compress_lzss_fast`) y el
> roundtrip compress→decompress se sigue verificando OK.
>
> Con el fix, re-extrayendo los 303 `.lz`: **116 arrancan con `GBIX` limpio y
> 38 con `maz` limpio** (154/303, ~51%) contra 0 antes. La razón
> emitido/declarado subió a una mediana de 74% (antes se documentaba caso por
> caso, ej. 78% para `next_stage.lz`, pero con la convención vieja — ese
> número puede no ser comparable). 95 archivos (31%) ya decodifican >95% del
> tamaño declarado.
>
> **Sigue sin cerrar**: en los casos probados a fondo (`0929_warning.lz`,
> `0666_ps_002_2p_1.lz`) la cadena `PVRT` aparece **verbatim en los bytes
> crudos comprimidos**, muy cerca del inicio (ej. offset 18 de
> `0666_ps_002_2p_1.lz`, justo después de `GBIX`+size), pero el decoder
> **no llega a reproducirla** en su salida — la decodificación se desincroniza
> en algún punto entre el header GBIX y ahí, o el offset real del stream
> comprimido no es 0x04 (retoma la hipótesis ya documentada de un preámbulo
> sin comprimir de tamaño variable antes del stream LZSS real). Tampoco se
> logró renderizar ningún `.dec` como imagen reconocible todavía
> (`lz_tool.py render` no encuentra `PVRT` en ninguno de los archivos
> probados). El fix del bit es una mejora real y verificable, no el cierre
> del caso.

> **Búsqueda del preámbulo (2026-08-27) — sin resultado.** Se buscó
> sistemáticamente dónde arranca el stream comprimido real:
> - La hipótesis "`u16[0]` = tamaño de header sin comprimir" **no generaliza**:
>   para `0597_HOW_ASH_000.lz` da 32 (encaja con la hipótesis ya anotada por
>   `lz_tool.py info` como "stream candidato 0x20"), pero para
>   `0666_ps_002_2p_1.lz` da `u16[0]=8224` — **igual al tamaño total
>   declarado** (`u16[1]=0`), lo que haría que "todo el archivo sea header"
>   si se aplicara la misma regla. `u16[0]`/`u16[1]` son probablemente solo
>   la palabra baja/alta del tamaño de 32 bits, sin significado de "tamaño de
>   header" — la coincidencia con 32 en el caso de Ash fue casualidad.
> - Se hizo una búsqueda exhaustiva de parámetros (bit literal 0/1, orden de
>   bits LSB/MSB, 3 fórmulas de offset/length distintas, `MIN_MATCH` 2 o 3,
>   posición inicial de ventana `0xFEE`/`0x000`/`0xFF0`) puntuando cada
>   combinación por si reproduce `GBIX`+`PVRT` en la salida. **Ninguna
>   combinación de las 36 probadas reproduce `PVRT`** — todas paran en el
>   mismo punto: justo donde deberían ir `'V'`/`'R'`, el flag byte real indica
>   un token de match (no literal), consumiendo esos dos bytes como
>   offset/length en vez de copiarlos tal cual.
> - Se generaron previews de diagnóstico (gris, twiddled, saltando 0/32/64
>   bytes de header, tamaños 128/256/512) para `warning.lz`, `ps_002_2p_1.lz`
>   y `HOW_ASH_000.lz`: **ninguna muestra una forma reconocible**, todas dan
>   ruido puro.
> - **Conclusión honesta**: el fix del bit de flag es una mejora real y
>   verificada (GBIX/maz limpios, mejor ratio emitido/declarado), pero no
>   alcanza para reconstruir una imagen. El problema restante parece
>   estructural, no un parámetro más para ajustar por prueba y error — la
>   vía con más chance de cerrarlo es ubicar la rutina real de descompresión
>   en el ejecutable SH-4 (ya sugerido en "Pistas para el análisis del
>   ejecutable" más abajo) y leer el algoritmo verdadero, en vez de seguir
>   adivinando parámetros contra la caja negra.

### Convención de Nombres de Archivos LZ

| Prefijo | Significado | Ejemplo |
|---------|-------------|---------|
| `ps_` | Player Select (selección de personaje) | `ps_000`, `ps_c_00` |
| `win_` | Win/Victoria | `win_000`, `win_b_00` |
| `win_c_` | Win effect/color | `win_c_l_00`, `win_c_M_00` |
| `HOW_` | How to Play (tutorial) | `HOW_ASH_000` |
| `ST_` | Stage (escenario) | `ST_00_GP`, `ST_00_DT` |
| `rating` | Pantalla de clasificación | `rating` |
| `warning` | Pantalla de advertencia | `warning` |

El sufijo `_00` indica variante o personaje/stage índice 0.

---

## 3. Formato PAL — Paleta FACE

### Archivo analizado: `0580_FACE.PAL` (20,480 bytes)

### Estructura

Igual que los archivos PAL de personajes (sin header, datos crudos ARGB1555)
pero **significativamente más grande**:

| Característica | PAL personaje | FACE.PAL |
|---------------|---------------|----------|
| Tamaño | 6,144 B | 20,480 B |
| Colores totales | 3,072 | 10,240 |
| Sub-paletas (×16) | 192 | 640 |
| Con color 0 transp. | ~187 | 40 |

### Contenido de la paleta

La primera sub-paleta contiene tonos oscuros predominantemente rojos/marrones,
característicos de retratos faciales con tonos de piel:

```
Color  0: RGBA(  0,  0,255,  0)  ← Transparente (chroma key azul)
Color  1: RGBA(  0,  0, 33,255)  ← Azul muy oscuro
Color  2: RGBA(  8,  8,  8,255)  ← Negro/sombra
...
Color 15: RGBA( 74,  0, 16,255)  ← Rojo oscuro
```

### Uso probable

FACE.PAL se usa para los **retratos faciales de personajes** en las pantallas
de selección, victoria, o HUD del juego. Las 640 sub-paletas de 16 colores
podrían distribuirse así:

- **~40 personajes** × **16 variantes de color** (costumes) = 640 paletas
- Cada retrato facial usa una sub-paleta de 16 colores (4bpp)
- Los retratos faciales serían texturas 4bpp indexadas almacenadas en algún
  archivo LZ o PVR acompañante

> **Diferencia clave:** Mientras que los PAL de personajes (`0003_0000.PAL` etc.)
> tienen ~187 paletas con transparencia en color 0, FACE.PAL tiene solo 40
> paletas transparentes. Esto sugiere que las 40 paletas transparentes
> corresponden a los retratos base de cada personaje, y las otras 600 son
> variaciones de color (cada una con color 0 opaco → fondo sólido o efecto
> especial).

### Dónde se usa

Basándose en el índice del filesystem (`0580`), FACE.PAL está ubicado cerca de
los archivos de UI del sistema:
- `0581_Fix.pvp` — paleta del Fix (overlay de UI)
- `0582_Fix.pvr` — textura Fix (números de vida, barras, nombres)

Esto confirma que FACE.PAL es parte del **sistema de UI** del juego, usado
probablemente en la pantalla de selección de personaje junto con texturas
comprimidas en los archivos `ps_*.lz`.

---

## 4. Formatos Auxiliares

### 4.1 PVR — Texturas PowerVR (GBIX+PVRT)

Formato de textura nativo del GPU PowerVR usado en Dreamcast/Naomi/Atomiswave.

```
Sección GBIX (16 bytes):
  +00  "GBIX"          (4 bytes magic)
  +04  data_size = 8   (u32 LE)
  +08  global_index    (u32 LE — ID único de la textura)
  +0C  padding          (4 bytes)

Sección PVRT (16 bytes header + pixel data):
  +00  "PVRT"          (4 bytes magic)
  +04  data_size       (u32 LE — tamaño de datos restantes)
  +08  color_format    (u8 — 0=ARGB1555, 5=4bpp, 6=8bpp)
  +09  data_type       (u8 — 1=twiddled, 5=4bpp_pal, 7=8bpp_pal)
  +0A  padding         (2 bytes)
  +0C  width           (u16 LE)
  +0E  height          (u16 LE)
  +10  pixel_data      (variable)
```

**Ejemplo verificado:** `0582_Fix.pvr` (512×512, 4bpp paletizado twiddled)
renderizado exitosamente con paleta de `0581_Fix.pvp`.

**Twiddling:** Las texturas PowerVR usan orden Morton (Z-order curve) para
optimizar acceso de caché del GPU. Los píxeles no están almacenados
linealmente sino en un patrón fractal que intercala los bits X e Y de las
coordenadas.

### 4.2 PVP — Paletas PowerVR (PVPL)

Paletas para texturas PVR. Pueden tener 16 o 256 colores.

```
+00  "PVPL"        (4 bytes magic)
+04  data_size     (u32 LE)
+08  metadata      (8 bytes)
+10  color_data    (N × 2 bytes ARGB1555)
```

| PVP | Colores | Tipo | Uso |
|-----|---------|------|-----|
| `0581_Fix.pvp` | 16 | Escala de grises | Textura Fix (UI overlay) |
| `0598_HOW_ASH_000.pvp` | 256 | Color | Texturas demo Ash |

### 4.3 MES — Mensajes de Texto

El archivo `0611_meswine.mes` (66,362 bytes) contiene mensajes/textos del
juego. Comienza con una tabla de offsets (u32 LE) que apuntan a cadenas de
texto individuales. El nombre "meswine" sugiere mensajes de victoria ("win").

---

## 5. Relaciones entre Archivos

### Grupos de Assets por Función

```
┌─────────────────────────────────────────────────────────┐
│              Player Select (Selección de Personaje)      │
├─────────────────────────────────────────────────────────┤
│  0580_FACE.PAL        ── Paletas de retratos (640×16)   │
│  0661_ps_000.lz       ── Textura principal (2MB decomp) │
│  0668_ps_c_00.lz      ── Cursor/indicador (64KB decomp) │
└─────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────┐
│              Stage 00 (Escenario)                        │
├─────────────────────────────────────────────────────────┤
│  0905_ST_00_DT.pk     ── Datos/layout del escenario     │
│  0906_ST_00_GP.lz     ── Gráficos del escenario (1.5MB) │
│        └── contiene PVPL embebida                       │
└─────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────┐
│              Pantallas de Victoria                        │
├─────────────────────────────────────────────────────────┤
│  0611_meswine.mes     ── Textos de victoria             │
│  0930_win_000.lz      ── Textura principal victoria     │
│  0931_win_b_00.lz     ── Fondo de victoria              │
│  0940_win_c_l_00.lz   ── Efecto de luz izquierda       │
│  0980_win_c_M_00.lz   ── Efecto de luz medio           │
└─────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────┐
│              UI del Sistema (Fix Layer)                   │
├─────────────────────────────────────────────────────────┤
│  0581_Fix.pvp         ── Paleta Fix (16 colores grises) │
│  0582_Fix.pvr         ── Textura Fix 512×512 4bpp      │
│  0873_rating.lz       ── Pantalla de rating             │
│  0929_warning.lz      ── Pantalla de advertencia        │
└─────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────┐
│              Demo/Tutorial (How to Play)                  │
├─────────────────────────────────────────────────────────┤
│  0597_HOW_ASH_000.lz  ── Atlas 512×256 (ya documentado) │
│  0598_HOW_ASH_000.pvp ── Paleta compartida 256 colores  │
│  0599_HOW_ASH_001.lz  ── Atlas 512×256                  │
│  0600_HOW_ASH_002.lz  ── Atlas 256×256                  │
└─────────────────────────────────────────────────────────┘
```

---

## 6. Herramienta de Análisis

Se creó `src/lz_tool.py` para analizar y trabajar con estos archivos:

```bash
# Ver información de cualquier archivo
python3 src/lz_tool.py info rom_samples/0905_ST_00_DT.pk
python3 src/lz_tool.py info rom_samples/0661_ps_000.lz
python3 src/lz_tool.py info rom_samples/0580_FACE.PAL
python3 src/lz_tool.py info rom_samples/0582_Fix.pvr

# Escanear todos los .lz de un directorio
python3 src/lz_tool.py scan rom_samples/

# Intentar descomprimir un archivo .lz
python3 src/lz_tool.py decompress rom_samples/demos/0597_HOW_ASH_000.lz

# Renderizar un PVR con su paleta
python3 src/lz_tool.py render rom_samples/0582_Fix.pvr rom_samples/0581_Fix.pvp
```

---

## 7. Trabajo Pendiente

### Para completar la extracción de imágenes de archivos LZ

1. **Confirmar la rutina LZSS en runtime** — El decoder coincide con salidas
   históricas autogeneradas, pero aún falta una referencia independiente.
   Hay que localizar la rutina equivalente en el
   ejecutable SH-4 (`ax3201p01.fmem1.dec_original`) y capturar durante Flycast
   la dirección destino y el tamaño real de una carga como `0614_next_stage`.
   Eso permitirá confirmar qué parte del buffer lógico se usa y si los 0x20
   bytes iniciales/cola omitida tienen significado adicional.

2. **Investigar formato MAZ** — Los archivos que descomprimen con prefijo "maz"
   requieren entender su estructura de contenedor interno.

3. **Investigar contenedor ST_GP** — El formato multi-recurso del Stage Graphics
   Pack necesita documentar su tabla de offsets y estructura de sub-recursos.

4. **Vincular FACE.PAL** — Identificar qué texturas usan las paletas de
   FACE.PAL (probablemente en los archivos `ps_*.lz` de Player Select).

### Pistas para el análisis del ejecutable

- La constante `0xFEE` aparece múltiples veces en el ejecutable pero mayormente
  en tablas de datos. Se necesita buscar la rutina de descompresión por su
  patrón de instrucciones SH-4 (lectura de flag byte + loop de 8 bits +
  branch condicional + copia literal o back-reference).

- El ejecutable contiene módulos del framework SYSTEM_X de SNK. La rutina de
  descompresión LZSS probablemente está en uno de los módulos `sx_*`.

---

## Apéndice: Resumen de Formatos

| Extensión | Header | Compresión | Colores | Uso |
|-----------|--------|------------|---------|-----|
| `.PAL` | Ninguno | No | 16/pal, ARGB1555 | Paletas de personajes/UI (4bpp) |
| `.pvp` | "PVPL" | No | 16 o 256, ARGB1555 | Paletas de texturas PVR |
| `.pvr` | "GBIX"+"PVRT" | No | Indexado 4/8bpp | Texturas PowerVR |
| `.lz` | u32 tamaño | LZSS | Depende del contenido | Texturas comprimidas |
| `.pk` | u32 count | No | N/A | Contenedor de datos de escenario |
| `.mes` | Tabla offsets | No | N/A | Cadenas de texto del juego |

## Caso de interfaz: `0614_next_stage.lz`

El archivo asociado a la transición Order Select → carga de pelea se pudo
descomprimir con `src/lz_tool.py` sin cambiar el algoritmo:

```text
entrada:       59.521 bytes
header u32 LE: 0x00040020 = 262.176 bytes (buffer lógico)
salida emitida:204.404 bytes
```

La salida comienza con el mismo patrón de bytes indexados y ceros que los
`.dec` de interfaces ya validados. La diferencia entre el tamaño declarado y
la salida no indica un algoritmo distinto: el compresor omite la cola de
padding/cero del buffer lógico. El mismo comportamiento se observa en los
`.dec` de referencia (por ejemplo, `0597_HOW_ASH_000.dec` mide 96.489 bytes
aunque su cabecera `.lz` declara 131.104).

Artefacto generado para inspección: `/tmp/next_stage.dec`. Comando reproducible:

```bash
python3 src/lz_tool.py decompress fs_extracted/0614_next_stage.lz -o /tmp/next_stage.dec
```

Conclusión provisional: el decoder actual puede recorrer `0614_next_stage.lz`
sin quedar sin tokens, pero esto no prueba que consuma el stream desde el
offset correcto ni que produzca exactamente el buffer usado por el juego. El
tamaño de cabecera se comporta como capacidad del buffer en esta hipótesis,
no como cantidad obligatoria de bytes emitidos.

La fórmula **sugiere** una geometría lógica si se interpreta
`decompressed_size - 0x20` como bytes de píxeles indexados: en `0614` daría
`0x40000` (posible 512×512, 8 bpp) y en `0615_Niji1` `0x8000` (posible
256×128, 8 bpp). Esto aún no está confirmado por runtime. El `.dec` contiene
el payload indexado/twiddled sin una cabecera PVR completa ni paleta local,
por lo que para renderizarlo hace falta asociar la paleta y layout usados por
la pantalla.

## Extracción masiva y roundtrip

`src/lz_tool.py` incluye el comando `extract`, que recorre una raíz,
descomprime todos los `.lz` y conserva los subdirectorios:

```bash
python3 src/lz_tool.py extract fs_extracted -o lz_decompressed
```

La extracción actual produjo 303 archivos `.dec` (68 MiB), sin errores. El
encoder también es compatible con el decoder: para `0614_next_stage.lz`, la
salida descomprimida mide 204.404 bytes, se recomprimió a 48.079 bytes y al
volver a descomprimir coincidió byte a byte. El encoder no intenta reproducir
el mismo tamaño comprimido del juego; garantiza el mismo payload al decodificar.

## Primera comprobación en Flycast (2026-08-26)

Se cargó `kofxi_2.state` y se capturó la RAM principal (16 MiB) y la VRAM
(8 MiB) en tres puntos: después de cargar el state, en Order Select y en la
pelea. La búsqueda byte a byte del payload de `0614_next_stage.dec` no halló
una copia completa en RAM. En VRAM tampoco apareció una cabecera `GBIX` o
`PVRT`, ni una coincidencia larga inequívoca del payload. Esto **no refuta** el
LZSS: una carga gráfica puede pasar por un buffer temporal y luego sufrir
conversión/twiddling antes de quedar en VRAM, y el state puede tomar otra ruta
de carga.

Artefactos reproducibles de esta prueba:

```text
/tmp/leader_leader_select_20260826_173954.bin
/tmp/leader_order_select_20260826_174014.bin
/tmp/leader_fight_20260826_174040.bin
/tmp/leader_vram_leader_select_20260826_173959.bin
/tmp/leader_vram_order_select_20260826_174020.bin
/tmp/leader_vram_fight_20260826_174046.bin
```

El lanzador ahora captura ambos espacios cuando se usa `--capture-full`.
Queda pendiente localizar la rutina SH-4 y observar sus argumentos (fuente,
destino y contador); esa será la prueba definitiva de cómo consume exactamente
`0614`.

Se añadió temporalmente un `INFO_LOG` a `AWCartridge::recalc_dma_offset()` y
`AWCartridge::GetDmaPtr()` para el record 614 y su rango de datos. Al repetir
la prueba desde `kofxi_2.state` no hubo ningún hit: ese savestate ya conserva
la carga de la transición y no vuelve a consultar `0614`. Por tanto, la
ausencia del payload en las capturas no es evidencia contra LZSS; hace falta
un state anterior a la carga del stage (o arrancar desde reset) para observar
la descompresión real.

El record G1ROM de `next_stage.lz` es el índice 614, con offset MPR secuencial
`0x0A91E000` y tamaño `0xE8A1`. Ese índice **no es** el selector que usa el
juego al cargar un archivo: `AWCartridge` entra en modo `MPR_FILE` y calcula la
dirección a partir de `mpr_first_file_index` y `mpr_file_offset`. Para el
filesystem de KOF XI el primer archivo es el record 3 (`offset=0x11000`), por
lo que el desplazamiento esperado del registro para `next_stage.lz` es
`(0x0A91E000 - 0x11000) / 2 = 0x05486800` (unidades de palabra). Recién al
sumarlo al `mpr_offset` (`0x02000000`) se obtiene el bus lógico
`0x0C91E000`. El watchpoint debe buscar esa secuencia de registros DMA, no el
número 614.

## Referencias estáticas a nombres LZSS en el ejecutable (2026-08-26)

La tabla de cadenas de `ax3201p01.fmem1.dec` contiene 187 nombres con sufijo
`.lz`. `next_stage.lz` está en el offset de FMEM `0x101DD8`, que corresponde a
la dirección SH-4 `0x8C111DD8` usando la base de carga `0x8C010000`. Al buscar
punteros de 32 bits hacia cada cadena, varios efectos/demos tienen referencias
directas (por ejemplo `WA1.lz` desde `0x8C09FDC0`), pero `next_stage.lz` no tiene
ningún puntero directo. Esto descarta que el juego use el índice 614 o un
puntero global literal para ese archivo: el nombre se alcanza mediante la
ruta genérica de búsqueda/carga (hash/tabla y luego registros `MPR_FILE`).

La zona de código alrededor de `0x8C1004F8` construye y compara claves de
24 bits a partir de los bytes 16--19 de una estructura y calcula entradas de
36 bytes; es consistente con ese lookup genérico, no con una rutina especial
para `next_stage.lz`. La siguiente captura runtime debe registrar los writes a
`AW_MPR_FIRST_FILE_INDEX`/`AW_MPR_FILE_OFFSET` y convertirlos con la fórmula de
`recalc_dma_offset()`.

## Prueba de geometría visual de `next_stage` (2026-08-26)

Se probó la salida descomprimida con el tamaño declarado (`0x40020`),
rellenando con ceros la cola que el stream no emite. Tanto la interpretación
lineal de 512×512 bytes como una reordenación Morton/twiddled producen ruido,
sin cabeceras `GBIX`/`PVRT`. La salida tiene 204.404 bytes efectivos, 245
valores de byte distintos y una gran concentración de `0x00`/`0xFF`; esto es
compatible con una máscara/índice o recurso intermedio del stage, no con un PVR
autodescriptivo. Las “manchas” no contradicen el LZSS: indican que `next_stage`
necesita paleta/metadatos y la conversión de tiles que aplica el juego antes de
mostrarlo. La coincidencia con `.dec` debe considerarse regresión interna hasta
obtener una referencia independiente de la herramienta.

Además, que la salida sea menor que el valor del header no es exclusivo de este
archivo: al escanear los 301 `.lz` extraídos, 189 tienen el mismo patrón
(`tamaño declarado` mayor que los tokens emitidos). El campo de 32 bits funciona
como capacidad/tamaño de buffer; la cola de relleno no está necesariamente
serializada en el stream.

### Corrección pendiente: cabecera PVR embebida

Una inspección de los bytes originales reveló que después del u32 de capacidad
hay una cabecera común (`00 GBIX ... PVRT ...`) antes del tramo comprimido. En
otras palabras, no es seguro asumir que el stream LZSS comienza siempre en
`offset 0x04`: para `0597_HOW_ASH_000.lz`, `0615_Niji1.lz` y `0614_next_stage.lz`
el bloque inicial de 32 bytes contiene metadatos PVR y el payload comienza
después. Las salidas `.dec` históricas se generaron con el decoder antiguo y
por eso empiezan con ceros; no constituyen una referencia independiente del
formato. La variante que conserva ese bloque y descomprime desde `0x20` produce
un payload coherente, pero todavía falta confirmar en runtime si el juego copia
esa cabecera literalmente o la reconstruye antes de la conversión gráfica.

### Inventario directo de wrappers (301 archivos, 2026-08-26)

Se añadió `scripts/report_lz_headers.py` para clasificar únicamente bytes
observables del ROM, sin usar la salida del decoder como referencia. El
inventario de `fs_extracted/*.lz` quedó así:

`src/lz_tool.py info` también muestra ahora el wrapper observado, los offsets
de firmas (`GBIX`, `PVRT`, `maz`) y, solo para PVR, el offset `0x20` como
**hipótesis** de inicio del stream. El comando `decompress` conserva su ruta
anterior deliberadamente hasta validar esa hipótesis en runtime.

| Clase observable | Cantidad | Criterio |
|---|---:|---|
| MAZ-wrapper | 169 | `maz` en offset `0x05` |
| PVR-wrapper | 112 | `GBIX` en `0x05` y `PVRT` en `0x12` |
| ST_GP-like | 7 | tabla `04 07 00 00` en `0x04` |
| GBIX sin PVRT | 2 | `GBIX` en `0x05` |
| Otros/raw | 11 | sin firma anterior |

Esto demuestra que no existe un único “header LZ”: al menos los recursos PVR,
MAZ, ST_GP y los pequeños recursos `dmo*` usan wrappers distintos. En
particular, los 112 PVR y 169 MAZ comparten la posición de la firma (`0x05`),
lo que sugiere un prefijo común de cinco bytes antes del contenedor, mientras
que los siete `ST_GP` empiezan con una tabla propia. El siguiente paso es
capturar una de cada clase en runtime y comparar el buffer fuente entregado por
`GetDmaPtr()` con estos bytes; hasta entonces el offset `0x20` del candidato
PVR no debe incorporarse al decoder por defecto.

Los cinco bytes iniciales no son constantes: en los PVR predominan
`20 80 00 00 00`, `20 00 01 00 00` y `20 20 00 00 00`; en los MAZ aparecen,
entre otros, `40 00 02 00 01` y `40 40 06 00 00`. Por ello se interpretan por
ahora como un descriptor de wrapper (tipo/tamaño/parámetros), no simplemente
como “cuatro bytes de tamaño + un flag”. El byte 0 sí separa claramente las
familias observadas (`0x20` para PVR, `0x40` para MAZ); los bytes restantes
requieren correlación con dimensiones y destinos de carga.

Comando reproducible:

```bash
python3 scripts/report_lz_headers.py fs_extracted
```

Para preparar watchpoints de runtime se añadió `scripts/report_lz_ranges.py`.
Lee `_manifest.txt` y convierte cada rango `.lz` a bytes y palabras, que son
las dos unidades usadas respectivamente por la tabla G1ROM y por
`AW_MPR_FILE_OFFSET`. Por ejemplo, `ex_000.lz` (record 575) ocupa
`0x0a62d800..0x0a6c7842` en bytes relativos al área MPR, equivalente a
`0x05316c00..0x05363c21` palabras. Sumando `mpr_offset=0x02000000`, ese rango
se puede observar directamente en `GetDmaPtr()` sin depender del nombre o del
orden de las primeras lecturas.

```bash
python3 scripts/report_lz_ranges.py fs_extracted
```

## Primera evidencia runtime de `MPR_FILE` (2026-08-26)

Con Flycast instrumentado y arrancando desde reset, el ejecutable escribió
repetidamente `first_file_index=3` y offsets como `0x0646C800`, `0x0636E000` y
`0x08A32000`. Esto confirma que el juego no usa el índice 614 para leer
archivos: usa siempre el record inicial 3 y un desplazamiento relativo en
palabras. La conversión del offset objetivo funciona como:

```text
0x11000 + 2 * 0x05486800 = 0x0A91E000  (next_stage.lz)
```

La corrida no llegó todavía a `0x05486800`, por lo que no capturamos una
solicitud de `next_stage.lz` específica; sí validó en vivo la unidad y la
fórmula que debe buscar el watchpoint.

En una corrida más larga desde reset (`/tmp/lz_next_stage_runtime2.log`) se
observaron más de mil escrituras `MPR_FILE` y se identificaron cargas de
`ps_000.lz`, `ps_c_05.lz` y numerosos `p_*_cut_*.lz`, pero ninguna entrada cayó
en el rango de `next_stage.lz`. Esto indica que el recurso se solicita durante
la transición de stage, no durante el arranque/menú; el filtro de Flycast ya
queda preparado para capturarla cuando se disponga de un state inmediatamente
anterior a esa transición.

El script `scripts/lz_header_probe.py` genera esta variante como
`*.lz.wrapped.dec`. En `0614` el candidato conserva los textos `GBIX/PVRT` del
archivo fuente y elimina la secuencia artificial de ceros del decoder antiguo.
Sin embargo, los campos internos quedan desplazados (el `PVRT` aparece en
`+0x12`, no en el `+0x10` de un PVR estándar). Por eso esta variante es una
hipótesis de wrapper, no una decodificación definitiva: todavía hay que
observar la rutina equivalente en Flycast para saber si esos bytes son cabecera
cruda, tokens iniciales o un formato PVR propio del juego.

Se dejó Flycast ejecutándose automáticamente durante 390 s (aprox. 6,5 min),
sin inputs, para cubrir intro y attract demo. El log
`/tmp/intro_demo_full.log` contiene 2.486 escrituras `MPR_FILE` y cargas de
recursos `ps_*`, `p_*_cut_*` y audio, pero cero accesos al rango de
`next_stage.lz`. En esta configuración el attract no entra en la transición
que se observa normalmente, o la versión del demo usa otra ruta; esto no
refuta el archivo. Hace falta un state exactamente antes de la transición
visual para capturar su DMA.

Se repitió la sesión automática durante 390 s con el filtro ampliado a los
tres bancos que contienen `next_stage.lz` (MROM1: `0x0A91E000`, MROM4/MROM7:
`0x0491E000`). El resultado quedó en
`/tmp/intro_demo_full_banks.log`: nuevamente hubo miles de cargas, pero cero
hits del rango de `next_stage`. El attract reproducido por Flycast no alcanza
esa transición concreta, aun cuando sí recorre intros y demos; su ausencia no
es evidencia de que el archivo no se consuma en el juego normal.

## Pipeline general de carga de archivos (confirmado en runtime)

La carga de recursos del juego sigue este flujo, independiente del nombre del
archivo:

1. El ejecutable consulta la tabla `G1ROM FILESYSTEM` y obtiene el record del
   archivo. Los records son de `0x40` bytes; el campo de offset es absoluto
   dentro del área de datos del banco MPR.
2. El código escribe `AW_MPR_FIRST_FILE_INDEX` (`0x5F7010`). En KOF XI se
   observó repetidamente el valor `3`. El record tiene `FILE_ABS_OFFSET`
   `0x11000` en el filesystem de MROM1 y en la copia de MROM4 usada por el
   banco 1; la tabla debe leerse en el banco actualmente seleccionado.
3. El código escribe `AW_MPR_FILE_OFFSETL/H` (`0x5F7014/0x5F7018`). Flycast
   combina ese valor (en palabras) con el `FILE_ABS_OFFSET` leído del record
   inicial en el banco MPR activo. `AWCartridge::recalc_dma_offset(MPR_FILE)`
   aplica este cálculo:

   ```text
   dma_offset = (mpr_offset + record_file_abs_offset
                 + 2 * mpr_file_offset) & 0x07FFFFFF
   if dma_offset >= mpr_offset:
       dma_offset += bank * 0x08000000
   ```

   `dma_offset` es la dirección física usada por el DMA del cartucho. Para
   compararla con `_manifest.txt`, hay que quitar el hueco del mapa físico y
   convertir el banco al segmento MROM secuencial correspondiente. `GetDmaPtr()`
   entrega bloques de hasta 32 bytes desencriptados al lector del juego. Las
   escrituras observadas avanzan en múltiplos de `0x400`/`0x800`, lo que
   confirma que los recursos se leen por ventanas parciales y no mediante una
   única transferencia del archivo entero.
5. El consumidor del juego copia esos bloques a un buffer de trabajo y luego
   aplica el desempaquetado (`.lz`) y la conversión gráfica/audio. Por eso una
   captura de RAM puede no contener el archivo comprimido completo ni conservar
   la cabecera original.

El mismo nombre puede existir en varios bancos: `next_stage.lz`, por ejemplo,
aparece en MROM1 (`0x0A91E000`) y en MROM4/MROM7 (`0x0491E000`). Esta
duplicación explica por qué las trazas deben registrar también `mpr_bank` y no
solo el offset relativo. El índice de filesystem sirve para localizar el
record, pero no aparece como selector durante la transferencia de datos.

## Muestra runtime de ventanas MPR (2026-08-26)

Se ejecutó una sesión corta con un binario alternativo instrumentado para
imprimir los primeros 16 bytes de cada ventana MPR. La primera región observada
fue `0x0e8ea000`, cuyo contenido comienza con `SDRV` y código ARM; es un recurso
de driver, no una textura `.lz`. Esto confirma que una traza global de las
primeras lecturas se satura con ejecutables y tablas antes de llegar a los
recursos gráficos. La instrumentación quedó preparada para filtrar por rangos
de records conocidos y reconocer directamente los descriptores PVR/MAZ; la
próxima corrida debe usar esos rangos, en vez de limitarse a las primeras
ventanas MPR del arranque.

Una corrida posterior capturó ventanas que empiezan con `40 .. .. .. .. 6d 61
7a 02 ...`, pero al convertir correctamente la dirección con `mpr_bank` se
observó que varias caen dentro de archivos `ADX`/`UNI`. Son coincidencias de
bytes con la firma MAZ, no una validación del wrapper en runtime. La
instrumentación debe correlacionar primero el rango completo contra el
manifest antes de etiquetar una ventana como `.lz`.

En la sesión de 55 s se observaron además múltiples variantes del descriptor:
`40 00 01 00 00`, `40 40 01 00 00` y `40 80 01 00 00`, todas seguidas de
`maz 02`. Los campos que siguen cambian de forma regular (`0x10`, `0x20`,
`0x30`, etc.), lo que es consistente con subrecursos/tamaños de una misma
familia MAZ. No apareció ningún bloque `GBIX` en esa ventana temporal; la
ausencia solo indica que los PVR no se cargaron durante ese tramo del attract,
no que la familia PVR use otro mecanismo. Estas observaciones se consideran
falsos positivos hasta que una ventana caiga dentro de un rango `.lz` conocido.

También se intentó filtrar `ps_000.lz` en ambos bancos (`0x0aa05800` y
`0x12a05800`) durante 80 s. No hubo lecturas dentro de esos rangos, por lo que
el attract no alcanza esa carga concreta. Esta prueba negativa evita confundir
la falta de un `GBIX` runtime con evidencia de que el wrapper PVR sea distinto.

Para hacer esta comprobación de forma reproducible se añadió
`scripts/correlate_dma_lz.py`. Convierte cada `dma=` del log a offset relativo
usando `mpr_offset` y `mpr_bank`, y luego busca el intervalo correspondiente en
`_manifest.txt`. Aplicado a `/tmp/lz_ex_runtime2.log`, todas las coincidencias
de `KOFXI_LZ_HEADER` cayeron en records `ADX`/otros, y el reporte no produjo
ninguna línea `LZ`; por tanto esa sesión no contiene aún una carga `.lz`
confirmada.

```bash
python3 scripts/correlate_dma_lz.py /tmp/lz_ex_runtime2.log \
    fs_extracted/_manifest.txt
```

## Estado del plan de investigación (corte 2026-08-26)

### Completado

- Pipeline G1ROM/MPR documentado y confirmado: record inicial 3, offsets en
  palabras, resolución por banco y lecturas parciales de 32 bytes.
- Inventario de los 301 `.lz` extraídos y clasificación observable de wrappers
  PVR, MAZ, `ST_GP`, GBIX incompletos y recursos raw.
- Herramientas reproducibles para inspección de headers, rangos G1ROM y
  correlación de direcciones DMA contra el manifest.
- Corrección de la interpretación de firmas runtime: coincidencias `maz` que
  caían en `ADX`/`UNI` fueron descartadas como falsos positivos.
- Documentación separa ahora hechos observados, hipótesis del decoder y
  resultados negativos.

### Pendiente

- Capturar una ventana DMA que caiga inequívocamente dentro de un `.lz` PVR,
  MAZ o `ST_GP` durante una carga real.
- Localizar la rutina SH-4 de descompresión y confirmar offset del stream,
  polaridad de flags, ventana, posición inicial y largo mínimo de match.
- Correlacionar el buffer descomprimido con RAM/VRAM y validar la conversión
  gráfica de cada wrapper.
- Actualizar `src/lz_tool.py` solo después de obtener esa referencia runtime
  independiente.

### Bloqueo actual

Las pruebas desde reset y attract no alcanzaron una carga gráfica `.lz` dentro
de los rangos conocidos, y no hay savestate disponible en el workspace que
fuerce esa transición. Por eso el decoder continúa siendo provisional. Todas
las instancias de Flycast, pads virtuales y servicios auxiliares fueron
verificadas como cerradas al finalizar este corte.

## Correccion de la instrumentacion y nueva evidencia negativa (2026-08-26,
## continuacion)

Al automatizar la captura (`scripts/capture_next_stage_lz.py`, ver mas abajo)
se encontraron dos problemas reales en la instrumentacion ad-hoc de
`AWCartridge` que explican por que las lecturas parecian "caoticas":

1. **`KOFXI_MPR_FILE`, `KOFXI_LZ0614` y el duplicado de `KOFXI_MPR_WRITE` via
   `INFO_LOG` nunca llegaban a stderr.** El build usado en toda esta
   investigacion es `RelWithDebInfo` (`cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo`),
   que define `NDEBUG`. En `core/log/Log.h`, `MAX_LOGLEVEL` se fija en
   `LWARNING` cuando `NDEBUG` esta definido, y el propio macro `GENERIC_LOG`
   descarta la llamada en tiempo de **compilacion** (`if (v <= MAX_LOGLEVEL)`
   con ambos lados constantes) para cualquier `INFO_LOG` (`LINFO=4 > LWARNING=3`).
   No es un problema de verbosidad en runtime (`emu.cfg` no tiene
   `Verbosity` seteado) - la llamada ni siquiera se genera en el binario.
   Se agregaron mirrors `std::fprintf(stderr, ...)` (mismo patron ya usado
   para `KOFXI_MPR_WRITE`) para las tres trazas afectadas.
2. **`KOFXI_DMA_SAMPLE`/`KOFXI_MPR_DMA_SAMPLE` agotaban su cupo (80/120 hits)
   en los primeros milisegundos** con strings `SYSTEM_X_APP` de arranque y
   streaming de audio ADX, mucho antes de cualquier ventana de interes real.
   Se eliminaron por completo (no aportaban señal, solo ruido y consumian el
   presupuesto de logging antes del evento buscado). El tope de
   `KOFXI_MPR_FILE` (antes 200) tambien se quito: con el bug de INFO_LOG ya
   corregido, el contador quedaba fijo en 0 (el `++` vivia en un argumento de
   una llamada eliminada en compilacion) y el trace nunca se cortaba solo por
   accidente; se lo dejo sin tope a proposito ahora, de forma explicita.
3. `scripts/correlate_dma_lz.py` solo reconocia lineas con literal `DMA dma=`
   o `SAMPLE dma=`; `KOFXI_MPR_FILE` (la traza mas limpia, sin ruido, con el
   `dma=` ya resuelto por llamada) no matcheaba. Se amplio el regex a
   `KOFXI_\w+.*?\bdma=`.

**Herramienta nueva**: `scripts/capture_next_stage_lz.py` automatiza el ciclo
completo - carga `SavestateSlot=1` (Order Select, mismo punto que usa
`scripts/leader_select_probe.py`), confirma el orden de equipo (A/B/C en
ambos lados), deja correr un tiempo configurable, cierra todo, y corre
`correlate_dma_lz.py` sobre el log resultante automaticamente.

**Resultado con la instrumentacion ya corregida** (`--settle 60`, sin tope en
ningun contador): en 60s reales tras confirmar el orden de equipo, `dma=`
never salio del rango `0x02011000..0x07ddd800` (audio ADX y otros recursos de
UI). El rango esperado de `next_stage.lz` (`0x0A91E000` banco 1 o `0x0491E000`
bancos 4/7) **no se alcanzo ni una vez**. Esto es evidencia limpia (no
enmascarada por el bug de logging) de que confirmar Order Select por si solo,
en el savestate `kofxi_1.state`, no dispara la carga de `next_stage.lz` en una
ventana de tiempo razonable.

**Hipotesis a revisar**: el nombre "next stage" es mas consistente con la
pantalla interstitial de KOF (modo arcade/survival) que anuncia al *siguiente*
rival tras **ganar** una pelea, no con la transicion Order Select -> primera
pelea. Si es asi, `kofxi_1.state` nunca podria disparar esta carga sin jugar
y ganar un combate real primero - lo que explicaria por que ni el intento de
esta sesion ni el intento anterior (arranque limpio + attract) lo alcanzaron.
Probarlo requiere una sesion que efectivamente termine un combate (via
inputs scripteados) y observe la transicion de victoria, no solo Order
Select.

**Confirmacion adicional (2026-08-26, corrida de 12 min desde reset, sin
input, tope de `KOFXI_MPR_FILE` ya quitado):** la lectura inicial de una
corrida corta (6 min) parecia mostrar un `dma=` subiendo de forma sostenida
(`0x02011000` -> `0x07ddc000`), lo que sugeria que alcanzar el rango de
`next_stage.lz` (`0x0A91E000`) era cuestion de esperar mas. **Eso era un
espejismo de la ventana corta**: en una corrida de 12 min completa, el
maximo de `dma=` se mantuvo exactamente en `0x07ddc000` durante todo el
resto de la sesion - una vez terminada la carga inicial secuencial de
assets de arranque, el attract entra en un loop real que salta entre
direcciones dentro de un rango acotado (`0x02011000..0x07ddc000`,
confirmado con 8310 muestras de `KOFXI_MPR_FILE`), sin progresar nunca mas
alla. **El attract/demo, sin importar cuanto tiempo se lo deje correr, no
carga `next_stage.lz`** - esto no es falta de tiempo, es que ese archivo
esta genuinamente fuera del conjunto de recursos que el attract usa.
Refuerza la hipotesis de la pantalla post-victoria: probarla requiere jugar
y ganar un combate real, no dejar correr el attract mas tiempo.

Todas las instancias de Flycast, pads virtuales y servicios
auxiliares fueron verificadas como cerradas al finalizar este corte.

## Búsqueda de la rutina de descompresión en el ejecutable (2026-08-27)

Abandonada la vía de fuerza bruta sobre parámetros LZSS (ver arriba, sin
resultado), se pasó a desensamblado estático del ejecutable real
(`decrypted/ax3201p01.fmem1.dec`, cargado con `scripts/sh4_disasm.py` —
segmento de código en RAM `0x8C010000..0x8C132820`, capstone en modo SH4).
Objetivo: encontrar la rutina SH-4 que realmente descomprime `.lz`, en vez
de seguir adivinando el algoritmo contra la caja negra.

### Lo que se descartó

- **La constante `0xFEE`** (posición inicial de ventana LZSS, "estándar
  arcade") **no aparece ni una vez** en el segmento de código
  (`0x8C010000..0x8C132820`). Sí aparece 165 veces en el resto del binario
  de 8MB, pero con un patrón de stride fijo de `0x20000` bytes — coincidencia
  de datos repetidos (probablemente relleno/tablas), no una constante de
  código real.
- **Búsqueda de `shlr Rn` seguido de `bt`/`bf`** (el idioma SH-4 típico para
  "extraer un bit y saltar"), permitiendo instrucciones intermedias que no
  pisan el flag T: solo 3 hits en las 594.960 instrucciones del segmento de
  código, y los tres resultaron ser **código de división por software**
  generado por el compilador (secuencias `rotcl`/`div1`/`div0s` clásicas),
  no relacionado con LZSS.
- **19 loops chicos de copia de bytes** (`mov.b @Rm+,Rx` / `mov.b
  Rx,@Rn+`-style, span ≤8 instrucciones) encontrados en todo el binario:
  la mayoría son memcpy genéricos: sin relación evidente con flags LZSS.
- Funciones descartadas explícitamente tras inspección: `0x8c024c38`
  (memcpy optimizado SH4 con `movca.l`/prefetch/copias de 32B alineadas —
  la "libc" del juego), `0x8c029e20` (dispatcher de 3 vías por tipo, no
  decodifica nada), `0x8c026d50` (traductor de código de error).

### Lo que sí se encontró y confirmó

**1. Rutina de arranque de carga de archivo — confirma la fórmula ya
documentada.** En `0x8C03F218` (llamada recursivamente desde
`0x8c03f80c`/`0x8c03f832`/`0x8c03fad4`/`0x8c03fb04`, una máquina de estados
async de I/O) se ubicaron las **únicas** escrituras a los registros MPR en
todo el ejecutable (un solo hit cada una, vía literal pool):
`AW_MPR_RECORD_INDEX` (`0x8C03F1FC`), `AW_MPR_FIRST_FILE_INDEX`
(`0x8C03F338`), `AW_MPR_FILE_OFFSETL/H` (`0x8C03F33C`/`0x8C03F340`). El
código en `0x8C03F2E6-0x8C03F2FC` hace `shlr r1` (÷2) antes de partir el
offset en palabra baja/alta — **confirma en el código real del juego**, no
solo por inferencia runtime, la fórmula ya documentada
(`file_abs_offset + 2*mpr_file_offset`).

**2. Dispatch por "bit de comprimido".** `0x8C024208` (llamada indirecta,
literal pool en `0x8c0242a4`-`0x8c0242b0`) testea el bit **`0x80000000`**
(bit 31) de `objeto->campo12->campo28` — un flag de tipo "alto bit set =
comprimido", patrón común en motores de la época. Si el bit está seteado
(y un parámetro booleano adicional es verdadero) llama a `0x8C046AA0`
(rama "comprimido"); si no, llama a `0x8C0248E2` (rama "directo/sin
comprimir", no explorada — candidato natural para comparar contra la rama
comprimida).

**3. Sub-dispatch por tipo de wrapper dentro de la rama comprimida
(`0x8C046AA0`).** Compara `objeto->campo8` contra 4 constantes (todas en
el byte alto de un u32, coincide con el patrón ya documentado de
`report_lz_headers.py` donde el byte 0 separa familias de wrapper):

| Constante | Byte alto | Handler llamado |
|---|---|---|
| `0x28000000` | `0x28` | `0x8C046B10` |
| `0x30000000` | `0x30` | `0x8C046CEA` (no explorada) |
| `objeto==3` (chequeo directo, no por campo8) | — | `0x8C046EA0` |
| `0x40000000` | `0x40` — **coincide exacto con el prefijo MAZ ya documentado** | `0x8C046EA0` (mismo handler que arriba) |
| `0x04000000` (+ bit `0x80000000` de otro campo) | `0x04` | `0x8C046DC0` (no explorada) |

**4. `0x8C046B10`/`0x8C046A00`: utilidad de copia dispatcheada por
longitud.** Para longitudes 1/2/3/4 usa loops desenrollados dedicados (sin
overhead de loop general); para longitud >4 cae a una rutina más genérica
en `0x8C046BE8`. Es la primitiva de bajo nivel más prometedora para un
back-reference LZSS (largo típico 3-18), pero **no se confirmó** que sea
*la* rutina — podría ser un memcpy corto genérico reusado para otra cosa.

**5. `0x8C046EA0`: reconstrucción de header de textura, NO el decoder.**
Copia campos de tamaño fijo (1, 2, 6, 16, 32 bytes) hacia una estructura
local en el stack, con un **lookup table indexado por formato**
(`0x8C047064`, `shll2` sobre `(tipo-1)` para indexar) que da el tamaño/
offset por variante. Llama dos veces a un "commit" (`jsr @r12`, puntero en
`0x8c046f28`) — una con el header, otra con offset `+32` (los datos). Esto
**opera sobre bytes ya descomprimidos** (arma la cabecera GBIX/PVRT desde
piezas) — confirma que la descompresión real pasa **antes** de este punto,
en algún lugar aún no ubicado entre el dispatch de `0x8C046AA0` y acá, o
dentro de la parte de `0x8C046EA0` que todavía no se leyó completa
(sigue después de `0x8c047030`, sin explorar).
   - Hermana descartada: `0x8C046920` (llamada desde el mismo vecindario,
     `0x8c024bb8`) es una función de **blit de textura fila-por-fila**
     (valida formato de píxel contra 4 constantes, calcula stride desde un
     ancho, loop de filas) — confirma que todo este vecindario es código
     gráfico real, pero tampoco es el decoder LZSS.

### `0x8C046CEA` y `0x8C046DC0` — mismo template que `0x8C046EA0`, tampoco son el decoder

Ambas funciones resultaron ser **variantes del mismo template** que
`0x8C046EA0`: arman el header de textura copiando campos de tamaño fijo
(8 bytes para `0x8C046CEA`, 16 para `0x8C046DC0`, contra 32 para `0x8C046EA0`
— un tamaño de header distinto por variante de wrapper), y las tres llaman
a las **mismas dos funciones compartidas**:

- **`0x8C047388`** — resultó ser una tabla de lookup potencia-de-2 → índice
  (mapea 1,2,4,8,...,1024 a 0-10), para clasificar tamaños/niveles de mip.
  No es el decoder.
- **`0x8C053000`** (y su gemela `0x8C053060`) — resultó ser el **commit a
  VRAM**: suma la dirección base de VRAM (`0xA4000000` banco 0,
  `0xA5000000` banco 1 — direcciones P2 no cacheadas estándar de
  Dreamcast/PowerVR) al offset relativo y llama a `0x8C040640` (la
  escritura real). Confirma que en este punto los bytes **ya están
  descomprimidos** — esto es commit final a VRAM, no lectura de stream
  comprimido.

**Conclusión de esta rama**: `0x8C046900-0x8C047500` completo (los 3
handlers de tipo + sus utilidades compartidas) es la etapa **posterior** a
la descompresión — arma headers PVR/MAZ y escribe a VRAM. El decoder LZSS
en sí no vive acá. Dado que tampoco vive en el dispatch de
`0x8C046AA0`/`0x8C024208` (que solo enrutan por tipo/flag), lo más
probable es que la descompresión ocurra **más atrás**, posiblemente
entrelazada con la lectura DMA en sí (la máquina de estados de
`0x8C03F218`) en vez de ser un paso separado — el juego podría
descomprimir sobre la marcha a medida que llegan bytes del cartucho, no
en un buffer ya completo.

### `0x8C03F05C` — descartada: no es lectura de bytes, es strcasecmp

Resultó ser una **comparación de strings case-insensitive con límite de
longitud** (convierte a-z→A-Z byte a byte con `add #-32`, compara, loop con
contador). El `r6=48` que se había visto antes en el caller no era "leer 48
bytes" sino "comparar hasta 48 caracteres" — encaja con la búsqueda de
archivos por **nombre** que ya estaba documentada (la tabla hash/lookup de
`ax3201p01.fmem1.dec` en "Referencias estáticas a nombres LZSS en el
ejecutable"), no con lectura de datos comprimidos. Descartada.

### `0x8C0248E2` — no es "el camino sin comprimir", es un parser TLV

Resultó ser más complejo de lo esperado: dispatcha por un tag de tipo (u16
en `@r14`), y en `0x8c024964` hay un **parser de registros tag-length-value**
— loop `mov.l @r14+,r12` (lee tag y avanza puntero) comparado contra 2
constantes conocidas (`0x8c024a80`, `0x8c024a84`) hasta un tag terminador
(`r10`, comparado con `cmp/eq r10,r12`), con 3 ramas: llamar un handler de
8 bytes, saltar un bloque redondeado a múltiplo de 4, o marcar error código
4. Encaja con el formato multi-recurso **ST_GP** que el doc ya sospechaba
("tabla de offsets interna a múltiples texturas de escenario") — pero
sigue siendo parseo de una estructura **ya en memoria**, no lectura de
stream comprimido. Tampoco es el decoder.

### `0x8c024a80`/`0x8c024a84` — confirmación fuerte: son literalmente "PVRT"/"GBIX"

El parser TLV de `0x8C0248E2` compara sus tags contra `0x54525650` y
`0x58494247` — que al reinterpretarlos como bytes LE son, literalmente,
las cadenas ASCII **"PVRT"** y **"GBIX"**. Esto confirma con certeza (no
por inferencia de caja negra) que ese parser camina chunks reales del
contenedor PVR por su magic string — es un `ParsePvrChunks`-style walker.
Su handler genérico para tags desconocidos es `0x8c024954` → `0x8c040ec0`.

### `0x8c040ec0` — descartada: también es commit a VRAM, no lectura

Comparte destino con `0x8C053000` (el commit a VRAM ya encontrado):
usa la misma base `0xA4000000` y llama al mismo `0x8c040640`. Hace
chequeo de alineación de 32 bytes en origen y destino, con un camino
rápido (alineado) y uno lento (con callback de "flush" via `jsr @r14`).
Es una variante más de "escribir N bytes a VRAM con cuidado de caché",
no "leer N bytes de un stream comprimido". Descartada.

**Patrón que se repite**: cada función de bajo nivel que se llega a
alcanzar desde los tres puntos de entrada (header builders, TLV walker,
dispatch por tipo) termina siendo о bien un commit a VRAM (`0xA4000000`),
o bien parseo/copia de una estructura que ya asume los bytes disponibles
en RAM. La descompresión real, si es un paso discreto, no está en ninguna
de las ~15 funciones inspeccionadas en esta rama — probablemente ocurre
en el momento en que el archivo *termina de cargarse* vía DMA (un
callback de "on file complete" en la máquina de estados de `0x8C03F218`
que todavía no se identificó), no como parte del pipeline de
construcción de textura que se recorrió acá.

### El resto de la máquina de estados de `0x8C03F218` — también descartado

Se recorrió el resto del módulo (`0x8C03F854`-`0x8C03FA40`, la parte que
faltaba desde el rastreo inicial): resultó ser manejo de **timeout de
DMA** (`mul.l r3,r2` contra un umbral ×100, código de error `-4` si se
cuelga) y contabilidad de reintentos/estado. Es exclusivamente la capa de
polling de hardware con timeout — **no hay descompresión en ningún punto
de este módulo**, de punta a punta (`0x8C03F1C0` a `0x8C03FA40`, todo
revisado a lo largo de esta sesión).

**Conclusión de la sesión completa**: se cubrieron exhaustivamente dos
capas completas del pipeline — (1) la capa de I/O cruda (DMA + timeout,
`0x8C03F000-0x8C03FA40`) y (2) la capa de post-procesamiento de textura
(dispatch por tipo, reconstrucción de header, parser TLV confirmado por
magic string, commits a VRAM, `0x8C024200-0x8C047500` + `0x8C053000`) —
y en ninguna de las dos vive el loop de flag-byte LZSS. O la
descompresión pasa por un consumidor distinto a `0x8C024208` (no
identificado — el dispatch de `0x8C046AA0` tiene más ramas de las que se
revisaron, y el chequeo `objeto==3` de `0x8C046EA0` sugiere que hay al
menos un tipo más además de los 4 ya vistos), o el algoritmo real no usa
el idioma "shift+test un bit a la vez" que se buscó — quizás está
tabulado, vectorizado, o el compilador lo generó de una forma que las
heurísticas usadas acá no cubren.

### Sesión con Ghidra + GhidraMCP (2026-08-27, continuación)

Se retomó con Ghidra 12.1.2 real (SuperH4:LE:32 cargado, `set_image_base`
a `0x8C00FF00` para que coincida con las direcciones RAM ya documentadas
— nota: el rebase actualiza `get_current_program_info` pero **no**
`list_segments`/`read_memory`, que siguen en offsets crudos de archivo;
hay que restar `0x8C00FF00` a mano al leer memoria/bytes aunque las
funciones y xrefs sí resuelven bien con la dirección rebased). El
decompilador **no funciona** para este Sleigh de SH4 (`decompile_function`
falla silenciosamente) — típico de specs de terceros que solo implementan
desensamblado, sin semántica P-code completa. Se trabajó con desensamblado
+ xrefs, que sí funcionan bien.

**Xrefs reales (lo que el rastreo manual con capstone no podía dar
directo):**
- `0x8C03F218` (loader MPR_FILE) tiene un único caller real en todo el
  programa: `FUN_0002f764` (`0x8C03F664`, ya explorada). Ningún otro sitio
  del binario llama directo a este loader.
- `FUN_0002f764` tiene un único caller: `FUN_0002e79a` (`0x8C03E69A`) —
  **dirección nueva**, no vista en el rastreo manual anterior.
- `FUN_0002e79a` resultó ser el dispatcher de **modo de transferencia
  hardware** (no de compresión): modo 1 → `0x8C03F406` (otro loader
  DMA-style, probablemente EPR — mismo patrón de polling+timeout que el
  ya conocido), modo 2 → el loader MPR_FILE ya conocido, modo 4 → puntero
  indirecto que resuelve a `0x8C03F92A` (otra pieza del mismo módulo de
  I/O). **Los 3 modos terminan en la misma capa de I/O crudo** — este
  dispatcher es "elegir modo EPR/MPR_RECORD/MPR_FILE", no compresión.
  `FUN_0002e79a` no tiene xrefs estáticos resueltos (probablemente
  invocada vía puntero de función/vtable que Ghidra no siguió) — sin
  callers identificados todavía.

**Búsqueda de patrón ampliada:** con `search_instructions` sobre las
~126K instrucciones que Ghidra ya tiene desensambladas (menos que las
~600K de la pasada manual con capstone sobre el segmento completo — la
auto-análisis de Ghidra no cubre el 100% del binario todavía), aparecieron
32 instancias de `shlr` (bit único). Se revisaron los dos clusters más
densos (5 hits cada uno):
- Un patrón repetido de "extraer 3 bits de un campo de tipo" — parte del
  sistema de Test Menu (ya visto antes en otra ubicación con la misma
  forma exacta).
- Un conversor de color RGB555 (`shlr8`/`shlr2`/`shlr` + `and #0x1f` por
  canal, empaquetado con `shll`/`or`) — legítimo pero no relacionado.

Tampoco se encontró una tabla de bytes `01 02 04 08 10 20 40 80` (máscara
de bit por posición) en todo el binario, que habría sido evidencia de un
decoder tabla-driven en vez de shift-driven.

**Conclusión de esta sesión**: incluso con xrefs reales y búsqueda de
instrucciones estructurada (en vez de heurísticas manuales con capstone),
el camino de "quién llama al loader" y la búsqueda de patrón de bits
siguen sin dar con la rutina. La vía más prometedora que queda sin probar:
**runtime real** — poner un breakpoint justo donde `FUN_0002e79a` retorna
(o en la rama de `0x8C024208`) durante una carga real de recurso, y mirar
el stack de llamadas/PC en el momento exacto en que se toca un archivo
`.lz` conocido, en vez de seguir adivinando estáticamente.

### Ampliando cobertura de análisis (2026-08-27, continuación)

`reanalyze()` por sí solo casi no agregó funciones (1275→1276) **y
resetea el rebase de imagen** (`set_image_base` hay que rehacerlo después
de cada `reanalyze`). La ganancia real vino de habilitar dos analizadores
que estaban apagados por defecto (`set_program_option`, grupo
`Analyzers`): **`Aggressive Instruction Finder`** (busca instrucciones
válidas en bytes no desensamblados — apagado por defecto porque puede
generar falsos positivos) y **`Function Start Search.Search Data Blocks`**
(busca patrones de inicio de función también en bloques no marcados como
ejecutables). Con ambos activos, `reanalyze()` subió la cuenta de
**1275 → 3582 funciones** (2.8×).

Con esa cobertura ampliada, `get_xrefs_to` en `0x8C03E69A` (el dispatcher
de modo de transferencia, antes sin callers resueltos) ahora sí devuelve
resultados reales:
- **`FUN_8C03E410`** (`0x8c03e628`, xref tipo `PARAM`) — resultó ser una
  función de **inicialización que registra `FUN_8C03E69A` como el
  "reader" de un tipo de recurso**, orquestando llamadas a los mismos
  helpers del módulo DMA ya conocidos (`0x8C03F12A`, `0x8C03F364`,
  `0x8C03F374`). Es plumbing de inicialización, no el decoder.
- **`FUN_8C020152`** (`0x8c020156`) — trampolín trivial de una sola
  instrucción, solo reenvía la llamada.
- **`FUN_8C02071A`** (`0x8c02071a`) — resultó ser un **driver genérico de
  "iniciar lectura + poll hasta completar"**: calcula un tamaño en
  unidades de 2048 bytes (`shll8`+`shll2`+`shll` = ×2048, el tamaño de
  sector estándar de GD-ROM/CD), llama al reader registrado, y hace polling
  (`jsr` en loop mientras el resultado sea `-1`) hasta que el estado pasa
  a error (código `-0x15`/-21) o éxito. Sigue siendo capa de I/O genérica
  — el tamaño en sectores de 2048B es consistente con esto siendo el
  driver de disco/cart genérico, no algo específico de LZSS.
- `FUN_8C020A20` — variante de `FUN_8C02071A` con manejo de interrupciones
  (guarda `SR`, fuerza `IMASK=0xF` para deshabilitar todas las
  interrupciones durante el poll, restaura `SR` al final) — misma lectura
  genérica en sección crítica, tampoco es el decoder.

**Conclusión**: la cadena completa ahora mapeada es: `FUN_8C02071A`
(driver poll genérico, tamaño en sectores) → reader registrado
(`FUN_8C03E69A`, dispatcher de modo hardware) → `FUN_8C03F664`/`FUN_8C03F92A`
→ `FUN_8C03F218` (loader MPR_FILE). Es un sistema de I/O genérico de
varias capas, consistente y sin rastro de descompresión en ninguna capa.
Si la descompresión es un paso discreto, debe pasar **después** de que
este sistema entrega el buffer completo — en el consumidor que llama a
`FUN_8C02071A` (todavía no identificado) o en `FUN_8C020A20` (sin
explorar).

**Un nivel más arriba de `FUN_8C02071A`/`FUN_8C020A20`**: 13+ callers
distintos repartidos por todo el binario (`0x8c0bd7f6`, `0x8c0e9164`,
`0x8c0de056`, `0x8c09f038`, `0x8c0a9978`, `0x8c0fd004`, `0x8c1047e4`,
etc.) — confirma que es una primitiva de lectura genérica muy reusada
(no específica de texturas). Se revisó la más cercana espacialmente a la
zona de texturas ya conocida (`FUN_8C04AD62`, en `0x8c04Axxx`): resultó
ser **otra** máquina de estados grande (jump table por estado, mismos
códigos de error `-0x15`/-21 que las otras capas) — mismo patrón repetido,
sin señal de LZSS. Con más de 10 callers y cada uno una máquina de
estados de este tamaño, seguir función por función acá tiene retorno
decreciente muy pronunciado; se frenó esta rama en este punto.

### Verificación en runtime (2026-08-27, flycast real vía GDB)

Con `flycast-gdb` (arranque en frío, sin savestate) se puso a prueba si
las direcciones mapeadas estáticamente realmente se ejecutan:

- **Bug propio encontrado y corregido durante la prueba**: un breakpoint
  de software (`Z0`) que se remueve *sin interrumpir primero* un `cont()`
  que sigue corriendo puede dejar el opcode parchado a medio restaurar —
  el proceso quedó con el PC pegado repitiendo el mismo trap (`S04`,
  SIGILL) en una dirección no relacionada, sin importar qué breakpoint/
  watch se pusiera después. Se resolvió matando el proceso y, de ahí en
  más, llamando siempre `interrupt()` antes de `remove_breakpoint()`
  cuando un `wait_stop()` da timeout.
- **`0x8C03F218` (loader MPR_FILE) — confirmado con certeza absoluta.**
  En vez de un breakpoint de software, se armó un **write watchpoint**
  sobre el registro de hardware real `AW_MPR_FIRST_FILE_INDEX`
  (`0xA05F7010`, mecanismo ya usado y probado en sesiones anteriores, no
  parchea código). El watch disparó (`S05`, SIGTRAP correcto) con
  **PC exacto en `0x8C03F2EA`** — la instrucción `mov.w r2,@r3` que la
  propia lectura estática ya había identificado como la escritura a ese
  registro. Coincidencia exacta entre lo predicho estáticamente y lo
  observado en ejecución real — confirma que el mapeo de direcciones
  (`FILE_TO_RAM_DELTA`) y la identificación del loader son correctos, no
  solo plausibles.
- **`0x8C024208` (dispatch por bit comprimido) — nunca disparó**, ni en
  15s ni en una ventana posterior de 50s (>60s reales de ejecución activa
  de boot+intro, con el loader MPR_FILE disparando de fondo todo ese
  tiempo, confirmado sano antes y durante la prueba). Como `0x8C046AA0`
  (sub-dispatch por tipo) solo se alcanza *después* de pasar por
  `0x8C024208`, no tiene sentido probarlo por separado si el primero
  nunca dispara.

**Conclusión**: el hallazgo estático más importante de esta sesión (el
loader MPR_FILE y su fórmula de offset) está **confirmado con evidencia
de ejecución real**, no solo inferencia. El camino "comprimido"
(`0x8C024208` en adelante) sigue sin observarse en runtime durante
boot/intro — consistente con todo lo ya documentado sobre que el
attract/intro no toca recursos `.lz`. Haría falta una sesión que llegue
hasta una carga real de textura comprimida (ej. terminar Order Select
hasta la pantalla de personaje, o forzar una carga de UI) para ver
`0x8C024208` disparar y así confirmar (o refutar) que ese es realmente el
camino que lleva al decoder LZSS.

Script corregido y reusable: `scripts/verify_lz_pipeline_runtime.py`
(agregado `wait_game_code()` — sondea PC hasta que arranca el código del
juego antes de armar el breakpoint, y ya no remueve breakpoints sin
interrumpir primero).

### Ciclo completo de attract mode (2026-08-27, 6 min reales, breakpoint en vez de rango DMA)

Se corrió el script corregido con un único breakpoint de software en
`0x8C024208` (en vez de vigilar rangos de direcciones DMA como en las
capturas anteriores) durante **6 minutos reales de ejecución**, desde
reset, dejando que el juego completara el ciclo de arranque + attract
solo. Es un método más confiable que el de rango DMA: un breakpoint de
código captura *cualquier* intento de cargar un recurso comprimido,
sin depender de adivinar qué dirección de bus exacta corresponde a qué
archivo `.lz`.

**Resultado: `0x8C024208` no disparó ni una sola vez en los 6 minutos
completos.** Sesión limpia, sin la corrupción del intento anterior (se
verificó `pgrep` al final, sin procesos colgados).

Esto **confirma con el método más confiable usado hasta ahora** —no ya
un rango de direcciones DMA que podría estar mal, sino el código real
que decide "este recurso está comprimido"— que el camino de recursos
comprimidos genuinamente no se ejecuta durante boot + attract, en toda
la duración del ciclo. Cierra definitivamente la pregunta "¿es que no
esperamos lo suficiente?": no es una cuestión de tiempo, es que el
attract mode de este juego simplemente no carga ninguna textura `.lz`
completa. Para observar el camino comprimido en runtime hace falta
llegar a una transición real dentro de una partida (ej. terminar Order
Select hasta la selección de personaje, o una pantalla de carga real),
no dejar correr el demo pasivamente.

### Order Select → transición de stage, con el mismo breakpoint (2026-08-27)

Se repitió el método (`scripts/verify_lz_order_select.py`): `SavestateSlot=1`
(Order Select), confirmar el orden de equipo A/B/C en ambos lados
(reusa el hallazgo de `leader_select_probe.py`), breakpoint en
`0x8C024208` armado desde antes de confirmar, siguiendo **todos** los
hits (no solo el primero) durante 45s reales post-confirmación — con
lectura del campo de flag real (`@(28, @(12,r4))`, exactamente lo que el
propio código compara contra `0x80000000`) en cada hit para saber al
instante si esa llamada específica es comprimida.

**Resultado: 0 hits en los 45s**, igual que en boot+attract. Ninguna
llamada a `0x8C024208` durante la confirmación de orden ni la transición
inmediatamente posterior.

**Esto es un resultado importante que replantea la hipótesis**: ya van
dos escenarios reales (boot+attract 6 min, y Order Select+transición 45s)
donde `0x8C024208` nunca dispara. O bien:
1. La pantalla que sigue a Order Select (donde el usuario ve "cargando")
   no dispara la carga pesada de assets del stage tan rápido como se
   asumía — puede requerir más tiempo de settle, o un paso intermedio
   (ej. una animación de introducción) antes de la carga real; o
2. `0x8C024208`, identificado por seguir la única cadena de callers de
   `FUN_8C02071A` encontrada, **no es el único gate de recursos
   comprimidos del juego** — podría haber una ruta de carga
   completamente distinta (otro `FUN_8C02071A`-equivalente, o un
   subsistema separado) para assets específicos de stage/fight que
   nunca pasa por esta función.

No se pudo diferenciar entre estas dos explicaciones en esta sesión.
Todos los procesos (flycast-gdb, daemons de pad, reporter) se verificaron
cerrados al finalizar.

**Hipótesis descartada: alias de memoria SH4 (P1 cacheado vs P2 sin
cachear).** El SH4 tiene varias áreas que son alias de la misma RAM
física con distinta política de caché (`0x8Cxxxxxx` = P1 cacheado,
`0xACxxxxxx` = P2 sin cachear — el watchpoint ya validado sobre
`0xA05F7010` usa justamente esa área, para el registro de hardware). Se
comparó, en una sesión en vivo, los 64 bytes en `0x8C024208` (P1) contra
`0xAC024208` (P2) y contra el archivo estático `ax3201p01.fmem1.dec` en
el offset correspondiente: **los tres son byte a byte idénticos**. La
dirección y el contenido de la función son correctos en cualquier vista
de memoria — el motivo de que el breakpoint no dispare no es un problema
de mapeo de direcciones, es que el camino de código genuinamente no se
ejecuta en los escenarios probados hasta ahora.

### Cómo retomar

Después de un rastreo extenso (DMA setup → dispatch por bit comprimido →
dispatch por tipo de wrapper → 3 variantes de reconstrucción de header →
lookup potencia-de-2 → commit a VRAM ×2 → parser TLV confirmado por magic
string → búsqueda de archivo por nombre) sin encontrar el loop de
flag-byte, la conclusión de esta sesión es que **toda la rama explorada
desde `0x8C024208` en adelante asume los bytes ya descomprimidos en RAM**.
El decoder, si es un paso discreto, está en un lugar todavía no
identificado — candidato principal:

1. **El callback de "archivo completo" en la máquina de estados de
   `0x8C03F218`** — no se identificó todavía dónde esa máquina de estados
   notifica "ya terminé de traer los bytes de este archivo, andá a
   procesarlos". Ese punto de conexión (entre el DMA crudo y el primer
   consumidor en `0x8C024208`) es donde más sentido tiene que viva la
   descompresión, y es el único tramo del pipeline de carga que **no** se
   recorrió todavía.
2. **`0x8C040640`** — el "write real" al que llegan ambos commits de VRAM
   (`0x8C053000` y `0x8c040ec0`); probablemente solo hardware/DMA de VRAM,
   pero no confirmado.
3. El resto de `0x8C046EA0` después de `0x8c047030` (no desensamblado
   todavía) y la tabla en `0x8C047064` (lookup por tipo).
4. **Replantear el método**: la búsqueda por patrón de instrucciones
   (`shlr`+branch, loops de copia) y el rastreo de xrefs a mano con
   capstone ya se agotaron sin resultado en una porción sustancial del
   binario (más de 20 funciones inspeccionadas esta sesión, ~600K
   instrucciones totales en el segmento de código). Herramientas con grafo
   de xrefs real (Ghidra/IDA) resolverían esto en minutos en vez de este
   proceso manual función-por-función; sin eso, seguir el mismo método
   tiene retorno decreciente.

Herramienta reusable: `scripts/sh4_disasm.py` (`disasm(addr, len)`,
`disasm_around(addr)`) ya mapea RAM↔offset de archivo correctamente y fue
la base de toda esta sesión. Los scripts de búsqueda de patrones
(`shlr`+branch, loops de copia, xref por literal pool) se armaron ad-hoc
en la sesión y no se commitearon — si hace falta repetir la búsqueda,
recrear el patrón "instrucciones T-safe permitidas entre `shlr` y el
branch" descrito arriba en vez de la búsqueda ingenua (que da falsos
negativos: cualquier `cmp`/`tst` intermedio pisa el flag T y la
"adyacencia estricta" no lo detecta).
