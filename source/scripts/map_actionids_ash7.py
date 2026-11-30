#!/usr/bin/env python3
"""Ronda 7: Nivose - probar apretando el boton ANTES de soltar la carga
hacia arriba (para que nunca haya un frame de "solo UP" que comprometa
un salto liso antes de que el reversal-check vea el boton). Carga mas
larga (3.5s) por si 2.2s todavia no alcanzaba los 30 frames minimos con
el interprete mas lento.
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
    print(f"{name:40s} actionID={a}", flush=True)
    go_neutral()
    return a


results = {}

def nivose_lk_v3():
    pad("hat", "DOWN")
    time.sleep(3.5)
    pad("down", BTN["LK"])   # boton apretado PRIMERO, con direccion todavia abajo
    pad("hat", "UP")         # ahora se suelta hacia arriba, con LK ya sostenido
    time.sleep(0.1)
    pad("up", BTN["LK"])

results["Nivose LK v3 (boton antes de UP, 3.5s charge)"] = do_move(
    "Nivose LK v3 (boton antes de UP, 3.5s charge)", nivose_lk_v3)

def nivose_hk_v3():
    pad("hat", "DOWN")
    time.sleep(3.5)
    pad("down", BTN["HK"])
    pad("hat", "UP")
    time.sleep(0.1)
    pad("up", BTN["HK"])

results["Nivose HK v3 (boton antes de UP, 3.5s charge)"] = do_move(
    "Nivose HK v3 (boton antes de UP, 3.5s charge)", nivose_hk_v3)

print("\n--- resumen ronda 7 ---", flush=True)
for k, v in results.items():
    print(f"{k:50s} -> actionID {v}", flush=True)

client.cont()
client.close()
