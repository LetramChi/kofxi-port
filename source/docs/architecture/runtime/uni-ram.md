# Mapeo UNI → RAM: Cómo los datos de personaje viven en memoria

## Resumen ejecutivo

Los archivos `.UNI` de KOF XI se cargan **verbatim (1:1)** en la RAM del Dreamcast/Atomiswave.
Todas las secciones excepto la Sección 22 (píxeles crudos de sprites) se copian sin
transformación alguna en un bloque contiguo de memoria. Cada personaje seleccionado
recibe su propia copia, y **P1 y P2 comparten la misma copia** cuando usan el mismo personaje.

**Hallazgo clave**: El campo `animDataPtr` (+0x200) del player struct es un **puntero SH-4
completo de 4 bytes** (no un offset de 2 bytes como se asumía antes), que apunta
directamente a datos dentro de la Sección 19 del UNI cargado en RAM.

## Metodología

Se utilizó un framecap de 4800 frames (`framecap_20260408_201428`) con ambos equipos
usando Ash / Oswald / Shen Woo. Se buscaron los bytes exactos de cada sección UNI en
los 16 MB de RAM, se trazaron los punteros SH-4 desde los player structs, y se
correlacionó con la documentación del formato UNI existente.

---

## 1. Mapa completo de secciones UNI en RAM

### Shen Woo (0008_0002.UNI) — Región gfx_hi baja

```
Sección  Dirección RAM          Tamaño     Match   Contenido
──────── ─────────────────────── ────────── ─────── ──────────────────────────────
Sec  1   0x9C25C0 - 0x9C28DF         800 B  100%   Tabla de atributos de frame
Sec  2   0x9C28E0 - 0x9C29DF         256 B  100%   Parámetros de hitbox/colisión
Sec  3   0x9C29E0 - 0x9C2F7F       1,440 B  100%   Descriptores de secuencias de animación
Sec  4   0x9C2F80 - 0x9C3FDF       4,192 B  100%   Definiciones de movimientos/comandos
Sec  5   0x9C3FE0 - 0x9C49FF       2,592 B  100%   Sub-header + datos compartidos
Sec  6   0x9C4A00 - 0x9C4A3F          64 B  100%   Datos adicionales de movimientos
Sec  7   0x9C4A40 - 0x9C4A5F          32 B  100%   Configuración corta
Sec  8   0x9C4A60 - 0x9C4A7F          32 B  100%   Parámetros de movimientos
Sec  9   0x9C4A80 - 0x9C4A9F          32 B  100%   Configuración corta
Sec 10   0x9C4AA0 - 0x9DE01F     103,808 B  100%   Tabla de frames de animación (1027 entries)
Sec 11   0x9DE020 - 0x9FE9DF     133,568 B  100%   Metadatos de tiles de sprites
Sec 12   0x9FE9E0 - 0x9FE9FF          32 B  100%   Header de config de sprites
Sec 13   0x9FEA00 - 0xA30AFF     205,056 B  100%   Contenedor SOSB #1 (sprite tiles)
Sec 14   0xA30B00 - 0xA30C5F         352 B  100%   Coordenadas/transformaciones
Sec 15   0xA30C60 - 0xA4145F      67,584 B  100%   Contenedor SOSB #2 (sprite tiles)
Sec 16   0xA41460 - 0xA414BF          96 B  100%   Coords/transformaciones #2
Sec 17   0xA414C0 - 0xA419FF       1,344 B  100%   Datos de timing de animación
Sec 18   0xA41A00 - 0xA44ADF      12,512 B  100%   Datos extendidos de movimientos/frames
Sec 19   0xA44AE0 - 0xA44F9F       1,216 B  100%   Configuraciones adicionales de animación
Sec 20   0xA44FA0 - 0xA44FBF          32 B  100%   Bloque de config final
Sec 22   NO EN RAM                994,146 B  ---    Píxeles 4bpp (va a VRAM/texturas)

Total cargado en RAM: 535,040 bytes (100% de secciones 1-20)
Bloque contiguo: 0x9C25C0 → 0xA44FC0 (~535 KB)
```

### Oswald (0006_0001.UNI) — Región gfx_hi alta

```
Sección  Dirección RAM          Tamaño     Match   Contenido
──────── ─────────────────────── ────────── ─────── ──────────────────────────────
Sec  1   0xB387E0 - 0xB38D7F       1,440 B  100%   Tabla de atributos de frame
Sec  2   0xB38D80 - 0xB38E7F         256 B  100%   Parámetros de hitbox/colisión
Sec  3   0xB38E80 - 0xB393FF       1,408 B  100%   Descriptores de secuencias de animación
Sec  4   0xB39400 - 0xB3ADBF       6,592 B  100%   Definiciones de movimientos/comandos
Sec  5   0xB3ADC0 - 0xB3B7DF       2,592 B  100%*  Sub-header + datos compartidos
Sec  6   0xB3B7E0 - 0xB3BD7F       1,440 B  100%   Datos adicionales de movimientos
Sec  7   0xB3BD80 - 0xB3BE3F         192 B  100%   Configuración corta
Sec  8   0xB3BE40 - 0xB3BFDF         416 B  100%   Parámetros de movimientos
Sec  9   0xB3BFE0 - 0xB3C03F          96 B  100%   Configuración corta
Sec 10   0xB3C040 - 0xB5B4FF     128,192 B  100%   Tabla de frames de animación (1027 entries)
Sec 11   0xB5B500 - 0xB81E9F     158,112 B  100%   Metadatos de tiles de sprites
Sec 12   0xB81EA0 - 0xB81EBF          32 B  100%   Header de config de sprites
Sec 13   0xB81EC0 - 0xBC66BF     280,576 B  100%   Contenedor SOSB #1 (sprite tiles)
Sec 14   0xBC66C0 - 0xBC681F         352 B  100%   Coordenadas/transformaciones
Sec 15   0xBC6820 - 0xBF6ABF     197,280 B  100%   Contenedor SOSB #2 (sprite tiles)
Sec 16   0xBF6AC0 - 0xBF6B9F         224 B  100%   Coords/transformaciones #2
Sec 17   0xBF6BA0 - 0xBF711F       1,408 B  100%   Datos de timing de animación
Sec 18   0xBF7120 - 0xBFA17F      12,384 B  100%   Datos extendidos de movimientos/frames
Sec 19   0xBFA180 - 0xBFA67F       1,280 B  100%   Configuraciones adicionales de animación
Sec 20   0xBFA680 - 0xBFA73F         192 B  100%   Bloque de config final
Sec 22   NO EN RAM              1,066,114 B  ---    Píxeles 4bpp (va a VRAM/texturas)

Total cargado en RAM: ~790,592 bytes (secciones 1-20)
Bloque contiguo: 0xB387E0 → 0xBFA740 (~791 KB)
```

