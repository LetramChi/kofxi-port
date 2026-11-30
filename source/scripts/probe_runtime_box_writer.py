#!/usr/bin/env python3
"""Locate the instruction that writes Gato's runtime attack box.

The probe watches player+0x314 (slot 0 boxID at +0x318), drives one normal,
and reports the stop PC plus the relevant player pointers when boxID 0x21 is
observed.  It intentionally leaves Flycast stopped after the first match.
"""
import struct
import sys
import threading
import time
import argparse

sys.path.insert(0, str(__import__("pathlib").Path(__file__).resolve().parent))
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from pad_seq import PadSeq


BASES = (0x8C196D3C, 0x8C19978C)
SLOT0 = 0x314


def player_state(c, base):
    d = c.read_mem(base, 0x400)
    boxes = []
    for slot in range(7):
        off = SLOT0 + slot * 10
        boxes.append({
            "slot": slot, "raw": d[off:off + 10].hex(),
            "boxid": d[off + 4],
            "x": struct.unpack_from("<h", d, off)[0],
            "y": struct.unpack_from("<h", d, off + 2)[0],
            "half_h": d[off + 6], "half_w": d[off + 7],
        })
    return {
        "action": struct.unpack_from("<H", d, 0xEC)[0],
        "fid": struct.unpack_from("<H", d, 0x2A4)[0] & 0xFFF,
        "animptr": struct.unpack_from("<I", d, 0x200)[0],
        "p208": struct.unpack_from("<I", d, 0x208)[0],
        "p250": struct.unpack_from("<I", d, 0x250)[0],
        "p3f8": struct.unpack_from("<I", d, 0x3F8)[0],
        "box": d[SLOT0:SLOT0 + 10].hex(),
        "boxid": d[SLOT0 + 4],
        "mask": d[0x39E],
        "boxes": boxes,
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pad", choices=("P1", "P2"), default="P1",
                    help="pad lógico que controla al jugador observado")
    ap.add_argument("--button", choices=("BTN_WEST", "BTN_NORTH", "BTN_SOUTH", "BTN_EAST"),
                    default="BTN_WEST", help="botón a pulsar; C=BTN_WEST, D=BTN_NORTH")
    ap.add_argument("--seconds", type=float, default=3.0)
    ap.add_argument("--p1-x", type=int, default=820)
    ap.add_argument("--p2-x", type=int, default=835,
                    help="posiciones para forzar pointblank (se escriben antes del input)")
    args = ap.parse_args()
    c = GdbClient()
    c.interrupt()
    # posX is the low word of coordPair at player+0x000.  Do not write the
    # old global addresses here: those are unrelated state and leave the
    # fighters at their original separation.
    for base, value in ((BASES[0], args.p1_x), (BASES[1], args.p2_x)):
        c.write_mem(base, struct.pack("<H", value & 0xFFFF))
    watch = BASES[0] + SLOT0 + 4  # boxID byte, not the whole slot
    c.insert_write_watch(watch, 1)

    def drive():
        time.sleep(0.15)
        p = PadSeq(args.pad)
        p.send(f"{args.button}:1")
        time.sleep(0.08)
        p.send(f"{args.button}:0")
        p.close()

    threading.Thread(target=drive, daemon=True).start()
    c.cont()
    try:
        reply = c.wait_stop(timeout=args.seconds)
        regs = c.read_regs()
        # El watchpoint detiene en la instrucción ``mov.b r0,@(4,r2)``;
        # ejecutar sólo esa instrucción permite observar el byte ya escrito
        # sin dejar que la acción avance varios frames.
        c.remove_write_watch(watch, 1)
        watch = None
        step_reply = c.step()
        states = [player_state(c, b) for b in BASES]
        print("stop reply", reply, "pc", hex(regs[16]),
              "step", step_reply, "r0-r7", [hex(x) for x in regs[:8]],
              "states", states, flush=True)
    finally:
        if watch is not None:
            c.remove_write_watch(watch, 1)
        c.close()


if __name__ == "__main__":
    main()
