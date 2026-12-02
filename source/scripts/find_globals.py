#!/usr/bin/env python3
"""
find_globals.py — Localiza los punteros GLOBALES de runtime de KOF XI (Atomiswave)
que faltaban para seguir el player struct vivo y dibujar hitboxes/posiciones reales.

Resuelve el BLOQUEANTE de flycast-dojo-training/PLAN.md (§2, §5):
  * playerTablePtr  (tabla global de 12 punteros SH-4 a structs de entidad)
  * cameraPtr       (struct de cámara, world->screen)
  * la cadena de indirección y la regla para identificar a los 2 luchadores activos.

Funciona OFFLINE sobre:
  (a) un framecap (frame_base.bin + deltas.bin) — reconstruye el frame pedido, o
  (b) un volcado plano de 16 MB (p.ej. kofxi_ram.bin de kofxi_ramdump.lua).

HALLAZGOS CONFIRMADOS (framecap_20260408_201428, equipo Ash/Oswald/Shen vs Jenet/Gato/Tizoc):
  * playerTablePtr  = 0x217FD0   (12 entradas u32 SH-4; [0..5] entidades de combate,
                                  [6..11] suelen ser proyectiles/efectos o copias nulas)
  * camera          = 0x27CAA8   (X @ +0 s16, Y @ +2 s16) — verificado vs cam del log
  * offsets internos del player struct (idénticos a PS2):
        +0x000 posX (s16, world)      +0x002 posY (s16, world; suelo = 672 = 0x2A0)
        +0x08C facing (0=izq, 2=der; las entidades NO-luchador traen 0x3C/0x3E)
        +0x0EC actionID (u16)         +0x200 animDataPtr (u32 SH-4; !=0 => slot vivo)
        +0x204 actionCategory (u16)   +0x2A4 animFrameIndex (u16)
        +0x314 hitboxes[7]x10B        +0x39E hitboxesActive (bitmask, p.ej. 0x3F0C)
  * Regla para los 2 luchadores en pantalla (sin necesitar team.point):
        recorrer la tabla y quedarse con las entradas cuyo animDataPtr (+0x200)
        sea un puntero SH-4 valido (>>24 == 0x8C) y facing ∈ {0,2}.
        Los indices activos CAMBIAN con tag/KO -> escanear la tabla cada frame,
        nunca hardcodear el indice.

Verificacion vs ground truth (rom_samples/kof_xi_hitboxes_*.ndjson):
  frame 1000 (cam=896,224): idx2 X=1444 face=R, idx3 X=1504 face=L  ==  ndjson
  (Ash world_x≈1437 facing der; P2 world_x=1504 facing izq).
"""
import argparse
import struct
import sys
from pathlib import Path

PAGE = 4096
PLAYER_TABLE = 0x217FD0      # global: 12 punteros SH-4
CAMERA       = 0x27CAA8      # camera.X @ +0, camera.Y @ +2 (s16)
TABLE_LEN    = 12

# offsets internos del player struct
O_POSX, O_POSY = 0x000, 0x002
O_FACING       = 0x08C
O_ACTION       = 0x0EC
O_ANIMPTR      = 0x200
O_CATEGORY     = 0x204
O_ANIMFRAME    = 0x2A4
O_HITBOXES     = 0x314
O_HBACTIVE     = 0x39E

DEFAULT_CAP = Path(
    r"C:\Users\Tortita\Documents\GitHub\kof-combo-hitboxes"
    r"\aw_data\sessions\framecap_20260408_201428"
)


def load_framecap(cap: Path, target_frame: int) -> bytearray:
    """Reconstruye el estado de la RAM en `target_frame` (frame_base + deltas)."""
    ram = bytearray((cap / "frame_base.bin").read_bytes())
    with open(cap / "deltas.bin", "rb") as f:
        f.read(20)  # cabecera FCAP
        while True:
            fh = f.read(6)
            if len(fh) < 6:
                break
            frame_no, n = struct.unpack("<IH", fh)
            for _ in range(n):
                pidx = struct.unpack("<H", f.read(2))[0]
                ram[pidx * PAGE:(pidx + 1) * PAGE] = f.read(PAGE)
            if frame_no >= target_frame:
                break
    return ram