### Ash (0004_0000.UNI) — Región ram_top

```
Sección  Dirección RAM          Tamaño     Match   Contenido
──────── ─────────────────────── ────────── ─────── ──────────────────────────────
Sec  1   0xCFFCE0 - 0xCFFFBF         736 B  100%   Tabla de atributos de frame
Sec  2   0xCFFFC0 - 0xD000BF         256 B  100%   Parámetros de hitbox/colisión
Sec  3   0xD000C0 - 0xD0065F       1,440 B  100%   Descriptores de secuencias de animación
Sec  4   0xD00660 - 0xD018DF       4,736 B  100%   Definiciones de movimientos/comandos
Sec  5   0xD018E0 - 0xD022FF       2,592 B  100%   Sub-header + datos compartidos
Sec  6   0xD02300 - 0xD0247F         384 B  100%   Datos adicionales de movimientos
Sec  7   0xD02480 - 0xD024DF          96 B  100%   Configuración corta
Sec  8   0xD024E0 - 0xD025DF         256 B  100%   Parámetros de movimientos
Sec  9   0xD025E0 - 0xD0261F          64 B  100%   Configuración corta
Sec 10   0xD02620 - 0xD1D49F     110,208 B  100%   Tabla de frames de animación (1027 entries)
Sec 11   0xD1D4A0 - 0xD3D3FF     130,912 B  100%   Metadatos de tiles de sprites
Sec 12   0xD3D400 - 0xD3D41F          32 B  100%   Header de config de sprites
Sec 13   0xD3D420 - 0xD741FF     224,736 B  100%   Contenedor SOSB #1 (sprite tiles)
Sec 14   0xD74200 - 0xD7437F         384 B  100%   Coordenadas/transformaciones
Sec 15   0xD74380 - 0xD8E73F     107,456 B  100%   Contenedor SOSB #2 (sprite tiles)
Sec 16   0xD8E740 - 0xD8E79F          96 B  100%   Coords/transformaciones #2
Sec 17   0xD8E7A0 - 0xD8F1FF       2,656 B  100%   Datos de timing de animación
Sec 18   0xD8F200 - 0xD921FF      12,288 B  100%   Datos extendidos de movimientos/frames
Sec 19   0xD92200 - 0xD92B3F       2,368 B  100%   Configuraciones adicionales de animación
Sec 20   0xD92B40 - 0xD92BBF         128 B  100%   Bloque de config final
Sec 22   NO EN RAM              1,293,474 B  ---    Píxeles 4bpp (va a VRAM/texturas)

Total cargado en RAM: 594,496 bytes (de 601,824 teóricos; 98.8%)
Bloque contiguo: 0xCFFCE0 → 0xD92BC0 (~594 KB)
```

> **Nota sobre el match parcial de Ash Sec 4 y Sec 5**: El script de búsqueda
> lineal encontró primero coincidencias parciales en la región de Shen Woo
> (0x9C2F80, 0x9C3FE0) porque hay datos similares entre personajes. Las
> ubicaciones reales 100% de Ash están en 0xD00660 (Sec 4) y 0xD018E0 (Sec 5),
> contiguas al resto de su bloque.

---

## 2. Layout de memoria general

```
RAM Address Map (16 MB)
═══════════════════════════════════════════════════════════════

  0x000000 ┬─── Código del juego / ejecutable ──────────────
           │
  0x190000 ├─── Player structs (P1 s0-s2, P2 s0-s2) ───────
           │    0x19885C = P1 slot0 player struct
           │    0x199660 = P1 slot1
           │    0x19A464 = P1 slot2
           │    0x19B2AC = P2 slot0
           │    0x19C0B0 = P2 slot1
           │    0x19CEB4 = P2 slot2
           │
  0x270000 ├─── Team structs ───────────────────────────────
           │    0x27CB50 = P1 Team
           │    0x27CD48 = P2 Team
           │
  0x300000 ├─── Decomp region ──────────────────────────────
           │    Región de descompresión temporal (LZSS)
           │
  0x35B300 ├─── Character Descriptor Table ─────────────────
           │    Tabla de 0x98 bytes por personaje cargado
           │    (punteros a fin de bloque UNI + metadatos)
           │
  0x400000 ├─── gfx_lo region ──────────────────────────────
           │
  0x800000 ├─── gfx_hi region ─────────────────────────────┐
           │                                                │
  0x9C25C0 │    ┌── Shen Woo UNI (535 KB) ──────────┐      │
           │    │ Sec 1-20 contiguas                │      │
  0xA44FC0 │    └───────────────────────────────────┘      │
           │                                                │
  0xB387E0 │    ┌── Oswald UNI (791 KB) ────────────┐      │
           │    │ Sec 1-20 contiguas                │      │
  0xBFA740 │    └───────────────────────────────────┘      │
           │                                                │
  0xC00000 ├─── ram_top region ────────────────────────────┘
           │
  0xCFFCE0 │    ┌── Ash UNI (594 KB) ───────────────┐
           │    │ Sec 1-20 contiguas                │
  0xD92BC0 │    └───────────────────────────────────┘
           │
  0xF32800 │    Otros datos (posiblemente más personajes
           │    si hubiera un roster distinto)
           │
  0xFFFFFF └─── Fin de RAM (16 MB)
```

**Orden de carga por charID**: Los personajes se cargan de mayor a menor charID
en la región gfx_hi, y el de menor charID (Ash, charID=0x00) termina en ram_top.
Esto sugiere un allocator de stack descendente.

---

