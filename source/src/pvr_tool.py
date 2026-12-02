#!/usr/bin/env python3
"""
pvr_tool.py — Conversor de texturas PVR/PVP de Dreamcast/Atomiswave.

Soporta formatos:
  - PVRT textures (8BPP paletted, ARGB4444/1555/RGB565 twiddled, VQ, rectangle)
  - PVPL palettes (ARGB1555/RGB565/ARGB4444 according to pixel_fmt)
  - GRC wrappers (portrait, PVRT-direct, raw VQ)

Uso:
    python pvr_tool.py info <archivo.pvr|.pvp|.grc>
    python pvr_tool.py convert <archivo.pvr> [-p paleta.pvp] [-o salida.png]
    python pvr_tool.py palette <archivo.pvp> [-o salida.png]
    python pvr_tool.py batch <directorio> [-o dir_salida]
"""

import struct
import sys
import os
import argparse

# ---------------------------------------------------------------------------
# Constantes PVR
# ---------------------------------------------------------------------------
PVRT_MAGIC = b'PVRT'
PVPL_MAGIC = b'PVPL'
GBIX_MAGIC = b'GBIX'

# Pixel formats
PF_ARGB1555 = 0x00
PF_RGB565   = 0x01
PF_ARGB4444 = 0x02
PF_YUV422   = 0x03
PF_BUMP     = 0x04
PF_4BPP     = 0x05
PF_8BPP     = 0x06

PF_NAMES = {
    0x00: 'ARGB1555', 0x01: 'RGB565', 0x02: 'ARGB4444',
    0x03: 'YUV422', 0x04: 'BUMP', 0x05: '4BPP', 0x06: '8BPP',
}

# Data formats
DF_TWIDDLED          = 0x01
DF_TWIDDLED_MIPMAP   = 0x02
DF_VQ                = 0x03
DF_VQ_MIPMAP         = 0x04
DF_4BIT              = 0x05
DF_4BIT_MIPMAP       = 0x06
DF_8BIT              = 0x07
DF_8BIT_MIPMAP       = 0x08
DF_RECTANGLE         = 0x09
DF_RECTANGLE_MIPMAP  = 0x0A
DF_SMALL_VQ          = 0x0B
DF_SMALL_VQ_MIPMAP   = 0x0C
DF_STRIDE            = 0x10

DF_NAMES = {
    0x01: 'TWIDDLED', 0x02: 'TWIDDLED_MIPMAP', 0x03: 'VQ',
    0x04: 'VQ_MIPMAP', 0x05: '4BIT', 0x06: '4BIT_MIPMAP',
    0x07: '8BIT', 0x08: '8BIT_MIPMAP', 0x09: 'RECTANGLE',
    0x0A: 'RECT_MIPMAP', 0x0B: 'SMALL_VQ', 0x0C: 'SMALL_VQ_MIPMAP',
    0x10: 'STRIDE',
}

# ---------------------------------------------------------------------------
# Untwiddling (Morton / Z-order curve)
# ---------------------------------------------------------------------------
def _build_twiddle_table(size):
    """Precalcular tabla de interleave para untwiddle."""
    table = [0] * size
    for i in range(size):
        val = 0
        bit = 0
        n = i
        while n > 0:
            if n & 1:
                val |= (1 << (bit * 2))
            n >>= 1
            bit += 1
        table[i] = val
    return table

_twiddle_cache = {}

def _get_twiddle_table(size):
    if size not in _twiddle_cache:
        _twiddle_cache[size] = _build_twiddle_table(size)
    return _twiddle_cache[size]

def untwiddle_index(x, y, w, h):
    """Convertir coordenada (x, y) a índice twiddled (Morton curve)."""
    tw = _get_twiddle_table(max(w, h))
    if w < h:
        return tw[x] | (tw[y] << 1)
    elif w > h:
        return (tw[x] << 1) | tw[y]
    else:
        return tw[x] | (tw[y] << 1)

