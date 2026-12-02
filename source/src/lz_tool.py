#!/usr/bin/env python3
"""
lz_tool.py — Herramienta para analizar y descomprimir archivos .lz de KOF XI Atomiswave.

Los archivos .lz contienen texturas PowerVR comprimidas con LZSS.
Al descomprimir, producen archivos PVR con cabeceras GBIX+PVRT u otros
formatos de texturas del sistema Atomiswave.

Uso:
    python3 lz_tool.py info <archivo.lz>          # Información del archivo
    python3 lz_tool.py decompress <archivo.lz>     # Descomprimir
    python3 lz_tool.py render <archivo.pvr> [paleta.pvp]  # Renderizar PVR a PNG
    python3 lz_tool.py scan <directorio>           # Escanear todos los .lz
"""

import struct
import sys
import os
import argparse


# ---------------------------------------------------------------------------
# Constantes del decodificador KOF XI
# ---------------------------------------------------------------------------
KOFXI_MAX_DISTANCE = 16
KOFXI_MAX_MATCH = 16


# ---------------------------------------------------------------------------
# Descompresión LZSS
# ---------------------------------------------------------------------------
def decompress_lzss(data):
    """
    Descomprime datos LZSS del formato usado en KOF XI Atomiswave.

    Formato del archivo:
        Offset 0x00: u32 LE — tamaño descomprimido
        Offset 0x04: datos comprimidos LZSS

    Parámetros confirmados en `DECORD_TASK` (`0x8C0EC3DC`):
        - Flag byte: MSB-first (`0x80`, `0x40`, ..., `0x01`)
        - Bit = 0: byte literal
        - Bit = 1: back-reference de 1 byte
        - Nibble alto: distancia hacia atrás `16 - nibble`
        - Nibble bajo: longitud; `0` significa 16, el resto es literal
        - La copia usa la salida ya producida, permitiendo solapamiento

    La tabla de longitudes en `0x8C113758` es
    `0x10, 0x01, 0x02, ..., 0x0F`. El decoder no usa una ventana circular
    de 4096 bytes: su distancia máxima es 16 bytes.
    """
    if len(data) < 4:
        raise ValueError("Archivo muy pequeño para contener header LZSS")

    decompressed_size = struct.unpack_from('<I', data, 0)[0]

    output = bytearray()
    pos = 4

    while pos < len(data) and len(output) < decompressed_size:
        flags = data[pos]
        pos += 1

        for bit in range(8):
            if pos >= len(data) or len(output) >= decompressed_size:
                break

            if not (flags & (0x80 >> bit)):  # Bit = 0: byte literal
                byte = data[pos]
                pos += 1
                output.append(byte)
            else:  # Bit = 1: back-reference compacta
                token = data[pos]
                pos += 1
                distance = KOFXI_MAX_DISTANCE - (token >> 4)
                length = token & 0x0F or KOFXI_MAX_MATCH
                if not 1 <= distance <= KOFXI_MAX_DISTANCE:
                    raise ValueError(f"Distancia LZSS inválida: {distance}")
                if distance > len(output):
                    raise ValueError(
                        f"Back-reference antes del inicio de salida: "
                        f"distancia={distance}, salida={len(output)}"
                    )
                for _ in range(length):
                    output.append(output[-distance])

    return bytes(output[:decompressed_size])


# ---------------------------------------------------------------------------
# Compresión experimental
# ---------------------------------------------------------------------------

def compress_lzss(data, buffer_size=None):
    """
    Comprime datos usando LZSS compatible con KOF XI Atomiswave.

    Genera un stream compatible con el decoder confirmado. Es una herramienta
    experimental: el juego puede usar decisiones de match distintas, pero el
    resultado debe volver a decodificar byte a byte.

    Args:
        data: bytes a comprimir
        buffer_size: tamaño del buffer descomprimido para el header.
                     Si es None, usa len(data).

    Returns:
        bytes con el formato .lz (header u32 LE + datos LZSS)
    """
    if buffer_size is None:
        buffer_size = len(data)

    result = bytearray()
    # Header: decompressed size
    result += struct.pack('<I', buffer_size)

    i = 0  # position in input data
    while i < len(data):
        flag_byte = 0
        flag_pos = len(result)
        result.append(0)  # placeholder for flag byte
        tokens = bytearray()

        for bit in range(8):
            if i >= len(data):
                break

            best_distance = 0
            best_length = 0
            for distance in range(1, min(KOFXI_MAX_DISTANCE, i) + 1):
                length = 0
                while (length < KOFXI_MAX_MATCH and i + length < len(data)
                       and data[i + length] == data[i + length - distance]):
                    length += 1
                if length > best_length:
                    best_distance, best_length = distance, length

            if best_length >= 2:
                # Bit 1 = back-reference; flags are emitted MSB-first.
                flag_byte |= 0x80 >> bit
                nibble = 0 if best_length == KOFXI_MAX_MATCH else best_length
                tokens.append(((KOFXI_MAX_DISTANCE - best_distance) << 4) | nibble)
                i += best_length
            else:
                tokens.append(data[i])
                i += 1

        result[flag_pos] = flag_byte
        result.extend(tokens)

    return bytes(result)


