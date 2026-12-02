#!/usr/bin/env python3
"""Ronda 19c: Brumaire con HP (misma tecnica que confirmo HK en la 19b)."""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
OSW = 0x8c19978c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN_HP = "BTN_WEST"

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


wait_both_idle()
pad("hat", "RIGHT")
time.sleep(0.1)
pad("down", BTN_HP)
time.sleep(0.15)
pad("up", BTN_HP)
pad("hat", "NEUTRAL")
seen = []
for i in range(14):
    seen.append(read_both())
    time.sleep(0.15)
print(f"Brumaire fwd+HP: {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
