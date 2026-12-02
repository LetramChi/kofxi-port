#!/usr/bin/env python3
"""Barrida (crouching HK) para tumbar a Oswald, luego salto adelante
intentando un crossup, con tracking continuo de X/Y/facing/actionID de
ambos personajes. Ver docs/plans/plan_debugging_runtime.md SS8.15.
"""
import sys, struct, time, subprocess
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

ASH = 0x8c196d3c
OSW = 0x8c19978c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "HP": "BTN_WEST", "LK": "BTN_SOUTH", "HK": "BTN_EAST"}

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_state():
    client.interrupt()
    a_action = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    o_action = struct.unpack_from("<H", client.read_mem(OSW + 0xEC, 2))[0]
    a_x, a_y = struct.unpack_from("<HH", client.read_mem(ASH, 4))
    o_x, o_y = struct.unpack_from("<HH", client.read_mem(OSW, 4))
    a_f = client.read_mem(ASH + 0x8C, 1)[0]
    o_f = client.read_mem(OSW + 0x8C, 1)[0]
    client.cont()
    return dict(t=time.time(), a_action=a_action, o_action=o_action,
                a_x=a_x, a_y=a_y, o_x=o_x, o_y=o_y, a_f=a_f, o_f=o_f)


def log(tag, s):
    print(f"{tag:10s} t={s['t']:.2f} Ash(act={s['a_action']:3d} x={s['a_x']:4d} y={s['a_y']:4d} f={s['a_f']:#04x})"
          f"  Osw(act={s['o_action']:3d} x={s['o_x']:4d} y={s['o_y']:4d} f={s['o_f']:#04x})", flush=True)

print("estado inicial:", flush=True)
log("initial", read_state())

# barrida
pad("hat", "DOWN")
time.sleep(0.15)
pad("down", BTN["HK"])
time.sleep(0.8)
pad("up", BTN["HK"])
log("post-sweep", read_state())

# esperar impacto/knockdown
for i in range(15):
    time.sleep(0.2)
    s = read_state()
    log(f"wait{i}", s)
    if s["o_action"] not in (0,):
        pass

pad("hat", "NEUTRAL")
time.sleep(0.3)

# salto adelante (crossup attempt)
print("--- intentando salto adelante (crossup) ---", flush=True)
pad("hat", "UPRIGHT")
for i in range(30):
    time.sleep(0.1)
    log(f"jump{i:02d}", read_state())
pad("hat", "NEUTRAL")

print("--- final ---", flush=True)
log("final", read_state())

client.cont()
client.close()