def compress_lzss_fast(data, buffer_size=None):
    """
    Alias de compatibilidad. El stream es pequeño y el matcher acotado a
    16 bytes; mantener dos implementaciones sólo duplicaría posibilidades de
    divergencia.
    """
    return compress_lzss(data, buffer_size=buffer_size)


# ---------------------------------------------------------------------------
# Análisis de archivos LZ
# ---------------------------------------------------------------------------
def parse_lz_header(data):
    """Parsea el header de un archivo .lz y retorna información."""
    if len(data) < 4:
        return None

    decompressed_size = struct.unpack_from('<I', data, 0)[0]
    compressed_size = len(data) - 4

    # El ROM contiene varias familias de wrapper.  Las firmas en offsets
    # 0x05/0x12 son observables en el archivo original; no asumimos todavía
    # que indiquen de forma definitiva dónde empieza el stream LZSS.
    gbix_offset = data.find(b'GBIX')
    pvrt_offset = data.find(b'PVRT')
    maz_offset = data.find(b'maz')
    if gbix_offset == 5 and pvrt_offset == 18:
        wrapper_kind = 'PVR (GBIX@0x05, PVRT@0x12)'
        stream_hypothesis = 0x20
    elif maz_offset == 5:
        wrapper_kind = 'MAZ (maz@0x05)'
        stream_hypothesis = None
    elif len(data) >= 8 and data[4:8] == b'\x04\x07\x00\x00':
        wrapper_kind = 'ST_GP-like (table@0x04)'
        stream_hypothesis = None
    else:
        wrapper_kind = 'raw/other'
        stream_hypothesis = None

    # Interpretar los primeros 4 bytes también como 2 u16
    header_size = struct.unpack_from('<H', data, 0)[0]
    page_count = struct.unpack_from('<H', data, 2)[0]
    computed_size = header_size + page_count * 65536

    # Detectar tipo basado en contenido después del header
    lz_type = "desconocido"
    inner_magic = ""

    if len(data) > 8:
        # Buscar GBIX cerca del inicio (puede estar en datos comprimidos)
        if b'GBIX' in data[4:20]:
            lz_type = "LZSS→PVR (GBIX+PVRT)"
            inner_magic = "GBIX"
        elif b'maz' in data[4:12]:
            lz_type = "LZSS→MAZ (multi-textura)"
            inner_magic = "maz"
        elif b'PVPL' in data[4:48] or b'PV' in data[30:48]:
            lz_type = "LZSS→multi-recurso (contiene PVPL)"
            inner_magic = "PVPL"
        else:
            lz_type = "LZSS→formato complejo"

    ratio = decompressed_size / len(data) if len(data) > 0 else 0

    return {
        'decompressed_size': decompressed_size,
        'compressed_size': compressed_size,
        'total_file_size': len(data),
        'header_u16_0': header_size,
        'header_u16_1': page_count,
        'computed_size_check': computed_size == decompressed_size,
        'ratio': ratio,
        'type': lz_type,
        'inner_magic': inner_magic,
        'wrapper_kind': wrapper_kind,
        'gbix_offset': gbix_offset,
        'pvrt_offset': pvrt_offset,
        'maz_offset': maz_offset,
        'stream_offset_hypothesis': stream_hypothesis,
    }


# ---------------------------------------------------------------------------
# Análisis de archivos PVR
# ---------------------------------------------------------------------------
PVR_PIXEL_FORMATS = {
    0: "ARGB1555",
    1: "RGB565",
    2: "ARGB4444",
    3: "YUV422",
    4: "BUMP",
}

