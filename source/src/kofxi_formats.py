"""Parsers y operaciones conservadoras para recursos de KOF XI.

La regla de este módulo es no inventar campos que todavía no conocemos:
las operaciones de edición reciben un archivo plantilla y sólo cambian el
payload solicitado. Esto es especialmente importante para MAZ y PVPL.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable

from lz_tool import compress_lzss, decompress_lzss


def _u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


@dataclass(frozen=True)
class MazInfo:
    width: int
    height: int
    pixel_format: int
    data_offset: int
    name: str
    payload_size: int


def parse_maz(data: bytes) -> MazInfo:
    if not data.startswith(b"maz") or len(data) < 0x40:
        raise ValueError("no es un MAZ válido")
    data_offset = _u32(data, 0x0C)
    wh = _u32(data, 0x10)
    end = data.find(b"\0", 0x30, 0x40)
    if end < 0:
        end = 0x40
    if data_offset > len(data):
        raise ValueError(f"offset de datos MAZ fuera del archivo: 0x{data_offset:x}")
    return MazInfo(wh & 0xffff, wh >> 16, _u32(data, 0x14), data_offset,
                   data[0x30:end].decode("ascii", "replace"),
                   len(data) - data_offset)


def maz_payload(data: bytes) -> bytes:
    info = parse_maz(data)
    return data[info.data_offset:]


def _maz_twiddle_component(value: int) -> int:
    result = 0
    bit = 0
    while value:
        if value & 1:
            result |= 1 << (bit * 2)
        value >>= 1
        bit += 1
    return result


def maz_twiddle_index(width: int, height: int, x: int, y: int) -> int:
    """Devuelve el índice Morton usado por los texels MAZ/PVR twiddled."""
    if not (0 <= x < width and 0 <= y < height):
        raise ValueError("coordenada fuera del frame MAZ")
    if width == height:
        tx = _maz_twiddle_component(x)
        ty = _maz_twiddle_component(y)
        return ty | (tx << 1)
    minimum = min(width, height)
    if width < height:
        tx = _maz_twiddle_component(x)
        ty = _maz_twiddle_component(y % minimum)
        return ty | (tx << 1) + (y // minimum) * minimum * minimum
    tx = _maz_twiddle_component(x % minimum)
    ty = _maz_twiddle_component(y)
    return (ty << 1) | tx + (x // minimum) * minimum * minimum


def maz_argb1555_frame(data: bytes, frame_index: int = 0) -> bytes:
    """Extrae un frame MAZ ARGB1555 twiddled en orden lineal X/Y.

    El resultado conserva dos bytes little-endian por pixel para que pueda
    editarse sin depender de Pillow. ``replace_maz_argb1555_frame`` invierte
    exactamente esta transformación.
    """
    info = parse_maz(data)
    pixels = info.width * info.height
    payload = data[info.data_offset:]
    frame_size = pixels * 2
    if len(payload) % frame_size:
        raise ValueError("payload MAZ no es múltiplo de un frame ARGB1555")
    count = len(payload) // frame_size
    if not 0 <= frame_index < count:
        raise ValueError(f"frame MAZ fuera de rango: {frame_index} (0..{count - 1})")
    source = frame_index * frame_size
    result = bytearray(frame_size)
    for y in range(info.height):
        for x in range(info.width):
            src = source + maz_twiddle_index(info.width, info.height, x, y) * 2
            dst = (y * info.width + x) * 2
            result[dst:dst + 2] = payload[src:src + 2]
    return bytes(result)


def replace_maz_argb1555_frame(template: bytes, frame_index: int,
                                linear_frame: bytes) -> bytes:
    """Reemplaza un frame lineal por sus texels Morton ARGB1555."""
    info = parse_maz(template)
    pixels = info.width * info.height
    frame_size = pixels * 2
    if len(linear_frame) != frame_size:
        raise ValueError(f"frame de {len(linear_frame)} bytes; se esperaban {frame_size}")
    payload = bytearray(template[info.data_offset:])
    if len(payload) % frame_size:
        raise ValueError("payload MAZ no es múltiplo de un frame ARGB1555")
    count = len(payload) // frame_size
    if not 0 <= frame_index < count:
        raise ValueError(f"frame MAZ fuera de rango: {frame_index} (0..{count - 1})")
    target = frame_index * frame_size
    for y in range(info.height):
        for x in range(info.width):
            src = (y * info.width + x) * 2
            dst = target + maz_twiddle_index(info.width, info.height, x, y) * 2
            payload[dst:dst + 2] = linear_frame[src:src + 2]
    result = bytearray(template)
    result[info.data_offset:] = payload
    return bytes(result)


def replace_maz_payload(template: bytes, payload: bytes) -> bytes:
    """Reemplaza el banco de texels, exigiendo exactamente el mismo tamaño."""
    info = parse_maz(template)
    if len(payload) != info.payload_size:
        raise ValueError(
            f"payload MAZ de {len(payload)} bytes; se esperaban "
            f"{info.payload_size} (edición segura sólo admite mismo tamaño)")
    result = bytearray(template)
    result[info.data_offset:] = payload
    return bytes(result)


@dataclass(frozen=True)
class PvrBlock:
    offset: int
    end: int
    pvrt_offset: int
    global_index: int
    width: int
    height: int
    pixel_format: int
    data_type: int
    pixel_offset: int

    @property
    def size(self) -> int:
        return self.end - self.offset


def find_pvr_blocks(data: bytes) -> list[PvrBlock]:
    """Encuentra bloques GBIX+PVRT, tanto PVR sueltos como listas PVPL/ST."""
    starts = []
    pos = 0
    while True:
        pos = data.find(b"GBIX", pos)
        if pos < 0:
            break
        starts.append(pos)
        pos += 4
    blocks: list[PvrBlock] = []
    for index, start in enumerate(starts):
        pvrt = data.find(b"PVRT", start + 4)
        if pvrt < 0 or pvrt + 16 > len(data):
            continue
        next_start = starts[index + 1] if index + 1 < len(starts) else len(data)
        # El tamaño de PVRT incluye sus 8 bytes de formato/dimensiones y los
        # texels; puede haber padding al final del contenedor.
        pvrt_end = pvrt + 8 + _u32(data, pvrt + 4)
        end = min(next_start, pvrt_end) if pvrt_end > pvrt else next_start
        if end <= start:
            continue
        pixel_format = data[pvrt + 8]
        data_type = data[pvrt + 9]
        width = struct.unpack_from("<H", data, pvrt + 12)[0]
        height = struct.unpack_from("<H", data, pvrt + 14)[0]
        blocks.append(PvrBlock(start, end, pvrt, _u32(data, start + 8),
                               width, height, pixel_format, data_type, pvrt + 16))
    return blocks


def pvr_pixel_data(data: bytes, block_index: int = 0) -> bytes:
    blocks = find_pvr_blocks(data)
    try:
        block = blocks[block_index]
    except IndexError as exc:
        raise ValueError(f"bloque PVR inexistente: {block_index}") from exc
    return data[block.pixel_offset:block.end]


def replace_pvr_pixels(template: bytes, pixels: bytes, block_index: int = 0) -> bytes:
    """Sustituye sólo texels de un bloque, sin mover ningún offset del contenedor."""
    blocks = find_pvr_blocks(template)
    if block_index < 0 or block_index >= len(blocks):
        raise ValueError(f"bloque PVR inexistente: {block_index}")
    block = blocks[block_index]
    expected = block.end - block.pixel_offset
    if len(pixels) != expected:
        raise ValueError(f"pixel payload de {len(pixels)} bytes; se esperaban {expected}")
    result = bytearray(template)
    result[block.pixel_offset:block.end] = pixels
    return bytes(result)


def _pvr_twiddle_index(width: int, height: int, x: int, y: int) -> int:
    """Índice Morton usado por los PVR 8bpp twiddled del juego."""
    from pvr_tool import _get_twiddle_table

    tx = _get_twiddle_table(width)
    ty = _get_twiddle_table(height)
    if width == height:
        return ty[y] | (tx[x] << 1)
    minimum = min(width, height)
    if width < height:
        return (ty[y % minimum] | (tx[x] << 1)
                | (y // minimum) * minimum * minimum)
    return ((ty[y] << 1) | tx[x % minimum]
            | (x // minimum) * minimum * minimum)


def pvr_index_plane(data: bytes, block_index: int = 0) -> bytes:
    """Extrae una textura PVR 8bpp twiddled en orden lineal X/Y.

    El resultado tiene ``width * height`` bytes, un índice por texel. Esta
    operación no inventa colores: la paleta puede ser externa y cargarse desde
    RAM por el juego, como ocurre con ``ps_c_*``.
    """
    blocks = find_pvr_blocks(data)
    if block_index < 0 or block_index >= len(blocks):
        raise ValueError(f"bloque PVR inexistente: {block_index}")
    block = blocks[block_index]
    if block.data_type != 0x07:
        raise ValueError(f"PVR no es 8bpp twiddled: data_type=0x{block.data_type:02x}")
    expected = block.width * block.height
    if block.end - block.pixel_offset < expected:
        raise ValueError("payload PVR 8bpp truncado")
    source = data[block.pixel_offset:block.pixel_offset + expected]
    linear = bytearray(expected)
    for y in range(block.height):
        for x in range(block.width):
            linear[y * block.width + x] = source[_pvr_twiddle_index(
                block.width, block.height, x, y)]
    return bytes(linear)


def replace_pvr_index_plane(template: bytes, linear: bytes,
                            block_index: int = 0) -> bytes:
    """Reemplaza una textura PVR 8bpp desde índices lineales X/Y."""
    blocks = find_pvr_blocks(template)
    if block_index < 0 or block_index >= len(blocks):
        raise ValueError(f"bloque PVR inexistente: {block_index}")
    block = blocks[block_index]
    if block.data_type != 0x07:
        raise ValueError(f"PVR no es 8bpp twiddled: data_type=0x{block.data_type:02x}")
    expected = block.width * block.height
    if len(linear) != expected:
        raise ValueError(f"índices de {len(linear)} bytes; se esperaban {expected}")
    encoded = bytearray(expected)
    for y in range(block.height):
        for x in range(block.width):
            encoded[_pvr_twiddle_index(block.width, block.height, x, y)] = \
                linear[y * block.width + x]
    result = bytearray(template)
    result[block.pixel_offset:block.pixel_offset + expected] = encoded
    return bytes(result)


def argb1555_palette_bank(data: bytes, bank: int = 0, colors: int = 256) -> bytes:
    """Extrae un banco crudo ARGB1555 (little-endian) de un archivo PAL."""
    if bank < 0 or colors <= 0:
        raise ValueError("banco o cantidad de colores inválidos")
    start = bank * colors * 2
    end = start + colors * 2
    if end > len(data):
        raise ValueError(f"banco PAL fuera de rango: {bank}")
    return data[start:end]


def replace_argb1555_palette_bank(template: bytes, bank: int,
                                  palette: bytes, colors: int = 256) -> bytes:
    """Reemplaza un banco crudo ARGB1555 conservando el resto del PAL."""
    expected = colors * 2
    if len(palette) != expected:
        raise ValueError(f"paleta de {len(palette)} bytes; se esperaban {expected}")
    start = bank * expected
    if bank < 0 or start + expected > len(template):
        raise ValueError(f"banco PAL fuera de rango: {bank}")
    result = bytearray(template)
    result[start:start + expected] = palette
    return bytes(result)


@dataclass(frozen=True)
class DmxEntry:
    ident: int
    offset: int
    packed_size: int


def parse_dmx(data: bytes) -> list[DmxEntry]:
    if len(data) < 4:
        raise ValueError("DMX demasiado pequeño")
    count = _u32(data, 0)
    table_end = 4 + count * 12
    if table_end > len(data):
        raise ValueError("tabla DMX fuera del archivo")
    entries = []
    for i in range(count):
        ident, offset, size = struct.unpack_from("<III", data, 4 + i * 12)
        if offset + size > len(data):
            raise ValueError(f"entrada DMX {i} fuera del archivo")
        entries.append(DmxEntry(ident, offset, size))
    return entries


def dmx_entry_stream(data: bytes, index: int) -> bytes:
    entries = parse_dmx(data)
    try:
        entry = entries[index]
    except IndexError as exc:
        raise ValueError(f"entrada DMX inexistente: {index}") from exc
    return data[entry.offset:entry.offset + entry.packed_size]


def decode_dmx_entry(data: bytes, index: int) -> bytes:
    return decompress_lzss(dmx_entry_stream(data, index))


def replace_dmx_entry(template: bytes, index: int, unpacked: bytes) -> bytes:
    """Recomprime una entrada DMX dentro de su slot físico existente."""
    entries = parse_dmx(template)
    if index < 0 or index >= len(entries):
        raise ValueError(f"entrada DMX inexistente: {index}")
    entry = entries[index]
    packed = compress_lzss(unpacked)
    if len(packed) > entry.packed_size:
        raise ValueError(
            f"entrada recompresa ocupa {len(packed)} bytes; el slot sólo tiene "
            f"{entry.packed_size}. Usa dmx-pack para reconstruir el contenedor.")
    result = bytearray(template)
    result[entry.offset:entry.offset + entry.packed_size] = b"\0" * entry.packed_size
    result[entry.offset:entry.offset + len(packed)] = packed
    struct.pack_into("<I", result, 4 + index * 12 + 8, len(packed))
    return bytes(result)


def _align(value: int, alignment: int) -> int:
    return (value + alignment - 1) // alignment * alignment


def pack_dmx(entries: Iterable[tuple[int, bytes]], alignment: int = 0x800) -> bytes:
    """Construye un DMX nuevo desde (id, datos_descomprimidos)."""
    values = list(entries)
    if alignment <= 0:
        raise ValueError("alignment debe ser positivo")
    table_end = 4 + len(values) * 12
    result = bytearray(_align(table_end, alignment))
    struct.pack_into("<I", result, 0, len(values))
    cursor = len(result)
    for i, (ident, unpacked) in enumerate(values):
        packed = compress_lzss(unpacked)
        cursor = _align(cursor, alignment)
        if len(result) < cursor:
            result.extend(b"\0" * (cursor - len(result)))
        if len(result) < cursor + len(packed):
            result.extend(b"\0" * (cursor + len(packed) - len(result)))
        result[cursor:cursor + len(packed)] = packed
        struct.pack_into("<III", result, 4 + i * 12, ident, cursor, len(packed))
        cursor += len(packed)
    return bytes(result)


@dataclass(frozen=True)
class DmoEntry:
    offset: int
    name: str


def parse_dmo_directory(data: bytes) -> list[DmoEntry]:
    if len(data) < 0x18:
        raise ValueError("DMO demasiado pequeño")
    count = _u32(data, 4) & 0xffff
    table = 0x18
    if table + count * 0x44 > len(data):
        raise ValueError("tabla DMO fuera del archivo")
    result = []
    for i in range(count):
        entry = table + i * 0x44
        end = data.find(b"\0", entry + 4, entry + 0x44)
        if end < 0:
            end = entry + 0x44
        result.append(DmoEntry(_u32(data, entry),
                               data[entry + 4:end].decode("ascii", "replace")))
    return result


def patch_dmo_directory(template: bytes, replacements: dict[int, str]) -> bytes:
    """Cambia nombres por índice, manteniendo tamaño y todos los campos reservados."""
    entries = parse_dmo_directory(template)
    result = bytearray(template)
    for index, name in replacements.items():
        if index < 0 or index >= len(entries):
            raise ValueError(f"entrada DMO inexistente: {index}")
        encoded = name.encode("ascii")
        if len(encoded) >= 0x40:
            raise ValueError("nombre DMO demasiado largo (máximo 63 bytes)")
        start = 0x18 + index * 0x44 + 4
        result[start:start + 0x40] = encoded + b"\0" * (0x40 - len(encoded))
    return bytes(result)


def classify(data: bytes) -> str:
    if data.startswith(b"maz"):
        return "MAZ"
    if data.startswith(b"GBIX"):
        return "PVR" if len(find_pvr_blocks(data)) == 1 else "PVPL/ST (lista PVR)"
    if data.startswith(b"PVPL") or b"PVPL" in data[:0x80]:
        return "PVPL"
    try:
        parse_dmo_directory(data)
        return "DMO directory"
    except ValueError:
        return "raw/unknown"
