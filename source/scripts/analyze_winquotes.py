#!/usr/bin/env python3
"""
KOF XI Win Quote Message Decoder
Decodes the 0611_meswine.mes file from KOF XI (Atomiswave).

File format:
  - Header: N × 32-bit LE offsets (pointer table)
  - N is determined by: first_offset / 4
  - Each offset points to a string of 16-bit LE character codes
  - Strings end implicitly (next offset marks the boundary)
  - Last 2 words of each string: 0x2000 (newline) + 0x1000 (terminator)

Character encoding:
  0x0001       = space
  0x0002-0x001B = A-Z (uppercase)
  0x001C-0x0035 = a-z (lowercase)
  0x0040       = ,  (comma)
  0x0041       = !  (exclamation mark)
  0x0042       = :  (colon)
  0x0044       = .  (period)
  0x0045       = "  (double quote)
  0x004A       = '  (apostrophe)
  0x004B       = ~  (tilde / special)
  0x004C       = *  (special marker, rare)
  0x004D       = -  (hyphen)
  0x005A       = ?  (question mark)
  0x005B       = …  (ellipsis)
  0x2000       = line break
  0x1000       = end of message
"""
import struct
import sys

# KOF XI character roster (arcade: 0x00-0x27, PS2 extras: 0x29-0x2F)
KOFXI_ROSTER = {
    0x00: "Ash Crimson",
    0x01: "Oswald",
    0x02: "Shen Woo",
    0x03: "Elisabeth Blanctorche",
    0x04: "Duo Lon",
    0x05: "Benimaru Nikaido",
    0x06: "Terry Bogard",
    0x07: "Kim Kaphwan",
    0x08: "Duck King",
    0x09: "Ryo Sakazaki",
    0x0A: "Yuri Sakazaki",
    0x0B: "King",
    0x0C: "B. Jenet",
    0x0D: "Gato",
    0x0E: "Tizoc / The Griffon",
    0x0F: "Ralf Jones",
    0x10: "Clark Still",
    0x11: "Whip",
    0x12: "Athena Asamiya",
    0x13: "Kensou",
    0x14: "Momoko",
    0x15: "Vanessa",
    0x16: "Blue Mary",
    0x17: "Ramon",
    0x18: "Malin",
    0x19: "Kasumi Todoh",
    0x1A: "Eiji Kisaragi",
    0x1B: "K'",
    0x1C: "Kula Diamond",
    0x1D: "Maxima",
    0x1E: "Kyo Kusanagi",
    0x1F: "Iori Yagami",
    0x20: "Shingo Yabuki",
    0x21: "Gai Tendo",
    0x22: "Hayate",
    0x23: "Adel Bernstein",
    0x24: "Silber",
    0x25: "Jyazu",
    0x26: "Shion",
    0x27: "Magaki",
    # PS2 extras
    0x29: "Mai Shiranui",
    0x2A: "Robert Garcia",
    0x2B: "Mr. Big",
    0x2C: "Geese Howard",
    0x2D: "Hotaru Futaba",
    0x2E: "Tung Fu Rue",
    0x2F: "Kyo (EX)",
}

def build_char_table():
    """Build the KOF XI character mapping table."""
    table = {}
    table[0x0001] = ' '
    # Uppercase A-Z: 0x02-0x1B
    for i in range(26):
        table[0x02 + i] = chr(ord('A') + i)
    # Lowercase a-z: 0x1C-0x35
    for i in range(26):
        table[0x1C + i] = chr(ord('a') + i)
    # Punctuation
    table[0x0040] = ','
    table[0x0041] = '!'
    table[0x0042] = ':'
    table[0x0044] = '.'
    table[0x0045] = '"'
    table[0x004A] = "'"
    table[0x004B] = '~'
    table[0x004C] = '*'
    table[0x004D] = '-'
    table[0x005A] = '?'
    table[0x005B] = '...'
    # Control codes
    table[0x2000] = '\n'
    table[0x1000] = ''
    return table


def decode_string(data, start, end, table):
    """Decode a string from binary data using the character table."""
    result = []
    pos = start
    while pos + 1 < end:
        w = struct.unpack_from('<H', data, pos)[0]
        if w in table:
            result.append(table[w])
        else:
            result.append(f'[0x{w:04X}]')
        pos += 2
    return ''.join(result).strip()


def main():
    filepath = sys.argv[1] if len(sys.argv) > 1 else "rom_samples/0611_meswine.mes"
    data = open(filepath, "rb").read()

    # Parse pointer table
    first_offset = struct.unpack_from('<I', data, 0)[0]
    n_entries = first_offset // 4
    offsets = [struct.unpack_from('<I', data, i * 4)[0] for i in range(n_entries)]

    table = build_char_table()

    # Structure: 39 characters × 13 quotes each = 507
    # Each character has: 4 generic + 4 generic duplicates + 5 vs-specific quotes
    # The arcade roster has 40 chars (0x00-0x27), one is missing from this file
    # Based on content analysis: Whip (0x11) or Clark (0x10) appears to be absent
    # File order maps to roster 0x00-0x10, then 0x12-0x27 (skipping one)
    QUOTES_PER_CHAR = 13
    n_chars_in_file = n_entries // QUOTES_PER_CHAR

    # Best-guess roster mapping (skipping 0x11 Whip based on content analysis)
    file_to_roster = {}
    roster_idx = 0
    skip_id = 0x11  # Whip - most likely absent from arcade win quotes
    for file_idx in range(n_chars_in_file):
        if roster_idx == skip_id:
            roster_idx += 1
        file_to_roster[file_idx] = roster_idx
        roster_idx += 1

    print(f"KOF XI Win Quote Decoder")
    print(f"File: {filepath}")
    print(f"Total strings: {n_entries}")
    print(f"Characters: {n_chars_in_file} × {QUOTES_PER_CHAR} quotes each")
    print(f"Structure per character: 4 generic + 4 duplicate + 5 vs-specific")
    print(f"{'='*70}")

    # Decode and print all strings
    for idx in range(n_entries):
        start = offsets[idx]
        end = offsets[idx + 1] if idx + 1 < n_entries else len(data)
        text = decode_string(data, start, end, table)

        char_file_idx = idx // QUOTES_PER_CHAR
        quote_num = idx % QUOTES_PER_CHAR
        roster_id = file_to_roster.get(char_file_idx, char_file_idx)
        char_name = KOFXI_ROSTER.get(roster_id, f"Character 0x{roster_id:02X}")

        # Quote type label
        if quote_num < 4:
            q_type = "Generic"
        elif quote_num < 8:
            q_type = "Generic (dup)"
        else:
            q_type = "Vs-specific"

        if quote_num == 0:
            print(f"\n{'─'*70}")
            print(f"  [{char_file_idx:2d}] {char_name} (Roster ID: 0x{roster_id:02X})")
            print(f"{'─'*70}")

        # Format multi-line quotes with indentation
        lines = text.split('\n')
        first_line = lines[0]
        rest = '\n'.join(f"{'':>22}{l}" for l in lines[1:])
        if rest:
            print(f"  {q_type:>14} {quote_num:2d}: {first_line}\n{rest}")
        else:
            print(f"  {q_type:>14} {quote_num:2d}: {first_line}")

    print(f"\n{'='*70}")
    print(f"Decoding complete: {n_entries} strings decoded.")


if __name__ == "__main__":
    main()
