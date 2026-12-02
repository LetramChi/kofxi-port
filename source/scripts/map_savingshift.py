#!/usr/bin/env python3
"""Ronda 32: Saving Shift (AC/BD cuando te pegan). Se controla a Oswald
(P2) para que le pegue a Ash con Standing HP, y en el hitstun se
intenta AC en P1.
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
p1 = PadSeq("P1")
p2 = PadSeq("P2")


def read_both():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    o = struct.unpack_from("<H", client.read_mem(OSW + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a, o


# Oswald (P2) pega con Standing HP
p2.send("BTN_WEST:1")
time.sleep(0.06)
p2.send("BTN_WEST:0")

# esperar el impacto (sin pausar, checkeamos con reads normales)
seen_pre = []
for i in range(8):
    seen_pre.append(read_both())
    time.sleep(0.15)
print(f"tras el golpe de Oswald: {seen_pre}", flush=True)

# apenas Ash muestre hitstun, intentar AC en P1
p1.send("BTN_NORTH:1")
p1.send("BTN_WEST:1")
time.sleep(0.08)
p1.send("BTN_NORTH:0")
p1.send("BTN_WEST:0")

seen = []
for i in range(16):
    seen.append(read_both())
    time.sleep(0.15)
print(f"Saving Shift (AC durante hitstun): {seen}", flush=True)

p1.send("NEUTRAL")
p2.send("NEUTRAL")
p1.close()
p2.close()

client.interrupt()
refill_all(client)
client.cont()
client.close()