# ---------------------------------------------------------------------------
# Decodificación de píxeles
# ---------------------------------------------------------------------------
def decode_argb1555(pixel):
    """Decodificar un pixel ARGB1555 a (R, G, B, A)."""
    a = 255 if (pixel >> 15) & 1 else 0
    r = ((pixel >> 10) & 0x1F) * 255 // 31
    g = ((pixel >> 5)  & 0x1F) * 255 // 31
    b = (pixel         & 0x1F) * 255 // 31
    return (r, g, b, a)

def decode_rgb565(pixel):
    """Decodificar un pixel RGB565 a (R, G, B, A)."""
    r = ((pixel >> 11) & 0x1F) * 255 // 31
    g = ((pixel >> 5)  & 0x3F) * 255 // 63
    b = (pixel         & 0x1F) * 255 // 31
    return (r, g, b, 255)

def decode_argb4444(pixel):
    """Decodificar un pixel ARGB4444 a (R, G, B, A)."""
    a = ((pixel >> 12) & 0x0F) * 255 // 15
    r = ((pixel >> 8)  & 0x0F) * 255 // 15
    g = ((pixel >> 4)  & 0x0F) * 255 // 15
    b = (pixel         & 0x0F) * 255 // 15
    return (r, g, b, a)

PIXEL_DECODERS = {
    PF_ARGB1555: decode_argb1555,
    PF_RGB565:   decode_rgb565,
    PF_ARGB4444: decode_argb4444,
}

# ---------------------------------------------------------------------------
# Parsing PVRT
# ---------------------------------------------------------------------------
def parse_pvrt_header(data, offset=0):
    """Parsear header PVRT. Retorna dict con campos del header."""
    magic = data[offset:offset+4]
    if magic != PVRT_MAGIC:
        return None

    data_len = struct.unpack_from('<I', data, offset + 4)[0]
    pixel_fmt = data[offset + 8]
    data_fmt = data[offset + 9]
    width = struct.unpack_from('<H', data, offset + 12)[0]
    height = struct.unpack_from('<H', data, offset + 14)[0]

    return {
        'magic': 'PVRT',
        'data_len': data_len,
        'pixel_fmt': pixel_fmt,
        'pixel_fmt_name': PF_NAMES.get(pixel_fmt, f'UNKNOWN(0x{pixel_fmt:02x})'),
        'data_fmt': data_fmt,
        'data_fmt_name': DF_NAMES.get(data_fmt, f'UNKNOWN(0x{data_fmt:02x})'),
        'width': width,
        'height': height,
        'data_offset': offset + 16,
    }

# ---------------------------------------------------------------------------
# Parsing PVPL
# ---------------------------------------------------------------------------
def parse_pvpl(data, offset=0):
    """Parsear paleta PVPL. Retorna lista de colores (R, G, B, A)."""
    magic = data[offset:offset+4]
    if magic != PVPL_MAGIC:
        raise ValueError(f"No es un archivo PVPL (magic: {magic})")

    data_len = struct.unpack_from('<I', data, offset + 4)[0]
    pixel_fmt = struct.unpack_from('<H', data, offset + 8)[0]
    # PVPL usa la misma codificación de pixel que PVRT. En este corpus, el
    # formato 0 es ARGB1555 y cada entrada ocupa 2 bytes: data_len=0x208
    # significa 256 colores, no 128 entradas RGBA de 4 bytes.
    palette_data_size = data_len - 8  # campos de formato incluidos en data_len
    decoder = PIXEL_DECODERS.get(pixel_fmt)
    if decoder is not None and palette_data_size % 2 == 0:
        n_colors = palette_data_size // 2
        colors = [decoder(struct.unpack_from('<H', data, offset + 16 + i * 2)[0])
                  for i in range(n_colors)]
    else:
        n_colors = palette_data_size // 4
        colors = []
        pal_start = offset + 16
        for i in range(n_colors):
            r = data[pal_start + i * 4]
            g = data[pal_start + i * 4 + 1]
            b = data[pal_start + i * 4 + 2]
            a = data[pal_start + i * 4 + 3]
            colors.append((r, g, b, a))

    return {
        'magic': 'PVPL',
        'data_len': data_len,
        'pixel_fmt': pixel_fmt,
        'n_colors': n_colors,
        'colors': colors,
    }