PVR_DATA_TYPES = {
    0x01: "square twiddled",
    0x02: "square twiddled + mipmaps",
    0x03: "VQ",
    0x04: "VQ + mipmaps",
    0x05: "4bpp palettized twiddled",
    0x06: "4bpp palettized twiddled + mipmaps",
    0x07: "8bpp palettized twiddled",
    0x08: "8bpp palettized twiddled + mipmaps",
    0x09: "rectangle",
    0x0B: "rectangle stride",
    0x0D: "rectangle twiddled",
    0x10: "small VQ",
    0x11: "small VQ + mipmaps",
    0x12: "square twiddled + mipmaps (alt)",
}


def parse_pvr(data):
    """Parsea un archivo PVR con cabecera GBIX+PVRT."""
    info = {}

    if data[:4] == b'GBIX':
        gbix_data_size = struct.unpack_from('<I', data, 4)[0]
        info['gbix_data_size'] = gbix_data_size
        info['gbix_global_index'] = struct.unpack_from('<I', data, 8)[0]
        pvrt_offset = 8 + gbix_data_size
    else:
        pvrt_offset = 0

    if data[pvrt_offset:pvrt_offset + 4] == b'PVRT':
        info['pvrt_offset'] = pvrt_offset
        info['pvrt_data_size'] = struct.unpack_from('<I', data, pvrt_offset + 4)[0]
        info['color_format'] = data[pvrt_offset + 8]
        info['data_type'] = data[pvrt_offset + 9]
        info['width'] = struct.unpack_from('<H', data, pvrt_offset + 12)[0]
        info['height'] = struct.unpack_from('<H', data, pvrt_offset + 14)[0]
        info['color_format_name'] = PVR_PIXEL_FORMATS.get(
            info['color_format'], f"desconocido (0x{info['color_format']:02X})")
        info['data_type_name'] = PVR_DATA_TYPES.get(
            info['data_type'], f"desconocido (0x{info['data_type']:02X})")
        info['pixel_data_offset'] = pvrt_offset + 16
        info['pixel_data_size'] = len(data) - pvrt_offset - 16
    else:
        info['pvrt_offset'] = None

    return info


# ---------------------------------------------------------------------------
# Análisis de archivos PVP (paleta)
# ---------------------------------------------------------------------------
def parse_pvp(data):
    """Parsea un archivo PVP (PVPL palette)."""
    info = {}

    if data[:4] != b'PVPL':
        info['error'] = "No es un archivo PVPL válido"
        return info

    info['magic'] = 'PVPL'
    info['header_size'] = 16
    color_data = data[16:]
    info['num_colors'] = len(color_data) // 2
    info['data_size'] = len(color_data)

    colors = []
    for i in range(info['num_colors']):
        val = struct.unpack_from('<H', color_data, i * 2)[0]
        a = (val >> 15) & 1
        r5 = (val >> 10) & 0x1F
        g5 = (val >> 5) & 0x1F
        b5 = val & 0x1F
        r8 = (r5 << 3) | (r5 >> 2)
        g8 = (g5 << 3) | (g5 >> 2)
        b8 = (b5 << 3) | (b5 >> 2)
        a8 = 255 if a else 0
        colors.append((r8, g8, b8, a8))

    info['colors'] = colors
    return info


