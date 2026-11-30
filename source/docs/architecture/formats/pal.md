# Análisis de Archivos PAL — Paletas de Personaje

## Resumen

Los archivos `.PAL` contienen **paletas de colores indexadas** usadas por los sprites
de los personajes de KOF XI. Cada archivo PAL está emparejado con un archivo UNI
del mismo personaje (formando un par PAL+UNI por personaje).

## Archivos Analizados

| Archivo | Tamaño | Índice ROM | Personaje |
|---------|--------|------------|-----------|
| `0003_0000.PAL` | 6144 bytes | 3 | Personaje 0 |
| `0005_0001.PAL` | 6144 bytes | 5 | Personaje 1 |
| `0007_0002.PAL` | 5984 bytes | 7 | Personaje 2 |

**Convención de nombres:** `XXXX_YYYY.PAL` donde `XXXX` = índice en el filesystem
del ROM y `YYYY` = índice del personaje. Los archivos PAL se intercalan con los UNI
(índices 3,5,7 = PAL; índices 4,6,8 = UNI).

## Formato de Color: ARGB1555 Little-Endian

Cada color se almacena como un valor de **16 bits (2 bytes)** en formato
**little-endian** con la siguiente distribución de bits:

```
Bit:  15   14-10    9-5     4-0
      A    RRRRR   GGGGG   BBBBB
      │    │       │       │
      │    │       │       └─ Blue  (5 bits, 0-31)
      │    │       └───────── Green (5 bits, 0-31)
      │    └───────────────── Red   (5 bits, 0-31)
      └────────────────────── Alpha (1 bit: 0=transparente, 1=opaco)
```

Este formato es el estándar del hardware **PowerVR2** usado en la placa Atomiswave.

### Conversión a RGB de 8 bits

```python
def argb1555_to_rgba(value):
    a = (value >> 15) & 1
    r = (value >> 10) & 0x1F
    g = (value >> 5) & 0x1F
    b = value & 0x1F
    # Escalar de 5 bits (0-31) a 8 bits (0-255)
    r8 = (r << 3) | (r >> 2)
    g8 = (g << 3) | (g >> 2)
    b8 = (b << 3) | (b >> 2)
    a8 = 255 if a else 0
    return (r8, g8, b8, a8)
```

## Estructura Interna

### Sin cabecera (header)

Los archivos PAL **no tienen magic number ni cabecera**. Son datos de paleta crudos
(raw), directamente un arreglo de valores ARGB1555 de 16 bits.

### Organización en sub-paletas de 16 colores

Cada archivo contiene múltiples **sub-paletas de 16 colores** (32 bytes cada una).
Esto corresponde a sprites indexados de **4 bits por píxel (4bpp)**, donde cada
nibble (0–15) mapea a un color de la paleta activa.

| Archivo | Palabras 16-bit | Sub-paletas de 16 colores |
|---------|-----------------|---------------------------|
| `0003_0000.PAL` | 3072 | **192** |
| `0005_0001.PAL` | 3072 | **192** |
| `0007_0002.PAL` | 2992 | **187** |

### Color 0 = Transparente

En **todas** las sub-paletas de los tres archivos, el **color 0** (primer color)
tiene el bit de alpha = 0, lo que lo marca como **transparente**. Esto es estándar
en los sistemas de sprites: el color de índice 0 es el fondo transparente.

Los colores 1–15 tienen alpha = 1 (opacos). La proporción es exactamente
**15/16 = 93.75%** de colores opacos en todos los archivos.

### Proporción Alpha

```
Colores con Alpha=1: 93.75% (15 de cada 16)
Colores con Alpha=0:  6.25% ( 1 de cada 16, siempre índice 0)
```

## Propósito de las Múltiples Sub-Paletas

Las ~187-192 sub-paletas por personaje cubren:

- **Paletas de vestuario** (colores alternativos del traje/pelo del personaje)
- **Efectos de golpe** (flash blanco, rojo cuando recibe daño)
- **Efectos de sombra** (versiones oscurecidas)
- **Efectos especiales** (brillos, fuego, electricidad)
- **Paletas de victoria/derrota**
- **Paletas de HUD/retrato**

## Relación con Archivos UNI

Cada par de archivos forma una unidad completa de personaje:

```
Personaje 0:  0003_0000.PAL (paleta)  +  0004_0000.UNI (sprites + datos)
Personaje 1:  0005_0001.PAL (paleta)  +  0006_0001.UNI (sprites + datos)
Personaje 2:  0007_0002.PAL (paleta)  +  0008_0002.UNI (sprites + datos)
```

Los sprites en el archivo UNI están en formato **4bpp indexado** — cada píxel es
un nibble (0–15) que referencia un color de la sub-paleta activa del PAL.

## Diferencias entre Archivos

- Los archivos de los personajes 0 y 1 tienen el mismo tamaño (6144 bytes = 192 paletas)
- El personaje 2 tiene menos paletas (5984 bytes = 187 paletas), probablemente
  porque tiene menos efectos visuales o variaciones de color
- Los valores RGB del color 0 (transparente) varían entre personajes (sirven como
  "chroma key" visual en herramientas, pero el bit alpha=0 los hace invisibles
  en el juego)

## Ubicación en el Repositorio

Los archivos PAL de ejemplo se encuentran en:

```
rom_samples/paletas/
├── 0003_0000.PAL   (Personaje 0, 192 sub-paletas)
├── 0005_0001.PAL   (Personaje 1, 192 sub-paletas)
└── 0007_0002.PAL   (Personaje 2, 187 sub-paletas)
```