# ---------------------------------------------------------------------------
# Decodificación de texturas
# ---------------------------------------------------------------------------
def decode_8bpp_paletted(data, hdr, palette_colors):
    """Decodificar textura 8BPP con paleta externa (datos twiddled)."""
    from PIL import Image

    w, h = hdr['width'], hdr['height']
    img = Image.new('RGBA', (w, h))
    pixels = img.load()
    data_off = hdr['data_offset']
    tw_x = _get_twiddle_table(w)
    tw_y = _get_twiddle_table(h)

    # 8BPP textures use Y-even/X-odd bit interleave
    # (different from 16-bit which uses X-even/Y-odd)
    min_dim = min(w, h)
    for y in range(h):
        for x in range(w):
            if w == h:
                twiddle_idx = tw_y[y] | (tw_x[x] << 1)
            elif w < h:
                block = y // min_dim
                twiddle_idx = tw_y[y % min_dim] | (tw_x[x] << 1)
                twiddle_idx += block * min_dim * min_dim
            else:
                block = x // min_dim
                twiddle_idx = (tw_y[y] << 1) | tw_x[x % min_dim]
                twiddle_idx += block * min_dim * min_dim

            byte_off = data_off + twiddle_idx
            if byte_off < len(data):
                idx = data[byte_off]
                if idx < len(palette_colors):
                    pixels[x, y] = palette_colors[idx]
                else:
                    pixels[x, y] = (0, 0, 0, 255)

    return img

