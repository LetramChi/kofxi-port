# Formatos de recursos de KOF XI / Atomiswave

Este documento resume lo confirmado hasta ahora y cómo probar modificaciones
sin perder metadatos que todavía no hemos identificado. Las conclusiones del
LZSS provienen de `DECORD_TASK` en Ghidra (`0x8C0EC3DC`) y fueron verificadas
también con Flycast/GDB.

## Mapa rápido

| Extensión / firma | Qué contiene | Operación disponible |
| --- | --- | --- |
| `.lz` | Stream LZSS con tamaño descomprimido en `u32 LE @ 0` | decodificar y recodificar |
| `maz\x02` | Banco de texels MAZ, normalmente varios frames | extraer/reemplazar payload del mismo tamaño |
| `GBIX` + `PVRT` | Una textura PVR | extraer/reemplazar texels del mismo tamaño |
| `PVPL` o varias parejas `GBIX/PVRT` | Lista de texturas PVR, usada por ST | editar un bloque sin mover offsets |
| `.dmx` / `.dm` | Contenedor físico: tabla de streams LZSS independientes | extraer, reemplazar por slot o reconstruir |
| directorio DMO | Índice de nombres y offsets lógicos | cambiar nombres conservando la tabla |

## LZSS confirmado

El archivo comienza con el tamaño descomprimido (`u32` little-endian). Después
van grupos de ocho tokens, controlados por un byte de flags leído de MSB a LSB:

- flag `0`: un byte literal;
- flag `1`: token de un byte de back-reference;
- nibble alto: distancia `16 - nibble`, de 1 a 16;
- nibble bajo: longitud, donde `0` significa 16 y los demás valores conservan su valor.

La copia permite solapamiento, por lo que es un LZSS de ventana máxima de 16
bytes, no el LZSS de ventana 4096 habitual. El encoder incluido produce streams
compatibles; no promete los mismos bytes comprimidos que el encoder original,
sólo que el decoder produce los mismos bytes descomprimidos.

## MAZ

Cabecera observada: firma `maz`; `u32 @ 0x0c` es el offset del banco de texels
(`0x40` o `0x60`); `u32 @ 0x10` contiene alto en los 16 bits superiores y
ancho en los inferiores; `u32 @ 0x14` es el formato gráfico; y el nombre ASCII
está en `0x30`. Desde `data_offset` vienen texels concatenados.

En el corpus, `p_cut_*` son bancos 64×64, `win_c_*` bancos 128×128,
rating/warning bancos 64×64 y las fuentes MAZ grandes son 4bpp. La comparación
visual con los frames de victoria resolvió una ambigüedad importante: los
bancos animados de interfaz/victoria observados usan texels ARGB1555 de 16
bits en orden Morton/Z (twiddled). El número de frames es
`payload_size / (width * height * 2)`. Por ejemplo:

| recurso | formato | payload | frames ARGB1555 |
| --- | ---: | ---: | ---: |
| `0931_win_b_00` | `0x306` | 589824 | 18 |
| `0940_win_c_l_00` | `0x403` | 393216 | 12 |
| `0980_win_c_M_00` | `0x302` | 196608 | 6 |
| `1020_win_c_s_00` | `0x202` | 131072 | 4 |
| `0873_rating` | `0x80a` | 655360 | 80 |

La excepción confirmada son las fuentes grandes: ratio `0.5`, un frame 4bpp,
que también se puede untwiddlear con el mismo índice Morton. Los valores de
formato aún deben conservarse tal cual al editar; la geometría y el layout de
texels ya no son una hipótesis para estos bancos.

La herramienta extrae el banco y lo sustituye sólo cuando conserva exactamente
su tamaño, dejando intacta la cabecera MAZ. `scripts/extract_browseable.py`
usa ahora ese layout para generar previews ARGB1555 correctos; el encoder de
payload puede modificar los bytes twiddled directamente y recomprimir el
contenedor sin cambiar su tamaño lógico.

## PVR, PVPL y ST

Un PVR individual empieza con `GBIX` y contiene `PVRT`. Las listas de escenarios
contienen varias parejas `GBIX/PVRT`; `ST_*_GP` suele tener seis bloques de
512×512, mientras algunos escenarios agregan un bloque de 256×256. Existe una
variante compacta como `ST_EFF_GP` sin firma `PVPL`, pero sus texturas siguen
siendo localizables por `GBIX`.

