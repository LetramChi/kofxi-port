#!/usr/bin/env python3
"""
mes_tool.py — Herramienta para leer, editar y reconstruir archivos .mes de KOF XI.

El formato .mes almacena win quotes (mensajes de victoria) con la siguiente estructura:

  HEADER:  N × uint32_LE  (tabla de punteros/offsets)
           N = primer_offset / 4
  DATOS:   Cada offset apunta a un string codificado en words de 16-bit LE.
           Cada string termina con 0x2000 (newline) + 0x1000 (terminador).

  Tabla de caracteres:
    0x0001       = espacio
    0x0002-0x001B = A-Z
    0x001C-0x0035 = a-z
    0x0040 = ,   0x0041 = !   0x0042 = :   0x0044 = .
    0x0045 = "   0x004A = '   0x004B = ~   0x004C = *
    0x004D = -   0x005A = ?   0x005B = ... (elipsis)
    0x2000 = salto de línea
    0x1000 = fin de mensaje

Uso:
  python mes_tool.py dump   <archivo.mes>                  # decodifica a texto
  python mes_tool.py export <archivo.mes> [salida.txt]     # exporta a txt editable
  python mes_tool.py import <texto.txt>   <salida.mes>     # reconstruye .mes desde txt
  python mes_tool.py info   <archivo.mes>                  # muestra info del archivo
"""
import struct
import argparse
import sys
import os

# ---------------------------------------------------------------------------
# Tabla de codificación
# ---------------------------------------------------------------------------

# Char → code
ENCODE_TABLE = {
    ' ':   0x0001,
    ',':   0x0040,
    '!':   0x0041,
    ':':   0x0042,
    '.':   0x0044,
    '"':   0x0045,
    "'":   0x004A,
    '~':   0x004B,
    '*':   0x004C,
    '-':   0x004D,
    'Ñ':   0x0059,
    '?':   0x005A,
}

# Code → char
DECODE_TABLE = {v: k for k, v in ENCODE_TABLE.items()}

# A-Z
for _i in range(26):
    _code = 0x02 + _i
    _char = chr(ord('A') + _i)
    ENCODE_TABLE[_char] = _code
    DECODE_TABLE[_code] = _char

# a-z
for _i in range(26):
    _code = 0x1C + _i
    _char = chr(ord('a') + _i)
    ENCODE_TABLE[_char] = _code
    DECODE_TABLE[_code] = _char

# Controles
CTRL_NEWLINE    = 0x2000
CTRL_END        = 0x1000

# Elipsis: se decodifica como "..." (3 puntos) y se re-codifica como un solo code
DECODE_TABLE[CTRL_NEWLINE] = '\n'
DECODE_TABLE[CTRL_END] = ''

ELLIPSIS_CODE = 0x005B
DECODE_TABLE[ELLIPSIS_CODE] = '\u2026'  # Unicode ellipsis character '…'
# Para encodear, mapeamos el carácter Unicode '…' al code
ENCODE_TABLE['\u2026'] = ELLIPSIS_CODE

# ---------------------------------------------------------------------------
# Lectura del .mes
# ---------------------------------------------------------------------------

def read_mes(filepath):
    """Lee un archivo .mes y retorna una lista de strings decodificados."""
    with open(filepath, 'rb') as f:
        data = f.read()

    first_offset = struct.unpack_from('<I', data, 0)[0]
    n_entries = first_offset // 4

    offsets = []
    for i in range(n_entries):
        off = struct.unpack_from('<I', data, i * 4)[0]
        offsets.append(off)

    strings = []
    for idx in range(n_entries):
        start = offsets[idx]
        end = offsets[idx + 1] if idx + 1 < n_entries else len(data)
        text = _decode_string(data, start, end)
        strings.append(text)

    return strings


def _decode_string(data, start, end):
    """Decodifica una secuencia de words 16-bit LE en texto.
    
    No incluye los terminadores (0x2000 + 0x1000) en el resultado.
    """
    # Leer todos los words
    words = []
    pos = start
    while pos + 1 < end:
        words.append(struct.unpack_from('<H', data, pos)[0])
        pos += 2

    # Quitar terminadores del final (0x2000 0x1000 o solo 0x1000)
    while words and words[-1] in (CTRL_END, CTRL_NEWLINE):
        words.pop()

    result = []
    for w in words:
        if w == CTRL_NEWLINE:
            result.append('\n')
        elif w in DECODE_TABLE:
            result.append(DECODE_TABLE[w])
        else:
            result.append(f'{{0x{w:04X}}}')
    return ''.join(result)