def decode_4bpp_paletted(data, hdr, palette_colors):
    """Decodificar textura 4BPP paletizada twiddled."""
    from PIL import Image

    w, h = hdr['width'], hdr['height']
    img = Image.new('RGBA', (w, h))
    pixels = img.load()
    data_off = hdr['data_offset']
    tw_x = _get_twiddle_table(w)
    tw_y = _get_twiddle_table(h)
    min_dim = min(w, h)
    for y in range(h):
        for x in range(w):
            if w == h:
                twiddle_idx = tw_y[y] | (tw_x[x] << 1)
            elif w < h:
                block = y // min_dim
                twiddle_idx = tw_y[y % min_dim] | (tw_x[x] << 1)
                twiddle_idx += block * min_dim * min_dim
            else:
                block = x // min_dim
                twiddle_idx = (tw_y[y] << 1) | tw_x[x % min_dim]
                twiddle_idx += block * min_dim * min_dim
            byte_off = data_off + (twiddle_idx // 2)
            if byte_off < len(data):
                packed = data[byte_off]
                index = (packed >> 4) & 0x0f if twiddle_idx % 2 == 0 else packed & 0x0f
                pixels[x, y] = palette_colors[index] if index < len(palette_colors) else (0, 0, 0, 255)
    return img

def decode_twiddled_16bit(data, hdr):
    """Decodificar textura twiddled de 16 bits (ARGB1555, RGB565, ARGB4444)."""
    from PIL import Image

    w, h = hdr['width'], hdr['height']
    decoder = PIXEL_DECODERS.get(hdr['pixel_fmt'])
    if decoder is None:
        raise ValueError(f"Formato de pixel no soportado: 0x{hdr['pixel_fmt']:02x}")

    img = Image.new('RGBA', (w, h))
    pixels = img.load()
    data_off = hdr['data_offset']
    tw_x = _get_twiddle_table(w)
    tw_y = _get_twiddle_table(h)

    min_dim = min(w, h)
    for y in range(h):
        for x in range(w):
            if w == h:
                twiddle_idx = tw_x[x] | (tw_y[y] << 1)
            elif w < h:
                twiddle_idx = tw_x[x] | (tw_y[y] << 1)
                # Para texturas rectangulares h > w
                block = y // min_dim
                twiddle_idx = tw_x[x] | (tw_y[y % min_dim] << 1)
                twiddle_idx += block * min_dim * min_dim
            else:
                # w > h
                block = x // min_dim
                twiddle_idx = (tw_x[x % min_dim] << 1) | tw_y[y]
                twiddle_idx += block * min_dim * min_dim

            byte_off = data_off + twiddle_idx * 2
            if byte_off + 2 <= len(data):
                pixel = struct.unpack_from('<H', data, byte_off)[0]
                pixels[x, y] = decoder(pixel)

    return img

def decode_vq(data, hdr):
    """Decodificar textura VQ (Vector Quantization) del Dreamcast."""
    from PIL import Image

    w, h = hdr['width'], hdr['height']
    decoder = PIXEL_DECODERS.get(hdr['pixel_fmt'])
    if decoder is None:
        raise ValueError(f"Formato de pixel no soportado para VQ: 0x{hdr['pixel_fmt']:02x}")

    data_off = hdr['data_offset']

    # Codebook: 256 entries x 4 pixels x 2 bytes = 2048 bytes
    codebook = []
    for i in range(256):
        entry = []
        for j in range(4):
            pixel = struct.unpack_from('<H', data, data_off + i * 8 + j * 2)[0]
            entry.append(decoder(pixel))
        codebook.append(entry)

    # Indices: bloques de 2x2, twiddled
    index_off = data_off + 2048
    bw = w // 2  # ancho en bloques
    bh = h // 2  # alto en bloques
    tw_x = _get_twiddle_table(bw)
    tw_y = _get_twiddle_table(bh)

    img = Image.new('RGBA', (w, h))
    pixels = img.load()

    for by in range(bh):
        for bx in range(bw):
            if bw == bh:
                twiddle_idx = tw_x[bx] | (tw_y[by] << 1)
            elif bw < bh:
                min_bd = min(bw, bh)
                block = by // min_bd
                twiddle_idx = tw_x[bx] | (tw_y[by % min_bd] << 1)
                twiddle_idx += block * min_bd * min_bd
            else:
                min_bd = min(bw, bh)
                block = bx // min_bd
                twiddle_idx = (tw_x[bx % min_bd] << 1) | tw_y[by]
                twiddle_idx += block * min_bd * min_bd

            idx_byte_off = index_off + twiddle_idx
            if idx_byte_off < len(data):
                cb_idx = data[idx_byte_off]
                entry = codebook[cb_idx]
                # 2x2 block layout: [0]=topleft, [1]=bottomleft, [2]=topright, [3]=bottomright
                px, py = bx * 2, by * 2
                if px + 1 < w and py + 1 < h:
                    pixels[px,     py]     = entry[0]
                    pixels[px,     py + 1] = entry[1]
                    pixels[px + 1, py]     = entry[2]
                    pixels[px + 1, py + 1] = entry[3]

    return img

def decode_rectangle(data, hdr):
    """Decodificar textura RECTANGLE (lineal, sin twiddling)."""
    from PIL import Image

    w, h = hdr['width'], hdr['height']
    decoder = PIXEL_DECODERS.get(hdr['pixel_fmt'])
    if decoder is None:
        raise ValueError(f"Formato no soportado: 0x{hdr['pixel_fmt']:02x}")

    img = Image.new('RGBA', (w, h))
    pixels = img.load()
    data_off = hdr['data_offset']

    for y in range(h):
        for x in range(w):
            byte_off = data_off + (y * w + x) * 2
            if byte_off + 2 <= len(data):
                pixel = struct.unpack_from('<H', data, byte_off)[0]
                pixels[x, y] = decoder(pixel)

    return img

# ---------------------------------------------------------------------------
# Conversión principal
# ---------------------------------------------------------------------------
def convert_pvr(pvr_data, pvp_data=None, pvr_offset=0):
    """
    Convertir datos PVRT a imagen PIL.

    Args:
        pvr_data: bytes del archivo PVR
        pvp_data: bytes del archivo PVP (opcional, para texturas paletizadas)
        pvr_offset: offset al header PVRT dentro de pvr_data

    Returns:
        (PIL.Image, dict_header) o raise ValueError
    """
    hdr = parse_pvrt_header(pvr_data, pvr_offset)
    if hdr is None:
        raise ValueError("No se encontró header PVRT válido")

    df = hdr['data_fmt']

    if df in (DF_4BIT, DF_4BIT_MIPMAP):
        if pvp_data is None:
            raise ValueError("Textura 4BPP requiere paleta .pvp")
        pal = parse_pvpl(pvp_data)
        img = decode_4bpp_paletted(pvr_data, hdr, pal['colors'])
    elif df in (DF_8BIT, DF_8BIT_MIPMAP):
        if pvp_data is None:
            raise ValueError("Textura 8BPP requiere paleta .pvp")
        pal = parse_pvpl(pvp_data)
        img = decode_8bpp_paletted(pvr_data, hdr, pal['colors'])
    elif df in (DF_TWIDDLED, DF_TWIDDLED_MIPMAP):
        img = decode_twiddled_16bit(pvr_data, hdr)
    elif df in (DF_VQ, DF_VQ_MIPMAP):
        img = decode_vq(pvr_data, hdr)
    elif df == DF_RECTANGLE:
        img = decode_rectangle(pvr_data, hdr)
    else:
        raise ValueError(f"Formato de datos no soportado: {hdr['data_fmt_name']}")

    return img, hdr

# ---------------------------------------------------------------------------
# Detección de tipo GRC
# ---------------------------------------------------------------------------
def detect_grc_type(data):
    """
    Detectar el sub-tipo de archivo GRC.

    Retorna: ('portrait', info), ('pvrt_direct', info), ('character', info), ('raw_vq', info)
    """
    if len(data) < 16:
        return ('unknown', {})

    # Tipo: PVRT directo
    if data[:4] == PVRT_MAGIC:
        hdr = parse_pvrt_header(data, 0)
        return ('pvrt_direct', hdr)

    first_u32 = struct.unpack_from('<I', data, 0)[0]
    second_u32 = struct.unpack_from('<I', data, 4)[0]

    # Tipo: Portrait (offset=8, PVRT at offset 8)
    if first_u32 == 0x08 and data[8:12] == PVRT_MAGIC:
        # pb*.grc — wrapper de 8 bytes + PVRT con datos VQ
        return ('portrait', {
            'wrapper_size': 8,
            'descriptor': second_u32,
            'pvrt_offset': 8,
        })

    # Tipo: Character GRC (primer u32 es un offset pequeño: 0x08-0x30)
    if 0x08 <= first_u32 <= 0x40:
        n_params = (first_u32 - 4) // 4
        params = []
        for i in range(n_params):
            params.append(struct.unpack_from('<I', data, 4 + i * 4)[0])
        return ('character', {
            'data_offset': first_u32,
            'n_params': n_params,
            'params': params,
        })

    # Tipo: Raw VQ (alta entropía, sin header reconocible)
    unique = len(set(data[:4096]))
    return ('raw_vq', {
        'entropy_hint': unique,
        'size': len(data),
    })

# ---------------------------------------------------------------------------
# Comando: info
# ---------------------------------------------------------------------------
def cmd_info(args):
    """Mostrar información de un archivo PVR, PVP o GRC."""
    filepath = args.file
    with open(filepath, 'rb') as f:
        data = f.read()

    name = os.path.basename(filepath)
    ext = os.path.splitext(filepath)[1].lower()
    size = len(data)

    if ext == '.pvp' or data[:4] == PVPL_MAGIC:
        pal = parse_pvpl(data)
        print(f"=== {name} (PVPL Palette) ===")
        print(f"  Tamaño: {size} bytes")
        print(f"  Formato pixel: 0x{pal['pixel_fmt']:04x}")
        print(f"  Colores: {pal['n_colors']}")
        print(f"  Primeros 5 colores:")
        for i, c in enumerate(pal['colors'][:5]):
            print(f"    [{i:3d}] R={c[0]:3d} G={c[1]:3d} B={c[2]:3d} A={c[3]:3d}")
        return

    if ext == '.pvr' or data[:4] == PVRT_MAGIC:
        hdr = parse_pvrt_header(data)
        if hdr:
            print(f"=== {name} (PVRT Texture) ===")
            print(f"  Tamaño: {size} bytes")
            print(f"  Data length: {hdr['data_len']}")
            print(f"  Pixel format: {hdr['pixel_fmt_name']} (0x{hdr['pixel_fmt']:02x})")
            print(f"  Data format: {hdr['data_fmt_name']} (0x{hdr['data_fmt']:02x})")
            print(f"  Dimensiones: {hdr['width']}x{hdr['height']}")
            return

    if ext == '.grc':
        grc_type, info = detect_grc_type(data)
        print(f"=== {name} (GRC {grc_type}) ===")
        print(f"  Tamaño: {size} bytes")
        if grc_type == 'pvrt_direct':
            print(f"  Pixel format: {info['pixel_fmt_name']} (0x{info['pixel_fmt']:02x})")
            print(f"  Data format: {info['data_fmt_name']} (0x{info['data_fmt']:02x})")
            print(f"  Dimensiones: {info['width']}x{info['height']}")
        elif grc_type == 'portrait':
            print(f"  Wrapper: {info['wrapper_size']} bytes")
            print(f"  Descriptor: 0x{info['descriptor']:08x}")
            vq_size = size - info['pvrt_offset'] - 4  # -4 para "PVRT" magic
            print(f"  Datos VQ (con codebook): {vq_size} bytes")
        elif grc_type == 'character':
            print(f"  Data offset: 0x{info['data_offset']:x}")
            print(f"  Parámetros ({info['n_params']}):")
            for i, p in enumerate(info['params']):
                print(f"    [{i}] 0x{p:08x} ({p})")
            # Estimar regiones
            if info['params']:
                idx_size = info['params'][0] - info['data_offset']
                sprite_size = size - info['params'][0]
                print(f"  Región índice: ~{idx_size} bytes")
                print(f"  Región sprites VQ: ~{sprite_size} bytes")
        elif grc_type == 'raw_vq':
            print(f"  Entropía (primeros 4KB): {info['entropy_hint']}/256 valores únicos")
        return

    print(f"Formato no reconocido: {name}")

# ---------------------------------------------------------------------------
# Comando: convert
# ---------------------------------------------------------------------------
def cmd_convert(args):
    """Convertir PVR a PNG."""
    with open(args.file, 'rb') as f:
        pvr_data = f.read()

    pvp_data = None
    if args.palette:
        with open(args.palette, 'rb') as f:
            pvp_data = f.read()

    # Detectar si es GRC
    ext = os.path.splitext(args.file)[1].lower()
    pvr_offset = 0

    if ext == '.grc':
        grc_type, info = detect_grc_type(pvr_data)
        if grc_type == 'pvrt_direct':
            pvr_offset = 0
        elif grc_type == 'portrait':
            # Intentar decodificar como VQ desde offset 8
            pvr_offset = 0
            # Los portraits tienen "PVRT" seguido de VQ codebook — construir header virtual
            print("Nota: Portrait GRC detectado — intentando decodificar VQ...")
            # Extraer datos VQ crudos y probar dimensiones comunes
            _try_portrait_vq(pvr_data, args)
            return
        else:
            print(f"Error: Tipo GRC '{grc_type}' no se puede convertir directamente a PNG")
            print("  Use 'grc_tool.py extract' para extraer secciones primero")
            return

    try:
        img, hdr = convert_pvr(pvr_data, pvp_data, pvr_offset)
    except ValueError as e:
        print(f"Error: {e}")
        # Si es 8BPP y no se proporcionó paleta, intentar auto-detectar
        hdr = parse_pvrt_header(pvr_data, pvr_offset)
        if hdr and hdr['data_fmt'] in (DF_8BIT, DF_8BIT_MIPMAP) and pvp_data is None:
            pvp_path = _find_matching_pvp(args.file)
            if pvp_path:
                print(f"  Auto-detectada paleta: {pvp_path}")
                with open(pvp_path, 'rb') as f:
                    pvp_data = f.read()
                img, hdr = convert_pvr(pvr_data, pvp_data, pvr_offset)
            else:
                return
        else:
            return

    output = args.output
    if not output:
        output = os.path.splitext(args.file)[0] + '.png'

    img.save(output)
    print(f"Guardado: {output} ({hdr['width']}x{hdr['height']})")

def _find_matching_pvp(pvr_path):
    """Buscar .pvp con nombre similar al .pvr."""
    base = os.path.splitext(pvr_path)[0]
    # Intentar mismo nombre con .pvp
    pvp = base + '.pvp'
    if os.path.exists(pvp):
        return pvp
    # Buscar en el mismo directorio
    dirname = os.path.dirname(pvr_path)
    pvr_name = os.path.basename(pvr_path)
    # Extraer nombre base sin prefijo numérico (e.g., "0008_aw_logo1")
    parts = pvr_name.split('_', 1)
    if len(parts) > 1:
        search_name = parts[1].rsplit('.', 1)[0]  # "aw_logo1"
        for f in os.listdir(dirname) if dirname else os.listdir('.'):
            if f.endswith('.pvp') and search_name in f:
                return os.path.join(dirname, f) if dirname else f
    return None

def _try_portrait_vq(data, args):
    """Intentar decodificar portrait GRC como VQ."""
    from PIL import Image

    # El portrait tiene: 8 bytes wrapper + "PVRT" magic + VQ data
    # VQ data = codebook (2048 bytes) + indices
    vq_start = 12  # 8 wrapper + 4 "PVRT" magic
    vq_data = data[vq_start:]

    if len(vq_data) < 2048:
        print("Error: datos insuficientes para codebook VQ")
        return

    # Leer codebook (256 entries x 8 bytes, RGB565)
    codebook = []
    for i in range(256):
        entry = []
        for j in range(4):
            pixel = struct.unpack_from('<H', vq_data, i * 8 + j * 2)[0]
            entry.append(decode_argb1555(pixel))
        codebook.append(entry)

    indices = vq_data[2048:]
    n_indices = len(indices)

    # Probar dimensiones comunes para portraits
    candidates = []
    for bw in [64, 128, 192, 256, 384, 512]:
        bh_calc = n_indices // (bw // 2)
        if bh_calc > 0 and (bw // 2) * bh_calc == n_indices:
            candidates.append((bw, bh_calc * 2))

    if not candidates:
        # Fuerza bruta para dimensiones rectangulares
        for bw in range(32, 1025, 2):
            if n_indices % (bw // 2) == 0:
                bh = n_indices // (bw // 2)
                h = bh * 2
                if 32 <= h <= 2048:
                    candidates.append((bw, h))

    if not candidates:
        print(f"No se encontraron dimensiones válidas para {n_indices} índices VQ")
        return

    # Usar la primera dimensión razonable (o la más cuadrada)
    best = min(candidates, key=lambda wh: abs(wh[0] - wh[1]))
    w, h = best
    bw, bh = w // 2, h // 2

    print(f"  Intentando dimensiones: {w}x{h} ({n_indices} índices, {len(candidates)} candidatos)")

    img = Image.new('RGBA', (w, h))
    pixels = img.load()

    for i, idx_byte in enumerate(indices[:bw * bh]):
        bx = i % bw
        by = i // bw
        entry = codebook[idx_byte]
        px, py = bx * 2, by * 2
        if px + 1 < w and py + 1 < h:
            pixels[px,     py]     = entry[0]
            pixels[px,     py + 1] = entry[1]
            pixels[px + 1, py]     = entry[2]
            pixels[px + 1, py + 1] = entry[3]

    output = args.output or os.path.splitext(args.file)[0] + '.png'
    img.save(output)
    print(f"  Guardado: {output} ({w}x{h})")

# ---------------------------------------------------------------------------
# Comando: palette
# ---------------------------------------------------------------------------
def cmd_palette(args):
    """Visualizar paleta PVP como imagen."""
    from PIL import Image

    with open(args.file, 'rb') as f:
        data = f.read()

    pal = parse_pvpl(data)
    n = pal['n_colors']
    cols = min(16, n)
    rows = (n + cols - 1) // cols
    cell = 16

    img = Image.new('RGBA', (cols * cell, rows * cell), (128, 128, 128, 255))
    pixels = img.load()

    for i, color in enumerate(pal['colors']):
        cx = (i % cols) * cell
        cy = (i // cols) * cell
        for dy in range(cell):
            for dx in range(cell):
                pixels[cx + dx, cy + dy] = color

    output = args.output or os.path.splitext(args.file)[0] + '_palette.png'
    img.save(output)
    print(f"Paleta guardada: {output} ({cols}x{rows} celdas, {n} colores)")

# ---------------------------------------------------------------------------
# Comando: batch
# ---------------------------------------------------------------------------
def cmd_batch(args):
    """Convertir todos los PVR/PVP de un directorio."""
    indir = args.directory
    outdir = args.output or os.path.join(indir, 'converted')
    os.makedirs(outdir, exist_ok=True)

    files = sorted(os.listdir(indir))
    pvr_files = [f for f in files if f.lower().endswith('.pvr')]
    pvp_files = {f: os.path.join(indir, f) for f in files if f.lower().endswith('.pvp')}

    converted = 0
    errors = 0

    for pvr_name in pvr_files:
        pvr_path = os.path.join(indir, pvr_name)
        out_path = os.path.join(outdir, os.path.splitext(pvr_name)[0] + '.png')

        try:
            with open(pvr_path, 'rb') as f:
                pvr_data = f.read()

            hdr = parse_pvrt_header(pvr_data)
            if hdr is None:
                print(f"  SKIP {pvr_name}: no es PVRT válido")
                continue

            pvp_data = None
            if hdr['data_fmt'] in (DF_8BIT, DF_8BIT_MIPMAP):
                pvp_path = _find_matching_pvp(pvr_path)
                if pvp_path:
                    with open(pvp_path, 'rb') as f:
                        pvp_data = f.read()
                else:
                    print(f"  SKIP {pvr_name}: requiere paleta .pvp no encontrada")
                    continue

            img, _ = convert_pvr(pvr_data, pvp_data)
            img.save(out_path)
            print(f"  OK {pvr_name} -> {os.path.basename(out_path)}")
            converted += 1

        except Exception as e:
            print(f"  ERR {pvr_name}: {e}")
            errors += 1

    print(f"\nConvertidos: {converted}, Errores: {errors}")

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(
        description='Conversor de texturas PVR/PVP de Dreamcast/Atomiswave')
    sub = parser.add_subparsers(dest='command')

    p_info = sub.add_parser('info', help='Mostrar información del archivo')
    p_info.add_argument('file', help='Archivo PVR, PVP o GRC')

    p_conv = sub.add_parser('convert', help='Convertir PVR/GRC a PNG')
    p_conv.add_argument('file', help='Archivo PVR o GRC')
    p_conv.add_argument('-p', '--palette', help='Archivo PVP de paleta')
    p_conv.add_argument('-o', '--output', help='Archivo PNG de salida')

    p_pal = sub.add_parser('palette', help='Visualizar paleta PVP')
    p_pal.add_argument('file', help='Archivo PVP')
    p_pal.add_argument('-o', '--output', help='Archivo PNG de salida')

    p_batch = sub.add_parser('batch', help='Convertir todos los PVR de un directorio')
    p_batch.add_argument('directory', help='Directorio con archivos PVR/PVP')
    p_batch.add_argument('-o', '--output', help='Directorio de salida')

    args = parser.parse_args()
    if args.command is None:
        parser.print_help()
        return

    cmds = {'info': cmd_info, 'convert': cmd_convert, 'palette': cmd_palette, 'batch': cmd_batch}
    cmds[args.command](args)

if __name__ == '__main__':
    main()