## 3. Punteros en el Player Struct que apuntan a datos UNI

### 3.1 `animDataPtr` (+0x200) — Puntero SH-4 a Sección 19

**Descubrimiento crítico**: Este campo NO es un `u16` como se asumía en
`analysis_utils.py`. Es un **puntero SH-4 completo de 4 bytes** (formato `0x8Cxxxxxx`)
que apunta directamente dentro de la Sección 19 (configuraciones adicionales de animación)
del UNI del personaje activo.

```
Player             Action  Puntero SH-4    RAM Target     Ubicación en UNI
───────────────── ──────── ─────────────── ────────────── ──────────────────
P1 s0 Ash          act=87  0x8CD924BE      0xD924BE       Sec 19 + 0x02BE
P1 s1 Oswald       act=66  0x00000000      (null)         KO anim, sin UNI
P1 s2 Shen Woo     act=87  0x8CA44D9E      0xA44D9E       Sec 19 + 0x02BE
P2 s0 Ash          act= 0  0x8CD92412      0xD92412       Sec 19 + 0x0212
P2 s1 Oswald       act=87  0x8CBFA43E      0xBFA43E       Sec 19 + 0x02BE*
P2 s2 Shen Woo     act=87  0x8CA44D9E      0xA44D9E       Sec 19 + 0x02BE
```

**Observaciones**:
- Los personajes "benched" (action=87) comparten offset +0x02BE dentro de su Sec 19
  — esto podría ser la definición de la pose de espera/standby.
- El personaje activo (P2 Ash, action=0 idle) apunta a +0x0212, un offset diferente
  — la animación de idle.
- Cuando un personaje está en animación de KO (P1 Oswald, action=66), el puntero se
  resetea a null (0x00000000).
- **P1 y P2 Shen Woo apuntan a la MISMA dirección** (0xA44D9E) porque comparten la
  misma copia de datos UNI en RAM.

### 3.2 `+0x3F8` y `+0x3FC` — Punteros a Sección 4 (definiciones de movimientos)

Estos dos campos de 4 bytes son punteros SH-4 que apuntan dentro de la Sección 4
del UNI del personaje. Sección 4 contiene las definiciones de movimientos/comandos.

```
Player             +0x3F8 target    +0x3FC target    Offset en Sec 4
───────────────── ────────────────── ────────────────── ─────────────────
P1 s0 Ash          0xD00FC2          0xD00FCA          +0x0962 / +0x096A
P1 s2 Shen Woo     0x9C38E2          0x9C38EA          +0x0962 / +0x096A
P2 s0 Ash          0xD0080E          0xD00818          +0x01AE / +0x01B8
P2 s1 Oswald       0xB39D60          0xB39D68          +0x0960 / +0x0968
P2 s2 Shen Woo     0x9C38E2          0x9C38EA          +0x0962 / +0x096A
```

**Observaciones**:
- Los personajes benched (P1 Ash, P1 Shen Woo, P2 Oswald, P2 Shen Woo) apuntan al
  offset ~0x0960 de sus respectivas Sec 4 — posiblemente la definición del estado
  "standby".
- El personaje activo (P2 Ash, action=0) apunta a +0x01AE — una posición diferente
  correspondiente al estado "idle".
- Los dos campos siempre están separados por 8 bytes (0x3FC - 0x3F8 = 4, pero el
  contenido apuntado dista 8: 0x096A - 0x0962 = 8), sugiriendo que representan
  dos sub-estructuras consecutivas de 8 bytes dentro de la definición de movimiento.
- P1 y P2 del mismo personaje benched apuntan a la misma dirección si ambos están
  en standby, confirmando la copia compartida.

### 3.3 `+0x09C` — Puntero al Character Descriptor (región decomp)

Este campo apunta a una estructura de 16+ bytes en la región decomp (~0x35Bxxx)
que actúa como **descriptor de personaje cargado**.

```
Player            Dirección     Contenido (primeros 16 bytes)
───────────────── ──────────── ─────────────────────────────────────────
Ash               0x35B308     C0 2B D9 8C  E0 AB 00 00  00 05 00 00  08 00 00 00
Oswald            0x35B3A0     40 A7 BF 8C  E0 AB 00 00  00 05 00 00  08 00 00 00
Shen Woo          0x35B438     C0 4F A4 8C  E0 AB 00 00  00 05 00 00  08 00 00 00
```

**Decodificación del descriptor**:

```
Offset  Tamaño  Campo                   Ash            Oswald         Shen Woo
+0x00   4       Puntero al fin del       0x8CD92BC0     0x8CBFA740     0x8CA44FC0
                bloque UNI              (= RAM end      (= RAM end     (= RAM end
                                        de Sec 20+1)   de Sec 20+1)   de Sec 20+1)
+0x04   4       Constante               0x0000ABE0     0x0000ABE0     0x0000ABE0
                                        (43,488)       (43,488)       (43,488)
+0x08   4       Constante               0x00000500     0x00000500     0x00000500
                                        (1,280)        (1,280)        (1,280)
+0x0C   4       Constante               0x00000008     0x00000008     0x00000008
```

**Hallazgo**: El primer campo del descriptor es un puntero SH-4 al **byte
inmediatamente después del fin del bloque UNI** (justo después de Sec 20).
Esto confirma que el engine conoce la extensión exacta del bloque de datos UNI
de cada personaje.

**Compartido**: P1 y P2 del mismo personaje apuntan al **mismo descriptor**.
Los descriptores están separados por 0x98 = 152 bytes entre sí:
```
Ash_desc    = 0x35B308
Oswald_desc = 0x35B3A0  (Ash + 0x98)
Shen_desc   = 0x35B438  (Oswald + 0x98)
```

Esto sugiere una tabla de descriptores de personajes cargados con entries de 0x98
bytes cada una.

---

## 4. Correlación charID → índice ROM → UNI

El roster del juego sigue un esquema de indexación predecible:

```
charID  PAL_idx  UNI_idx  ROM PAL          ROM UNI
──────  ───────  ───────  ───────────────── ──────────────────
0x00    3        4        0003_xxxx.PAL     0004_0000.UNI (Ash)
0x01    5        6        0005_xxxx.PAL     0006_0001.UNI (Oswald)
0x02    7        8        0007_xxxx.PAL     0008_0002.UNI (Shen Woo)
...     ...      ...      ...               ...
```

