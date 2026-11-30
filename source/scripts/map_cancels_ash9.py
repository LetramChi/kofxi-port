#!/usr/bin/env python3
"""Ronda 27: cancel close-LK -> Messidor, cancel disparado ~0.9s despues
de LK (cerca de cuando conecta realmente, segun la ronda 26: el hit
llego a los ~1.3s reales).
"""
import sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all
from pad_seq import PadSeq

ASH = 0x8c196d3c
OSW = 0x8c19978c

client = GdbClient()
client.cont()
pad = PadSeq("P1")

pad.send("BTN_SOUTH:1")
pad.sleep(0.05)
pad.send("BTN_SOUTH:0")
pad.sleep(0.85)
pad.send("HAT:RIGHT")
pad.sleep(0.03)
pad.send("BTN_NORTH:1")
pad.sleep(0.05)
pad.send("BTN_NORTH:0")
pad.send("HAT:NEUTRAL")


def read_both():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    o = struct.unpack_from("<H", client.read_mem(OSW + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a, o


seen = []
for i in range(20):
    seen.append(read_both())
    time.sleep(0.1)
print(f"cancel close-LK -> Messidor (cancel a 0.9s): {seen}", flush=True)

pad.send("NEUTRAL")
pad.close()

client.interrupt()
refill_all(client)
client.cont()
client.close()
