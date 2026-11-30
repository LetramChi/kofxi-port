#!/usr/bin/env python3
"""Probe real reads of selected mode-2 Sec18 records in one Flycast session.

The mode argument passed to uni_sec18_get_record_base is zero-based.  The
static mode-2 consumer uses eight-byte records, matching the third structural
Sec18 block in Ash (128 bytes / 16 records).  This tool derives the section
address from the live UNI mapping and watches those candidate records.
"""
from __future__ import annotations

import argparse
import json
import os
import pathlib
import socket
import struct
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD_DAEMON = DEBUGGER / "virtual_pad_daemon.py"
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(DEBUGGER))

from gdb_client import GdbClient  # noqa: E402
from locate_uni_sections_live import locate_sections  # noqa: E402
from pad_seq import PadSeq  # noqa: E402


ASH = 0x8C196D3C
P2_TEAM = 0x8C27CD4C
ASH_UNI = ROOT / "fs_extracted/0004_0000.UNI"
DESCRIPTOR_WRITE_TARGETS = {
    "P1": ASH + 0xDC,
    "P2": 0x8C19978C + 0xDC,
    "upstream_r4_0": 0x8C1966FC + 0xDC,
    "upstream_r4_1": 0x8C19914C + 0xDC,
    "sec18_global": 0x8C35AB38,
}
REGISTRY_SELECTED = 0x8C27CBF8
REGISTRY_SLOTS = 0x8C27CC0C
REGISTRY_STRIDE = 0x1F8
OBJECT_CHAIN = {
    0x8C0E24E4: "uni_sec18_common_object_entry",
    0x8C0E27AC: "uni_sec18_common_object_dispatch",
    0x8C0E2800: "uni_sec18_primary_dispatch_call",
    0x8C0E280E: "uni_sec18_secondary_dispatch_call",
}
OBJECT_UPSTREAM = {
    0x8C0744E0: "uni_sec18_object_upstream_entry",
    0x8C074502: "uni_sec18_object_getter_call",
    0x8C074588: "uni_sec18_object_chain_caller",
}


def u16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<H", data, offset)[0]


def u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def object_snapshot(client: GdbClient, pointer: int) -> dict[str, object] | None:
    if not (0x8C000000 <= pointer < 0x8D000000):
        return None
    try:
        raw = client.read_mem(pointer, 0x4A0)
    except (OSError, ValueError, RuntimeError):
        return {"base": hex(pointer), "readable": False}
    return {
        "base": hex(pointer),
        "descriptor_dc": hex(u32(raw, 0xDC)),
        "selector_ea": hex(raw[0xEA]),
        "state_f7": hex(raw[0xF7]),
        "gate_490": hex(u32(raw, 0x490)),
        "gate_49c": hex(u32(raw, 0x49C)),
        "cursor_208": hex(u32(raw, 0x208)),
        "cursor_250": hex(u32(raw, 0x250)),
        "action_id": hex(u16(raw, 0xEC)),
    }


def cursor_snapshot(client: GdbClient) -> dict[str, dict[str, object]]:
    result = {}
    for name, base in (("P1", ASH), ("P2", 0x8C19978C)):
        raw = client.read_mem(base, 0x300)
        result[name] = {
            "action_id": hex(u16(raw, 0xEC)),
            "cursor_208": hex(u32(raw, 0x208)),
            "cursor_250": hex(u32(raw, 0x250)),
        }
    table = client.read_mem(0x8C217FD0, 12 * 4)
    players = []
    for index in range(12):
        base = u32(table, index * 4)
        if not (0x8C000000 <= base < 0x8D000000):
            continue
        raw = client.read_mem(base, 0x300)
        players.append({
            "table_slot": index,
            "base": hex(base),
            "action_id": hex(u16(raw, 0xEC)),
            "cursor_208": hex(u32(raw, 0x208)),
            "cursor_250": hex(u32(raw, 0x250)),
        })
    result["player_table"] = players
    return result