# ---------------------------------------------------------------------------
# Escritura del .mes
# ---------------------------------------------------------------------------

def write_mes(filepath, strings):
    """Reconstruye un archivo .mes a partir de una lista de strings."""
    # Codificar todos los strings a bytes
    encoded = []
    for text in strings:
        encoded.append(_encode_string(text))

    n_entries = len(encoded)
    header_size = n_entries * 4  # Tabla de offsets

    # Calcular offsets
    offsets = []
    current_offset = header_size
    for enc in encoded:
        offsets.append(current_offset)
        current_offset += len(enc)

    # Construir el archivo
    out = bytearray()
    # Header: tabla de offsets
    for off in offsets:
        out += struct.pack('<I', off)
    # Datos: strings codificados
    for enc in encoded:
        out += enc

    with open(filepath, 'wb') as f:
        f.write(out)

    return len(out)


def _encode_string(text):
    """Codifica un string de texto a bytes (words 16-bit LE)."""
    words = []
    i = 0
    while i < len(text):
        ch = text[i]

        # Escapar valores hexadecimales como {0x1234}
        if ch == '{' and i + 7 < len(text) and text[i+1:i+3] == '0x' and text[i+7] == '}':
            hex_str = text[i+3:i+7]
            try:
                words.append(int(hex_str, 16))
                i += 8
                continue
            except ValueError:
                pass

        if ch == '\n':
            words.append(CTRL_NEWLINE)
        elif ch in ENCODE_TABLE:
            words.append(ENCODE_TABLE[ch])
        else:
            # Carácter desconocido → lo escapamos como {0xXXXX} pero con code 0
            # Esto no debería pasar si el texto es válido
            print(f"Advertencia: carácter desconocido '{ch}' (U+{ord(ch):04X}) en posición {i}", file=sys.stderr)
            words.append(ord(ch))
        i += 1

    # Agregar terminador: newline + end
    # Solo si el string no termina ya con estos
    if not words or words[-1] != CTRL_END:
        if not words or words[-1] != CTRL_NEWLINE:
            words.append(CTRL_NEWLINE)
        words.append(CTRL_END)

    return b''.join(struct.pack('<H', w) for w in words)


# ---------------------------------------------------------------------------
# Formato de texto plano (export/import)
# ---------------------------------------------------------------------------

SEPARATOR = '---'  # Separador entre mensajes

def export_text(strings, filepath=None):
    """Exporta los strings a formato de texto plano editable."""
    lines = []
    for idx, text in enumerate(strings):
        lines.append(f'# {idx}')
        lines.append(text)
        lines.append(SEPARATOR)

    output = '\n'.join(lines) + '\n'

    if filepath:
        with open(filepath, 'w', encoding='utf-8') as f:
            f.write(output)
    else:
        sys.stdout.write(output)

    return len(strings)


def import_text(filepath):
    """Importa strings desde un archivo de texto plano editable."""
    with open(filepath, 'r', encoding='utf-8') as f:
        content = f.read()

    strings = []
    current_lines = []
    current_idx = None

    for line in content.split('\n'):
        stripped = line.strip()

        # Línea de índice: # N
        if stripped.startswith('#') and stripped[1:].strip().isdigit():
            # Si teníamos un string acumulado sin cerrar, guardarlo
            if current_idx is not None and current_lines:
                strings.append('\n'.join(current_lines))
                current_lines = []
            current_idx = int(stripped[1:].strip())
            continue

        # Separador
        if stripped == SEPARATOR:
            if current_idx is not None:
                strings.append('\n'.join(current_lines))
                current_lines = []
                current_idx = None
            continue

        # Líneas vacías o comentarios con texto (ignorar comentarios sin número)
        if current_idx is not None:
            current_lines.append(line)

    # Último string si no tenía separador
    if current_idx is not None and current_lines:
        strings.append('\n'.join(current_lines))

    return strings


# ---------------------------------------------------------------------------
# Comandos CLI
# ---------------------------------------------------------------------------

