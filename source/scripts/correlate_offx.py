#!/usr/bin/env python3
import struct
import sys

sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/src")
from pal_uni_parser import UNIFile

ASH_UNI = "/home/tortita/Coding/kofxi_aw_modding/rom_samples/personajes/0004_0000.UNI"
CAPTURE = "/home/tortita/Coding/kofxi_aw_modding/rom_samples/offset_capture_ash_20260820.tsv"

data = open(ASH_UNI, "rb").read()
uni = UNIFile.parse(data)
sec10 = uni.sections[10]
print(f"Sec10: {len(uni.frame_offsets)} frame offsets parsed (filtered, NOT used below)")

# El parser filtra entradas invalidas de la tabla -> los indices no
# corresponden 1:1 al animFrameIndex que usa el motor (que indexa la tabla
# CRUDA sin filtrar). Releer la tabla cruda directamente.
first_off = struct.unpack_from("<I", sec10.data, 0)[0]
raw_table_count = first_off // 4
print(f"Sec10 raw table_count = {raw_table_count}")


def raw_frame_offset(animidx):
    if animidx >= raw_table_count:
        return None
    off = struct.unpack_from("<I", sec10.data, animidx * 4)[0]
    if off >= len(sec10.data):
        return None
    return off

rows = []
for line in open(CAPTURE):
    parts = line.strip().split("\t")
    if len(parts) != 5:
        continue
    ts, action, animidx, offx, offy = parts
    action = int(action.split("=")[1])
    animidx = int(animidx.split("=")[1])
    offx = int(offx.split("=")[1])
    offy = int(offy.split("=")[1])
    rows.append((action, animidx, offx, offy))

print(f"{len(rows)} capture rows")

# dedupe by (action, animidx)
# action 90/95/118 comparten header identico pese a offX distinto -> son
# hitstun/reaccion con componente dinamica de knockback superpuesta;
# excluir de la correlacion estatica.
EXCLUDE_ACTIONS = {90, 95, 118}
seen = {}
for action, animidx, offx, offy in rows:
    if action in EXCLUDE_ACTIONS:
        continue
    seen[(action, animidx)] = (offx, offy)

print(f"{len(seen)} unique (action, animIdx) pairs\n")

# for each, resolve the Sec10 32-byte header and print alongside offX/offY
headers = {}
for (action, animidx), (offx, offy) in sorted(seen.items()):
    frame_off = raw_frame_offset(animidx)
    if frame_off is None:
        print(f"action={action} animIdx={animidx}: OUT OF RANGE (raw table_count={raw_table_count})")
        continue
    header = sec10.data[frame_off:frame_off + 32]
    headers[(action, animidx)] = (header, offx, offy)
    print(f"action={action:3d} animIdx={animidx:4d} off={frame_off:#06x}  offX={offx:4d} offY={offy:4d}  header={header.hex()}")

# Now scan every byte position 0..31 as s8, and every u16-aligned position as s16,
# compute correlation with offX across all samples.
print("\n--- Buscando byte/word que correlacione con offX ---")
import statistics

xs = [v[1] for v in headers.values()]
n = len(xs)


def corr(a, b):
    if len(a) < 2 or len(set(a)) < 2:
        return 0.0
    ma, mb = statistics.mean(a), statistics.mean(b)
    num = sum((x - ma) * (y - mb) for x, y in zip(a, b))
    da = (sum((x - ma) ** 2 for x in a)) ** 0.5
    db = (sum((y - mb) ** 2 for y in b)) ** 0.5
    if da == 0 or db == 0:
        return 0.0
    return num / (da * db)


best = []
for pos in range(32):
    s8vals = [struct.unpack_from("<b", h, pos)[0] for h, _, _ in headers.values()]
    u8vals = [struct.unpack_from("<B", h, pos)[0] for h, _, _ in headers.values()]
    c8 = corr(s8vals, xs)
    best.append((abs(c8), f"s8@+{pos:02d}", c8))
    if pos < 31:
        s16vals = [struct.unpack_from("<h", h, pos)[0] for h, _, _ in headers.values()]
        c16 = corr(s16vals, xs)
        best.append((abs(c16), f"s16@+{pos:02d}", c16))

best.sort(reverse=True)
print("Top 10 correlaciones con offX:")
for absval, name, val in best[:10]:
    print(f"  {name}: r={val:+.3f}")
