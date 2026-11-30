#!/usr/bin/env python3
"""Ronda 9: supers (Thermidor QCFx2+P, Pluviose QCFx2+K), con la barra de
super llena a mano (fill_meter.py). Motion QCF = DOWN, DOWNRIGHT, RIGHT.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

ASH_BASE = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "HP": "BTN_WEST", "LK": "BTN_SOUTH", "HK": "BTN_EAST"}

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH_BASE + 0xEC, 2))[0]
    client.cont()
    return a


def read_super():
    client.interrupt()
    v = client.read_mem(0x8C27CBDC, 1)[0]
    client.cont()
    return v


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_idle(timeout=5.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if read_action() == 0:
            return True
        time.sleep(0.15)
    return False


def qcf_step(step_delay=0.12):
    pad("hat", "DOWN")
    time.sleep(step_delay)
    pad("hat", "DOWNRIGHT")
    time.sleep(step_delay)
    pad("hat", "RIGHT")
    time.sleep(step_delay)


def do_move(name, fn):
    ok = wait_idle()
    if not ok:
        print(f"  (WARN: {name} arranco sin confirmar idle=0)", flush=True)
    print(f"  super antes de {name}: {read_super()}", flush=True)
    fn()
    time.sleep(0.2)
    a = read_action()
    print(f"{name:35s} actionID={a}  super_despues={read_super()}", flush=True)
    go_neutral()
    return a


results = {}

def thermidor():
    qcf_step()
    qcf_step()
    pad("press", BTN["LP"])

results["Thermidor (QCFx2+LP)"] = do_move("Thermidor (QCFx2+LP)", thermidor)

def pluviose():
    qcf_step()
    qcf_step()
    pad("press", BTN["LK"])

results["Pluviose (QCFx2+LK)"] = do_move("Pluviose (QCFx2+LK)", pluviose)

print("\n--- resumen ronda 9 ---", flush=True)
for k, v in results.items():
    print(f"{k:35s} -> actionID {v}", flush=True)

client.cont()
client.close()