def registry_snapshot(client: GdbClient, groups: int = 2, slots: int = 4) -> dict[str, object]:
    """Read the object registries used by the static Sec18 resolver.

    The selected registry stores one record pointer per group.  The slot
    registry stores record pointers at row + 4*slot.  A record's payload is
    the word at record+0x10; only pointers in the SH-4 RAM range are
    dereferenced.  This is deliberately a snapshot, not an assertion that a
    given route is active.
    """
    result: dict[str, object] = {
        "selected_base": hex(REGISTRY_SELECTED),
        "slots_base": hex(REGISTRY_SLOTS),
        "stride": hex(REGISTRY_STRIDE),
        "groups": [],
    }
    group_rows = []
    for group in range(groups):
        selected_row = REGISTRY_SELECTED + REGISTRY_STRIDE * group
        slots_row = REGISTRY_SLOTS + REGISTRY_STRIDE * group
        selected_record = u32(client.read_mem(selected_row, 4), 0)
        row = {
            "group": group,
            "selected_record": hex(selected_record),
            "slots": [],
        }
        records = [selected_record]
        for slot in range(slots):
            record = u32(client.read_mem(slots_row + slot * 4, 4), 0)
            records.append(record)
            row["slots"].append({"slot": slot, "record": hex(record)})
        payloads = []
        for record in records:
            if not (0x8C000000 <= record < 0x8D000000):
                continue
            try:
                payload = u32(client.read_mem(record + 0x10, 4), 0)
                if not (0x8C000000 <= payload < 0x8D000000):
                    payloads.append({"record": hex(record), "payload": hex(payload)})
                    continue
                raw = client.read_mem(payload, 0x254)
                payloads.append({
                    "record": hex(record),
                    "payload": hex(payload),
                    "descriptor_dc": hex(u32(raw, 0xDC)),
                    "field_ea": hex(raw[0xEA]),
                    "field_f7": hex(raw[0xF7]),
                    "cursor_208": hex(u32(raw, 0x208)),
                    "cursor_250": hex(u32(raw, 0x250)),
                })
            except (OSError, ValueError, RuntimeError):
                payloads.append({"record": hex(record), "payload": "unreadable"})
        row["payloads"] = payloads
        group_rows.append(row)
    result["groups"] = group_rows
    return result