Fórmulas: `PAL_idx = 2 × charID + 3`, `UNI_idx = 2 × charID + 4`

Los índices ROM 0, 1, 2 son archivos del sistema (probablemente fix tiles,
fuentes, datos de UI).

---

## 5. Sección 22 — Sprite pixels: ¿dónde van?

La Sección 22 contiene los **datos crudos de píxeles** (formato 4bpp, ~1 MB por
personaje). Esta sección **NO se encuentra en la RAM principal** con match
significativo. Las coincidencias reportadas en offsets bajos (0x200000, etc.)
son falsos positivos por bytes comunes (runs de ceros al inicio de datos gráficos).

Las posibilidades son:
1. **VRAM/Texture RAM**: El PowerVR2 del Dreamcast/Atomiswave tiene su propia memoria
   de texturas separada de la RAM principal. Los datos de sprites probablemente se
   envían directamente al GPU.
2. **Descompresión on-demand**: Los sprites se descomprimen y envían al GPU frame por
   frame según la animación activa, sin mantener una copia completa en RAM en ningún
   momento.

---

## 6. Flujo de datos: UNI → RAM → Player Struct → Hitboxes

```
┌──────────────────────────────────────────────────────────────────┐
│                    ARCHIVO .UNI en ROM                            │
│  ┌─────────┐                                                     │
│  │ Header  │ 22 secciones empaquetadas                           │
│  │ Sec 1-20│ → Se cargan VERBATIM en RAM (bloque contiguo)      │
│  │ Sec 22  │ → Se envía a VRAM/texturas (no en RAM principal)   │
│  └─────────┘                                                     │
└──────────────────────────────────────────────────────────────────┘
         │ Carga 1:1
         ▼
┌──────────────────────────────────────────────────────────────────┐
│                    BLOQUE UNI EN RAM                              │
│                                                                   │
│  ┌── Sec 4 ──────────────────────────────────┐                   │
│  │ Definiciones de movimientos/comandos       │                   │
│  │ ← player+0x3F8/0x3FC apuntan aquí         │                   │
│  └────────────────────────────────────────────┘                   │
│                                                                   │
│  ┌── Sec 10 ─────────────────────────────────┐                   │
│  │ Tabla de 1027 offsets de frames            │                   │
│  │ Cada offset → cabecera de 32 bytes con:    │                   │
│  │   - duration, flags, grid dims             │                   │
│  │   - hitbox_1[6B] + hitbox_2[6B]            │                   │
│  │ ← El engine indexa con animFrameIndex      │                   │
│  └────────────────────────────────────────────┘                   │
│                                                                   │
│  ┌── Sec 19 ─────────────────────────────────┐                   │
│  │ Configuraciones adicionales de animación   │                   │
│  │ ← animDataPtr (+0x200) apunta aquí         │                   │
│  └────────────────────────────────────────────┘                   │
│                                                                   │
└──────────────────────────────────────────────────────────────────┘
         │ El engine lee Sec 10
         │ usando animFrameIndex
         ▼
┌──────────────────────────────────────────────────────────────────┐
│                    PLAYER STRUCT (+0x314)                         │
│                                                                   │
│  hitboxesActive (+0x39E): bitmask de 7 slots                     │
│  Hitbox[0..6]: 10 bytes cada uno                                 │
│    [half_w, box_id, half_h, y_off, x_off, ?, ?, ?, ?, ?]        │
│                                                                   │
│  Los hitboxes UNI (6 bytes) se expanden a 10 bytes en runtime    │
│  agregando campos computados (posición final, flags de facing)   │
└──────────────────────────────────────────────────────────────────┘
```

---

## 7. Corrección al modelo de datos: animDataPtr es u32, no u16

En `tools/analysis_utils.py`, `animDataPtr` estaba definido como:

```python
"animDataPtr": (0x200, 2, "H"),  # u16 — INCORRECTO
```

El valor correcto es:

```python
"animDataPtr": (0x200, 4, "I"),  # u32 — puntero SH-4 completo
```

Los valores de 2 bytes que se leían anteriormente (e.g., `0x24BE`, `0x4D9E`)
eran en realidad la **mitad baja del puntero SH-4**. Al leer 4 bytes, se obtiene
el puntero completo (e.g., `0x8CD924BE`) que se puede traducir directamente a
offset RAM con la fórmula estándar: `(ptr & 0x1FFFFFFF) - 0x0C000000`.

---

## 8. Preguntas abiertas (estado actualizado)

### Resueltas

1. **✅ ¿Cómo se indexa Sec 10 desde el player struct?** — `animFrameIndex`
   (+0x2A4, u8) es un **índice directo** en la tabla de offsets u32 de Sec 10.
   → Ver sección 9.

2. **✅ ¿Qué es el campo +0x226 (`charBankSelector`)?** — Es un selector de banco
   que cambia durante acciones especiales (e.g., Ash: 0→20 durante act=186, charID
   0x0D: 0→2→41). Probablemente selecciona variantes de sprites o paletas para
   power-ups / supers.
   → Ver sección 13.

3. **⏳ ¿Sección 22 usa DMA a VRAM?** — Aún no confirmado. La Sec 22 (píxeles
   4bpp) sigue sin aparecer en los 16 MB de RAM principal. Se mantiene la hipótesis
   de transferencia directa a la memoria de texturas del PowerVR2.

4. **✅ ¿Cómo se expanden los 6B de hitbox UNI a los 10B del player struct?** —
   Decodificado completamente: posY = half_h × 2, boxID se copia directo, half_w
   pasa a RT+6, y los campos extra1/extra2 del UNI se copian a RT+8/RT+7.
   → Ver sección 12.

5. **✅ Tabla de descriptores completa** — 4 entries de 0x98 bytes en esta partida
   (1 desconocido + 3 personajes del equipo). Contiene punteros SH-4 a **todas las
   secciones UNI** del personaje.
   → Ver sección 10.

### Nuevas preguntas

