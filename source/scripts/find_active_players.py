#!/usr/bin/env python3
"""Localiza los player_base activos via playerTablePtr (metodo preferido,
2026-08-22) - reemplaza el escaneo por Seccion 19 de find_player_base.py.

playerTablePtr @ 0x8C217FD0 es una DIRECCION FIJA (no cambia por savestate,
a diferencia del player_base clasico) con un array de 12 punteros SH-4:
personajes en juego + banca + proyectiles/efectos segun el slot. Hallazgo
original: kofxi_training_lua/docs/PLAN.md. Verificado en vivo por primera
vez con GDB en esta sesion (docs/plans/plan_debugging_runtime.md SS8.12):
coincide exacto con las direcciones ya documentadas para el savestate #3
(Ash 0x8C196D3C, Oswald 0x8C19978C).

Regla de luchador activo: facing (+0x8C, u8) in {0, 2}. Banca trae 0x3C/0x3E.

Uso:
    python3 find_active_players.py          # lista los 2 activos
    python3 find_active_players.py --all     # lista los 12 slots crudos
"""
import sys, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

PLAYER_TABLE_PTR = 0x8C217FD0
NUM_SLOTS = 12
ACTIVE_FACING = (0, 2)


def read_slots(client):
    raw = client.read_mem(PLAYER_TABLE_PTR, NUM_SLOTS * 4)
    ptrs = struct.unpack(f"<{NUM_SLOTS}I", raw)
    slots = []
    for i, base in enumerate(ptrs):
        if base == 0:
            continue
        chunk = client.read_mem(base, 0x300)
        facing = chunk[0x8C]
        action_id = struct.unpack_from("<H", chunk, 0xEC)[0]
        anim_data_ptr = struct.unpack_from("<I", chunk, 0x200)[0]
        pos_x = struct.unpack_from("<H", chunk, 0x000)[0]
        slots.append(dict(slot=i, base=base, facing=facing, action_id=action_id,
                           anim_data_ptr=anim_data_ptr, pos_x=pos_x,
                           active=facing in ACTIVE_FACING and (anim_data_ptr >> 24) == 0x8C))
    return slots


if __name__ == "__main__":
    show_all = "--all" in sys.argv
    c = GdbClient()
    c.interrupt()
    slots = read_slots(c)
    c.cont()
    c.close()
    for s in slots:
        if show_all or s["active"]:
            tag = "ACTIVE" if s["active"] else "benched/other"
            print(f"slot{s['slot']:2d} base={s['base']:#010x} facing={s['facing']:#04x} "
                  f"actionID={s['action_id']:4d} posX={s['pos_x']:5d} animDataPtr={s['anim_data_ptr']:#010x}  [{tag}]")
