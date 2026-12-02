#!/usr/bin/env python3
"""Ronda 4: direcciones solas sin boton (atras=walk back, abajo=crouch,
adelante=walk fwd) - lo que el usuario noto que faltaba. Timeout de
wait_idle mas largo (4s) para no repetir la contaminacion de la ronda 3.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

ASH_BASE = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH_BASE + 0xEC, 2))[0]
    client.cont()
    return a


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_idle(timeout=4.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a = read_action()
        if a == 0:
            return True
        time.sleep(0.15)
    return False


def do_move(name, fn, settle=0.5):
    ok = wait_idle()
    if not ok:
        print(f"  (WARN: no volvio a idle antes de {name})", flush=True)
    fn()
    time.sleep(settle)
    a = read_action()
    print(f"{name:30s} actionID={a}", flush=True)
    go_neutral()
    return a


results = {}

def hold_dir(direction, dur=0.6):
    pad("hat", direction)
    time.sleep(dur)

results["Walk back (solo B)"] = do_move("Walk back (solo B)", lambda: hold_dir("LEFT"))
results["Crouch (solo D)"] = do_move("Crouch (solo D)", lambda: hold_dir("DOWN"))
results["Walk fwd (solo F)"] = do_move("Walk fwd (solo F)", lambda: hold_dir("RIGHT"))

print("\n--- resumen ronda 4 ---", flush=True)
for k, v in results.items():
    print(f"{k:30s} -> actionID {v}", flush=True)

client.cont()
client.close()
