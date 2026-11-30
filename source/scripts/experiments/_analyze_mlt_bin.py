"""Deep analysis of MLT and BIN formats."""
import struct, os

work = 'work_kofnw/fs_extracted'

# MLT kofaw.mlt
with open(os.path.join(work, '0044_kofaw.mlt'), 'rb') as f:
    d = f.read()
sz = len(d)
print(f'kofaw.mlt: {sz} bytes')
hdr_hex = ' '.join('%02X' % b for b in d[:32])
print(f'Header: {hdr_hex}')
nbanks = struct.unpack_from('<I', d, 8)[0]
print(f'Banks: {nbanks}')
for i in range(nbanks):
    off = 0x20 + i * 32
    entry = d[off:off+32]
    magic = entry[:4].decode('ascii', errors='replace')
    bid = struct.unpack_from('<I', entry, 4)[0]
    boff_rom = struct.unpack_from('<I', entry, 8)[0]
    bsz = struct.unpack_from('<I', entry, 12)[0]
    print(f'  [{i}] {magic} id={bid} rom_off=0x{boff_rom:x} sz={bsz} ({bsz//1024}KB)')
    hexdump = ' '.join('%02X' % b for b in entry[16:32])
    print(f'      extra: {hexdump}')

bank_hdr_end = 0x20 + nbanks * 32
print(f'Bank headers end at: 0x{bank_hdr_end:x}')
print(f'File size: {sz} = 0x{sz:x}')
if bank_hdr_end < sz:
    remaining = d[bank_hdr_end:bank_hdr_end+64]
    rhex = ' '.join('%02X' % b for b in remaining[:min(64, len(remaining))])
    print(f'Data after headers: {rhex}')
    if remaining[:4] == b'SOSB':
        print('  -> SOSB embedded!')
        dsz = struct.unpack_from('<I', remaining, 8)[0]
        nprg = struct.unpack_from('<I', remaining, 12)[0]
        print(f'     data_size={dsz}, n_programs={nprg}')

print()

# BIN message files
for bf in ['0038_fmes.bin', '0051_mdmes.bin']:
    p = os.path.join(work, bf)
    sz = os.path.getsize(p)
    with open(p, 'rb') as f:
        d = f.read()
    first_off = struct.unpack_from('<H', d, 0)[0]
    n_strings = first_off // 2
    print(f'{bf}: sz={sz}, first_off=0x{first_off:x}, n_strings={n_strings}')
    offsets = [struct.unpack_from('<H', d, i * 2)[0] for i in range(n_strings)]
    print(f'  offsets: {[hex(o) for o in offsets[:10]]}')
    for i in range(min(5, n_strings)):
        start = offsets[i]
        end = offsets[i + 1] if i + 1 < n_strings else sz
        raw = d[start:end]
        term = raw.find(b'\xff\xff')
        if term >= 0:
            raw = raw[:term]
        try:
            text = raw.decode('shift_jis', errors='replace')
        except Exception:
            text = repr(raw)
        print(f'  [{i}] @0x{start:x}: {text[:80]}')
