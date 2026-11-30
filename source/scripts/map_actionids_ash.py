#!/usr/bin/env python3
"""Mapea actionID -> nombre real de movida para Ash, ejecutando cada input
del FAQ (kofxi_ash_faq.txt) via pad.py y leyendo player+0xEC en vivo.
Requiere flycast-gdb corriendo con GDB en :3263 y los pads virtuales
(virtual_pad_daemon.py P1) activos. Ver docs/plans/plan_debugging_runtime.md SS8.12/13.

IMPORTANTE: usa UNA sola conexion GDB persistente para todo el script -
crear una GdbClient() nueva por lectura (como hacia la v1 de este script)
dispara agentInterrupt() en cada conexion y satura al emulador (casi lo
cuelga, ver docs/plans/plan_debugging_runtime.md SS8.9). No repetir ese error.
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

results["Standing LP"] = do_move("Standing LP", lambda: pad("press", BTN["LP"]))
results["Standing LK"] = do_move("Standing LK", lambda: pad("press", BTN["LK"]))
results["Standing HP"] = do_move("Standing HP", lambda: pad("press", BTN["HP"]))
results["Standing HK"] = do_move("Standing HK", lambda: pad("press", BTN["HK"]))

def crouch_btn(btn):
    pad("hat", "DOWN")
    time.sleep(0.15)
    pad("press", btn)

results["Crouching LP"] = do_move("Crouching LP", lambda: crouch_btn(BTN["LP"]))
results["Crouching LK"] = do_move("Crouching LK", lambda: crouch_btn(BTN["LK"]))
results["Crouching HP"] = do_move("Crouching HP", lambda: crouch_btn(BTN["HP"]))
results["Crouching HK"] = do_move("Crouching HK", lambda: crouch_btn(BTN["HK"]))

def dir_btn(direction, btn, hold=0.15):
    pad("hat", direction)
    time.sleep(hold)
    pad("down", btn)
    time.sleep(0.1)
    pad("up", btn)

results["Messidor (F+LP)"] = do_move("Messidor (F+LP)", lambda: dir_btn("RIGHT", BTN["LP"]))
results["Floreal (B+HP)"] = do_move("Floreal (B+HP)", lambda: dir_btn("LEFT", BTN["HP"]))
results["Prairial (B+LK)"] = do_move("Prairial (B+LK)", lambda: dir_btn("LEFT", BTN["LK"]))

def all4():
    for b in BTN.values():
        subprocess.run(["python3", PAD, "P1", "down", b], check=True)
    time.sleep(0.1)
    for b in BTN.values():
        subprocess.run(["python3", PAD, "P1", "up", b], check=True)

results["Sans-Culottes (4P)"] = do_move("Sans-Culottes (4P)", all4)

print("\n--- resumen ---", flush=True)
for k, v in results.items():
    print(f"{k:30s} -> actionID {v}", flush=True)

client.cont()
client.close()