6. **¿Qué son los campos constantes del descriptor?** — Los campos +0x04 (0xABE0 =
   44,000), +0x08 (0x500 = 1,280), +0x0C (8), +0x10 (8) son idénticos para todos
   los personajes. ¿Son parámetros globales del engine (texturas, paletas, grid)?

7. **¿Qué apunta `+0x14` y `+0x24` del descriptor?** — Ambos son SH-4 pointers
   que caen ANTES de Sec 1 en RAM (separados ~60 bytes). Podrían apuntar al header
   de secciones UNI o a una tabla de offsets pre-sección.

8. **¿Cómo se determina el slot de runtime para cada hitbox?** — Los hitboxes UNI
   se colocan en diferentes slots RT (2, 3, 6...) pero el mecanismo de asignación
   no es por índice 1:1. Posiblemente box_id determina el slot destino.

9. **¿Cuál es el formato completo de Sec 4 (move definitions)?** — Empieza con
   una tabla de offsets u16, seguida de bloques con comandos tipo `XX A0` que
   parecen ser opcodes de un lenguaje interpretado de movimientos.

---

## 9. Mecanismo de indexación de Sec 10 (animFrameIndex)

El campo `animFrameIndex` (+0x2A4, u8) del player struct es un **índice directo**
en la tabla de offsets u32 que encabeza la Sección 10. No pasa por Sec 3 ni Sec 19
como intermediarios.

### Flujo de resolución

```
animFrameIndex (u8, +0x2A4)
    │
    ▼
Sec 10 offset table ──── 1027 entries de u32 LE ────
    │                     cada u32 = offset relativo
    │                     dentro de Sec 10 al frame header
    ▼
Frame header (32 bytes)
    ├── duration      (+0, u8)    Duración en ticks del engine
    ├── flags         (+1, u8)    Flags de frame (0x20, 0xA0, etc.)
    ├── state_type    (+2, u8)    Tipo de estado de animación
    ├── hitbox_flags  (+7, u8)    Bitmask de hitboxes activos
    ├── grid_w        (+8, u8)    Columnas del sprite grid
    ├── grid_h        (+9, u8)    Filas del sprite grid
    ├── tile_ref      (+12, u16)  Referencia a descriptor de tile
    ├── sprite_idx    (+16, u8)   Índice de secuencia de sprite
    ├── hitbox_0      (+20, 6B)   Primer hitbox embebido
    └── hitbox_1      (+26, 6B)   Segundo hitbox embebido
```

> **Nota (19 octubre 2026):** este diagrama es el del modelo refutado de «frame
> header de 32 bytes». En el registro vigente de Sec10 (`2 B` de cabecera + `10 B`
> de cuerpo + `6 B` por descriptor activo, ver
> [uni-animations.md](../formats/uni-animations.md) §2.1) `+12` y `+14` son los
> offsets de dibujo x/y — enteros de 10 bits con signo — y `+16` lleva 10 bits de
> `frame_id`, 2 de flags y 4 de índice de descriptor.

### Evidencia empírica

```
Personaje   Frame  Action  animIdx  Sec10 Offset  Duration  Flags   HBflags
──────────  ─────  ──────  ───────  ────────────  ────────  ──────  ───────
Ash           200       0        7       0x01378         2    0x20     0x0F
Ash           300      58       62       0x024AC         3    0x20     0x0F
Ash           500       0        3       0x011D8         5    0x20     0x00
Ash           700      72       72       0x02928         4    0x00     0x00
Ash           900     173       71       0x028D4         2    0x00     0x0F
Shen Woo      700     204       41       0x01B4C         6    0x00     0x00
Shen Woo      900     125      137       0x04E8E         1    0x20     0x00
Shen Woo     2500       0        3       0x0123C         2    0x00     0x00
```

El `animFrameIndex` cambia continuamente (cycling 0→7→12→19→23→0 para Ash idle)
mientras el personaje está animando. El offset resultante apunta siempre a una
posición válida dentro de Sec 10 con datos coherentes de duración y flags.

---

## 10. Tabla de descriptores de personaje: decode completo (0x98 bytes)

Se encontraron **4 entries** en la tabla de descriptores a partir de 0x35B270,
con stride de 0x98 (152 bytes). Un entry desconocido (charID no identificado)
más los 3 personajes del equipo actual.

### Layout del descriptor

```
Offset  Tam  Campo                        Ash              Oswald           Shen Woo
──────  ───  ──────────────────────  ──────────────── ──────────────── ────────────────
+0x00    4   UNI block end (SH-4)    0x8CD92BC0       0x8CBFA740       0x8CA44FC0
+0x04    4   Constante A             0x0000ABE0       0x0000ABE0       0x0000ABE0
+0x08    4   Constante B             0x00000500       0x00000500       0x00000500
+0x0C    4   Constante C             0x00000008       0x00000008       0x00000008
+0x10    4   Constante D             0x00000008       0x00000008       0x00000008
+0x14    4   → (pre-Sec1)            0xCFED40         0xB37D20         0x9C1D00
+0x18    4   → Sec 10 START          0xD02620         0xB3C040         0x9C4AA0
+0x1C    4   → Sec 11 START          0xD1D4A0         0xB5B500         0x9DE020
+0x20    4   → Sec 1  START          0xCFFCE0         0xB387E0         0x9C25C0
+0x24    4   → (pre-Sec1 +0x60)      0xCFEDA0         0xB37D80         0x9C1D60
+0x28    4   → Sec 4  START          0xD00660         0xB39400         0x9C2F80
+0x2C    4   → Sec 5  START          0xD018E0         0xB3ADC0         0x9C3FE0
+0x30    4   → Sec 6  START          0xD02300         0xB3B7E0         0x9C4A00
+0x34    4   → Sec 7  START          0xD02480         0xB3BD80         0x9C4A40
+0x38    4   → Sec 8  START          0xD024E0         0xB3BE40         0x9C4A60
+0x3C    4   → Sec 9  START          0xD025E0         0xB3BFE0         0x9C4A80
+0x40    4   → Sec 2  START          0xCFFFC0         0xB38D80         0x9C28E0
+0x44    4   → Sec 3  START          0xD000C0         0xB38E80         0x9C29E0
+0x48    4   → Sec 14 START          0xD74200         0xBC66C0         0xA30B00
+0x4C    4   → Sec 16 START          0xD8E740         0xBF6AC0         0xA41460
+0x50    4   → Sec 13 START          0xD3D420         0xB81EC0         0x9FEA00
+0x54    4   → Sec 15 START          0xD74380         0xBC6820         0xA30C60
+0x58    4   → Sec 17 START          0xD8E7A0         0xBF6BA0         0xA414C0
+0x5C    4   → Sec 18 START          0xD8F200         0xBF7120         0xA41A00
+0x60    4   → Sec 19 START          0xD92200         0xBFA180         0xA44AE0
+0x64    4   → Sec 20 START          0xD92B40         0xBFA680         0xA44FA0
+0x68    4   (null)                  0x00000000       0x00000000       0x00000000
+0x6C    4   Flag/const              0xABE00001       0xABE00001       0xABE00001
+0x70    4   ID parcial?             0x00209DE5       0x00208224       0x0020795B
+0x74   32   (zeros)                 0                0                0
+0x94    4   Siempre 2               0x00000002       0x00000002       0x00000002
```