El parser encuentra los bloques por sus firmas y usa el siguiente `GBIX` (o el
final del archivo) como límite. La edición segura reemplaza sólo texels y exige
igual longitud, preservando tablas y offsets del escenario.

Las paletas `PVPL/PVP` también deben interpretarse según su `pixel_fmt`: en el
corpus, `pixel_fmt=0` es ARGB1555 de 16 bits por entrada. Por eso un archivo de
528 bytes contiene 256 colores (no 128 colores RGBA). Las listas ST llevan esa
paleta dentro del propio recurso, mientras que `HOW` usa un `.pvp` compartido.
Los `ps_c_*` son 8bpp y no tienen un `.pvp` individual: comparten
`0580_FACE.PAL`, que mide 20480 bytes = 40 bancos de 256 colores ARGB1555.
El sufijo hexadecimal de cada archivo selecciona su banco (`ps_c_00` usa el
banco 0, etc.). El extractor construye internamente un PVPL equivalente, por
lo que los PNG de Player Select se renderizan con colores y transparencia
reales.

Para esos PVR se añadió una ruta exacta independiente de la paleta:
`pvr-indexes` convierte los texels Morton a un plano lineal de `width*height`
bytes, y `pvr-indexes-replace` vuelve a escribirlos en Morton conservando
cabeceras, GBIX y cualquier dato posterior. En el corpus `ps_c_*` esto equivale
a 256×256 = 65536 índices y el round-trip byte a byte está probado con
`0668_ps_c_00.lz` descomprimido. La paleta es externa al PVR, pero ya está
identificada en ROM y puede editarse por separado.

`make browse-extract` deja esos planos en
`artifacts/kofxi_browse/indices/` y los PNG correspondientes en `images/`.
Los PNG de `ps_c_*` usan `FACE.PAL`; los PVR indexados sin paleta identificada
siguen usando una vista de índices.

Para MAZ, `*_sheet.png` conserva la hoja numerada de diagnóstico, mientras que
`*_atlas.png` recompone el mismo orden de frames sin etiquetas y `*_anim.gif`
permite revisar bancos pequeños como animación. Son salidas del decoder para
inspección: el encoder continúa trabajando sobre frames lineales y los vuelve
a escribir en Morton sin modificar el formato del juego.

El color de los MAZ de dos bytes por texel no es uniforme. El campo `0x18` del
header MAZ selecciona `ARGB1555` cuando vale `0` y `ARGB4444` cuando vale `2`.
Esto es especialmente importante en DMO/DMX: `11rogo`, `0100` y varias
ilustraciones del Opening Demo son ARGB4444; `dlogo_02_sega` es ARGB1555.
Interpretar todos como 1555 produce logos magenta/rojos y personajes con
colores completamente falsos.

Los slices MAZ dentro de DMX son una excepción: sus piezas forman imágenes
grandes, no una animación. El pipeline conserva `*_sheet.png` como evidencia y
genera `*_jigsaw.png` seleccionando el factor de filas/columnas que minimiza
la discontinuidad de los bordes entre piezas. Ejemplos confirmados son
`dlogo_01_adx` 3×4, `dlogo_02_sega` 5×2, `staffr_092` 4×3 y bancos de 70
piezas 10×7. Esta recomposición es sólo una vista; los índices de pieza y el
payload Morton originales permanecen intactos para el encoder.

La misma detección se aplica ahora a MAZ directos: los bancos con una
separación fuerte entre la mejor y la segunda grilla reciben `*_jigsaw.png`
(por ejemplo `p_cut_*`, `rating` y muchos `win_*`), mientras que los bancos
sin evidencia suficiente conservan `*_atlas.png` y `*_anim.gif`. Así una
animación real no se fuerza a ser un puzzle, y una imagen partida sí se vuelve
legible automáticamente.

## DMX

Los `.dmx` y algunos `.dm` observados comienzan con un `u32` de cantidad y una tabla de
registros de 12 bytes desde `0x04`:

```text
u32 id, u32 offset_físico, u32 tamaño_comprimido
```

Cada slice es un `.lz` completo e independiente. Los offsets suelen estar
alineados a `0x800`. Por ejemplo, `0546_dmoLogo.dmx` contiene tres streams que
descomprimen a MAZ de 64×64; se confirmaron 11/11 streams exactos en los tres
DMX del corpus.

