#!/usr/bin/env python3
"""
kofnw_msg_tool.py — Extractor de mensajes binarios de KOF NeoWave.

Los archivos .bin contienen tablas de mensajes con indices de tile/font de 16 bits.
El formato usa offsets u16 LE en la cabecera, seguidos de secuencias de indices u16
que referencian el tileset de fuente del juego.

NOTA: Los valores u16 son indices al tileset de fuente del juego, NO texto Shift-JIS.
Sin una tabla de mapeo del font del juego, solo se pueden extraer los indices crudos.
Algunos valores conocidos: 0x000D = salto de linea.

Uso:
    python kofnw_msg_tool.py extract <archivo.bin> [-o salida.json]
    python kofnw_msg_tool.py info <archivo.bin>
    python kofnw_msg_tool.py batch <directorio> [-o dir_salida]
"""

import struct
import sys
import os
import argparse
import json

# ---------------------------------------------------------------------------
# Parsing de mensajes BIN
# ---------------------------------------------------------------------------
def parse_bin_messages(data):
    """
    Parsear archivo BIN de mensajes.

    Formato:
      - Offset 0x00: tabla de offsets u16 LE
      - El primer offset / 2 = numero de mensajes
      - Cada mensaje es una secuencia de u16 LE (indices de tile/font)
      - 0x000D = salto de linea

    Returns:
        lista de dicts con info de cada mensaje
    """
    if len(data) < 2:
        return []

    first_offset = struct.unpack_from('<H', data, 0)[0]
    if first_offset == 0 or first_offset % 2 != 0:
        return []

    n_strings = first_offset // 2

    # Leer offsets
    offsets = []
    for i in range(n_strings):
        off = struct.unpack_from('<H', data, i * 2)[0]
        offsets.append(off)

    # Extraer mensajes como secuencias de indices u16
    messages = []
    for i in range(n_strings):
        start = offsets[i]
        end = offsets[i + 1] if i + 1 < n_strings else len(data)

        raw = data[start:end]

        # Parsear como secuencia de u16 LE (indices de tile)
        indices = []
        j = 0
        while j + 1 < len(raw):
            val = struct.unpack_from('<H', raw, j)[0]
            indices.append(val)
            j += 2

        messages.append({
            'index': i,
            'offset': start,
            'size': len(raw),
            'raw_hex': raw.hex(),
            'tile_indices': indices,
            'text': _indices_to_display(indices),
        })

    return messages


def _indices_to_display(indices):
    """Convertir indices de tile a representacion legible."""
    parts = []
    for val in indices:
        if val == 0x000D:
            parts.append('\\n')
        elif val == 0x0000:
            pass  # terminador
        else:
            parts.append(f'[{val:04X}]')
    return ''.join(parts)

# ---------------------------------------------------------------------------
# Comando: info
# ---------------------------------------------------------------------------
def cmd_info(args):
    """Mostrar información de un archivo BIN de mensajes."""
    with open(args.file, 'rb') as f:
        data = f.read()

    name = os.path.basename(args.file)
    msgs = parse_bin_messages(data)

    print(f"=== {name} ({len(data)} bytes) ===")
    print(f"  Mensajes: {len(msgs)}")

    for msg in msgs:
        text_preview = msg['text'][:60].replace('\n', '\\n')
        print(f"  [{msg['index']:3d}] @0x{msg['offset']:04x} ({msg['size']:3d}B): {text_preview}")

# ---------------------------------------------------------------------------
# Comando: extract
# ---------------------------------------------------------------------------
def cmd_extract(args):
    """Extraer mensajes a JSON y texto plano."""
    with open(args.file, 'rb') as f:
        data = f.read()

    msgs = parse_bin_messages(data)
    base_name = os.path.splitext(os.path.basename(args.file))[0]

    # JSON output
    json_path = args.output or os.path.splitext(args.file)[0] + '.json'
    json_data = {
        'source': os.path.basename(args.file),
        'size': len(data),
        'n_messages': len(msgs),
        'messages': msgs,
    }
    with open(json_path, 'w', encoding='utf-8') as f:
        json.dump(json_data, f, ensure_ascii=False, indent=2)
    print(f"JSON: {json_path}")

    # Text output
    txt_path = os.path.splitext(json_path)[0] + '.txt'
    with open(txt_path, 'w', encoding='utf-8') as f:
        for msg in msgs:
            f.write(f"--- [{msg['index']}] @0x{msg['offset']:04x} ---\n")
            f.write(msg['text'] + '\n\n')
    print(f"Texto: {txt_path}")
    print(f"Mensajes extraídos: {len(msgs)}")

# ---------------------------------------------------------------------------
# Comando: batch
# ---------------------------------------------------------------------------
def cmd_batch(args):
    """Extraer todos los BIN de un directorio."""
    indir = args.directory
    outdir = args.output or os.path.join(indir, 'messages_extracted')
    os.makedirs(outdir, exist_ok=True)

    files = sorted(f for f in os.listdir(indir) if f.lower().endswith('.bin'))

    for f in files:
        path = os.path.join(indir, f)
        with open(path, 'rb') as fh:
            data = fh.read()

        msgs = parse_bin_messages(data)
        base = os.path.splitext(f)[0]

        json_path = os.path.join(outdir, base + '.json')
        json_data = {
            'source': f,
            'size': len(data),
            'n_messages': len(msgs),
            'messages': msgs,
        }
        with open(json_path, 'w', encoding='utf-8') as fh:
            json.dump(json_data, fh, ensure_ascii=False, indent=2)

        txt_path = os.path.join(outdir, base + '.txt')
        with open(txt_path, 'w', encoding='utf-8') as fh:
            for msg in msgs:
                fh.write(f"--- [{msg['index']}] @0x{msg['offset']:04x} ---\n")
                fh.write(msg['text'] + '\n\n')

        print(f"  {f}: {len(msgs)} mensajes -> {json_path}")

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(
        description='Extractor de mensajes BIN de KOF NeoWave')
    sub = parser.add_subparsers(dest='command')

    p_info = sub.add_parser('info', help='Información del archivo')
    p_info.add_argument('file', help='Archivo BIN')

    p_ext = sub.add_parser('extract', help='Extraer mensajes a JSON/texto')
    p_ext.add_argument('file', help='Archivo BIN')
    p_ext.add_argument('-o', '--output', help='Archivo JSON de salida')

    p_batch = sub.add_parser('batch', help='Extraer todos los BIN de un directorio')
    p_batch.add_argument('directory', help='Directorio con archivos BIN')
    p_batch.add_argument('-o', '--output', help='Directorio de salida')

    args = parser.parse_args()
    if args.command is None:
        parser.print_help()
        return

    cmds = {'info': cmd_info, 'extract': cmd_extract, 'batch': cmd_batch}
    cmds[args.command](args)

if __name__ == '__main__':
    main()
