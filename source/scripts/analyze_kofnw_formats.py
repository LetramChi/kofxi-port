#!/usr/bin/env python3
"""Analyze file formats in KOF NeoWave extracted filesystem."""

import struct
import os
import sys

WORK = 'work_kofnw/fs_extracted'


def hex_dump(data, n=64):
    lines = []
    for i in range(0, min(len(data), n), 16):
        chunk = data[i:i+16]
        hex_str = ' '.join(f'{b:02X}' for b in chunk)
        ascii_str = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
        lines.append(f'  {i:04X}: {hex_str:<48s} {ascii_str}')
    return '\n'.join(lines)


def analyze_grc_characters():
    """Analyze character GRC files which have a header table."""
    print('=== CHARACTER GRC FILES - HEADER TABLE ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    char_grcs = []
    for f in all_files:
        if not f.endswith('.grc'):
            continue
        name = f.split('_', 1)[1] if '_' in f else f
        base = name.replace('.grc', '')
        # Character files: p00-p32
        if len(base) == 3 and base[0] == 'p' and all(c in '0123456789abcdef' for c in base[1:]):
            char_grcs.append(f)
    
    print(f'Found {len(char_grcs)} character GRC files')
    print()
    
    for f in char_grcs[:8]:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(512)
        
        n_words = min(32, len(data) // 4)
        words = struct.unpack_from(f'<{n_words}I', data, 0)
        
        print(f'{f} ({sz:,} bytes):')
        first = words[0]
        if first < 256:
            n_sections = (first - 4) // 4  # subtract first word, each offset is 4 bytes
            print(f'  Header size: {first} bytes -> {n_sections} section offsets')
            offsets = list(words[1:1 + n_sections])
            print(f'  Section offsets: {[f"0x{o:06x}" for o in offsets[:8]]}')
            
            # Check section sizes
            sizes = []
            for i, off in enumerate(offsets):
                if i + 1 < len(offsets):
                    sizes.append(offsets[i+1] - off)
                else:
                    sizes.append(sz - off)
            print(f'  Section sizes: {[f"{s:,}" for s in sizes[:8]]}')
            
            # Peek at each section's first bytes
            for i, off in enumerate(offsets):
                if off < len(data) - 16:
                    section_data = data[off:off+16]
                    section_hex = ' '.join(f'{b:02X}' for b in section_data)
                    print(f'  Section {i} @ 0x{off:06x}: {section_hex}')
                elif off < sz:
                    with open(path, 'rb') as fh:
                        fh.seek(off)
                        section_data = fh.read(16)
                    section_hex = ' '.join(f'{b:02X}' for b in section_data)
                    print(f'  Section {i} @ 0x{off:06x}: {section_hex}')
        print()


def analyze_grc_backgrounds():
    """Analyze background and UI GRC files (no header table)."""
    print('=== BACKGROUND/UI GRC FILES ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    bg_grcs = [f for f in all_files if f.endswith('.grc') and '_bg0' in f]
    
    for f in bg_grcs[:3]:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(64)
        
        print(f'{f} ({sz:,} bytes):')
        print(hex_dump(data, 64))
        
        # Check if it might be raw compressed texture data (VQ or similar)
        # Dreamcast VQ compression uses codebook entries
        byte_counts = [0] * 256
        with open(path, 'rb') as fh:
            sample = fh.read(min(8192, sz))
        for b in sample:
            byte_counts[b] += 1
        unique = sum(1 for c in byte_counts if c > 0)
        print(f'  Unique byte values in first 8K: {unique}/256')
        print(f'  -> Likely raw VQ-compressed texture data (Dreamcast PVR format)')
        print()


def analyze_grc_pb():
    """Analyze pb## (portrait/background) GRC files."""
    print('=== PB (PORTRAIT/BG) GRC FILES ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    pb_grcs = [f for f in all_files if f.endswith('.grc') and '_pb0' in f]
    
    for f in pb_grcs[:3]:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(128)
        
        words = struct.unpack_from('<16I', data, 0)
        print(f'{f} ({sz:,} bytes):')
        print(f'  First 16 u32: {[f"0x{w:08x}" for w in words[:8]]}')
        
        first = words[0]
        if first < 256:
            n_sections = (first - 4) // 4
            offsets = list(words[1:1 + n_sections])
            print(f'  Header size: {first} -> {n_sections} sections')
            print(f'  Offsets: {[f"0x{o:06x}" for o in offsets]}')
        else:
            print(f'  No offset table detected')
        print()


def analyze_osb():
    """Analyze OSB sound bank files."""
    print('=== OSB (SOUND BANK) FORMAT ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    osb_files = [f for f in all_files if f.endswith('.osb') or f.endswith('.OSB')]
    
    print(f'Found {len(osb_files)} OSB files')
    print()
    
    # All OSB files start with 'SOSB' magic
    for f in osb_files[:5]:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(256)
        
        magic = data[:4].decode('ascii', errors='replace')
        version = struct.unpack_from('<I', data, 4)[0]
        total_size = struct.unpack_from('<I', data, 8)[0]
        n_programs = struct.unpack_from('<I', data, 12)[0]
        
        print(f'{f} ({sz:,} bytes):')
        print(f'  Magic: {magic}, Version: {version}, Data size: 0x{total_size:x} ({total_size:,})')
        print(f'  Programs/sections: {n_programs}')
        
        if n_programs < 256:
            offsets = []
            for i in range(min(n_programs, 8)):
                off = struct.unpack_from('<I', data, 16 + i * 4)[0]
                offsets.append(off)
            print(f'  Program offsets: {[f"0x{o:x}" for o in offsets]}')
            
            # Read first program header
            if offsets and offsets[0] + 16 < len(data):
                prog_magic = data[offsets[0]:offsets[0]+4].decode('ascii', errors='replace')
                print(f'  First program magic: {prog_magic}')
        print()


def analyze_mlt():
    """Analyze MLT multi-sound container files."""
    print('=== MLT (MULTI-SOUND CONTAINER) FORMAT ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    mlt_files = [f for f in all_files if f.endswith('.mlt')]
    
    for f in mlt_files:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(512)
        
        magic = data[:4].decode('ascii', errors='replace')
        version = struct.unpack_from('<I', data, 4)[0]
        n_banks = struct.unpack_from('<I', data, 8)[0]
        
        print(f'{f} ({sz:,} bytes):')
        print(f'  Magic: {magic}, Version: {version}, Banks: {n_banks}')
        
        # Each bank entry is 32 bytes starting at offset 0x20
        bank_start = 0x20
        for i in range(min(n_banks, 8)):
            off = bank_start + i * 32
            if off + 32 > len(data):
                break
            bank_magic = data[off:off+4].decode('ascii', errors='replace')
            bank_id = struct.unpack_from('<I', data, off + 4)[0]
            bank_offset = struct.unpack_from('<I', data, off + 8)[0]
            bank_size = struct.unpack_from('<I', data, off + 12)[0]
            print(f'  Bank {i}: magic={bank_magic}, id={bank_id}, offset=0x{bank_offset:x}, size=0x{bank_size:x} ({bank_size:,})')
        print()


def analyze_p04():
    """Analyze P04 audio stream files."""
    print('=== P04 (AUDIO STREAM) FORMAT ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    p04_files = [f for f in all_files if f.endswith('.p04')]
    
    # P04 = AICA ADPCM or similar Dreamcast audio
    # Check if they have recognizable headers
    for f in p04_files[:5]:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(64)
        
        print(f'{f} ({sz:,} bytes):')
        print(hex_dump(data, 64))
        
        # Check for 4-bit ADPCM pattern (bytes should be mostly in certain ranges)
        byte_counts = [0] * 256
        with open(path, 'rb') as fh:
            sample = fh.read(min(4096, sz))
        for b in sample:
            byte_counts[b] += 1
        unique = sum(1 for c in byte_counts if c > 0)
        print(f'  Unique bytes in first 4K: {unique}/256')
        print()


def analyze_pvr_pvp():
    """Analyze PVR texture and PVP palette files."""
    print('=== PVR (TEXTURE) AND PVP (PALETTE) FORMAT ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    
    for ext in ['.pvr', '.pvp']:
        files = [f for f in all_files if f.lower().endswith(ext)]
        for f in files:
            path = os.path.join(WORK, f)
            sz = os.path.getsize(path)
            with open(path, 'rb') as fh:
                data = fh.read(32)
            
            magic = data[:4].decode('ascii', errors='replace')
            print(f'{f} ({sz:,} bytes):')
            print(f'  Magic: {magic}')
            
            if ext == '.pvr':
                # PVRT header
                data_len = struct.unpack_from('<I', data, 4)[0]
                pixel_fmt = struct.unpack_from('<H', data, 8)[0]  
                data_fmt = struct.unpack_from('<H', data, 10)[0]
                width = struct.unpack_from('<H', data, 12)[0]
                height = struct.unpack_from('<H', data, 14)[0]
                
                fmt_names = {0x00: 'ARGB1555', 0x01: 'RGB565', 0x02: 'ARGB4444', 0x06: 'VQ_8bit'}
                data_names = {0x01: 'TWIDDLED', 0x02: 'TWIDDLED_MIPMAP', 0x03: 'VQ', 0x06: '8BIT', 0x07: '4BIT'}
                
                print(f'  Data length: {data_len:#x} ({data_len:,})')
                print(f'  Pixel format: {pixel_fmt:#x} ({fmt_names.get(pixel_fmt, "unknown")})')
                print(f'  Data format: {data_fmt:#x} ({data_names.get(data_fmt, "unknown")})')
                print(f'  Dimensions: {width}x{height}')
                
            elif ext == '.pvp':
                # PVPL header
                data_len = struct.unpack_from('<I', data, 4)[0]
                pixel_fmt = struct.unpack_from('<H', data, 8)[0]
                n_entries = struct.unpack_from('<H', data, 12)[0]
                
                print(f'  Data length: {data_len:#x} ({data_len:,})')
                print(f'  Pixel format: {pixel_fmt:#x}')
                print(f'  Color entries: {n_entries}')
            
            print()


def analyze_pvm():
    """Analyze PVM texture archive files."""
    print('=== PVM (TEXTURE ARCHIVE) FORMAT ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    pvm_files = [f for f in all_files if f.lower().endswith('.pvm')]
    
    for f in pvm_files:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(128)
        
        # PVM may have a PVMH header or be raw
        magic = data[:4]
        print(f'{f} ({sz:,} bytes):')
        if magic == b'PVMH':
            n_tex = struct.unpack_from('<H', data, 6)[0]
            print(f'  Magic: PVMH, Textures: {n_tex}')
        else:
            print(f'  No PVMH magic - raw pixel data')
            print(hex_dump(data, 64))
        print()


def analyze_drv():
    """Analyze DRV sound driver file."""
    print('=== DRV (SOUND DRIVER) FORMAT ANALYSIS ===')
    print()
    
    path = os.path.join(WORK, '0050_manatee.drv')
    if not os.path.exists(path):
        print('  Not found')
        return
    
    sz = os.path.getsize(path)
    with open(path, 'rb') as fh:
        data = fh.read(256)
    
    magic = data[:4].decode('ascii', errors='replace')
    version = struct.unpack_from('<I', data, 4)[0]
    
    print(f'manatee.drv ({sz:,} bytes):')
    print(f'  Magic: {magic}')
    print(f'  Version word: {version:#010x}')
    
    # Find copyright string
    copyright_area = data[0x50:0x90].decode('ascii', errors='replace')
    print(f'  Copyright: {copyright_area.rstrip(chr(0))}')
    print()


def analyze_bin():
    """Analyze BIN message files."""
    print('=== BIN (MESSAGE DATA) FORMAT ANALYSIS ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    bin_files = [f for f in all_files if f.endswith('.bin')]
    
    for f in bin_files:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(min(256, sz))
        
        print(f'{f} ({sz:,} bytes):')
        
        # These look like offset tables (16-bit LE offsets)
        n_offsets = struct.unpack_from('<H', data, 0)[0] // 2
        print(f'  First u16: 0x{struct.unpack_from("<H", data, 0)[0]:04x} -> possibly {n_offsets} string offsets')
        
        offsets = []
        for i in range(min(n_offsets, 20)):
            off = struct.unpack_from('<H', data, i * 2)[0]
            offsets.append(off)
        print(f'  Offsets: {[f"0x{o:04x}" for o in offsets[:10]]}')
        
        # Try reading strings at offsets (Shift-JIS encoded)
        for i, off in enumerate(offsets[:5]):
            if off < sz:
                end = data.find(b'\xff\xff', off) if off < len(data) else -1
                if end == -1:
                    end = min(off + 40, len(data))
                chunk = data[off:end]
                try:
                    text = chunk.decode('shift_jis', errors='replace')
                    print(f'  String {i} @ 0x{off:04x}: {text[:60]}')
                except:
                    print(f'  String {i} @ 0x{off:04x}: (binary)')
        print()


def analyze_txt():
    """Analyze TXT files."""
    print('=== TXT (TEXT) FORMAT ANALYSIS ===')
    print()
    
    path = os.path.join(WORK, '0045_kofaw.txt')
    if os.path.exists(path):
        sz = os.path.getsize(path)
        print(f'kofaw.txt ({sz:,} bytes): Developer file map (Shift-JIS encoded)')
        print(f'  Maps all files in the ROM with addresses, sizes, and original source paths')
        print()


def analyze_dat():
    """Analyze DAT files."""
    print('=== DAT FORMAT ANALYSIS ===')
    print()
    
    path = os.path.join(WORK, '0187_temp.dat')
    if os.path.exists(path):
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(sz)
        all_zero = all(b == 0 for b in data)
        print(f'temp.dat ({sz:,} bytes): {"All zeros - placeholder/scratch area" if all_zero else "Has data"}')
        print()


def analyze_character_pairs():
    """Analyze the pXX.grc + PXX.osb character pair structure."""
    print('=== CHARACTER FILE PAIRS (pXX.grc + PXX.osb) ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    
    # Find matching pairs
    grcs = {}
    osbs = {}
    for f in all_files:
        name = f.split('_', 1)[1] if '_' in f else f
        base = name.split('.')[0].lower()
        if name.endswith('.grc') and len(base) == 3 and base[0] == 'p':
            grcs[base] = f
        elif name.lower().endswith('.osb') and len(base) == 3 and base[0] == 'p':
            osbs[base] = f
    
    print(f'GRC character files: {len(grcs)}')
    print(f'OSB character files: {len(osbs)}')
    
    # KOF NeoWave character roster
    # p00-p32 (hex) = 0-50 decimal = 51 character slots
    char_names = {
        'p00': 'Kyo', 'p01': 'Benimaru', 'p02': 'Goro', 'p03': 'Terry', 
        'p04': 'Andy', 'p05': 'Joe', 'p06': 'Ryo', 'p07': 'Robert',
        'p08': 'Yuri', 'p09': 'Leona', 'p0a': 'Ralf', 'p0b': 'Clark',
        'p0c': 'Athena', 'p0d': 'Kensou', 'p0e': 'Chin', 'p0f': 'Chizuru',
        'p10': 'Mai', 'p11': 'King', 'p12': 'Kim', 'p13': 'Chang',
        'p14': 'Choi', 'p15': 'Iori', 'p16': 'Mature', 'p17': 'Vice',
        'p18': 'K\'', 'p19': 'Maxima', 'p1a': 'Whip', 'p1b': 'Vanessa',
        'p1c': 'Seth', 'p1d': 'Ramon', 'p1e': 'Lin', 'p1f': 'Shingo',
        'p20': 'Jhun', 'p21': 'Bao', 'p22': 'Hinako',
        'p23': 'May Lee', 'p24': 'Angel',
        'p25': 'K9999', 'p26': 'Kula', 'p27': 'Foxy',
        'p28': 'Nameless', 'p29': 'Kusanagi',
        'p2b': '???', 'p2c': '???', 'p2d': '???',
        'p2e': '???', 'p2f': '???',
        'p30': '???', 'p31': '???', 'p32': '???'
    }
    
    print()
    print(f'  {"ID":<5s} {"Name":<15s} {"GRC Size":>12s} {"OSB Size":>12s}')
    print(f'  {"-"*5} {"-"*15} {"-"*12} {"-"*12}')
    
    for key in sorted(set(list(grcs.keys()) + list(osbs.keys()))):
        name = char_names.get(key, '???')
        grc_f = grcs.get(key)
        osb_f = osbs.get(key)
        grc_sz = os.path.getsize(os.path.join(WORK, grc_f)) if grc_f else 0
        osb_sz = os.path.getsize(os.path.join(WORK, osb_f)) if osb_f else 0
        grc_str = f'{grc_sz:>12,}' if grc_f else '        -   '
        osb_str = f'{osb_sz:>12,}' if osb_f else '        -   '
        print(f'  {key:<5s} {name:<15s} {grc_str} {osb_str}')
    
    print()


def analyze_grc_internal_sections():
    """Deep-dive into character GRC section contents."""
    print('=== CHARACTER GRC INTERNAL SECTION ANALYSIS ===')
    print()
    print('Analyzing p00.grc (first character) section by section:')
    print()
    
    path = os.path.join(WORK, '0062_p00.grc')
    if not os.path.exists(path):
        print('  Not found')
        return
    
    sz = os.path.getsize(path)
    with open(path, 'rb') as fh:
        data = fh.read(sz)
    
    # Read header
    header_size = struct.unpack_from('<I', data, 0)[0]
    n_sections = (header_size - 4) // 4
    
    offsets = []
    for i in range(n_sections):
        off = struct.unpack_from('<I', data, 4 + i * 4)[0]
        offsets.append(off)
    
    print(f'Header size: {header_size} bytes, {n_sections} sections')
    print()
    
    for i, off in enumerate(offsets):
        if i + 1 < len(offsets):
            sec_size = offsets[i + 1] - off
        else:
            sec_size = sz - off
        
        section_data = data[off:off + min(256, sec_size)]
        
        # Try to identify section type
        sec_type = 'unknown'
        if section_data[:4] == b'PVRT':
            sec_type = 'PVR Texture'
            w = struct.unpack_from('<H', section_data, 12)[0]
            h = struct.unpack_from('<H', section_data, 14)[0]
            sec_type += f' ({w}x{h})'
        elif section_data[:4] == b'PVPL':
            sec_type = 'PVP Palette'
        elif section_data[:4] == b'SOSB':
            sec_type = 'OSB Sound Bank'
        elif all(b < 2 for b in section_data[:4]):
            # Could be raw data or an index
            sec_type = 'raw/index data'
        
        # Check if data looks like VQ compressed texture
        unique = len(set(section_data[:min(256, sec_size)]))
        if unique > 200 and sec_size > 10000:
            if sec_type == 'unknown':
                sec_type = 'compressed/VQ data'
        
        first_bytes = ' '.join(f'{b:02X}' for b in section_data[:16])
        print(f'  Section {i}: offset=0x{off:06x}, size={sec_size:>8,} bytes, type={sec_type}')
        print(f'    First 16: {first_bytes}')
    
    print()


def analyze_now_grc():
    """Analyze 'now loading' GRC files."""
    print('=== NOW LOADING GRC FILES ===')
    print()
    
    all_files = sorted(os.listdir(WORK))
    now_files = [f for f in all_files if f.endswith('.grc') and '_now0' in f]
    
    for f in now_files[:3]:
        path = os.path.join(WORK, f)
        sz = os.path.getsize(path)
        with open(path, 'rb') as fh:
            data = fh.read(64)
        
        words = struct.unpack_from('<8I', data, 0)
        first = words[0]
        print(f'{f} ({sz:,} bytes):')
        if first < 256:
            n_sec = (first - 4) // 4
            offs = list(words[1:1+n_sec])
            print(f'  Header: {first} bytes, {n_sec} sections, offsets: {[f"0x{o:x}" for o in offs]}')
        else:
            print(hex_dump(data, 32))
        print()


def summary():
    """Print format summary."""
    print('=' * 70)
    print('KOF NEOWAVE FILE FORMAT SUMMARY')
    print('=' * 70)
    print()
    print('Engine: INGS "Manatee" (Dreamcast/NAOMI/Atomiswave middleware)')
    print('Developer: SNK Playmore (formerly SNK)')
    print()
    print('File Formats:')
    print()
    print('  .grc  - Graphics Resource Container')
    print('          Two sub-types:')
    print('          a) Character GRC (pXX.grc): Has offset table header,')
    print('             contains sprite sheets, palettes, animation data')
    print('          b) Background/UI GRC: Raw VQ-compressed PVR texture data')
    print()
    print('  .osb  - SOSB Sound Bank (SEGA sound format)')
    print('          Contains SOSP (Sound Programs) with ADPCM audio samples')
    print('          Used for voice clips and sound effects per character')
    print()
    print('  .mlt  - SMLT Multi-Sound Container')
    print('          Contains multiple SOSB banks in a single archive')
    print('          kofaw.mlt is the main sound container (~997 KB)')
    print()  
    print('  .p04  - AICA 4-bit ADPCM Audio Stream')
    print('          Background music tracks (BGM01-BGM11)')
    print('          Stage music (ST01-ST08)')
    print('          Raw 4-bit ADPCM without header')
    print()
    print('  .pvr  - PVRT Sega PVR Texture')
    print('          Standard Dreamcast/NAOMI texture format')
    print('          VQ compressed, twiddled pixel layout')
    print()
    print('  .pvp  - PVPL Sega PVR Palette')
    print('          Color lookup table for indexed PVR textures')
    print()
    print('  .pvm  - PVM Texture Container')
    print('          Raw pixel data (no standard PVM header)')
    print()
    print('  .drv  - SDRV Sound Driver')
    print('          Manatee sound driver binary for AICA DSP')
    print('          Copyright: "(C)SEGA ENTERPRISES 2000.07.11"')
    print()
    print('  .bin  - Binary Message Data')
    print('          String offset tables with Shift-JIS encoded text')
    print()
    print('  .txt  - Developer Map File')
    print('          Lists all ROM files with addresses and source paths')
    print()
    print('  .dat  - Temporary/Scratch Data (all zeros)')
    print()


if __name__ == '__main__':
    analyze_grc_characters()
    analyze_grc_backgrounds()
    analyze_grc_internal_sections()
    analyze_now_grc()
    analyze_grc_pb()
    analyze_character_pairs()
    analyze_osb()
    analyze_mlt()
    analyze_p04()
    analyze_pvr_pvp()
    analyze_pvm()
    analyze_drv()
    analyze_bin()
    analyze_txt()
    analyze_dat()
    print()
    summary()
