#!/usr/bin/env python3
"""Ronda 5: Floreal (variantes de timing), Ventose (con wait_idle real
respetado esta vez), Standing E via RB/BTN_TR (Blow Off confirmado SS8.7),
y jumping normals de regalo.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

ASH_BASE = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "HP": "BTN_WEST", "LK": "BTN_SOUTH", "HK": "BTN_EAST", "E": "BTN_TR"}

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


def wait_idle(timeout=5.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a = read_action()
        if a == 0:
            return True
        time.sleep(0.15)
    return False


def do_move(name, fn):
    ok = wait_idle()
    if not ok:
        print(f"  (WARN: {name} arranco sin confirmar idle=0)", flush=True)
    fn()
    time.sleep(0.15)
    a = read_action()
    print(f"{name:35s} actionID={a}", flush=True)
    go_neutral()
    return a


results = {}

def floreal_v3():
    pad("hat", "LEFT")
    time.sleep(0.6)
    mid = read_action()
    print(f"   (mid-hold actionID={mid}, esperado 2=walk back)", flush=True)
    pad("down", BTN["HP"])
    time.sleep(0.08)
    pad("up", BTN["HP"])

results["Floreal v3 (confirma walk-back antes)"] = do_move("Floreal v3 (confirma walk-back antes)", floreal_v3)

def ventose_v2():
    pad("hat", "LEFT")
    time.sleep(2.5)
    pad("hat", "RIGHT")
    time.sleep(0.03)
    pad("press", BTN["LP"])

results["Ventose LP v2 (2.5s charge)"] = do_move("Ventose LP v2 (2.5s charge)", ventose_v2)

results["Standing E (RB/BTN_TR)"] = do_move("Standing E (RB/BTN_TR)", lambda: pad("press", BTN["E"]))

def jump_atk(btn):
    pad("hat", "UP")
    time.sleep(0.35)
    pad("press", btn)
    time.sleep(0.6)

results["Jumping LP"] = do_move("Jumping LP", lambda: jump_atk(BTN["LP"]))
results["Jumping LK"] = do_move("Jumping LK", lambda: jump_atk(BTN["LK"]))
results["Jumping HP"] = do_move("Jumping HP", lambda: jump_atk(BTN["HP"]))
results["Jumping HK"] = do_move("Jumping HK", lambda: jump_atk(BTN["HK"]))

print("\n--- resumen ronda 5 ---", flush=True)
for k, v in results.items():
    print(f"{k:40s} -> actionID {v}", flush=True)

client.cont()
client.close()
