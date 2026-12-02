#!/usr/bin/env python3
"""Trigger Ash's Germinal and watch one exact Section 10 record read.

This keeps input, frame stepping, RAM validation, and the read watchpoint on
one GDB connection. Frame stops are explicitly armed, so an ordinary GDB
attachment no longer turns every VBlank into a false watchpoint hit.
"""
from __future__ import annotations

import argparse
import socket
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, "/home/tortita/flycast-debugger")

from frame_wait import wait_frames  # noqa: E402
from gdb_client import GdbClient  # noqa: E402
from locate_uni_sections_live import locate_sections  # noqa: E402
from pad_seq import PadSeq  # noqa: E402
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402
from refill import refill_all  # noqa: E402

ASH = 0x8C196D3C
OSWALD = 0x8C19978C
METER = 0x8C27CBDC
ACTION = ASH + 0xEC
BUTTONS = ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST", "BTN_TR")


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("uni", type=Path)
    ap.add_argument("anim_id", type=int, nargs="?", default=185)
    ap.add_argument("seq", type=int, nargs="?", default=43)
    ap.add_argument("--pad", default="P2",
                    help="uinput socket controlling game P1 in this boot")
    ap.add_argument("--attempts", type=int, default=6)
    ap.add_argument("--timeout", type=float, default=12.0)
    ap.add_argument("--probe-only", action="store_true",
                    help="press LP once and report Ash actionID, then exit")
    args = ap.parse_args()

    uni = UNIFile.parse(args.uni.read_bytes())
    anims = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}
    record = anims[args.anim_id].records[args.seq]

    client = GdbClient()
    pad = PadSeq(args.pad)
    watch_addr = None

    def action() -> int:
        return struct.unpack("<H", client.read_mem(ACTION, 2))[0]

    def oswald_action() -> int:
        return struct.unpack("<H", client.read_mem(OSWALD + 0xEC, 2))[0]

    def set_button(name: str, down: bool) -> None:
        pad.send(f"{name}:{1 if down else 0}")

    def neutral() -> None:
        pad.send("HAT:NEUTRAL")
        for button in BUTTONS:
            set_button(button, False)

    def step(n: int) -> None:
        wait_frames(client, n, timeout=3.0)

    def wait_idle(limit: int = 180) -> bool:
        neutral()
        for _ in range(limit):
            if action() == 0:
                return True
            step(1)
        return False

    def fill_three_bars() -> None:
        refill_all(client)
        client.write_mem(METER, struct.pack("<H", 336))

    def sans_wave() -> list[int]:
        # Crouching A,B,C,D in sequence (not standing): standing far-A locks
        # into its own long recovery and swallows the rest (§18.4). Crouching
        # A gives a real cancel window - confirmed live 2026-08-25.
        lp, lk, hp, hk = BUTTONS[:4]
        seen = []
        pad.send("HAT:DOWN")
        step(2)
        set_button(lp, True)
        step(4); seen.append(action())
        set_button(lk, True)
        step(4); seen.append(action())
        set_button(lp, False); set_button(hp, True)
        step(4); seen.append(action())
        set_button(lk, False); set_button(hk, True)
        step(4); seen.append(action())
        set_button(hp, False)
        step(4); seen.append(action())
        set_button(hk, False)
        pad.send("HAT:NEUTRAL")
        for _ in range(40):
            seen.append(action())
            if seen[-1] == 195:
                return seen
            step(1)
        return seen

    def qcf2_e() -> list[int]:
        seen = []
        for direction in ("DOWN", "DOWNRIGHT", "RIGHT", "DOWN", "DOWNRIGHT"):
            pad.send(f"HAT:{direction}")
            step(3); seen.append(action())
        pad.send("HAT:RIGHT")
        set_button("BTN_TR", True)
        step(3); seen.append(action())
        set_button("BTN_TR", False)
        pad.send("HAT:NEUTRAL")
        return seen

    try:
        client.interrupt()
        sections = locate_sections(client, args.uni, ASH)
        sec10_base = sections[10][0]
        record_addr = sec10_base + record.offset
        expected = uni.sections[10].data[record.offset:record.offset + 20]
        actual = client.read_mem(record_addr, 20)
        if expected != actual:
            raise RuntimeError("el registro Sec10 no coincide entre archivo y RAM")
        print(f"Sec10=0x{sec10_base:08X} anim={args.anim_id} seq={args.seq} "
              f"record=0x{record_addr:08X} xflags=0x{record.xflags:04X}", flush=True)

        if args.probe_only:
            fill_three_bars()
            neutral()
            step(2)
            pad.send("HAT:RIGHT")
            direction_actions = []
            for _ in range(12):
                step(1)
                direction_actions.append((action(), oswald_action()))
            pad.send("HAT:NEUTRAL")
            step(2)
            set_button("BTN_NORTH", True)
            probe_actions = []
            for _ in range(12):
                step(1)
                probe_actions.append((action(), oswald_action()))
            print(f"probe {args.pad}: RIGHT={direction_actions} LP={probe_actions}",
                  flush=True)
            set_button("BTN_NORTH", False)
            step(2)
            return

        activated = False
        for attempt in range(1, args.attempts + 1):
            if not wait_idle():
                raise RuntimeError("Ash no volvió a idle antes del intento")
            fill_three_bars()
            step(3)
            seen = sans_wave()
            print(f"Sans intento {attempt}: {seen}", flush=True)
            if 195 in seen or action() == 195:
                activated = True
                break
        if not activated:
            raise RuntimeError("Sans-Culottes no activó; reintentar o revisar --pad")

        # La pose de activacion (action=195) bloquea el reconocimiento de
        # motion inputs mientras esta jugando - confirmado en vivo
        # 2026-08-25. Hay que esperar a que Ash vuelva a idle (el buff en
        # si sigue activo mucho mas tiempo, es un campo distinto) antes de
        # meter el motion.
        pose_frames = 0
        while action() != 0 and pose_frames < 300:
            step(1)
            pose_frames += 1
        print(f"pose de activacion: {pose_frames} frames, de vuelta a idle "
              f"(buffed)", flush=True)

        watch_addr = record_addr + 18
        client.insert_read_watch(watch_addr, 2, 0x8C08304C)
        print(f"watch xflags=0x{watch_addr:08X} armado", flush=True)

        step(3)
        motion = qcf2_e()
        print(f"QCFx2+E actions: {motion}; actual={action()}", flush=True)
        client.cont()
        reply = client.wait_stop(timeout=args.timeout)
        if not reply.startswith("S"):
            raise RuntimeError(f"stop inesperado: {reply!r}")
        regs = client.read_regs()
        print(f"HIT pc=0x{regs[16]:08X} r0=0x{regs[0]:08X} "
              f"r5=0x{regs[5]:08X} action={action()}", flush=True)
        if regs[16] != 0x8C08304C:
            raise RuntimeError("la parada no vino del lector Sec10 filtrado")

        client.remove_read_watch(watch_addr, 2)
        watch_addr = None
        client.step()
    except (socket.timeout, TimeoutError) as exc:
        raise RuntimeError("timeout esperando el registro de Germinal") from exc
    finally:
        neutral()
        if watch_addr is not None:
            try:
                client.interrupt()
                client.remove_read_watch(watch_addr, 2)
            except Exception as exc:
                print(f"warning quitando watchpoint: {exc}", flush=True)
        try:
            client.cont()
        except Exception:
            pass
        pad.close()
        client.close()


if __name__ == "__main__":
    main()
