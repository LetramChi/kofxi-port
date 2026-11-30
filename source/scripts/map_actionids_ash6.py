#!/usr/bin/env python3
"""Ronda 6: Floreal corregido a B+HK (el usuario detecto que el FAQ decia
HP pero el texto describe un kick - probable error de parseo/OCR del
FAQ). Nivose con carga de 2s+ (30 frames minimo, pero el emulador corre
mas lento que tiempo real con el debugger conectado) y el boton apretado
justo al soltar la carga, todavia en el piso.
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

def floreal_hk():
    pad("hat", "LEFT")
    time.sleep(0.6)
    mid = read_action()
    print(f"   (mid-hold actionID={mid}, esperado 2=walk back)", flush=True)
    pad("down", BTN["HK"])
    time.sleep(0.08)
    pad("up", BTN["HK"])

results["Floreal (B+HK)"] = do_move("Floreal (B+HK)", floreal_hk)

def nivose_lk_v2():
    pad("hat", "DOWN")
    time.sleep(2.2)
    # soltar hacia arriba y apretar K en el mismo instante, sin dejar
    # que el personaje ya haya despegado antes de que el boton registre
    pad("hat", "UP")
    pad("down", BTN["LK"])
    time.sleep(0.08)
    pad("up", BTN["LK"])

results["Nivose LK (charge 2.2s, tap on release)"] = do_move("Nivose LK (charge 2.2s, tap on release)", nivose_lk_v2)

def nivose_hk_v2():
    pad("hat", "DOWN")
    time.sleep(2.2)
    pad("hat", "UP")
    pad("down", BTN["HK"])
    time.sleep(0.08)
    pad("up", BTN["HK"])

results["Nivose HK (charge 2.2s, tap on release)"] = do_move("Nivose HK (charge 2.2s, tap on release)", nivose_hk_v2)

print("\n--- resumen ronda 6 ---", flush=True)
for k, v in results.items():
    print(f"{k:45s} -> actionID {v}", flush=True)

client.cont()
client.close()
