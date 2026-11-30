#!/usr/bin/env python3
"""Ronda 2 del mapeo actionID->movida: E, Floreal (retry con pre-hold mas
largo), Ventose y Nivose (especiales con carga). Misma conexion GDB
persistente que la ronda 1. Ver map_actionids_ash.py.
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

# Standing E = LP+LK juntos (segun convencion tipica KOF de "blow off" en
# esta epoca de la serie: boton E = LP+HP en muchos juegos, o L1/R1 fisico
# en consolas - en Atomiswave suele ser un boton dedicado. Probamos LP+HP
# simultaneo como primer candidato.
def standing_e():
    pad("down", BTN["LP"])
    pad("down", BTN["HP"])
    time.sleep(0.08)
    pad("up", BTN["LP"])
    pad("up", BTN["HP"])

results["Standing E (LP+HP)"] = do_move("Standing E (LP+HP)", standing_e)

def floreal_retry():
    pad("hat", "LEFT")
    time.sleep(0.4)
    pad("press", BTN["HP"])
    time.sleep(0.15)

results["Floreal retry (B+HP, pre-hold 400ms)"] = do_move("Floreal retry (B+HP, pre-hold 400ms)", floreal_retry)

def ventose_lp():
    pad("hat", "LEFT")
    time.sleep(1.0)
    pad("hat", "RIGHT")
    time.sleep(0.05)
    pad("press", BTN["LP"])

results["Ventose LP (chargeB->F+LP)"] = do_move("Ventose LP (chargeB->F+LP)", ventose_lp)

def nivose_lk():
    pad("hat", "DOWN")
    time.sleep(1.0)
    pad("hat", "UP")
    time.sleep(0.05)
    pad("press", BTN["LK"])

results["Nivose LK (chargeD->U+LK)"] = do_move("Nivose LK (chargeD->U+LK)", nivose_lk)

print("\n--- resumen ronda 2 ---", flush=True)
for k, v in results.items():
    print(f"{k:40s} -> actionID {v}", flush=True)

client.cont()
client.close()
