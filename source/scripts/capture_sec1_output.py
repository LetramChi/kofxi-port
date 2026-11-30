#!/usr/bin/env python3
"""Captura en vivo los valores reales de la struct de salida que arma
`0x8C07D114` desempaquetando un registro de Sec1 (ver
docs/architecture/formats/uni-animations.md SS3.7). El "output base" es literalmente
r15 (stack pointer) del CALLER en el momento del `bsr` - se captura con
un breakpoint justo despues de que la llamada retorna
(0x8C07CE98, el frame de la callee ya se desarmo, r15 == output base).

Uso: python3 scripts/capture_sec1_output.py [n_capturas]
"""
import sys, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

BP_ADDR = 0x8C07CE98
N = int(sys.argv[1]) if len(sys.argv) > 1 else 5

client = GdbClient()
client.interrupt()
client.insert_breakpoint(BP_ADDR)
client.cont()

for i in range(N):
    reply = client.wait_stop(timeout=15.0)
    if not reply.startswith("S"):
        print(f"[{i}] parada inesperada: {reply!r}")
        break
    regs = client.read_regs()
    r15 = regs[15]
    out_base = r15
    data = client.read_mem(out_base, 0x40)
    f04 = struct.unpack_from('<H', data, 0x04)[0]
    f0a = struct.unpack_from('<H', data, 0x0A)[0]
    f0c = struct.unpack_from('<H', data, 0x0C)[0]
    f0e = struct.unpack_from('<H', data, 0x0E)[0]  # flags
    f21 = data[0x21]
    f22 = data[0x22]
    f24 = data[0x24]
    print(f"[{i}] out_base=0x{out_base:08X} "
          f"+04={f04} +0A={f0a} +0C={f0c} +0E(flags)=0x{f0e:04X} "
          f"+21={f21} +22={f22} +24={f24}")
    client.step()
    client.cont()

client.interrupt()
client.remove_breakpoint(BP_ADDR)
client.cont()