# ---------------------------------------------------------------------------
# Renderizar PVR a imagen PNG
# ---------------------------------------------------------------------------
def render_pvr_to_png(pvr_data, palette_data=None, output_path=None):
    """
    Renderiza un archivo PVR a PNG usando la paleta proporcionada.

    Args:
        pvr_data: bytes del archivo PVR (GBIX+PVRT)
        palette_data: bytes del archivo PVP (PVPL), o None para usar paleta interna
        output_path: ruta de salida para el PNG

    Returns:
        PIL.Image o None si no se pudo renderizar
    """
    try:
        from PIL import Image
    except ImportError:
        print("Error: Se requiere Pillow (pip install Pillow)")
        return None

    pvr_info = parse_pvr(pvr_data)
    if pvr_info.get('pvrt_offset') is None:
        print("Error: No se encontró sección PVRT en el archivo")
        return None

    width = pvr_info['width']
    height = pvr_info['height']
    data_type = pvr_info['data_type']
    pixel_start = pvr_info['pixel_data_offset']
    pixel_data = pvr_data[pixel_start:]

    # Obtener paleta
    palette = None
    if palette_data:
        pvp_info = parse_pvp(palette_data)
        palette = pvp_info.get('colors')
    if palette is None:
        # Paleta por defecto (escala de grises)
        palette = [(i, i, i, 255) for i in range(256)]
        palette[0] = (0, 0, 0, 0)  # Transparente

    # Crear imagen
    img = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    pixels = img.load()

    is_4bpp = data_type in (0x05, 0x06)
    is_8bpp = data_type in (0x07, 0x08)
    is_twiddled = data_type in (0x01, 0x02, 0x05, 0x06, 0x07, 0x08, 0x0D)

    if is_twiddled:
        for y in range(height):
            for x in range(width):
                # Morton Z-order (un-twiddle)
                twiddled_idx = 0
                for bit in range(16):
                    twiddled_idx |= ((x >> bit) & 1) << (2 * bit)
                    twiddled_idx |= ((y >> bit) & 1) << (2 * bit + 1)

                if is_4bpp:
                    byte_idx = twiddled_idx // 2
                    if byte_idx < len(pixel_data):
                        byte = pixel_data[byte_idx]
                        color_idx = ((byte >> 4) & 0x0F) if (twiddled_idx & 1) else (byte & 0x0F)
                        if color_idx < len(palette):
                            pixels[x, y] = palette[color_idx]
                elif is_8bpp:
                    if twiddled_idx < len(pixel_data):
                        color_idx = pixel_data[twiddled_idx]
                        if color_idx < len(palette):
                            pixels[x, y] = palette[color_idx]
    else:
        # Lineal (no twiddled)
        if is_4bpp:
            for i in range(len(pixel_data)):
                pix_low = pixel_data[i] & 0x0F
                pix_high = (pixel_data[i] >> 4) & 0x0F
                pos1 = i * 2
                pos2 = i * 2 + 1
                x1, y1 = pos1 % width, pos1 // width
                x2, y2 = pos2 % width, pos2 // width
                if y1 < height and pix_low < len(palette):
                    pixels[x1, y1] = palette[pix_low]
                if y2 < height and pix_high < len(palette):
                    pixels[x2, y2] = palette[pix_high]
        elif is_8bpp:
            for i in range(len(pixel_data)):
                x, y = i % width, i // width
                if y < height and pixel_data[i] < len(palette):
                    pixels[x, y] = palette[pixel_data[i]]

    if output_path:
        img.save(output_path)
        print(f"Imagen guardada: {output_path} ({width}×{height})")

    return img


# ---------------------------------------------------------------------------
# Análisis de archivos PAL (ARGB1555)
# ---------------------------------------------------------------------------
def parse_pal(data):
    """Parsea un archivo PAL (paletas ARGB1555 sin header)."""
    total_colors = len(data) // 2
    subpalettes_16 = total_colors // 16

    info = {
        'file_size': len(data),
        'total_colors': total_colors,
        'subpalettes_16': subpalettes_16,
        'subpalettes': [],
    }

    for p in range(subpalettes_16):
        pal_offset = p * 32
        colors = []
        for i in range(16):
            val = struct.unpack_from('<H', data, pal_offset + i * 2)[0]
            a = (val >> 15) & 1
            r5 = (val >> 10) & 0x1F
            g5 = (val >> 5) & 0x1F
            b5 = val & 0x1F
            r8 = (r5 << 3) | (r5 >> 2)
            g8 = (g5 << 3) | (g5 >> 2)
            b8 = (b5 << 3) | (b5 >> 2)
            a8 = 255 if a else 0
            colors.append((r8, g8, b8, a8))
        info['subpalettes'].append(colors)

    # Contar paletas con color 0 transparente
    transparent_count = sum(
        1 for pal in info['subpalettes']
        if pal[0][3] == 0
    )
    info['transparent_first_color_count'] = transparent_count

    return info


