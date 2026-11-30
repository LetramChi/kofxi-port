#!/usr/bin/env python3
import sys, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from pad_seq import PadSeq
from refill import refill_all

BP_ADDR = 0x8C07CE98
SHEN = 0x8C198944
OSWALD = 0x8C19978C

client = GdbClient()
client.interrupt()
refill_all(client)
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
    shen_act = struct.unpack_from('<H', client.read_mem(SHEN + 0xEC, 2))[0]
    shen_filter = client.read_mem(SHEN + 0xF7, 1)[0]
    osw_act = struct.unpack_from('<H', client.read_mem(OSWALD + 0xEC, 2))[0]
    vals = tuple(struct.unpack_from('<H', data, o)[0] for o in (0x04,0x0A,0x0C,0x0E))
    vals += (data[0x21], data[0x22], data[0x24])
    print(f"shen_act={shen_act:3d} shen_f7={shen_filter:02X} osw_act={osw_act:3d} out=0x{out_base:08X} "
          f"+04={vals[0]} +0A={vals[1]} +0C={vals[2]} +0E=0x{vals[3]:04X} "
          f"+21={vals[4]} +22={vals[5]} +24={vals[6]}")
    client.step()
    client.cont()

print("--- idle ---")
for _ in range(4):
    capture_one()

print("--- LP de Shen ---")
p2.send('BTN_NORTH:1')
for _ in range(20):
    capture_one()
p2.send('BTN_NORTH:0')
p2.send('NEUTRAL')

client.interrupt()
client.remove_breakpoint(BP_ADDR)
client.cont()
p2.close()