def cmd_info(args):
    """Muestra información del archivo .mes."""
    data = open(args.file, 'rb').read()
    first_offset = struct.unpack_from('<I', data, 0)[0]
    n_entries = first_offset // 4

    offsets = []
    for i in range(n_entries):
        off = struct.unpack_from('<I', data, i * 4)[0]
        offsets.append(off)

    sizes = []
    for i in range(n_entries):
        end = offsets[i + 1] if i + 1 < n_entries else len(data)
        sizes.append(end - offsets[i])

    print(f"Archivo:         {args.file}")
    print(f"Tamaño:          {len(data)} bytes (0x{len(data):X})")
    print(f"Num. mensajes:   {n_entries}")
    print(f"Header size:     {first_offset} bytes ({n_entries} × 4)")
    print(f"Data offset:     0x{first_offset:X}")
    print(f"Tamaño strings:  min={min(sizes)}B, max={max(sizes)}B, avg={sum(sizes)//len(sizes)}B")


def cmd_dump(args):
    """Decodifica y muestra todos los mensajes."""
    strings = read_mes(args.file)
    for idx, text in enumerate(strings):
        lines = text.split('\n')
        header = f"[{idx:3d}]"
        indent = ' ' * len(header)
        for i, line in enumerate(lines):
            if i == 0:
                print(f"{header} {line}")
            else:
                print(f"{indent} {line}")
        print()


def cmd_export(args):
    """Exporta a formato de texto editable."""
    strings = read_mes(args.file)
    output = args.output or os.path.splitext(args.file)[0] + '.txt'
    n = export_text(strings, output)
    print(f"Exportados {n} mensajes a: {output}")


def cmd_import(args):
    """Importa desde texto editable y reconstruye el .mes."""
    strings = import_text(args.text)
    size = write_mes(args.output, strings)
    print(f"Importados {len(strings)} mensajes → {args.output} ({size} bytes)")


def cmd_roundtrip(args):
    """Test de roundtrip: lee .mes, reescribe, y compara byte a byte."""
    original = open(args.file, 'rb').read()
    strings = read_mes(args.file)

    # Reescribir a un archivo temporal
    tmp_path = args.file + '.roundtrip_tmp'
    write_mes(tmp_path, strings)
    rebuilt = open(tmp_path, 'rb').read()

    if original == rebuilt:
        print(f"Roundtrip OK: {len(original)} bytes, idéntico.")
        os.remove(tmp_path)
    else:
        print(f"DIFERENCIA detectada!")
        print(f"  Original:    {len(original)} bytes")
        print(f"  Reconstruido: {len(rebuilt)} bytes")

        # Encontrar primera diferencia
        min_len = min(len(original), len(rebuilt))
        for i in range(min_len):
            if original[i] != rebuilt[i]:
                print(f"  Primera diferencia en offset 0x{i:X}: "
                      f"original=0x{original[i]:02X}, reconstruido=0x{rebuilt[i]:02X}")
                # Mostrar contexto
                ctx_start = max(0, i - 8)
                ctx_end = min(min_len, i + 8)
                print(f"  Original:     {original[ctx_start:ctx_end].hex()}")
                print(f"  Reconstruido: {rebuilt[ctx_start:ctx_end].hex()}")
                break
        if len(original) != len(rebuilt):
            print(f"  Diferencia de tamaño: {len(rebuilt) - len(original):+d} bytes")

        # Dejar el archivo para inspección
        print(f"  Archivo reconstruido guardado en: {tmp_path}")


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(
        description='Herramienta para archivos .mes de KOF XI (win quotes)')

    sub = parser.add_subparsers(dest='command', required=True)

    # info
    p_info = sub.add_parser('info', help='Muestra información del archivo')
    p_info.add_argument('file', help='Archivo .mes')
    p_info.set_defaults(func=cmd_info)

    # dump
    p_dump = sub.add_parser('dump', help='Decodifica y muestra los mensajes')
    p_dump.add_argument('file', help='Archivo .mes')
    p_dump.set_defaults(func=cmd_dump)

    # export
    p_export = sub.add_parser('export', help='Exporta a texto editable')
    p_export.add_argument('file', help='Archivo .mes')
    p_export.add_argument('output', nargs='?', help='Archivo de salida (default: mismo nombre .txt)')
    p_export.set_defaults(func=cmd_export)

    # import
    p_import = sub.add_parser('import', help='Reconstruye .mes desde texto')
    p_import.add_argument('text', help='Archivo de texto editable')
    p_import.add_argument('output', help='Archivo .mes de salida')
    p_import.set_defaults(func=cmd_import)

    # roundtrip
    p_rt = sub.add_parser('roundtrip', help='Test de roundtrip (lee y reescribe)')
    p_rt.add_argument('file', help='Archivo .mes')
    p_rt.set_defaults(func=cmd_roundtrip)

    args = parser.parse_args()
    args.func(args)


if __name__ == '__main__':
    main()