### Observaciones clave

- **21 punteros SH-4** (offsets +0x00 a +0x64) apuntan directamente a las
  secciones UNI cargadas en RAM. El engine usa estos punteros como fast-path
  para acceder a cualquier sección sin buscar.

- Los **punteros no están en orden de sección**: La secuencia de secciones
  en el descriptor es 10, 11, 1, ?, 4, 5, 6, 7, 8, 9, 2, 3, 14, 16, 13,
  15, 17, 18, 19, 20. Esto probablemente refleja el orden de acceso más
  frecuente del engine.

- El campo +0x14 y +0x24 son ligeramente anteriores a Sec 1 en RAM. La
  distancia varía por personaje (Ash: 4000B, Oswald: 2752B, Shen: 2240B),
  sugiriendo que apuntan al **inicio del bloque UNI** (antes de Sec 1),
  posiblemente a la tabla de offsets de secciones del header UNI.

- +0x94 = 2 para todos los personajes (¿team slot? ¿total de paletas?).

---

## 11. Estructura de Sec 3 (Descriptores de secuencias de animación)

Sec 3 contiene una tabla de offsets seguida de datos de secuencias de animación.

### Header: Tabla de offsets u16

```
Ash Sec 3 (1440 bytes):

+0000: 1A 00   ← Primer offset = 0x001A (26 decimal)
+0002: 9A 04   ← 1178 (offset a secuencia 1)
+0004: B2 04   ← 1202
+0006: B8 04   ← 1208
+0008: E8 04   ← 1256
+000A: 48 05   ← 1352
+000C: 50 05   ← 1360
+000E: 60 05   ← 1376
+0010: 6C 05   ← 1388
+0012: 74 05   ← 1396
+0014: 7E 05   ← 1406
+0016: 82 05   ← 1410
+0018: FF FF   ← Terminador (0xFFFF)
```

El primer u16 (0x1A = 26) apunta al byte 26 dentro de Sec 3, que es exactamente
donde empieza la primera secuencia de datos después del terminador 0xFFFF. Hay
12 offsets válidos (posiblemente 12 animaciones base o estados de movimiento).

### Datos de secuencia (post-header)

```
+001A: 01 00 05 04 00 00 07 06 05 00 06 00 00 00 00 00
+002A: 07 00 01 00 08 07 00 00 0A 09 07 00 08 00 00 00
```

Los datos consisten en bloques de bytes pequeños (0x00-0x0F), posiblemente
indexando frames de animación dentro de la tabla de Sec 10. Cada secuencia
define una cadena de frames con timing y transiciones.

---

## 12. Expansión de hitbox: UNI 6 bytes → Runtime 10 bytes

### Mapeo de campos UNI → Runtime

```
UNI (6 bytes en Sec 10 frame header):
  +0: half_width   (u8)    Mitad del ancho de la caja
  +1: box_id       (u8)    Tipo de hitbox (→ boxtypes_common.lua)
  +2: half_height  (u8)    Mitad de la altura de la caja
  +3: y_offset     (s8)    Offset vertical adicional (signed)
  +4: extra1       (u8)    Altura real para el engine (?)
  +5: extra2       (u8)    Anchura real para el engine (?)

Runtime (10 bytes en player struct +0x314):
  +0: posX         (s16)   Posición X final (rel. al personaje)
  +1: posY         (s16)   Posición Y final (= half_height × 2)
  +4: boxID        (u8)    Copia directa de UNI box_id
  +5: unk5         (u8)    Siempre 0 observado
  +6: halfWidth    (u8)    Copia directa de UNI half_width
  +7: width        (u8)    Copia de UNI extra2
  +8: height       (u8)    Copia de UNI extra1
  +9: flags        (u8)    0xFF = normal, 0x00 = ataque/especial

        UNI  →  Runtime
        ────────────────────────────────
        half_w → RT[6]  (halfWidth)
        box_id → RT[4]  (boxID)
        half_h → RT[2:4] × 2  (posY)
        y_off  → afecta RT[0:2] (posX, con facing)
        extra1 → RT[8]  (height)
        extra2 → RT[7]  (width)
```

### Evidencia: Oswald idle (frame 190)

```
UNI HB0: [3F 01 30 00 0C 0C]
  half_w=63  box_id=0x01(vuln)  half_h=48  y_off=0  ex1=12  ex2=12

RT slot 2: [00 00 60 00 01 00 3F 0C 0C FF]
  posX=0  posY=96  boxID=0x01  unk=0  half_w=63  w=12  h=12  flags=0xFF
                    ↑            ↑     ↑          ↑     ↑
                    box_id       0     half_w     ex2   ex1
  posY = 48 × 2 = 96 ✓

UNI HB1: [3F 02 17 00 2E 18]
  half_w=63  box_id=0x02(vuln)  half_h=23  y_off=0  ex1=46  ex2=24

RT slot 3: [00 00 2E 00 02 00 3F 18 2E FF]
  posX=0  posY=46  boxID=0x02  unk=0  half_w=63  w=24  h=46  flags=0xFF
  posY = 23 × 2 = 46 ✓ | w = ex2 = 24 ✓ | h = ex1 = 46 ✓
```

