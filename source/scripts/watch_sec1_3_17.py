#!/usr/bin/env python3
"""Watchpoint de lectura real (parche de flycast-gdb, ver
docs/plans/plan_debugging_runtime.md SS9.10) sobre Sec1/Sec3/Sec17 en vivo de
un personaje, buscando que codigo del motor las lee - investigacion del
~65-70% de animaciones huerfanas (SS12.13/SS12.14).

Dispara una variedad de acciones (caminar, saltar, normales) mientras
escucha. Si algun watch dispara, imprime el PC exacto (para buscarlo
en disasm/ax3201p01_full.txt) y sigue escuchando (step-and-rearm).

Uso: python3 scripts/watch_sec1_3_17.py
"""
import sys, time
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from pad_seq import PadSeq
from refill import refill_all
from locate_uni_sections_live import locate_sections

ASH = 0x8C196D3C
ASH_UNI = "/home/tortita/Coding/kofxi_aw_modding/fs_extracted/0004_0000.UNI"

client = GdbClient()
client.interrupt()
refill_all(client)
ranges = locate_sections(client, ASH_UNI, ASH)
client.cont()

watches = {
    "Sec1": ranges[1][0],
    "Sec3": ranges[3][0],
    "Sec17": ranges[17][0],
}
for name, addr in watches.items():
    client.interrupt()
    client.insert_read_watch(addr, 4)
    client.cont()
    print(f"watch {name} @ 0x{addr:08X} armado")

p = PadSeq("P2")


def do(cmd, sleep=0.15):
    p.send(cmd)
    time.sleep(sleep)


def check_hits(budget_s):
    """Escucha stops durante budget_s segundos reales, step-and-rearm en cada hit."""
    t_end = time.time() + budget_s
    hits = []
    while time.time() < t_end:
        try:
            reply = client.wait_stop(timeout=max(0.05, t_end - time.time()))
        except Exception:
            break
        if reply and reply.startswith("S"):
            pc = client.read_pc()
            hits.append(pc)
            print(f"  HIT pc=0x{pc:08X}")
            client.step()
            client.cont()
        else:
            break
    return hits


actions = [
    ("neutral", "NEUTRAL"),
    ("camina adelante", "HAT:RIGHT"),
    ("neutral", "NEUTRAL"),
    ("camina atras", "HAT:LEFT"),
    ("neutral", "NEUTRAL"),
    ("salto", "HAT:UP"),
    ("neutral", "NEUTRAL"),
    ("agachado", "HAT:DOWN"),
    ("neutral", "NEUTRAL"),
]

all_hits = []
for label, cmd in actions:
    do(cmd, sleep=0.3)
    hits = check_hits(0.6)
    all_hits += hits
    print(f"[{label}] {len(hits)} hits")

for btn in ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"):
    p.send(f"{btn}:1")
    time.sleep(0.1)
    p.send(f"{btn}:0")
    hits = check_hits(0.8)
    all_hits += hits
    print(f"[{btn}] {len(hits)} hits")

p.send("NEUTRAL")
print(f"\nTOTAL: {len(all_hits)} hits, PCs unicos: {sorted(set(all_hits))}")
p.close()
