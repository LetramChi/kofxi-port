#!/usr/bin/env python3
import sys, struct, time
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from pad_seq import PadSeq

BP_ADDR = 0x8C07CE98
ASH = 0x8C196D3C

client = GdbClient()
client.interrupt()
client.insert_breakpoint(BP_ADDR)
client.cont()
p2 = PadSeq('P2')

def capture_one():
    reply = client.wait_stop(timeout=15.0)
    if not reply.startswith("S"):
        return None
    regs = client.read_regs()
    out_base = regs[15]
    data = client.read_mem(out_base, 0x40)
    act = struct.unpack_from('<H', client.read_mem(ASH + 0xEC, 2))[0]
    filter_value = client.read_mem(ASH + 0xF7, 1)[0]
    vals = tuple(struct.unpack_from('<H', data, o)[0] for o in (0x04,0x0A,0x0C,0x0E))
    vals += (data[0x21], data[0x22], data[0x24])
    print(f"act={act:3d} f7={filter_value:02X} out=0x{out_base:08X} +04={vals[0]} +0A={vals[1]} +0C={vals[2]} +0E=0x{vals[3]:04X} +21={vals[4]} +22={vals[5]} +24={vals[6]}")
    client.step()
    client.cont()
    return vals

print("--- idle ---")
for _ in range(3):
    capture_one()

print("--- disparando LP ---")
p2.send('BTN_NORTH:1')
for _ in range(15):
    capture_one()
p2.send('BTN_NORTH:0')
p2.send('NEUTRAL')

client.interrupt()
client.remove_breakpoint(BP_ADDR)
client.cont()
p2.close()