def mode2_records() -> dict[int, tuple[int, bytes]]:
    from pal_uni_parser import UNIFile

    uni = UNIFile.parse(ASH_UNI.read_bytes())
    data = uni.sections[18].data
    rel = [u16(data, 0x10 + 2 * i) for i in range(6)]
    mode2_start = 0x10 + rel[2]
    mode2_end = 0x10 + rel[3]
    block = data[mode2_start:mode2_end]
    if len(block) % 8:
        raise ValueError(f"Sec18 mode-2 candidate no tiene ancho múltiplo de 8: {len(block)}")
    return {
        index: (mode2_start + index * 8, block[index * 8:(index + 1) * 8])
        for index in range(len(block) // 8)
    }


def assert_free(port: int) -> None:
    try:
        sock = socket.create_connection(("127.0.0.1", port), timeout=0.25)
    except OSError:
        return
    sock.close()
    raise RuntimeError(f"GDB {port} ya está ocupado")


def remove_stale_pad(side: str) -> None:
    path = pathlib.Path(f"/tmp/kof_pad_{side.lower()}.sock")
    if not path.exists():
        return
    try:
        sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        sock.settimeout(0.2)
        sock.connect(str(path))
    except OSError:
        path.unlink(missing_ok=True)
    else:
        sock.close()
        raise RuntimeError(f"daemon de pad {side} ya está activo")


def send_tag(pad: PadSeq) -> None:
    pad.send("BTN_SOUTH:1")
    pad.send("BTN_EAST:1")
    time.sleep(0.08)
    pad.send("BTN_SOUTH:0")
    pad.send("BTN_EAST:0")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--entries", default="0,1,8,15",
                    help="índices de registros candidatos del modo 2 a vigilar")
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--window", type=float, default=1.0)
    ap.add_argument("--watch-consumer", action="store_true",
                    help="vigilar ejecución de 0x8C0E82D0 además de los registros")
    ap.add_argument("--watch-category", action="store_true",
                    help="registrar el valor que entra a 0x8C0E4660")
    ap.add_argument("--watch-queue", action="store_true",
                    help="capturar entradas de uni_sec18_process_event_queue")
    ap.add_argument("--watch-entry-points", action="store_true",
                    help="capturar las entradas primarias de categorías 6 y 7")
    ap.add_argument("--watch-resolver", action="store_true",
                    help="capturar argumentos de uni_sec18_get_record_base")
    ap.add_argument("--resolver-only", action="store_true",
                    help="no requiere una pelea activa; sólo observa el resolvedor")
    ap.add_argument("--transition-input", action="store_true",
                    help="añade coin/start y navegación para cubrir transiciones de menú")
    ap.add_argument("--tag-input", action="store_true",
                    help="intenta tag-out de P2 al final de la secuencia")
    ap.add_argument("--force-win", action="store_true",
                    help="escribe vida visible 0 en P2 para observar round-end")
    ap.add_argument("--watch-object-chain", action="store_true",
                    help="captura la cadena común que alimenta los dispatchers Sec18")
    ap.add_argument("--watch-object-upstream", action="store_true",
                    help="captura los callers estáticos previos a 0x8C0E24E4")
    ap.add_argument("--watch-descriptor-writes", action="store_true",
                    help="vigila stores sobre descriptores +0xDC y el global Sec18")
    ap.add_argument("--chain-only", action="store_true",
                    help="omite la localización de Sec18 y captura sólo la cadena de objetos")
    ap.add_argument("--watch-registries", action="store_true",
                    help="captura los registros globales CBF8/CC0C en cada acción")
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3263")),
                    help="puerto GDB local (también se usa al lanzar Flycast)")
    ap.add_argument("--rom", type=pathlib.Path,
                    default=ROM, help="ROM ZIP que abrirá Flycast")
    ap.add_argument("--quiet", action="store_true",
                    help="oculta el log de Flycast y deja sólo el resultado JSON")
    ap.add_argument("--json-output", type=pathlib.Path,
                    help="guarda el resultado JSON además de imprimirlo")
    args = ap.parse_args()
    entries = [int(value, 0) for value in args.entries.split(",") if value]
    records = {} if args.chain_only else mode2_records()
    missing = [] if args.chain_only else [index for index in entries if index not in records]
    if missing:
        raise ValueError(f"índices de modo 2 inexistentes: {missing}")
    assert_free(args.gdb_port)
    for side in ("P1", "P2"):
        remove_stale_pad(side)

    children: list[subprocess.Popen] = []
    client = None
    watches: list[tuple[int, int]] = []
    consumer_breakpoint = False
    category_breakpoint = False
    queue_breakpoint = False
    entry_breakpoints: list[int] = []
    resolver_breakpoint = False
    object_breakpoints: list[int] = []
    upstream_breakpoints: list[int] = []
    descriptor_watches: dict[str, int] = {}
    force_win_info = None
    try:
        child_output = subprocess.DEVNULL if args.quiet else None
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD_DAEMON), side],
                cwd=DEBUGGER, start_new_session=True,
                stdout=child_output, stderr=child_output,
            ))
            time.sleep(0.2)
        config = (
            "config:Debug.GDBEnabled=yes,"
            f"config:Debug.GDBWaitForConnection={'yes' if args.resolver_only else 'no'},"
            "config:Dreamcast.AutoLoadState=yes,"
            f"config:Dreamcast.SavestateSlot={args.slot},"
            f"config:Debug.GDBPort={args.gdb_port}"
        )
        children.append(subprocess.Popen(
            [str(DEBUGGER / "flycast-gdb"), "-config", config, str(args.rom)],
            cwd=DEBUGGER, start_new_session=True,
            stdout=child_output, stderr=child_output,
        ))
        time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        if not args.resolver_only:
            client.cont()
            time.sleep(0.4)
            client.interrupt()
        sec18_base = None
        if args.resolver_only:
            if not args.watch_resolver:
                raise ValueError("--resolver-only requiere --watch-resolver")
        elif args.chain_only:
            ranges = {}
        else:
            ranges = locate_sections(client, str(ASH_UNI), ASH)
            sec18_base = ranges[18][0]
        target_info = {}
        if not args.resolver_only and not args.chain_only:
            for index in entries:
                file_offset, payload = records[index]
                address = sec18_base + file_offset
                target_info[index] = {
                    "file_offset": hex(file_offset),
                    "runtime_address": hex(address),
                    "file_bytes": payload.hex(),
                }
                client.insert_read_watch(address, min(4, max(1, len(payload))))
                watches.append((address, min(4, max(1, len(payload)))))
        if args.watch_consumer:
            client.insert_exec_breakpoint(0x8C0E82D0)
            consumer_breakpoint = True
        if args.watch_category:
            client.insert_exec_breakpoint(0x8C0E4660)
            category_breakpoint = True
        if args.watch_queue:
            client.insert_exec_breakpoint(0x8C0E84EA)
            queue_breakpoint = True
        if args.watch_entry_points:
            entry_breakpoints = [0x8C0E7F2A, 0x8C0E7F64]
            for address in entry_breakpoints:
                client.insert_exec_breakpoint(address)
        if args.watch_resolver:
            client.insert_exec_breakpoint(0x8C0BCD48)
            resolver_breakpoint = True
        if args.watch_object_chain:
            object_breakpoints = list(OBJECT_CHAIN)
            for address in object_breakpoints:
                client.insert_exec_breakpoint(address)
        if args.watch_object_upstream:
            upstream_breakpoints = list(OBJECT_UPSTREAM)
            for address in upstream_breakpoints:
                client.insert_exec_breakpoint(address)
        if args.watch_descriptor_writes:
            for name, address in DESCRIPTOR_WRITE_TARGETS.items():
                client.insert_write_watch(address, 4)
                descriptor_watches[name] = address

        pad = PadSeq("P1")
        pad.send("HAT:NEUTRAL")
        for button in ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"):
            pad.send(f"{button}:0")
        tag_pad = None
        if args.tag_input:
            tag_pad = PadSeq("P2")
            tag_pad.send("HAT:NEUTRAL")
            for button in ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"):
                tag_pad.send(f"{button}:0")
        if args.force_win:
            point = client.read_mem(P2_TEAM + 0x03, 1)[0]
            if point > 2:
                raise ValueError(f"P2 point inválido: {point}")
            health = P2_TEAM + 0x150 + point * 0x20 + 0x04
            visible_health = P2_TEAM + 0x150 + point * 0x20 + 0x06
            client.write_mem(health, struct.pack("<H", 0))
            client.write_mem(visible_health, struct.pack("<H", 0))
            force_win_info = {
                "point_slot": point,
                "health_address": hex(health),
                "visible_health_address": hex(visible_health),
            }
        client.cont()

        actions = [("neutral", "NEUTRAL")]
        if args.transition_input:
            actions += [
                ("coin", "BTN_SELECT"),
                ("start", "BTN_START"),
                ("start-again", "BTN_START"),
                ("move-menu", "HAT:RIGHT"),
                ("confirm", "BTN_NORTH"),
                ("confirm-again", "BTN_START"),
            ]
        actions += [
            ("close-lk", "BTN_SOUTH"),
            ("close-lp", "BTN_NORTH"),
            ("special", "BTN_WEST"),
            ("forward", "HAT:RIGHT"),
            ("jump", "HAT:UP"),
        ]
        if args.tag_input:
            actions.append(("tag-p2", "TAG_P2"))
        hits = []
        for label, command in actions:
            if command == "TAG_P2":
                send_tag(tag_pad)
            elif command.startswith("BTN_"):
                pad.send(f"{command}:1")
                time.sleep(0.06)
                pad.send(f"{command}:0")
            else:
                pad.send(command)
            deadline = time.time() + args.window
            while time.time() < deadline:
                try:
                    reply = client.wait_stop(timeout=max(0.05, deadline - time.time()))
                except Exception:
                    break
                if not reply or not reply.startswith("S"):
                    break
                pc = client.read_pc()
                event = {"action": label, "pc": hex(pc)}
                if pc in OBJECT_CHAIN:
                    regs = client.read_regs()
                if pc in OBJECT_UPSTREAM:
                    regs = client.read_regs()
                    event["object_upstream"] = {
                        "name": OBJECT_UPSTREAM[pc],
                        "r0_r7": [hex(value) for value in regs[:8]],
                        "candidate_r4": hex(regs[4]),
                        "candidate_r5": hex(regs[5]),
                    }
                    stack = regs[15]
                    event["object_upstream"]["stack_pointer"] = hex(stack)
                    for offset in (4, 20, 24):
                        try:
                            pointer = u32(client.read_mem(stack + offset, 4), 0)
                        except (OSError, ValueError, RuntimeError, struct.error):
                            continue
                        snapshot = object_snapshot(client, pointer)
                        if snapshot is not None:
                            event["object_upstream"][f"stack_{offset}_object"] = snapshot
                if args.watch_descriptor_writes:
                    written = {
                        name: hex(int.from_bytes(client.read_mem(address, 4), "little"))
                        for name, address in descriptor_watches.items()
                    }
                    event["descriptor_write"] = {
                        "targets": {name: hex(address)
                                    for name, address in descriptor_watches.items()},
                        "values": written,
                        "r0_r7": [hex(value) for value in client.read_regs()[:8]],
                    }
                if pc == 0x8C0E7F2A:
                    event["entry_point"] = "category6"
                elif pc == 0x8C0E7F64:
                    event["entry_point"] = "category7"
                if pc == 0x8C0BCD48:
                    regs = client.read_regs()
                    event["resolver_call"] = {
                        "selector_r4": hex(regs[4] & 0xFFFF),
                        "subselector_r5": hex(regs[5] & 0xFFFF),
                        "flags_r6": hex(regs[6] & 0xFF),
                        "mode_r7": hex(regs[7] & 0xFF),
                    }
                if pc == 0x8C0E4660:
                    thresholds = [9, 15, 35, 47, 62, 73, 79, 121, 127, 175,
                                  191, 193, 200, 208, 215, 229, 237, 242, 253, 255]
                    regs = client.read_regs()
                    value = regs[4] & 0xFF
                    category = next((i for i, threshold in enumerate(thresholds)
                                     if threshold >= value), 19)
                    event["category_input"] = value
                    event["category"] = category
                if pc == 0x8C0E84EA:
                    regs = client.read_regs()
                    object_ptr = regs[5]
                    queue_event = {
                        "r4_param1": hex(regs[4]),
                        "object": hex(object_ptr),
                        "r6_mode": hex(regs[6]),
                    }
                    # The decompiled function reads its backward event cursor
                    # from object+0x208. Keep this as an observation only: a
                    # bad object pointer must not abort the whole probe.
                    try:
                        cursor = int.from_bytes(client.read_mem(object_ptr + 0x208, 4), "little")
                        queue_event["queue_cursor"] = hex(cursor)
                        if 0x8C000000 <= cursor < 0x90000000:
                            queue_event["queue_tail_bytes"] = client.read_mem(max(0, cursor - 12), 12).hex()
                    except (OSError, ValueError, RuntimeError):
                        queue_event["queue_cursor"] = "unreadable"
                    event["event_queue"] = queue_event
                if pc in OBJECT_CHAIN:
                    event["object_chain"] = {
                        "r0_r7": [hex(value) for value in regs[:8]],
                        "candidate_r4": hex(regs[4]),
                        "candidate_r5": hex(regs[5]),
                    }
                    for name, pointer in (("r4", regs[4]), ("r5", regs[5])):
                        if 0x8C000000 <= pointer < 0x8D000000:
                            try:
                                raw = client.read_mem(pointer, 0x300)
                                event["object_chain"][name] = {
                                    "base": hex(pointer),
                                    "action_id": hex(u16(raw, 0xEC)),
                                    "cursor_208": hex(u32(raw, 0x208)),
                                    "cursor_250": hex(u32(raw, 0x250)),
                                }
                            except (OSError, ValueError, RuntimeError):
                                pass
                hits.append(event)
                if descriptor_watches:
                    for name, address in descriptor_watches.items():
                        client.remove_write_watch(address, 4)
                client.step()
                if descriptor_watches:
                    for name, address in descriptor_watches.items():
                        client.insert_write_watch(address, 4)
                client.cont()
            pad.send("NEUTRAL")
            try:
                client.interrupt()
                cursor_state = cursor_snapshot(client)
                if args.watch_registries:
                    cursor_state["object_registries"] = registry_snapshot(client)
            except (OSError, ValueError, RuntimeError) as exc:
                cursor_state = {"error": str(exc)}
            hits.append({"action": label, "pc": None,
                         "cursor_snapshot": cursor_state})
            client.cont()
        result = {
            "file": ASH_UNI.name,
            "section": 18,
            "mode": 2,
            "file_block_candidate": 3,
            "section18_runtime_base": hex(sec18_base) if sec18_base is not None else None,
            "entries": target_info,
            "hits": hits,
        }
        if force_win_info is not None:
            result["force_win"] = force_win_info
        encoded = json.dumps(result, indent=2)
        print(encoded)
        if args.json_output:
            args.json_output.write_text(encoded + "\n", encoding="utf-8")
        return 0
    finally:
        if client is not None:
            for name, address in descriptor_watches.items():
                try:
                    client.remove_write_watch(address, 4)
                except Exception:
                    pass
            for address, length in watches:
                try:
                    client.remove_read_watch(address, length)
                except Exception:
                    pass
            if consumer_breakpoint:
                try:
                    client.remove_exec_breakpoint(0x8C0E82D0)
                except Exception:
                    pass
            if category_breakpoint:
                try:
                    client.remove_exec_breakpoint(0x8C0E4660)
                except Exception:
                    pass
            if queue_breakpoint:
                try:
                    client.remove_exec_breakpoint(0x8C0E84EA)
                except Exception:
                    pass
            for address in entry_breakpoints:
                try:
                    client.remove_exec_breakpoint(address)
                except Exception:
                    pass
            if resolver_breakpoint:
                try:
                    client.remove_exec_breakpoint(0x8C0BCD48)
                except Exception:
                    pass
            for address in object_breakpoints:
                try:
                    client.remove_exec_breakpoint(address)
                except Exception:
                    pass
            for address in upstream_breakpoints:
                try:
                    client.remove_exec_breakpoint(address)
                except Exception:
                    pass
            try:
                client.interrupt()
            except Exception:
                pass
            client.close()
        for child in children:
            child.terminate()
        for child in children:
            try:
                child.wait(timeout=2)
            except subprocess.TimeoutExpired:
                child.kill()


if __name__ == "__main__":
    raise SystemExit(main())
