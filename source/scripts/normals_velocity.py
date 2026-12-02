import sys, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/src")
from pal_uni_parser import UNIFile, parse_animation_table

ASH_UNI = "/home/tortita/Coding/kofxi_aw_modding/rom_samples/personajes/0004_0000.UNI"
data = open(ASH_UNI, "rb").read()
uni = UNIFile.parse(data)
sec5 = uni.sections[5].data
sec4 = uni.sections[4].data
anims = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}

ARG_BYTES = {0x01: 2, 0x15: 0, 0x10: 0, 0x29: 0, 0x28: 0, 0x5C: 0, 0x1A: 4, 0x1C: 6, 0x2C: 4}

def sec5_entry(action_id):
    base = 0x16 + action_id*4
    return struct.unpack_from("<H", sec5, base)[0]

def sec4_script_offset(entry_idx):
    count = struct.unpack_from("<H", sec4, 0)[0]
    rel = struct.unpack_from("<H", sec4, 2 + entry_idx*2)[0]
    return 2 + count*2 + rel

def first_anim_id(action_id):
    entry = sec5_entry(action_id)
    pos = sec4_script_offset(entry)
    for _ in range(30):
        opword = struct.unpack_from("<H", sec4, pos)[0]
        if (opword >> 8) != 0xA0:
            return None
        opcode = opword & 0xFF
        nargs = ARG_BYTES.get(opcode)
        if nargs is None:
            return None
        if opcode == 0x01:
            return struct.unpack_from("<H", sec4, pos+2)[0]
        pos += 2 + nargs
        if opcode == 0x5C:
            return None

NAMED = {
    0: "Idle", 1: "Walk fwd", 2: "Walk back", 5: "Crouch",
    89: "Standing LP", 92: "Standing LK", 95: "Standing HP", 98: "Standing HK",
    90: "Crouching LP", 93: "Crouching LK", 96: "Crouching HP", 99: "Crouching HK",
    91: "Standing close LK",
    100: "NormalJump LP", 103: "NormalJump LK", 106: "NormalJump HP", 109: "NormalJump HK",
    136: "HighJump LP", 139: "HighJump LK", 142: "HighJump HP", 145: "HighJump HK",
    160: "Standing E",
    184: "Messidor", 186: "Floreal", 187: "Prairial",
    188: "Ventose LP", 189: "Ventose HP", 190: "Nivose LK", 191: "Nivose HK",
    176: "Brumaire HP", 177: "Brumaire HK",
}

for act, name in NAMED.items():
    aid = first_anim_id(act)
    a = anims.get(aid)
    if a is None:
        print(f"act={act:3d} {name:20s} animID={aid}  NO ENCONTRADO")
        continue
    vel_records = []
    for r in a.records:
        if r.xflags & 0x0020:
            extra = r.extra
            off = 4 if (r.xflags & 0x8000) else 0
            if len(extra) >= off + 2:
                vel = struct.unpack_from("<h", extra, off)[0]
                vel_records.append((r.frame_id, vel, r.duration))
    tag = "CON VELOCIDAD" if vel_records else "sin velocidad (estatico)"
    print(f"act={act:3d} {name:22s} animID={aid:4d} frames={len(a.records):3d}  {tag}  {vel_records}")

print("\n--- estados de salto puros (no el ataque, el salto en si) ---")
JUMP_NAMED = {8: "Hop startup", 14: "Hop air", 23: "Hop/Normal/HighJump landing",
              11: "Normal jump air", 9: "Fast hop startup", 18: "Fast hop air", 24: "Fast hop landing",
              20: "High jump air"}
for act, name in JUMP_NAMED.items():
    aid = first_anim_id(act)
    a = anims.get(aid)
    if a is None:
        print(f"act={act:3d} {name:25s} animID={aid}  NO ENCONTRADO")
        continue
    vel_records = []
    for r in a.records:
        if r.xflags & 0x0020:
            extra = r.extra
            off = 4 if (r.xflags & 0x8000) else 0
            if len(extra) >= off + 2:
                vel = struct.unpack_from("<h", extra, off)[0]
                vel_records.append((r.frame_id, vel, r.duration))
    tag = "CON VELOCIDAD" if vel_records else "sin velocidad (estatico)"
    print(f"act={act:3d} {name:25s} animID={aid:4d} frames={len(a.records):3d}  {tag}  {vel_records}")
