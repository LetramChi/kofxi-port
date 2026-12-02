#!/usr/bin/env python3
"""Ronda 18: jumping normals durante High Jump (LP/LK/HP/HK) y Jumping LK
limpio durante Normal jump (para completar el set de la ronda 5, que
quedo contaminado con Nivose).
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "HP": "BTN_WEST", "LK": "BTN_SOUTH", "HK": "BTN_EAST"}

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_idle(timeout=6.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if read_action() == 0:
            return True
        time.sleep(0.15)
    return False


def high_jump_atk(btn):
    pad("hat", "DOWNLEFT")
    time.sleep(0.08)
    pad("hat", "DOWNRIGHT")
    time.sleep(0.08)
    pad("hat", "UP")
    time.sleep(0.3)
    pad("press", btn)
    time.sleep(0.5)
    pad("hat", "NEUTRAL")


def normal_jump_atk(btn):
    pad("hat", "UP")
    time.sleep(0.35)
    pad("press", btn)
    time.sleep(0.5)
    pad("hat", "NEUTRAL")


def do_move(name, fn):
    wait_idle()
    fn()
    time.sleep(0.15)
    a = read_action()
    print(f"{name:30s} actionID={a}", flush=True)
    go_neutral()
    return a


results = {}
results["HighJump LP"] = do_move("HighJump LP", lambda: high_jump_atk(BTN["LP"]))
results["HighJump LK"] = do_move("HighJump LK", lambda: high_jump_atk(BTN["LK"]))
results["HighJump HP"] = do_move("HighJump HP", lambda: high_jump_atk(BTN["HP"]))
results["HighJump HK"] = do_move("HighJump HK", lambda: high_jump_atk(BTN["HK"]))
results["NormalJump LK (retry)"] = do_move("NormalJump LK (retry)", lambda: normal_jump_atk(BTN["LK"]))

print("\n--- resumen ronda 18 ---", flush=True)
for k, v in results.items():
    print(f"{k:30s} -> actionID {v}", flush=True)

client.interrupt()
refill_all(client)
client.cont()
client.close()