### Asignación de slots runtime

Los hitboxes UNI **no se asignan 1:1 a los slots de runtime** (UNI HB0 ≠ RT slot 0).
En idle, los dos hitboxes de vulnerabilidad se colocan en slots 2 y 3 (vulnBox2 y
vulnBox3 según la nomenclatura Lua). Los slots parecen asignarse por tipo:

```
Slot  Nombre (Lua)    box_id típico    Uso
────  ──────────────  ──────────────   ──────────────────
  0   attackBox       0x20-0x60        Cajas de ataque
  1   vulnBox1        0x01-0x0D        Vulnerabilidad
  2   vulnBox2        0x01-0x0D        Vulnerabilidad
  3   vulnBox3        0x01-0x0D        Vulnerabilidad
  4   grabBox         0x1C-0x1E        Agarre/guard
  5   hb6             ?                (Uso especial)
  6   collisionBox    0x01-0x02        Colisión push
```

El campo `hitboxesActive` (+0x39E, u8 bitmask) indica qué slots están activos
en el frame actual. Por ejemplo, 0x0C = bits 2,3 = vulnBox2 + vulnBox3.

### Observación sobre persistencia

Los hitboxes de runtime son **persistentes** (sticky): cuando el engine cambia
de frame de animación, los slots que no se actualizan conservan los valores del
frame anterior hasta que se sobrescriben o se desactivan vía `hitboxesActive`.

---

## 13. charBankSelector (+0x226): Análisis

El campo `charBankSelector` (u8 en +0x226) cambia de valor durante ciertos
estados de acción, sugiriendo que selecciona entre bancos alternativos de datos
de sprite/animación.

### Valores observados por personaje

```
Jugador        Personaje          Valores observados
─────────────  ─────────────────  ──────────────────
P1 slot 0      Ash               {0}
P1 slot 1      Oswald            {0}
P1 slot 2      Shen Woo          {0}
P2 slot 0      Ash               {0, 20}
P2 slot 1      Oswald            {0}
P2 slot 2      Shen Woo          {0}
P2 slot 1      charID=0x0D (*)   {0, 2, 41}
```

(*) El charID 0x0D aparece transitoriamente — posiblemente un personaje
invocado (striker/assist) o un reemplazo durante un tag.

### Correlación con acciones

```
Frame   Personaje  Action  Bank  Observación
──────  ─────────  ──────  ────  ─────────────────
  200   Ash           0      0   Idle normal
  400   Ash         186     20   Acción especial (super?)
  500   Ash           0      0   Vuelve a idle → bank reset
```

El bank=20 aparece durante `act=186` (posible super move). Para charID=0x0D,
los valores {0, 2, 41} sugieren múltiples estados/variantes. El valor de bank
podría indexar en la tabla del descriptor (+0x14 a +0x64) para apuntar a datos
alternativos de sprite.

---

## 14. Bloque +0x200-0x230 del Player Struct: Campos decodificados

Análisis del bloque de 48 bytes a partir de +0x200 del player struct, que
contiene los campos de control de animación/estado.

### Layout reconstruido

```
Offset  Tam  PLAYER_OFFSETS key     Tipo    Descripción
──────  ───  ───────────────────    ────    ───────────────────────────────────
+0x200   4   animDataPtr            u32     Puntero SH-4 a Sec 19 (anim config)
+0x204   1   actionCategory         u8      Categoría numérica del action type
+0x205   3   (desconocido)                  Posible sub-categoría o padding
+0x208   4   (puntero?)             u32     SH-4 ptr observado en algunos states
+0x20C   4   (flags/state)          u32     Bit field, varía con action
+0x210   4   (desconocido)                  Mayormente 0
+0x214   4   (counter A)            u32     0 o 1, posible flag booleano
+0x218   4   (counter B)            u32     0 o 1, similar
+0x21C   4   (timer/value)          u32     Varía: 0xFF en idle, 0x2A en KO,
                                            0x28/0x47 en combos
+0x220   4   (desconocido)                  Siempre 0 observado
+0x224   2   (desconocido)                  Posible offset o flags
+0x226   1   charBankSelector       u8      Selector de banco de sprites
+0x227   1   (desconocido)                  Posible padding
+0x228   4   (counter/timer)        u32     Varía: 0x60, 0xBA, etc.
+0x22C   4   (desconocido)                  0x14 durante ciertos acts, 0 otros
```

### Patrones observados (dumps de P2 activo)

```
Frame   act  +200(ptr)   +204  +208(ptr)   +20C  +214 +218 +21C   +228
──────  ───  ──────────  ────  ──────────  ────  ──── ──── ────   ────
  200     0  8CD92412      0   00000000    0000    1    1   0xFF   0x00
  300    58  00000000    0xA0  8CD921F9    0000    1    1   0xFF   0x60
  400   186  8CD92618    0x7A  8CD9215F    0001    0    0   0x47   0x60
  500     0  8CD92412      0   8CD921F9    0001    1    0   0xFF   0xBE
  700    72  00000000    0x0A  00000000    0000    1    1   0xE6   0xBA
  800   173  8CD92602    0xFF  8CD92096    0001    0    1   0x2A   0xBA
```

**Observaciones**:
- `animDataPtr` (+0x200) se anula (=0) durante ciertos estados de acción
  (act=58, act=72), posiblemente indicando animaciones controladas por el
  engine en lugar de datos UNI precargados.
- El campo +0x208 parece ser otro puntero SH-4 a Sec 19 (cuando no es null,
  apunta dentro del rango de Sec 19 del personaje).
- +0x21C contiene 0xFF durante idle, valores menores durante combos/KO,
  posible health/guard/timer.
- +0x204 (`actionCategory`) agrupa actions: 0=idle, 0xA0=ground_normal,
  0x7A=super??, 0xFF=KO.

---

## 15. Estructura de Sec 19 (Configuración de animación)

Sec 19 es el target del puntero `animDataPtr` (+0x200). Contiene datos de
configuración que controlan la reproducción de animaciones.

### Header (Ash, 2368 bytes)