def load_flat(path: Path) -> bytearray:
    """Carga un volcado plano de 16 MB (kofxi_ram.bin)."""
    return bytearray(path.read_bytes())


class RAM:
    def __init__(self, buf): self.b = buf
    def u8(self, o):  return self.b[o]
    def u16(self, o): return struct.unpack_from("<H", self.b, o)[0]
    def s16(self, o): return struct.unpack_from("<h", self.b, o)[0]
    def u32(self, o): return struct.unpack_from("<I", self.b, o)[0]

    @staticmethod
    def deref(v):
        """SH-4 (0x8C/0x0C/0xAC xxxxxx) -> offset crudo de RAM, o None."""
        if (v >> 24) in (0x0C, 0x8C, 0xAC):
            return (v & 0x1FFFFFFF) - 0x0C000000
        return None


def analyze(ram: RAM):
    cam = (ram.s16(CAMERA), ram.s16(CAMERA + 2))
    entities, fighters = [], []
    for i in range(TABLE_LEN):
        b = ram.deref(ram.u32(PLAYER_TABLE + i * 4))
        if b is None or not (0 <= b < len(ram.b) - 0x600):
            entities.append((i, None))
            continue
        rec = dict(
            idx=i, base=b,
            pos=(ram.s16(b + O_POSX), ram.s16(b + O_POSY)),
            facing=ram.u16(b + O_FACING),
            action=ram.u16(b + O_ACTION),
            animframe=ram.u16(b + O_ANIMFRAME),
            category=ram.u16(b + O_CATEGORY),
            hbactive=ram.u16(b + O_HBACTIVE),
            animptr=ram.u32(b + O_ANIMPTR),
        )
        entities.append((i, rec))
        live = (rec["animptr"] >> 24) == 0x8C
        if live and rec["facing"] in (0, 2):
            fighters.append(rec)
    return cam, entities, fighters


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cap", type=Path, default=DEFAULT_CAP,
                    help="carpeta del framecap (frame_base.bin + deltas.bin)")
    ap.add_argument("--frame", type=int, default=1000,
                    help="frame a reconstruir del framecap (default 1000, combate activo)")
    ap.add_argument("--flat", type=Path, default=None,
                    help="en vez del framecap, un volcado plano de 16 MB (kofxi_ram.bin)")
    args = ap.parse_args()

    if args.flat:
        ram = RAM(load_flat(args.flat))
        src = f"{args.flat.name} (volcado plano)"
    else:
        ram = RAM(load_framecap(args.cap, args.frame))
        src = f"{args.cap.name} @ frame {args.frame}"

    cam, entities, fighters = analyze(ram)
    print(f"Fuente: {src}")
    print(f"playerTablePtr = 0x{PLAYER_TABLE:06X}   camera = 0x{CAMERA:06X}  -> cam={cam}\n")
    print("Tabla de entidades (12 entradas):")
    for i, rec in entities:
        if rec is None:
            print(f"  [{i:2d}] (null / no-puntero)")
            continue
        face = {0: "L", 2: "R"}.get(rec["facing"], f"0x{rec['facing']:X}")
        live = "LIVE" if (rec["animptr"] >> 24) == 0x8C else "    "
        print(f"  [{i:2d}] {live} base=0x{rec['base']:06X} pos={rec['pos']} "
              f"face={face} act={rec['action']} animFr={rec['animframe']} "
              f"cat={rec['category']} hbAct=0x{rec['hbactive']:X}")
    print(f"\n=> {len(fighters)} luchador(es) activo(s) (animPtr valido & facing in 0/2):")
    for r in fighters:
        print(f"   idx{r['idx']} base=0x{r['base']:06X} "
              f"X={r['pos'][0]} face={'R' if r['facing']==2 else 'L'} act={r['action']}")
    if not fighters:
        print("   (ninguno: frame de transicion/round-end; proba otro --frame)")


if __name__ == "__main__":
    main()
