import sys, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/src")
from pal_uni_parser import UNIFile, parse_animation_table

FILES = {
    "Ash": "/home/tortita/Coding/kofxi_aw_modding/rom_samples/personajes/0004_0000.UNI",
    "Oswald": "/home/tortita/Coding/kofxi_aw_modding/rom_samples/personajes/0006_0001.UNI",
}

for name, path in FILES.items():
    data = open(path, "rb").read()
    uni = UNIFile.parse(data)
    anims = parse_animation_table(uni.sections[10].data)
    print(f"=== {name}: {len(anims)} animaciones parseadas ===")
    count_with_vel = 0
    for a in anims:
        vel_records = []
        for r in a.records:
            if r.xflags & 0x0020:
                # extra block: velocidad s16 al principio de r.extra (tras el offset del bloque 0x8000 si aplica)
                extra = r.extra
                off = 4 if (r.xflags & 0x8000) else 0
                if len(extra) >= off + 2:
                    vel = struct.unpack_from("<h", extra, off)[0]
                    vel_records.append((r.frame_id, vel, r.duration))
        if vel_records:
            count_with_vel += 1
            print(f"  animID={a.anim_id:4d} ({len(a.records)} frames): velocidades={vel_records}")
    print(f"  --> {count_with_vel} animaciones con datos de velocidad de {len(anims)} totales\n")
