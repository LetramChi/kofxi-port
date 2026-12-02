#!/usr/bin/env python3
"""Ronda 3: reintento de Ventose con carga larga (4s reales, por si el
intérprete corre mucho mas lento que tiempo real) y Floreal con el boton
apretado en el momento del cambio de direccion en vez de despues.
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


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_idle(timeout=2.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a = read_action()
        if a == 0:
            return True
        time.sleep(0.15)
    return False


def do_move(name, fn):
    go_neutral()
    wait_idle()
    fn()
    time.sleep(0.15)
    a = read_action()
    print(f"{name:30s} actionID={a}", flush=True)
    go_neutral()
    return a


results = {}

def ventose_lp_long():
    pad("hat", "LEFT")
    time.sleep(4.0)
    pad("hat", "RIGHT")
    time.sleep(0.05)
    pad("press", BTN["LP"])

results["Ventose LP (charge 4s)"] = do_move("Ventose LP (charge 4s)", ventose_lp_long)

def floreal_overlap():
    pad("hat", "LEFT")
    pad("down", BTN["HP"])
    time.sleep(0.1)
    pad("up", BTN["HP"])

results["Floreal (B+HP simultaneo)"] = do_move("Floreal (B+HP simultaneo)", floreal_overlap)

print("\n--- resumen ronda 3 ---", flush=True)
for k, v in results.items():
    print(f"{k:35s} -> actionID {v}", flush=True)

client.cont()
client.close()
