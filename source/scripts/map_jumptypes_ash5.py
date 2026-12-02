#!/usr/bin/env python3
"""Ronda 20: Normal jump LP/LK limpio - la ronda 18 seguia contaminada
con el estado de arranque del salto (0.35s no alcanzaba). Se sube a
0.55s (justo antes del aterrizaje segun la secuencia 11(aire)->23(landing)
de la ronda 17, que duro ~1.3s reales en total) para asegurar estar
en pleno aire antes de apretar el boton.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "LK": "BTN_SOUTH"}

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


def normal_jump_atk(btn, pre_delay):
    pad("hat", "UP")
    time.sleep(pre_delay)
    mid = read_action()
    print(f"   (justo antes del boton, actionID={mid}, esperado 11=aire)", flush=True)
    pad("press", btn)
    time.sleep(0.4)
    pad("hat", "NEUTRAL")


def do_move(name, btn, pre_delay):
    wait_idle()
    normal_jump_atk(btn, pre_delay)
    time.sleep(0.15)
    a = read_action()
    print(f"{name:30s} actionID={a}", flush=True)
    go_neutral()
    return a


results = {}
results["NormalJump LP (0.55s)"] = do_move("NormalJump LP (0.55s)", BTN["LP"], 0.55)
results["NormalJump LK (0.55s)"] = do_move("NormalJump LK (0.55s)", BTN["LK"], 0.55)

print("\n--- resumen ronda 20 ---", flush=True)
for k, v in results.items():
    print(f"{k:30s} -> actionID {v}", flush=True)

client.interrupt()
refill_all(client)
client.cont()
client.close()