# ---------------------------------------------------------------------------
# Análisis de archivos PK
# ---------------------------------------------------------------------------
def parse_pk(data):
    """Parsea un archivo PK (pack/archive)."""
    if len(data) < 4:
        return None

    count = struct.unpack_from('<I', data, 0)[0]
    info = {
        'entry_count': count,
        'file_size': len(data),
        'entries': [],
    }

    for i in range(count):
        table_offset = 4 + i * 4
        if table_offset + 4 > len(data):
            break
        offset = struct.unpack_from('<H', data, table_offset)[0]
        entry_id = struct.unpack_from('<H', data, table_offset + 2)[0]

        if i < count - 1:
            next_offset = struct.unpack_from('<H', data, table_offset + 4)[0]
        else:
            next_offset = len(data)

        entry_size = next_offset - offset
        entry_data = data[offset:offset + min(16, entry_size)]

        entry = {
            'index': i,
            'offset': offset,
            'id': entry_id,
            'size': entry_size,
            'first_bytes': entry_data.hex(),
        }

        # Detectar resolución de pantalla (640×480)
        if entry_size >= 4:
            w = struct.unpack_from('<H', data, offset)[0]
            h = struct.unpack_from('<H', data, offset + 2)[0]
            if w == 640 and h == 480:
                entry['screen_resolution'] = f"{w}×{h}"

        info['entries'].append(entry)

    return info


# ---------------------------------------------------------------------------
# Comandos CLI
# ---------------------------------------------------------------------------
def cmd_info(args):
    """Muestra información de un archivo .lz, .pvr, .pvp, .PAL o .pk."""
    filepath = args.file
    with open(filepath, 'rb') as f:
        data = f.read()
    ext = os.path.splitext(filepath)[1].lower()
    basename = os.path.basename(filepath)

    print(f"=== {basename} ({len(data):,} bytes) ===\n")

    if ext == '.lz':
        info = parse_lz_header(data)
        if info:
            print(f"  Tipo:               {info['type']}")
            print(f"  Wrapper observado:  {info['wrapper_kind']}")
            if info['stream_offset_hypothesis'] is not None:
                print(f"  Stream candidato:   0x{info['stream_offset_hypothesis']:02X} (hipótesis)")
            print(f"  Tamaño comprimido:  {info['compressed_size']:,} bytes")
            print(f"  Tamaño descomp.:    {info['decompressed_size']:,} bytes")
            print(f"  Ratio compresión:   {info['ratio']:.1f}×")
            print(f"  Header u16[0]:      0x{info['header_u16_0']:04X} ({info['header_u16_0']})")
            print(f"  Header u16[1]:      0x{info['header_u16_1']:04X} ({info['header_u16_1']})")
            print(f"  Fórmula válida:     {'sí' if info['computed_size_check'] else 'no'}"
                  f" (u16[0] + u16[1] × 65536 = {info['decompressed_size']:,})")
            print(f"\n  Primeros 32 bytes:")
            print(f"    {' '.join(f'{b:02X}' for b in data[:32])}")

    elif ext == '.pvr':
        info = parse_pvr(data)
        if 'pvrt_offset' in info and info['pvrt_offset'] is not None:
            print(f"  GBIX global index:  0x{info.get('gbix_global_index', 0):08X}")
            print(f"  Formato color:      {info['color_format_name']}")
            print(f"  Tipo datos:         {info['data_type_name']}")
            print(f"  Dimensiones:        {info['width']}×{info['height']}")
            print(f"  Datos de píxeles:   {info['pixel_data_size']:,} bytes")
        else:
            print("  No se encontró cabecera PVR válida")

    elif ext == '.pvp':
        info = parse_pvp(data)
        print(f"  Magic:    {info.get('magic', 'N/A')}")
        print(f"  Colores:  {info.get('num_colors', 0)}")
        if 'colors' in info:
            for i, c in enumerate(info['colors'][:16]):
                print(f"    Color {i:3d}: RGBA({c[0]:3d},{c[1]:3d},{c[2]:3d},{c[3]:3d})")
            if info['num_colors'] > 16:
                print(f"    ... ({info['num_colors'] - 16} colores más)")

    elif ext.lower() == '.pal':
        info = parse_pal(data)
        print(f"  Colores totales:    {info['total_colors']:,}")
        print(f"  Sub-paletas (×16):  {info['subpalettes_16']}")
        print(f"  Con color 0 transp: {info['transparent_first_color_count']}")
        print(f"\n  Primera sub-paleta:")
        for i, c in enumerate(info['subpalettes'][0]):
            print(f"    Color {i:2d}: RGBA({c[0]:3d},{c[1]:3d},{c[2]:3d},{c[3]:3d})")

    elif ext == '.pk':
        info = parse_pk(data)
        if info:
            print(f"  Entradas:  {info['entry_count']}")
            for e in info['entries']:
                res = f" [{e['screen_resolution']}]" if 'screen_resolution' in e else ""
                print(f"    [{e['index']}] offset=0x{e['offset']:04X} "
                      f"id={e['id']:5d} size={e['size']:5d}{res}")
                print(f"         hex: {e['first_bytes']}")

    else:
        print(f"  Extensión no reconocida: {ext}")
        print(f"  Primeros 32 bytes:")
        print(f"    {' '.join(f'{b:02X}' for b in data[:32])}")


