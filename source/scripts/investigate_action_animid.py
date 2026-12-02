import sys, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/src")
from pal_uni_parser import UNIFile, parse_animation_table

ASH_UNI = "/home/tortita/Coding/kofxi_aw_modding/rom_samples/personajes/0004_0000.UNI"
data = open(ASH_UNI, "rb").read()
uni = UNIFile.parse(data)
sec5 = uni.sections[5].data
sec4 = uni.sections[4].data
sec10 = uni.sections[10].data

def sec5_entry(action_id):
    base = 0x16 + action_id*4
    entry = struct.unpack_from("<H", sec5, base)[0]
    typ = sec5[base+2]
    slot = sec5[base+3]
    return entry, typ, slot

def sec4_script_offset(entry_idx):
    count = struct.unpack_from("<H", sec4, 0)[0]
    off_table_base = 2
    rel = struct.unpack_from("<H", sec4, off_table_base + entry_idx*2)[0]
    base = 2 + count*2
    return base + rel

def find_anim_ids_in_script(entry_idx):
    off = sec4_script_offset(entry_idx)
    anim_ids = []
    pos = off
    # scan forward until 5C A0 (end) or sane limit
    for _ in range(200):
        if pos+2 > len(sec4): break
        opword = struct.unpack_from("<H", sec4, pos)[0]
        if (opword >> 8) != 0xA0:
            pos += 2
            continue
        opcode = opword & 0xFF
        if opcode == 0x01:  # play animID
            animid = struct.unpack_from("<H", sec4, pos+2)[0]
            anim_ids.append(animid)
            pos += 4
        elif opcode == 0x5C:  # end
            break
        else:
            pos += 2
    return anim_ids, off

for action in (98, 160):
    entry, typ, slot = sec5_entry(action)
    anim_ids, scr_off = find_anim_ids_in_script(entry)
    print(f"action={action} sec5_entry={entry} type={typ} slot={slot} script_off={hex(scr_off)} animIDs_found={anim_ids}")

anims = parse_animation_table(sec10)
anim_by_id = {a.anim_id: a for a in anims}
for action in (98, 160):
    entry, typ, slot = sec5_entry(action)
    anim_ids, scr_off = find_anim_ids_in_script(entry)
    for aid in anim_ids:
        a = anim_by_id.get(aid)
        if a is None:
            print(f"  action={action} animID={aid}: NOT in parsed table (missing/aliased)")
            continue
        print(f"  action={action} animID={aid}: {len(a.records)} records, frame_ids={[r.frame_id for r in a.records]}")
        for r in a.records:
            print(f"     frame_id={r.frame_id:4d} tile_ref-1024={r.tile_ref-1024:6d} dur={r.duration} flags={hex(r.flags)}")
