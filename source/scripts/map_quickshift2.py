#!/usr/bin/env python3
"""Ronda 31b: Quick Shift retry, AC disparado antes (0.12s en vez de
0.3s) mientras Standing HP todavia deberia estar activo.
"""
import sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all
from pad_seq import PadSeq

ASH = 0x8c196d3c

client = GdbClient()
client.cont()
pad = PadSeq("P1")


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a


pad.send("BTN_WEST:1")
pad.sleep(0.06)
pad.send("BTN_WEST:0")
pad.sleep(0.12)
pad.send("BTN_NORTH:1")
pad.send("BTN_WEST:1")
pad.sleep(0.08)
pad.send("BTN_NORTH:0")
pad.send("BTN_WEST:0")

seen = []
for i in range(20):
    seen.append(read_action())
    time.sleep(0.1)
print(f"Quick Shift v2 (AC a 0.12s): {seen}", flush=True)

pad.send("NEUTRAL")
pad.close()

client.interrupt()
refill_all(client)
client.cont()
client.close()
