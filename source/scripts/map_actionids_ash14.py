#!/usr/bin/env python3
"""Ronda 14: Messidor (overhead) conecta, e INMEDIATAMENTE despues se
intenta Vendemiaire (grab) - para ver si conecta un segundo hit o si
Oswald recupera/evade antes de que el grab llegue. Pregunta directa del
usuario: "que pasa cuando conectan ambas cosas".
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
OSW = 0x8c19978c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "HP": "BTN_WEST"}

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_both():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    o = struct.unpack_from("<H", client.read_mem(OSW + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a, o


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_both_idle(timeout=6.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a, o = read_both()
        if a == 0 and o == 0:
            return True
        time.sleep(0.15)
    return False


def hcf_step(step_delay=0.25):
    pad("hat", "LEFT")
    time.sleep(step_delay)
    pad("hat", "DOWNLEFT")
    time.sleep(step_delay)
    pad("hat", "DOWN")
    time.sleep(step_delay)
    pad("hat", "DOWNRIGHT")
    time.sleep(step_delay)
    pad("hat", "RIGHT")
    time.sleep(step_delay)


wait_both_idle()
print("--- Messidor ---", flush=True)
pad("hat", "RIGHT")
time.sleep(0.15)
pad("press", BTN["LP"])
pad("hat", "NEUTRAL")
seen = []
for i in range(6):
    seen.append(read_both())
    time.sleep(0.15)
print(f"post-Messidor: {seen}", flush=True)

print("--- Vendemiaire inmediatamente despues ---", flush=True)
hcf_step()
pad("press", BTN["HP"])
seen2 = []
for i in range(20):
    seen2.append(read_both())
    time.sleep(0.15)
print(f"post-Vendemiaire: {seen2}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