def cmd_decompress(args):
    """Descomprime un archivo .lz."""
    filepath = args.file
    with open(filepath, 'rb') as f:
        data = f.read()
    output_path = args.output or filepath.replace('.lz', '.dec')

    info = parse_lz_header(data)
    if not info:
        print("Error: no se pudo parsear el archivo")
        return

    print(f"Descomprimiendo {os.path.basename(filepath)}...")
    print(f"  Tipo: {info['type']}")
    print(f"  Tamaño esperado: {info['decompressed_size']:,} bytes")

    result = decompress_lzss(data)
    actual_size = len(result)

    if actual_size == info['decompressed_size']:
        print(f"  Resultado: {actual_size:,} bytes ✓")
    else:
        print(f"  Resultado: {actual_size:,} bytes "
              f"(capacidad declarada: {info['decompressed_size']:,})")
        print("  Nota: el stream puede omitir la cola de padding/cero; "
              "la salida emitida sigue siendo válida para este formato")

    with open(output_path, 'wb') as f:
        f.write(result)
    print(f"  Guardado: {output_path}")

    # Analizar contenido descomprimido
    if result[:4] == b'GBIX':
        pvr_info = parse_pvr(result)
        if pvr_info.get('pvrt_offset') is not None:
            print(f"\n  Contenido PVR detectado:")
            print(f"    Dimensiones: {pvr_info['width']}×{pvr_info['height']}")
            print(f"    Formato: {pvr_info['data_type_name']}")


def cmd_compress(args):
    """Comprime un archivo a formato .lz."""
    filepath = args.file
    with open(filepath, 'rb') as f:
        data = f.read()

    output_path = args.output or filepath + '.lz'
    buf_size = args.buffer_size or len(data)

    print(f"Comprimiendo {os.path.basename(filepath)}...")
    print(f"  Tamaño original: {len(data):,} bytes")
    print(f"  Buffer size (header): {buf_size:,} bytes")

    result = compress_lzss_fast(data, buffer_size=buf_size)

    ratio = len(data) / len(result) if len(result) > 0 else 0
    print(f"  Comprimido: {len(result):,} bytes (ratio {ratio:.2f}×)")

    # Verification: decompress and compare
    verify = decompress_lzss(result)
    if verify == data:
        print(f"  Verificación roundtrip: ✓ PERFECTO")
    else:
        min_len = min(len(verify), len(data))
        diffs = sum(1 for i in range(min_len) if verify[i] != data[i])
        print(f"  Verificación roundtrip: ⚠ {diffs} bytes difieren "
              f"(out={len(verify)}, orig={len(data)})")

    with open(output_path, 'wb') as f:
        f.write(result)
    print(f"  Guardado: {output_path}")


def cmd_render(args):
    """Renderiza un archivo PVR a PNG."""
    with open(args.file, 'rb') as f:
        pvr_data = f.read()
    palette_data = None
    if args.palette:
        with open(args.palette, 'rb') as f:
            palette_data = f.read()
    output = args.output or args.file.rsplit('.', 1)[0] + '.png'

    pvr_info = parse_pvr(pvr_data)
    if pvr_info.get('pvrt_offset') is None:
        print("Error: No se encontró sección PVRT")
        return

    print(f"Renderizando {os.path.basename(args.file)}...")
    print(f"  Dimensiones: {pvr_info['width']}×{pvr_info['height']}")
    print(f"  Formato: {pvr_info['data_type_name']}")

    img = render_pvr_to_png(pvr_data, palette_data, output)
    if img:
        print(f"  Resultado: {output}")


