"""Quick analysis of PVR/PVP/OSB/SOSP headers for converter development."""
import struct, os

work = 'work_kofnw/fs_extracted'

print('=== PVR FILES ===')
for f in ['0008_aw_logo1.pvr', '0010_aw_logo2.pvr', '0011_aw_logo3.pvr']:
    p = os.path.join(work, f)
    sz = os.path.getsize(p)
    with open(p, 'rb') as fh:
        d = fh.read(16)
    pf = d[8]
    df = d[9]
    w = struct.unpack_from('<H', d, 12)[0]
    h = struct.unpack_from('<H', d, 14)[0]
    dlen = struct.unpack_from('<I', d, 4)[0]
    print(f'{f}: sz={sz}, dlen={dlen}, pix_fmt=0x{pf:02x}, data_fmt=0x{df:02x}, {w}x{h}')

print('\n=== PVP FILES ===')
for f in ['0007_aw_logo1.pvp', '0009_aw_logo2.pvp']:
    p = os.path.join(work, f)
    sz = os.path.getsize(p)
    with open(p, 'rb') as fh:
        d = fh.read(1040)
    dlen = struct.unpack_from('<I', d, 4)[0]
    pf = struct.unpack_from('<H', d, 8)[0]
    unk = struct.unpack_from('<H', d, 10)[0]
    ncolors_field = struct.unpack_from('<H', d, 12)[0]
    unk2 = struct.unpack_from('<H', d, 14)[0]
    print(f'{f}: sz={sz}, dlen={dlen}, pix_fmt=0x{pf:04x}, unk=0x{unk:04x}, ncolors_field={ncolors_field}, unk2=0x{unk2:04x}')
    # The palette data starts at offset 16, each entry 4 bytes RGBA
    actual_colors = (sz - 16) // 4
    print(f'  Actual colors from size: {actual_colors}')
    for i in range(min(5, actual_colors)):
        r, g, b, a = d[16+i*4], d[16+i*4+1], d[16+i*4+2], d[16+i*4+3]
        print(f'  color[{i}]: R={r} G={g} B={b} A={a}')
    print(f'  color[255]: R={d[-4]} G={d[-3]} B={d[-2]} A={d[-1]}')

print('\n=== OSB DEEP ANALYSIS ===')
f = '0063_P00.osb'
p = os.path.join(work, f)
sz = os.path.getsize(p)
with open(p, 'rb') as fh:
    d = fh.read(2048)

ver = struct.unpack_from('<I', d, 4)[0]
dsz = struct.unpack_from('<I', d, 8)[0]
nprg = struct.unpack_from('<I', d, 12)[0]
print(f'{f}: ver={ver}, data_sz={dsz} (0x{dsz:x}), n_programs={nprg}')

# Read all program offsets
prog_offsets = []
for i in range(min(nprg, 5)):
    off = struct.unpack_from('<I', d, 16 + i * 4)[0]
    prog_offsets.append(off)
print(f'First 5 program offsets: {[hex(o) for o in prog_offsets]}')

# Analyze first SOSP program in detail
for idx, off in enumerate(prog_offsets[:2]):
    prog = d[off:off + 80]
    pmag = prog[:4]
    print(f'\n  Program {idx} @ offset 0x{off:x}:')
    for row in range(0, min(80, len(prog)), 16):
        chunk = prog[row:row+16]
        hexs = ' '.join(f'{b:02X}' for b in chunk)
        ascs = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
        print(f'    {off+row:04X}: {hexs:<48s} {ascs}')

# Find ENDP marker positions
print('\n  Scanning for ENDP markers in first 2KB...')
pos = 0
while pos < len(d) - 4:
    if d[pos:pos+4] == b'ENDP':
        print(f'    ENDP @ 0x{pos:x}')
    pos += 1

# Now check a small OSB
print('\n=== SMALL OSB (kof2002.osb) ===')
f2 = '0043_kof2002.osb'
p2 = os.path.join(work, f2)
sz2 = os.path.getsize(p2)
with open(p2, 'rb') as fh:
    d2 = fh.read(sz2)
nprg2 = struct.unpack_from('<I', d2, 12)[0]
print(f'{f2}: sz={sz2}, n_programs={nprg2}')
# Dump entire first program
off2 = struct.unpack_from('<I', d2, 16)[0]
prog2 = d2[off2:]
print(f'  Program 0 @ 0x{off2:x} ({len(prog2)} bytes):')
for row in range(0, min(96, len(prog2)), 16):
    chunk = prog2[row:row+16]
    hexs = ' '.join(f'{b:02X}' for b in chunk)
    ascs = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f'    {off2+row:04X}: {hexs:<48s} {ascs}')

# Check where ENDP is
endp_pos = d2.find(b'ENDP', off2)
if endp_pos >= 0:
    print(f'  ENDP @ 0x{endp_pos:x}')
    header_size = endp_pos - off2
    audio_data = d2[endp_pos + 4:]
    print(f'  Header region: {header_size} bytes (0x{off2:x} to 0x{endp_pos:x})')
    print(f'  Audio data after ENDP: {len(audio_data)} bytes')
    # Check audio data pattern
    if len(audio_data) > 32:
        hexs = ' '.join(f'{b:02X}' for b in audio_data[:32])
        print(f'  Audio first 32 bytes: {hexs}')

print('\n=== PVM FILES ===')
for f in ['0052_mn19.pvm', '0061_ONLINE.pvm']:
    p = os.path.join(work, f)
    sz = os.path.getsize(p)
    with open(p, 'rb') as fh:
        d = fh.read(32)
    # Check if data looks like 16-bit RGB555 pixels
    pixels = struct.unpack_from(f'<{min(16, sz//2)}H', d, 0)
    print(f'{f}: sz={sz}, first 8 pixels as RGB555: {[hex(p) for p in pixels[:8]]}')
    # Check size: what dimensions could this be?
    n_pixels = sz // 2
    import math
    sq = int(math.sqrt(n_pixels))
    # Common sizes
    for w, h in [(128, 128), (256, 128), (256, 256), (512, 256), (64, 64), (32, 32), (64, 48), (128, 64)]:
        if w * h == n_pixels:
            print(f'  -> Could be {w}x{h} ({w*h} pixels)')
    print(f'  Total pixels (16-bit): {n_pixels}, sqrt={sq}')