```
+0000: 10 00 9E 04  FF FF FF FF  FF FF FF FF  FF FF FF FF
        ↑           ↑
        offset_base  total_size? (0x049E = 1182)
```

Los primeros 2 bytes (0x0010 = 16) indican el offset al inicio de la tabla
de datos. El segundo u16 (0x049E = 1182) podría ser el tamaño total de datos.
Bytes +4 a +F están rellenados con 0xFF.

### Tabla de offsets (a partir de +0x10)

```
+0010: 00 01 02 02 04 02 06 02 08 02 0A 02 0C 02 0E 02
+0020: 10 02 11 02 13 02 15 02 17 02 19 02 1B 02 1D 02
```

Interpretados como pares de bytes: cada par define un rango (start, end?)
dentro de los datos de Sec 19. Por ejemplo:

```
Par 0:  0x00, 0x01  → rango de 1 entrada
Par 1:  0x02, 0x02  → rango vacío / mismo punto
Par 2:  0x04, 0x02  → (?)
```

Alternativamente como u16 LE: 0x0100, 0x0202, 0x0204, 0x0206, 0x0208...
que se incrementan en 2 (posibles offsets a pares de bytes de datos de animación).

### Zonas de datos específicas

**Offset +0x0212 (idle target)**: El puntero animDataPtr de Ash idle apunta aquí.

```
+0212: 00 FF 01 FF 02 FF 09 FF 04 FF 03 FF 05 FF
+0220: FF 20 FF 24 FF 28 FF 21 FF 25 FF 29 FF 21
```

Patrón: `valor FF valor FF valor FF...` — los valores 0x00-0x09 son posibles
índices de secuencia de animación, separados por delimitadores 0xFF. Estos
indices podrían referir a las secuencias definidas en Sec 3.

Después del primer grupo (00-05, con 09 intercalado), aparecen valores
0x20-0x2B que corresponden a box_id de tipo `attack` en boxtypes_common.lua.
Esto sugiere que la estructura mezcla secuencias de animación con datos de
colisión/ataque.

**Offset +0x02BE (bench/standby target)**: Todos los personajes benched apuntan aquí.

```
+02BE: FF 31 FF 35 FF 49 FF 33 7A FF 35 FF 4B FF 31 7A
+02CE: FF 35 7A FF 49 7A FF 31 7A FF 35 7A FF 4B 7A FF
```

Patrón diferente con valores 0x31, 0x35, 0x49, 0x4B (box_ids), intercalados
con 0x7A (= 122). El byte 0x7A aparece como un modificador — podría indicar
un estado especial de la caja (transparente/inactivo durante bench?).

---

## 16. Sec 4: Move definitions (formato parcial)

Sec 4 contiene las definiciones de movimientos, referenciados por los campos
+0x3F8/+0x3FC del player struct. El formato consiste en una tabla de offsets
seguida de bloques de comandos.

### Tabla de offsets (Ash, 4736 bytes)

```
+0000: D5 00   ← primer offset = 0x00D5 (213 decimal)
+0002: 02 00   ← segundo = 0x0002 (offset al inicio de la tabla misma?)
+0004: 0E 00 1A 00 26 00 38 00 4A 00 56 00 62 00 6E 00
+0014: 7A 00 86 00 A6 00 C6 00 E6 00 06 01 26 01 46 01
```

Los offsets son u16 LE, separados en incrementos que corresponden al tamaño
de cada definición de movimiento.

### Bloques de idle (+0x01AE) y bench (+0x0962)

```
Idle (+0x01AE):
  01 A0 00 00 15 A0 29 A0 28 A0 5C A0 01 A0 01 00
  15 A0 29 A0 28 A0 5C A0 01 A0 02 00 15 A0 29 A0

Bench (+0x0962):
  01 A0 3F 00 29 A0 28 A0 5C A0 01 A0 4D 00 10 A0
  29 A0 1A A0 FF FF 01 00 28 A0 01 A0 4E 00 29 A0
```

Los comandos siguen un patrón `XX A0` donde `A0` podría ser un opcode base
y `XX` el subcomando. Opcodes observados:

```
Opcode   Frecuencia   Posible significado
───────  ──────────   ────────────────────
01 A0    Alta         Set state / begin action
15 A0    Alta         Load animation sequence?
29 A0    Alta         Enable collision/hitbox?
28 A0    Alta         Update physics?
5C A0    Alta         Frame transition / next
10 A0    Media        Load alternate resources?
1A A0    Media        Check condition / branch
FF FF    Baja         End marker / terminator
```

La secuencia `01 A0 XX 00` al inicio de cada bloque podría significar
"Iniciar acción con ID=XX" (XX=0x00 para idle, 0x3F para bench).

---

## Apéndice A — Script de correlación

El script `tools/uni_ram_correlate.py` implementa 7 estrategias de búsqueda:

1. **Byte-exact section search**: Busca los bytes exactos de cada sección UNI en RAM
2. **SOSB/SOSP magic scan**: Localiza containers de sprites por sus bytes mágicos
3. **Player struct pointer scan**: Escanea punteros SH-4 en el player struct
4. **Hitbox pattern match**: Busca patrones de hitbox de frame 1 (idle) en RAM
5. **Decomp region profile**: Perfila qué secciones se encuentran en cada región
6. **charID-to-UNI mapping**: Verifica la fórmula de indexación ROM
7. **animDataPtr trace**: Traza los campos de animación de cada player slot

El script complementario `tools/_debug_uni_ptrs.py` profundiza en los punteros
+0x200, +0x3F8, +0x3FC y +0x09C trazando su target exacto dentro del UNI cargado.

## Apéndice B — Scripts de investigación profunda

- `tools/_investigate_open_q.py`: Primer script de investigación. Escanea la tabla
  de descriptores (Q5), demuestra indexación directa de Sec 10 (Q1), vuelca
  estructuras de Sec 3 y Sec 19.

- `tools/_investigate_fast.py`: Script optimizado con carga incremental de framecaps.
  Compara hitboxes UNI vs runtime (Q4), analiza charBankSelector (Q2), vuelca
  campos del bloque +0x200, decodifica completamente los descriptores.