def cmd_scan(args):
    """Escanea un directorio buscando archivos .lz y muestra resumen."""
    directory = args.directory

    lz_files = []
    for root, dirs, files in os.walk(directory):
        for f in sorted(files):
            if f.lower().endswith('.lz'):
                lz_files.append(os.path.join(root, f))

    if not lz_files:
        print(f"No se encontraron archivos .lz en {directory}")
        return

    print(f"{'Archivo':<35} {'Comp':>10} {'Descomp':>10} {'Ratio':>6} {'Tipo'}")
    print("-" * 90)

    for filepath in lz_files:
        with open(filepath, 'rb') as f:
            data = f.read()
        info = parse_lz_header(data)
        if info:
            name = os.path.basename(filepath)
            print(f"{name:<35} {info['total_file_size']:>10,} "
                  f"{info['decompressed_size']:>10,} "
                  f"{info['ratio']:>5.1f}× {info['type']}")


def cmd_extract(args):
    """Descomprime todos los .lz preservando la estructura de directorios."""
    source = os.path.abspath(args.directory)
    target = os.path.abspath(args.output)
    files = []
    for root, _dirs, names in os.walk(source):
        for name in names:
            if name.lower().endswith('.lz'):
                files.append(os.path.join(root, name))
    files.sort()
    if not files:
        print(f"No se encontraron archivos .lz en {source}")
        return
    ok = errors = 0
    print(f"Extrayendo {len(files)} archivos .lz en {target}")
    for filepath in files:
        rel = os.path.relpath(filepath, source)
        outpath = os.path.join(target, os.path.splitext(rel)[0] + '.dec')
        os.makedirs(os.path.dirname(outpath), exist_ok=True)
        try:
            with open(filepath, 'rb') as f:
                result = decompress_lzss(f.read())
            with open(outpath, 'wb') as f:
                f.write(result)
            print(f"  OK {rel} -> {os.path.relpath(outpath, target)} ({len(result):,} B)")
            ok += 1
        except Exception as exc:
            print(f"  ERROR {rel}: {exc}")
            errors += 1
    print(f"\nExtraídos: {ok}; errores: {errors}")


def main():
    parser = argparse.ArgumentParser(
        description="Herramienta para archivos .lz de KOF XI Atomiswave")
    subparsers = parser.add_subparsers(dest='command')

    # info
    p_info = subparsers.add_parser('info', help='Información del archivo')
    p_info.add_argument('file', help='Archivo a analizar (.lz, .pvr, .pvp, .PAL, .pk)')

    # decompress
    p_dec = subparsers.add_parser('decompress', help='Descomprimir archivo .lz')
    p_dec.add_argument('file', help='Archivo .lz a descomprimir')
    p_dec.add_argument('-o', '--output', help='Archivo de salida')

    # compress
    p_comp = subparsers.add_parser('compress', help='Comprimir archivo a .lz')
    p_comp.add_argument('file', help='Archivo a comprimir')
    p_comp.add_argument('-o', '--output', help='Archivo .lz de salida')
    p_comp.add_argument('-b', '--buffer-size', type=int,
                        help='Tamaño del buffer (header). Por defecto: tamaño del archivo')

    # render
    p_render = subparsers.add_parser('render', help='Renderizar PVR a PNG')
    p_render.add_argument('file', help='Archivo PVR')
    p_render.add_argument('palette', nargs='?', help='Archivo de paleta PVP (opcional)')
    p_render.add_argument('-o', '--output', help='Archivo PNG de salida')

    # scan
    p_scan = subparsers.add_parser('scan', help='Escanear directorio para .lz')
    p_scan.add_argument('directory', help='Directorio a escanear')

    # extract
    p_extract = subparsers.add_parser('extract',
                                      help='Extraer todos los .lz a otra carpeta')
    p_extract.add_argument('directory', help='Directorio raíz con archivos .lz')
    p_extract.add_argument('-o', '--output', required=True,
                           help='Carpeta destino para los archivos .dec')

    args = parser.parse_args()

    if args.command == 'info':
        cmd_info(args)
    elif args.command == 'decompress':
        cmd_decompress(args)
    elif args.command == 'compress':
        cmd_compress(args)
    elif args.command == 'render':
        cmd_render(args)
    elif args.command == 'scan':
        cmd_scan(args)
    elif args.command == 'extract':
        cmd_extract(args)
    else:
        parser.print_help()


if __name__ == '__main__':
    main()