`dmx-replace` mantiene el slot físico y rechaza un resultado comprimido más
grande. `dmx-pack` construye un contenedor nuevo con offsets alineados si el
recurso ya no cabe.

El archivo `0567_dmoOpening_00.dm` es una variante importante: aunque usa
extensión `.dm`, valida con la misma tabla y contiene 122 slices. Cada slice
produce un MAZ de 64×64 con varios frames, por lo que el extractor lo publica
en `artifacts/kofxi_browse/dmx/0567_dmoOpening_00/`. Los `.dm` vecinos
`0568_dmoOpening_00_00` y `0569_dmoOpening_00_00` no forman un contenedor DMX
completo según el parser actual y se conservan como binarios raw.

También hay contenedores DMX cuyo nombre perdió completamente la extensión:
`0515_dmoBossBefore_05` contiene 72 slices y `0549_dmoMiddleBoss_04` contiene
5. El extractor prueba la estructura DMX en los archivos sin extensión y sólo
los reclasifica cuando la tabla completa valida; los demás recursos de película
siguen apareciendo como raw.

En este contenedor no se fuerza la hipótesis de rompecabezas: cada MAZ se
clasifica de forma independiente. Los bancos con continuidad fuerte reciben
`*_jigsaw.png`; los demás conservan `*_atlas.png` y/o `*_anim.gif`.

## Directorios DMO

Los `.lz` llamados `dmoLogo`, `dmoWarning` y `dmoRating` pueden descomprimir a
un directorio lógico. El contador está en `u32 @ 0x04` (bajos 16 bits), la tabla
comienza en `0x18` y cada entrada mide `0x44` bytes:

```text
u32 offset_lógico
char nombre[0x40]
```

Los offsets empiezan normalmente en `0x1000`, `0x2000`, etc. El directorio
apunta a recursos; no contiene por sí mismo los texels de los DMX. Se puede
parchear un nombre, pero cambiar offsets exige entender el cargador completo.

## Flujo recomendado

```bash
python3 scripts/kofxi_resource_tool.py lz-decode fs_extracted/0873_rating.lz /tmp/rating.dec
python3 scripts/kofxi_resource_tool.py lz-encode /tmp/rating.dec /tmp/rating_new.lz
python3 scripts/kofxi_resource_tool.py info fs_extracted/0546_dmoLogo.dmx
python3 scripts/kofxi_resource_tool.py dmx-extract fs_extracted/0546_dmoLogo.dmx /tmp/dmoLogo
python3 scripts/kofxi_resource_tool.py maz-payload /tmp/dmoLogo/000_00000000.dec /tmp/pixels.bin
python3 scripts/kofxi_resource_tool.py maz-replace /tmp/dmoLogo/000_00000000.dec /tmp/pixels_edit.bin /tmp/maz_edit.dec
python3 scripts/kofxi_resource_tool.py lz-encode /tmp/maz_edit.dec /tmp/maz_edit.lz
# Un frame ARGB1555 MAZ en orden lineal para editarlo y devolverlo a Morton:
python3 scripts/kofxi_resource_tool.py maz-frame win.dec frame0.bin --frame 0
python3 scripts/kofxi_resource_tool.py maz-frame-replace win.dec frame0_edit.bin win_edit.dec --frame 0
# PVR 8bpp indexado (ps_c_*), sin asumir la paleta runtime:
python3 scripts/kofxi_resource_tool.py pvr-indexes ps_c.dec ps_c.indices
python3 scripts/kofxi_resource_tool.py pvr-indexes-replace ps_c.dec ps_c.indices_edit ps_c_edit.dec
# Paleta Player Select (40 bancos de 256 ARGB1555):
python3 scripts/kofxi_resource_tool.py pal-bank fs_extracted/0580_FACE.PAL face6.bin --bank 6
python3 scripts/kofxi_resource_tool.py pal-bank-replace fs_extracted/0580_FACE.PAL face6_edit.bin FACE_edit.PAL --bank 6
```

Para el primer experimento conviene modificar un solo frame o unos pocos bytes,
verificar el round-trip y probar una copia del juego. En un `.lz` suelto el
tamaño comprimido puede cambiar; en DMX se debe usar `dmx-replace` (si cabe) o
`dmx-pack`.
