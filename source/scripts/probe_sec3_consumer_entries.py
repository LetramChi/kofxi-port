#!/usr/bin/env python3
"""Capture entry arguments of the still-unobserved Sec3 consumers.

This probe complements ``probe_sec3_reads.py``.  A read watch can miss a
consumer when the selected record is indirect or when the routine exits
before touching the candidate subtable.  Execution breakpoints at the
Ghidra-confirmed consumer entries answer the narrower question: did one of
the pending Sec3 routes execute, and with which SH-4 arguments?

The capture is deliberately descriptive.  It does not infer an action name
or a Sec3 index from register values; those mappings remain hypotheses until
the caller and runtime descriptor are correlated.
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
P1_PLAYER = 0x8C196D3C
P2_PLAYER = 0x8C19978C
P2_TEAM = 0x8C27CD4C
PLAYER_TABLE_PTR = 0x8C217FD0
PLAYER_OBJECT_MIN = 0x8C190000
PLAYER_OBJECT_MAX = 0x8C1C0000
CATEGORY_CALLER = 0x8C07F724
CATEGORY_RESOLVER_ENTRY = 0x8C07A3E2
CATEGORY_RESOLVER_RETURN = 0x8C07F756
CATEGORY_CALLSITE = 0x8C07FC16
RUNTIME_INDIRECT_TARGETS = {
    0x8C07F784: "category_resolver",
    0x8C07F84C: "sec3_getter_or_parameter_resolver",
    0x8C07FCA4: "category_consumer",
}
RUNTIME_OFFSET_POOLS = {
    0x8C07F77E: "category_state_offset",
}
CATEGORY_STATE_OFFSET = 0xDC
SEC3_11_CALLSITE = 0x8C0CAD92
ROSTER_STATE_GLOBAL = 0x8C27CB98
ROSTER_STATE_MACHINE = 0x8C0CA0C8
ROSTER_REGISTER_CALLSITE = 0x8C0C9FF8
ROSTER_DEMO_SETUP = 0x8C0C9FB8
ROSTER_GAME_SETUP = 0x8C0CA038
ROSTER_DEMO_STATE_CALLSITE = 0x8C0C9FB6
ROSTER_GAME_STATE_CALLSITE = 0x8C0CA042
ROSTER_GAME_REGISTER_CALLSITE = 0x8C0CA07A
ROSTER_SCENE_STATE_SETTER = 0x8C0950CC
ROSTER_UPSTREAM_LEADER_SELECT = 0x8C0699BC
ROSTER_UPSTREAM_EVENT_GATE = 0x8C06E0F2
ROSTER_UPSTREAM_CHARA_PARENT = 0x8C066992
ROSTER_UPSTREAM_CHARA_SETUP = 0x8C0669EE
ROSTER_UPSTREAM_PLAYER_SELECT = 0x8C0EA218
ROSTER_UPSTREAM_PLAYER_SELECT_TASK = 0x8C0EA2C4
ROSTER_UPSTREAM_PLAYER_SELECT_NEXT = 0x8C0EA364
PLAYER_SELECT_STATE = 0x8C369956
ROSTER_UPSTREAM_REGISTER = 0x8C07A118
ROSTER_UPSTREAM_REGISTER_ALT = 0x8C07A156
ARCADE_FOLLOWUP_CALLBACKS = {
    0x8C0EA3AC: "arcade_after_player_select",
    0x8C0EA44C: "arcade_resource_wait",
    0x8C0EA498: "arcade_resource_complete",
    0x8C0EAB7C: "arcade_order_or_leader_setup",
    0x8C0EAC68: "arcade_order_task_gate",
    0x8C0EACCC: "arcade_order_task_complete",
    0x8C0E978C: "arcade_scene_0100_setup",
    0x8C0E9838: "arcade_scene_0100_wait",
    0x8C0E98EC: "arcade_scene_0100_complete",
    0x8C0C9FAC: "game_play_demo_setup",
    0x8C0CA038: "game_play_setup",
    0x8C0698A8: "leader_select_setup",
    0x8C069A84: "leader_select_wait",
    0x8C069AB0: "leader_select_complete",
}
# These two callbacks run every frame while waiting for a resource.  Leaving
# them as execution breakpoints can starve the producer that sets 0x8C217544.
ARCADE_FOLLOWUP_ENTRY_CALLBACKS = set(ARCADE_FOLLOWUP_CALLBACKS) - {
    0x8C0EA44C,
    0x8C0E9838,
}
SCENE_SELECTOR = 0x8C0CD84C
SCENE_DISPATCHER = 0x8C0CD9C4
SCENE_SELECTOR_CALLSITE = 0x8C0CBB56
SCENE_TASK_UPDATE = 0x8C0CB978
SCENE_PRELOADER = 0x8C0CBA64
SCENE_TASK_SETUP = 0x8C0CB790
SCENE_TASK_SETUP_BRANCH = 0x8C0CB7C6
SCENE_TASK_SETUP_REGISTER = 0x8C0CB954
SCENE_TASK_TRANSITION = 0x8C0CB596
SCENE_TRANSITION_SETUP = 0x8C0CAEE0
SCENE_TASK_REGISTER = 0x8C079B32
SCENE_TRANSITION_STATE = 0x8C27CB64
SCENE_TRANSITION_COUNT = 0x8C27CB90
RESOURCE_READY_FLAG = 0x8C217544
CPU_CONTROL_FLAGS = 0x8C35AB38
# 0x400 is the debug-menu CP/Center Point marker.  Cpu Select is bit 19.
CPU_SELECT_BIT = 0x00080000
# The selector result is in r0 at this point, immediately before the case
# branches.  These are indirect-call sites in the eight dispatcher families.
SCENE_SELECTOR_RESULT = 0x8C0CDA06
SCENE_DISPATCH_CALLS = {
    0x8C0CDA52: "scene_case_0",
    0x8C0CDA64: "scene_case_1",
    0x8C0CDA96: "scene_case_2_flags_a",
    0x8C0CDAA0: "scene_case_2_flags_b",
    0x8C0CDAAA: "scene_case_2",
    0x8C0CDABC: "scene_case_3",
    0x8C0CDB02: "scene_case_6",
    0x8C0CDB08: "scene_case_4",
    0x8C0CDB0E: "scene_case_4_aux",
    0x8C0CDB20: "scene_case_7_or_default",
}
SCENE_CALLBACK_POOLS = {
    0x8C0CB9F4: "task_update_callback_literal",
    0x8C0CBA5C: "preloader_callback_literal",
    0x8C0CBB98: "selector_function_pointer",
    0x8C0CBBA0: "preloader_registration_function_pointer",
    0x8C0CDAD8: "primary_scene_registration_function_pointer",
    0x8C0CDB7C: "secondary_scene_registration_function_pointer",
}
# This literal is populated when the game image has finished loading.  Before
# that point a cold boot can overwrite software breakpoints while MPR/DMA is
# still copying the executable into SH-4 RAM.
BOOT_CODE_SIGNATURE_ADDRESS = 0x8C0CADD4
BOOT_CODE_SIGNATURE = bytes.fromhex("84 d2 0b 8c")
TRANSITION_FAMILY_CALLERS = {
    0x8C07FFD8: "transition_family_optional_probe",
    0x8C080120: "transition_family_main_route",
    0x8C0803D8: "transition_family_parallel_0",
    0x8C080488: "transition_family_parallel_1",
    0x8C080534: "transition_family_parallel_2",
    0x8C0805E0: "transition_family_parallel_3",
    0x8C080764: "transition_family_indirect_parallel",
    0x8C080842: "transition_family_special_state",
    0x8C080CD0: "transition_family_aux_0",
    0x8C080D10: "transition_family_aux_1",
    0x8C080D84: "transition_family_aux_2",
    0x8C080DD0: "transition_family_aux_3",
    0x8C080E08: "transition_family_aux_4",
}
sys.path.insert(0, str(DEBUGGER))

from gdb_client import GdbClient  # noqa: E402
from pad_seq import PadSeq  # noqa: E402


CONSUMERS = {
    1: (0x8C0BCF8C, "combat_get_parameter_byte"),
    7: (0x8C0BD39E, "combat_get_counted_parameter"),
    8: (0x8C0BD39E, "combat_get_counted_parameter"),
    9: (0x8C0BD39E, "combat_get_counted_parameter"),
    10: (0x8C0BD39E, "combat_get_counted_parameter"),
    11: (0x8C0BD284, "combat_get_first_parameter_word"),
    12: (0x8C0BD718, "combat_get_bounded_parameter_word"),
}


def parse_int(value: str) -> int:
    return int(value, 0)


def selected_transition_family_callers(spec: str) -> set[int]:
    if spec == "all":
        return set(TRANSITION_FAMILY_CALLERS)
    selected = {parse_int(value) for value in spec.split(",") if value}
    unknown = selected - set(TRANSITION_FAMILY_CALLERS)
    if unknown:
        raise ValueError(f"callers de transición desconocidos: {[hex(value) for value in sorted(unknown)]}")
    return selected


def assert_free(port: int) -> None:
    try:
        sock = socket.create_connection(("127.0.0.1", port), timeout=0.25)
    except OSError:
        return
    sock.close()
    raise RuntimeError(f"GDB {port} ya está ocupado")


def wait_for_port(port: int, timeout: float = 20.0) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=0.3):
                return
        except OSError:
            time.sleep(0.1)
    raise TimeoutError(f"GDB {port} no abrió en {timeout:g}s")


def wait_for_code_image(client: GdbClient, timeout: float = 40.0) -> dict[str, object]:
    """Wait until the cold-boot game image has replaced the pre-load RAM."""
    deadline = time.monotonic() + timeout
    attempts = 0
    while time.monotonic() < deadline:
        attempts += 1
        try:
            observed = client.read_mem(BOOT_CODE_SIGNATURE_ADDRESS,
                                       len(BOOT_CODE_SIGNATURE))
        except (OSError, ValueError, RuntimeError):
            observed = b""
        if observed == BOOT_CODE_SIGNATURE:
            return {
                "address": hex(BOOT_CODE_SIGNATURE_ADDRESS),
                "expected": BOOT_CODE_SIGNATURE.hex(),
                "observed": observed.hex(),
                "polls": attempts,
            }
        client.cont()
        time.sleep(0.25)
        client.interrupt()
    raise TimeoutError(
        f"no apareció la firma de código en {BOOT_CODE_SIGNATURE_ADDRESS:#x} "
        f"en {timeout:g}s"
    )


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


def action_sequence(transition_input: bool, tag_input: bool = False,
                    combat_inputs: bool = False,
                    player_select: bool = False) -> list[tuple[str, str]]:
    actions = [("neutral", "NEUTRAL")]
    if player_select:
        actions += [
            ("wait-attract", "WAIT:1.0"),
            ("coin", "BTN_SELECT"),
            ("wait-after-coin", "WAIT:0.5"),
            ("start", "BTN_START"),
            ("wait-after-start", "WAIT:3.0"),
            ("start-again", "BTN_START"),
            ("wait-after-start-again", "WAIT:2.0"),
            ("menu-confirm", "BTN_NORTH"),
            ("wait-after-confirm", "WAIT:1.0"),
            ("menu-confirm-start", "BTN_START"),
            ("wait-before-roster", "WAIT:2.0"),
            ("menu-right", "HAT:RIGHT"),
            ("wait-before-roster-confirm", "WAIT:0.5"),
            ("roster-confirm", "BTN_NORTH"),
        ]
    elif transition_input:
        actions += [
            ("coin", "BTN_SELECT"),
            ("start", "BTN_START"),
            ("start-again", "BTN_START"),
            ("menu-right", "HAT:RIGHT"),
            ("menu-left", "HAT:LEFT"),
            ("menu-confirm", "BTN_NORTH"),
            ("menu-confirm-start", "BTN_START"),
        ]
    actions += [
        ("forward", "HAT:RIGHT"),
        ("back", "HAT:LEFT"),
        ("down", "HAT:DOWN"),
        ("jump", "HAT:UP"),
        ("close-lk", "BTN_SOUTH"),
        ("close-lp", "BTN_NORTH"),
        ("special", "BTN_WEST"),
        ("heavy-special", "BTN_EAST"),
    ]
    if tag_input:
        actions.append(("tag-p2", "TAG_P2"))
    if combat_inputs:
        actions += [
            ("walk-back-hold", "WALK_BACK"),
            ("standing-lp", "BTN_NORTH"),
            ("standing-lk", "BTN_SOUTH"),
            ("crouching-lp", "CROUCH_LP"),
            ("crouching-lk", "CROUCH_LK"),
            ("floreal", "FLOREAL"),
            ("messidor", "MESSIDOR"),
            ("jumping-lk", "JUMP_LK"),
        ]
    return actions


def send_action(pad: PadSeq, command: str) -> None:
    if command.startswith("WAIT:"):
        time.sleep(float(command.split(":", 1)[1]))
    elif command.startswith("OBSERVE:"):
        pass
    elif command.startswith("BTN_"):
        pad.send(f"{command}:1")
        time.sleep(0.06)
        pad.send(f"{command}:0")
    elif command == "WALK_BACK":
        pad.send("HAT:LEFT")
        time.sleep(0.55)
        pad.send("HAT:NEUTRAL")
    elif command in ("CROUCH_LP", "CROUCH_LK"):
        pad.send("HAT:DOWN")
        time.sleep(0.15)
        send_action(pad, "BTN_NORTH" if command.endswith("LP") else "BTN_SOUTH")
        pad.send("HAT:NEUTRAL")
    elif command in ("FLOREAL", "MESSIDOR"):
        pad.send("HAT:LEFT" if command == "FLOREAL" else "HAT:RIGHT")
        time.sleep(0.22)
        send_action(pad, "BTN_WEST" if command == "FLOREAL" else "BTN_NORTH")
        pad.send("HAT:NEUTRAL")
    elif command == "JUMP_LK":
        pad.send("HAT:UP")
        time.sleep(0.32)
        send_action(pad, "BTN_SOUTH")
        pad.send("HAT:NEUTRAL")
    else:
        pad.send(command)


def send_tag(pad: PadSeq) -> None:
    pad.send("BTN_SOUTH:1")
    pad.send("BTN_EAST:1")
    time.sleep(0.08)
    pad.send("BTN_SOUTH:0")
    pad.send("BTN_EAST:0")


def write_ko_setup(client: GdbClient) -> dict[str, str]:
    """Make the active P2 point one hit away, matching the context probe."""
    point = client.read_mem(P2_TEAM + 0x03, 1)[0]
    if point > 2:
        raise ValueError(f"P2 point inválido: {point}")
    health = P2_TEAM + 0x150 + point * 0x20 + 0x04
    visible = P2_TEAM + 0x150 + point * 0x20 + 0x06
    client.write_mem(health, struct.pack("<H", 1))
    client.write_mem(visible, struct.pack("<H", 1))
    p1_object = resolve_active_player(client, P1_PLAYER)
    p2_object = resolve_active_player(client, P2_PLAYER, exclude=p1_object)
    opponent_x = struct.unpack_from("<H", client.read_mem(p2_object, 2))[0]
    player_x = (opponent_x - 48) & 0xFFFF
    for offset in (0x000, 0x00A, 0x00E, 0x012, 0x03C):
        client.write_mem(p1_object + offset, struct.pack("<H", player_x))
    return {
        "point_slot": str(point),
        "health_address": hex(health),
        "visible_health_address": hex(visible),
        "p1_position": hex(player_x),
        "p2_position": hex(opponent_x),
        "p1_object": hex(p1_object),
        "p2_object": hex(p2_object),
    }


def resume_after_memory_stop(client: GdbClient) -> None:
    """Leave a GDB memory stop by executing one instruction before `continue`.

    The patched Flycast GDB server can otherwise retain the halted SH-4 after
    an interrupt followed by an `M` packet, even though the client has sent
    `c`.  Stepping once makes the resume boundary explicit and is harmless for
    the disposable runtime probes.
    """
    try:
        client.step(timeout=2.0)
    except (OSError, TimeoutError, socket.timeout, ValueError, RuntimeError):
        pass
    client.cont()


def resolve_active_player(client: GdbClient, preferred: int,
                          exclude: int | None = None) -> int:
    """Resolve an active player object, tolerating savestates with remapped bases."""
    try:
        client.read_mem(preferred, 2)
        return preferred
    except (OSError, ValueError, RuntimeError):
        pass
    try:
        data = client.read_mem(preferred, 0x300)
        if (len(data) >= 0x204
                and struct.unpack_from("<I", data, 0x200)[0] >> 24 == 0x8C):
            return preferred
    except (OSError, ValueError, RuntimeError):
        pass
    table = client.read_mem(PLAYER_TABLE_PTR, 12 * 4)
    candidates = []
    for (base,) in struct.iter_unpack("<I", table):
        if not (PLAYER_OBJECT_MIN <= base < PLAYER_OBJECT_MAX) or base == exclude:
            continue
        try:
            data = client.read_mem(base, 0x300)
        except (OSError, ValueError, RuntimeError):
            continue
        if len(data) < 0x204:
            continue
        facing = data[0x8C]
        anim_ptr = struct.unpack_from("<I", data, 0x200)[0]
        if facing in (0, 2) and anim_ptr >> 24 == 0x8C:
            candidates.append(base)
    if len(candidates) == 1:
        return candidates[0]
    if candidates:
        return candidates[0]
    raise RuntimeError(f"no se pudo resolver jugador activo, preferred={preferred:#x}")


def force_win_setup(client: GdbClient) -> dict[str, str]:
    """Request the normal KO path by clearing P2 active/visible health."""
    team = client.read_mem(P2_TEAM, 0x1B0)
    point = team[3]
    if point > 2:
        raise ValueError(f"P2 point inválido: {point}")
    health = P2_TEAM + 0x150 + point * 0x20 + 0x04
    visible = health + 2
    original = client.read_mem(health, 4)
    client.write_mem(health, b"\0\0\0\0")
    return {
        "point_slot": str(point),
        "health_address": hex(health),
        "visible_health_address": hex(visible),
        "original_health_bytes": original.hex(),
        "health_bytes_after_write": client.read_mem(health, 4).hex(),
    }


def force_roster_init_state(client: GdbClient) -> dict[str, str]:
    """Put the roster state machine back at state 1 for one disposable run."""
    original = client.read_mem(ROSTER_STATE_GLOBAL, 4)
    client.write_mem(ROSTER_STATE_GLOBAL, struct.pack("<I", 1))
    updated = client.read_mem(ROSTER_STATE_GLOBAL, 4)
    return {
        "address": hex(ROSTER_STATE_GLOBAL),
        "original": original.hex(),
        "forced": "01000000",
        "readback": updated.hex(),
    }


def consumer_for_pc(pc: int) -> tuple[int | None, str | None]:
    matches = [(index, name) for index, (address, name) in CONSUMERS.items()
               if address == pc]
    if not matches:
        return None, None
    # Several indices intentionally share 0x8C0BD39E.  The probe records the
    # complete list; no index is guessed here.
    return matches[0][0], matches[0][1]


def read_runtime_indirect_targets(client: GdbClient) -> dict[str, str]:
    targets = {}
    for address, name in RUNTIME_INDIRECT_TARGETS.items():
        raw = client.read_mem(address, 4)
        targets[name] = {
            "pool_address": hex(address),
            "target": hex(struct.unpack("<I", raw)[0]),
        }
    return targets


def read_runtime_offset_pools(client: GdbClient) -> dict[str, str]:
    pools = {}
    for address, name in RUNTIME_OFFSET_POOLS.items():
        raw = client.read_mem(address, 2)
        pools[name] = {
            "pool_address": hex(address),
            "value": hex(struct.unpack("<H", raw)[0]),
        }
    return pools


def read_scene_callback_pools(client: GdbClient) -> dict[str, dict[str, str]]:
    pools = {}
    for address, name in SCENE_CALLBACK_POOLS.items():
        raw = client.read_mem(address, 4)
        pools[name] = {
            "pool_address": hex(address),
            "target": hex(struct.unpack("<I", raw)[0]),
        }
    return pools


def force_category_source(client: GdbClient, low_bits: int) -> dict[str, dict[str, str]]:
    """Temporarily force object+0xDC low bits; the emulator process is disposable."""
    if low_bits not in (2, 3):
        raise ValueError("la categoría forzada debe ser 2 o 3")
    changes = {}
    for name, base in (("P1", P1_PLAYER), ("P2", P2_PLAYER)):
        address = base + CATEGORY_STATE_OFFSET
        original = struct.unpack("<I", client.read_mem(address, 4))[0]
        value = (original & ~0x3) | low_bits
        client.write_mem(address, struct.pack("<I", value))
        changes[name] = {
            "address": hex(address),
            "original": hex(original),
            "forced": hex(value),
        }
    return changes


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--no-autoload", action="store_true",
                    help="arranca desde reset y observa boot/attract sin savestate")
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3277")))
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--boot-code-timeout", type=float, default=40.0,
                    help="segundos para esperar la imagen antes de armar breakpoints")
    ap.add_argument("--window", type=float, default=0.8)
    ap.add_argument("--transition-input", action="store_true",
                    help="añade coin/start y navegación de menús")
    ap.add_argument("--player-select-input", action="store_true",
                    help="usa la secuencia temporizada conocida para llegar a Player Select")
    ap.add_argument("--coin-start-only", action="store_true",
                    help="envía sólo crédito y START; deja la primera pantalla arcade intacta")
    ap.add_argument("--start-only", action="store_true",
                    help="no inserta crédito; envía únicamente START desde el savestate")
    ap.add_argument("--interactive-input", action="store_true",
                    help="lee comandos de input desde stdin usando la conexión P1 persistente")
    ap.add_argument("--cpu-select-before-run", action="store_true",
                    help="activa Cpu Select antes de reanudar el estado y no durante la pelea")
    ap.add_argument("--coin-start-followup", action="store_true",
                    help="coin+START, espera la instalación del selector y navega una confirmación")
    ap.add_argument("--selector-wait-seconds", type=float, default=20.0,
                    help="espera después de coin+START antes de navegar el selector")
    ap.add_argument("--followup-wait-seconds", type=float, default=30.0,
                    help="espera después de la navegación del selector")
    ap.add_argument("--confirm-delay", type=float, default=0.5,
                    help="espera después de RIGHT antes de confirmar")
    ap.add_argument("--confirm-retries", type=int, default=1,
                    help="cantidad de pulsaciones NORTH de confirmación")
    ap.add_argument("--idle-input", action="store_true",
                    help="no envía botones; deja correr attract/demo durante la ventana")
    ap.add_argument("--idle-seconds", type=float, default=30.0,
                    help="duración de --idle-input")
    ap.add_argument("--post-wait-seconds", type=float, default=0.0,
                    help="observa este tiempo después de completar la secuencia")
    ap.add_argument("--tag-input", action="store_true",
                    help="intenta tag-out de P2 al final de la secuencia")
    ap.add_argument("--combat-inputs", action="store_true",
                    help="añade normales, crouch, salto y command normals")
    ap.add_argument("--ko-input", action="store_true",
                    help="deja P2 a 1 de vida y ejecuta el botón elegido al final")
    ap.add_argument("--force-win", action="store_true",
                    help="pone a cero la vida activa/visible de P2 antes de la secuencia")
    ap.add_argument("--force-roster-init", action="store_true",
                    help="fuerza el estado global de roster a 1 después de cargar")
    ap.add_argument("--ko-button", choices=("BTN_SOUTH", "BTN_NORTH", "BTN_WEST", "BTN_EAST"),
                    default="BTN_SOUTH",
                    help="botón usado por --ko-input")
    ap.add_argument("--force-category-source", type=int, choices=(2, 3),
                    help="fuerza temporalmente los bits bajos de P1/P2 object+0xDC")
    ap.add_argument("--entries", default="1,7,8,9,10,11,12",
                    help="índices pendientes (varios pueden compartir consumidor)")
    ap.add_argument("--watch-category-caller", action="store_true",
                    help="captura caller y callsite 0x8C07FC16 antes del consumidor")
    ap.add_argument("--watch-category-resolver", action="store_true",
                    help="captura entrada y retorno del resolvedor 0x8C07A3E2")
    ap.add_argument("--watch-independent-callers", action="store_true",
                    help="captura el callsite Ghidra de Sec3[11] en roster init")
    ap.add_argument("--watch-roster-state-machine", action="store_true",
                    help="captura la entrada de la máquina de estado de roster")
    ap.add_argument("--watch-roster-registration", action="store_true",
                    help="captura el registro del callback de roster")
    ap.add_argument("--watch-roster-setups", action="store_true",
                    help="captura preparadores GAME_PLAY_DEMO y GAME_PLAY")
    ap.add_argument("--watch-roster-upstream", action="store_true",
                    help="captura rutas LEADER_SELECT y gate de evento que registran roster")
    ap.add_argument("--watch-player-select-tasks", action="store_true",
                    help="incluye callbacks por frame de Player Select (puede ralentizar GDB)")
    ap.add_argument("--watch-player-select-next", action="store_true",
                    help="captura el callback posterior al temporizador de Player Select")
    ap.add_argument("--watch-arcade-followup", action="store_true",
                    help="captura callbacks posteriores a scene state 0100 y GAME_PLAY")
    ap.add_argument("--watch-player-state-writes", action="store_true",
                    help="captura stores al estado RAM 0x8C369956")
    ap.add_argument("--watch-scene-dispatch", action="store_true",
                    help="captura selector y dispatch indirecto de escenas UNI")
    ap.add_argument("--watch-transition-state-writes", action="store_true",
                    help="captura escrituras al estado y contador de transición UNI")
    ap.add_argument("--watch-resource-flag-writes", action="store_true",
                    help="captura escrituras a la bandera de recursos 0x8C217544")
    ap.add_argument("--watch-transition-families", action="store_true",
                    help="captura los callers de familias de transición recuperados en Ghidra")
    ap.add_argument("--transition-family-addresses", default="all",
                    help="filtro hexadecimal separado por comas para --watch-transition-families")
    ap.add_argument("--rom", type=pathlib.Path, default=ROM)
    ap.add_argument("--json-output", type=pathlib.Path)
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    actions = ([('interactive', 'INTERACTIVE')]
               if args.interactive_input else
               ([('idle', f'WAIT:{args.idle_seconds}')]
               if args.idle_input else
               ([('neutral', 'NEUTRAL'), ('wait-attract', 'WAIT:1.0'),
                 ('start-only', 'BTN_START'), ('post-wait',
                                               f'OBSERVE:{args.post_wait_seconds or 30.0}')]
                if args.start_only else
               ([('neutral', 'NEUTRAL'), ('wait-attract', 'WAIT:1.0'),
                 ('coin', 'BTN_SELECT'), ('wait-after-coin', 'WAIT:0.5'),
                 ('start', 'BTN_START'), ('post-wait',
                                         f'OBSERVE:{args.post_wait_seconds or 30.0}')]
                if args.coin_start_only else
               ([('neutral', 'NEUTRAL'), ('wait-attract', 'WAIT:1.0'),
                 ('coin', 'BTN_SELECT'), ('wait-after-coin', 'WAIT:0.5'),
                 ('start', 'BTN_START'), ('wait-selector-install',
                                          f'WAIT:{args.selector_wait_seconds}'),
                 ('move-right', 'HAT:RIGHT'),
                 ('wait-before-confirm', f'WAIT:{args.confirm_delay}'),
                 ('neutral-before-confirm', 'NEUTRAL')]
                + [(f'confirm-{index + 1}', 'BTN_NORTH')
                   for index in range(max(1, args.confirm_retries))]
                + [('post-wait',
                    f'OBSERVE:{args.post_wait_seconds or args.followup_wait_seconds}')]
                if args.coin_start_followup else
                action_sequence(args.transition_input, args.tag_input, args.combat_inputs,
                               args.player_select_input))))))
    if args.ko_input:
        actions.append((f"ko-{args.ko_button.lower()}", f"KO:{args.ko_button}"))
    if args.post_wait_seconds > 0 and not (
            args.interactive_input or args.start_only or args.coin_start_only
            or args.coin_start_followup):
        actions.append(("post-wait", f"OBSERVE:{args.post_wait_seconds}"))

    entries = [parse_int(value) for value in args.entries.split(",") if value]
    invalid = [entry for entry in entries if entry not in CONSUMERS]
    if invalid:
        raise ValueError(f"índices Sec3 sin consumidor configurado: {invalid}")
    assert_free(args.gdb_port)
    for side in ("P1", "P2"):
        remove_stale_pad(side)

    children: list[subprocess.Popen] = []
    client = None
    pad = None
    tag_pad = None
    ko_setup = None
    player_state_watch_armed = False
    transition_state_watches_armed = False
    resource_flag_watch_armed = False
    transition_family_addresses = selected_transition_family_callers(
        args.transition_family_addresses)
    addresses = sorted(
        {CONSUMERS[index][0] for index in entries}
        | ({CATEGORY_CALLER, CATEGORY_CALLSITE}
           if args.watch_category_caller else set())
        | ({CATEGORY_RESOLVER_ENTRY, CATEGORY_RESOLVER_RETURN}
           if args.watch_category_resolver else set())
        | ({SEC3_11_CALLSITE} if args.watch_independent_callers else set())
        | ({ROSTER_STATE_MACHINE} if args.watch_roster_state_machine else set())
        | ({ROSTER_REGISTER_CALLSITE} if args.watch_roster_registration else set())
        | ({ROSTER_DEMO_SETUP, ROSTER_GAME_SETUP,
            ROSTER_DEMO_STATE_CALLSITE, ROSTER_GAME_STATE_CALLSITE,
            ROSTER_SCENE_STATE_SETTER,
            ROSTER_GAME_REGISTER_CALLSITE}
           if args.watch_roster_setups else set())
        | ({ROSTER_UPSTREAM_LEADER_SELECT, ROSTER_UPSTREAM_EVENT_GATE,
            ROSTER_UPSTREAM_CHARA_PARENT, ROSTER_UPSTREAM_CHARA_SETUP,
            ROSTER_UPSTREAM_PLAYER_SELECT,
            ROSTER_UPSTREAM_REGISTER, ROSTER_UPSTREAM_REGISTER_ALT}
           if args.watch_roster_upstream else set())
        | ({ROSTER_UPSTREAM_PLAYER_SELECT_TASK}
           if args.watch_player_select_tasks else set())
        | ({ROSTER_UPSTREAM_PLAYER_SELECT_NEXT}
           if args.watch_player_select_next else set())
        | (ARCADE_FOLLOWUP_ENTRY_CALLBACKS
           if args.watch_arcade_followup else set())
        | ({SCENE_TASK_REGISTER, SCENE_TASK_UPDATE, SCENE_PRELOADER,
            SCENE_TASK_TRANSITION, SCENE_TASK_SETUP, SCENE_TASK_SETUP_BRANCH,
            SCENE_TASK_SETUP_REGISTER, SCENE_TRANSITION_SETUP,
            SCENE_SELECTOR,
            SCENE_SELECTOR_CALLSITE, SCENE_DISPATCHER,
            SCENE_SELECTOR_RESULT}
           | set(SCENE_DISPATCH_CALLS)
           if args.watch_scene_dispatch else set())
        | (transition_family_addresses
           if args.watch_transition_families else set())
    )
    result = {
        "file": "0004_0000.UNI",
        "section": 3,
        "savestate_slot": args.slot,
        "autoload": not args.no_autoload,
        "entries_requested": entries,
        "consumer_breakpoints": [
            {"address": hex(address),
             "indices": [index for index in entries if CONSUMERS[index][0] == address],
             "name": ("sec3_category_caller"
                      if address == CATEGORY_CALLER else
                      "sec3_category_resolver_entry"
                      if address == CATEGORY_RESOLVER_ENTRY else
                      "sec3_category_resolver_return"
                      if address == CATEGORY_RESOLVER_RETURN else
                      "sec3_11_roster_callsite"
                      if address == SEC3_11_CALLSITE else
                      "roster_state_machine"
                      if address == ROSTER_STATE_MACHINE else
                      "roster_callback_registration"
                      if address == ROSTER_REGISTER_CALLSITE else
                      "roster_demo_setup"
                      if address == ROSTER_DEMO_SETUP else
                      "roster_game_setup"
                      if address == ROSTER_GAME_SETUP else
                      "roster_demo_state_callsite"
                      if address == ROSTER_DEMO_STATE_CALLSITE else
                      "roster_game_state_callsite"
                      if address == ROSTER_GAME_STATE_CALLSITE else
                      "roster_scene_state_setter"
                      if address == ROSTER_SCENE_STATE_SETTER else
                      "roster_game_registration"
                      if address == ROSTER_GAME_REGISTER_CALLSITE else
                      "roster_upstream_leader_select"
                      if address == ROSTER_UPSTREAM_LEADER_SELECT else
                      "roster_upstream_event_gate"
                      if address == ROSTER_UPSTREAM_EVENT_GATE else
                      "roster_upstream_chara_parent"
                      if address == ROSTER_UPSTREAM_CHARA_PARENT else
                      "roster_upstream_chara_setup"
                      if address == ROSTER_UPSTREAM_CHARA_SETUP else
                      "roster_upstream_player_select"
                      if address == ROSTER_UPSTREAM_PLAYER_SELECT else
                      "roster_upstream_player_select_task"
                      if address == ROSTER_UPSTREAM_PLAYER_SELECT_TASK else
                      "roster_upstream_player_select_next"
                      if address == ROSTER_UPSTREAM_PLAYER_SELECT_NEXT else
                      ARCADE_FOLLOWUP_CALLBACKS[address]
                      if address in ARCADE_FOLLOWUP_CALLBACKS else
                      "roster_upstream_register"
                      if address == ROSTER_UPSTREAM_REGISTER else
                      "roster_upstream_register_alt"
                      if address == ROSTER_UPSTREAM_REGISTER_ALT else
                      "uni_scene_selector"
                      if address == SCENE_SELECTOR else
                      "uni_scene_selector_callsite"
                      if address == SCENE_SELECTOR_CALLSITE else
                      "uni_scene_dispatcher"
                      if address == SCENE_DISPATCHER else
                      "uni_scene_selector_result"
                      if address == SCENE_SELECTOR_RESULT else
                      "uni_scene_task_update"
                      if address == SCENE_TASK_UPDATE else
                      "uni_scene_preloader"
                      if address == SCENE_PRELOADER else
                      "uni_scene_task_setup"
                      if address == SCENE_TASK_SETUP else
                      "uni_scene_task_transition"
                      if address == SCENE_TASK_TRANSITION else
                      "uni_scene_transition_setup"
                      if address == SCENE_TRANSITION_SETUP else
                      "uni_scene_task_setup_branch"
                      if address == SCENE_TASK_SETUP_BRANCH else
                      "uni_scene_task_setup_register_callsite"
                      if address == SCENE_TASK_SETUP_REGISTER else
                      "uni_scene_task_register"
                      if address == SCENE_TASK_REGISTER else
                      SCENE_DISPATCH_CALLS[address]
                      if address in SCENE_DISPATCH_CALLS else
                      "sec3_category_callsite"
                      if address == CATEGORY_CALLSITE else
                      TRANSITION_FAMILY_CALLERS.get(address) or
                      next(name for index, (candidate, name) in CONSUMERS.items()
                           if index in entries and candidate == address))}
            for address in addresses
        ],
        "scope": "bounded execution-entry probe; no subindex inferred from shared consumers",
        "runtime_indirect_targets": {},
        "runtime_offset_pools": {},
        "scene_callback_pools": {},
        "forced_category_source": None,
        "force_win": None,
        "force_roster_init": None,
        "boot_code_signature": None,
        "actions": [{"label": label, "command": command}
                    for label, command in actions],
        "hits": [],
    }
    try:
        child_output = subprocess.DEVNULL if args.quiet else None
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD_DAEMON), side], cwd=DEBUGGER,
                start_new_session=True, stdout=child_output, stderr=child_output))
            time.sleep(0.2)
        config = (
            "config:Debug.GDBEnabled=yes,"
            "config:Debug.GDBWaitForConnection=no,"
            f"config:Dreamcast.AutoLoadState={'no' if args.no_autoload else 'yes'},"
            f"config:Dreamcast.SavestateSlot={args.slot},"
            f"config:Debug.GDBPort={args.gdb_port}"
        )
        children.append(subprocess.Popen(
            [str(DEBUGGER / "flycast-gdb"), "-config", config, str(args.rom)],
            cwd=DEBUGGER, start_new_session=True,
            stdout=child_output, stderr=child_output))
        if args.no_autoload:
            wait_for_port(args.gdb_port)
        else:
            # Autoload can expose the port slightly after the emulator
            # process starts.  Waiting on the socket also makes settle=0 a
            # valid early-attach mode instead of racing GDB startup.
            wait_for_port(args.gdb_port)
            time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        client.cont()
        time.sleep(0.4)
        client.interrupt()
        if args.cpu_select_before_run:
            before = int.from_bytes(client.read_mem(CPU_CONTROL_FLAGS, 4), "little")
            after = before | CPU_SELECT_BIT
            client.write_mem(CPU_CONTROL_FLAGS, after.to_bytes(4, "little"))
            result["cpu_select_before_run"] = {
                "address": hex(CPU_CONTROL_FLAGS),
                "before": hex(before),
                "after": hex(after),
                "option": "Cpu Select",
            }
        if args.no_autoload:
            # The ROM loader can overwrite any software breakpoint installed
            # before the game image is present.  Wait for a stable literal in
            # the loaded image, then arm all logical breakpoints.
            result["boot_code_signature"] = wait_for_code_image(
                client, timeout=args.boot_code_timeout)
        try:
            result["runtime_indirect_targets"] = read_runtime_indirect_targets(client)
            result["runtime_offset_pools"] = read_runtime_offset_pools(client)
            result["scene_callback_pools"] = read_scene_callback_pools(client)
            if args.force_category_source is not None:
                result["forced_category_source"] = force_category_source(
                    client, args.force_category_source)
            if args.force_win:
                result["force_win"] = force_win_setup(client)
            if args.force_roster_init:
                result["force_roster_init"] = force_roster_init_state(client)
        except (OSError, ValueError, RuntimeError) as exc:
            result["runtime_indirect_targets_error"] = str(exc)
        if args.cpu_select_before_run:
            resume_after_memory_stop(client)
        for address in addresses:
            client.insert_exec_breakpoint(address)
        if args.watch_player_state_writes:
            client.insert_write_watch(PLAYER_SELECT_STATE, 1)
            player_state_watch_armed = True
        if args.watch_transition_state_writes:
            client.insert_write_watch(SCENE_TRANSITION_STATE, 2)
            client.insert_write_watch(SCENE_TRANSITION_COUNT, 4)
            transition_state_watches_armed = True
        if args.watch_resource_flag_writes:
            client.insert_write_watch(RESOURCE_READY_FLAG, 1)
            resource_flag_watch_armed = True
        if args.no_autoload:
            client.cont()
            time.sleep(args.settle)
            client.interrupt()
        pad = PadSeq("P1")
        pad.send("HAT:NEUTRAL")
        if args.tag_input:
            tag_pad = PadSeq("P2")
            tag_pad.send("HAT:NEUTRAL")
        if args.ko_input:
            # Prepare the opponent while the restored fight objects are still
            # stable; the final KO action only sends the attack edge.
            ko_setup = write_ko_setup(client)
        client.cont()
        if args.interactive_input:
            # The persistent PadSeq connection is intentionally the only
            # input channel in this mode.  External pad.py connections would
            # block behind the daemon's accepted socket and create the false
            # impression that a button was ignored.
            for line in sys.stdin:
                command = line.strip()
                if not command:
                    continue
                if command.upper() in {"QUIT", "EXIT"}:
                    break
                if command.upper() in {"CPU", "CPU_SELECT"}:
                    # Stop explicitly before RAM access.  The local GDB
                    # server may leave the target halted after servicing an
                    # `m`/`M` packet issued while the SH-4 is running.
                    client.interrupt()
                    flags = int.from_bytes(client.read_mem(CPU_CONTROL_FLAGS, 4), "little")
                    client.write_mem(CPU_CONTROL_FLAGS,
                                     (flags | CPU_SELECT_BIT).to_bytes(4, "little"))
                    result["interactive_cpu_select"] = {
                        "address": hex(CPU_CONTROL_FLAGS),
                        "before": hex(flags),
                        "after": hex(flags | CPU_SELECT_BIT),
                        "option": "Cpu Select",
                    }
                    # GDB memory packets are serviced while the SH-4 is
                    # stopped.  Resume explicitly; otherwise the interactive
                    # CP command freezes the transition screen immediately
                    # after the flag write.
                    resume_after_memory_stop(client)
                    continue
                if command.upper() in {"KO", "KO:BTN_SOUTH"}:
                    # Controlled victory path: alter only the active P2 health
                    # and positions, resume the target, then send one normal
                    # attack edge.  This is intentionally separate from
                    # Cpu Select because it preserves the real arcade route.
                    client.interrupt()
                    result["interactive_ko_setup"] = write_ko_setup(client)
                    resume_after_memory_stop(client)
                    time.sleep(0.2)
                    send_action(pad, "BTN_SOUTH")
                    continue
                send_action(pad, command)
            client.interrupt()
        for label, command in ([] if args.interactive_input else actions):
            if command == "TAG_P2":
                send_tag(tag_pad)
            elif command.startswith("KO:"):
                result["ko_setup"] = ko_setup
                # Match capture_damage_trial.py: let the restored object state
                # settle for a few frames before the hit input edge.
                time.sleep(0.15)
                send_action(pad, command[3:])
            else:
                send_action(pad, command)
            observation_window = (float(command.split(":", 1)[1])
                                  if command.startswith("OBSERVE:") else args.window)
            deadline = time.monotonic() + observation_window
            while time.monotonic() < deadline:
                try:
                    reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
                except (TimeoutError, socket.timeout):
                    break
                if not reply.startswith("S"):
                    break
                regs = client.read_regs()
                # ``read_pc()`` también solicita el paquete completo de
                # registros. Pedirlo antes de ``read_regs()`` podía consumir
                # dos respuestas para un único stop y desincronizar GDB,
                # sobre todo con watchpoints durante cold boot.
                pc = regs[16]
                first_index, name = consumer_for_pc(pc)
                result["hits"].append({
                    "action": label,
                    "pc": hex(pc),
                    "consumer_name": name,
                    "shared_consumer_indices": [index for index in entries
                                                 if CONSUMERS[index][0] == pc],
                    "entry_registers_r0_r7": [hex(value) for value in regs[:8]],
                    "r4": hex(regs[4]), "r5": hex(regs[5]),
                    "r6": hex(regs[6]), "r7": hex(regs[7]),
                    "index_hint": first_index,
                })
                if args.watch_player_state_writes:
                    result["hits"][-1]["player_select_state_after"] = \
                        client.read_mem(PLAYER_SELECT_STATE, 1).hex()
                if args.watch_transition_state_writes:
                    transition_pc = pc
                    if transition_pc not in addresses:
                        # No leer memoria mientras el watchpoint está armado:
                        # este backend puede dejar esa respuesta en la cola y
                        # desincronizar el siguiente remove/insert. El PC del
                        # stop identifica al escritor; los valores se leen en
                        # la siguiente entrada de función si hace falta.
                        result["hits"][-1]["transition_state_write"] = {
                            "watchpoint_pc": hex(transition_pc),
                        }
                # A resource write-watch stops at the writing PC, which is
                # not necessarily one of the execution breakpoints above.
                # Do not label every ordinary entry hit as a flag write just
                # because the watch remains armed between stops.
                if resource_flag_watch_armed and pc not in addresses:
                    result["hits"][-1]["resource_flag_write"] = {
                        "watchpoint_pc": hex(pc),
                        "address": hex(RESOURCE_READY_FLAG),
                    }
                if pc == CATEGORY_CALLER:
                    result["hits"][-1]["category_caller"] = {
                        "object_or_descriptor_r4": hex(regs[4]),
                        "category_r5": hex(regs[5] & 0xFF),
                        "record_count_r6": hex(regs[6]),
                        "mode_r7": hex(regs[7]),
                    }
                elif pc == CATEGORY_RESOLVER_ENTRY:
                    result["hits"][-1]["category_resolver_entry"] = {
                        "source_state_r4": hex(regs[4]),
                        "object_or_context_r5": hex(regs[5]),
                    }
                elif pc == CATEGORY_RESOLVER_RETURN:
                    result["hits"][-1]["category_resolver_return"] = {
                        "resolved_category_r0": hex(regs[0] & 0xFF),
                        "object_r4": hex(regs[4]),
                        "record_pointer_r5": hex(regs[5]),
                        "record_count_r6": hex(regs[6]),
                        "mode_r7": hex(regs[7]),
                    }
                elif pc == SEC3_11_CALLSITE:
                    result["hits"][-1]["sec3_11_roster_callsite"] = {
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                    }
                elif pc == ROSTER_STATE_MACHINE:
                    result["hits"][-1]["roster_state_machine"] = {
                        "state_global": client.read_mem(ROSTER_STATE_GLOBAL, 4).hex(),
                        "argument_r4": hex(regs[4]),
                    }
                elif pc == ROSTER_REGISTER_CALLSITE:
                    result["hits"][-1]["roster_callback_registration"] = {
                        "handler_r4": hex(regs[4]),
                        "task_object_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                    }
                elif pc in (ROSTER_DEMO_SETUP, ROSTER_GAME_SETUP):
                    result["hits"][-1]["roster_setup"] = {
                        "scene": ("GAME_PLAY_DEMO"
                                   if pc == ROSTER_DEMO_SETUP else "GAME_PLAY"),
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                    }
                elif pc in (ROSTER_DEMO_STATE_CALLSITE, ROSTER_GAME_STATE_CALLSITE):
                    result["hits"][-1]["roster_state_setter_callsite"] = {
                        "scene": ("GAME_PLAY_DEMO"
                                   if pc == ROSTER_DEMO_STATE_CALLSITE else
                                   "GAME_PLAY"),
                        "state_argument_r4": hex(regs[4]),
                        "setter_pool": hex(0x8C0CA008
                                            if pc == ROSTER_DEMO_STATE_CALLSITE
                                            else 0x8C0CA088),
                    }
                elif pc == ROSTER_SCENE_STATE_SETTER:
                    result["hits"][-1]["roster_scene_state_setter"] = {
                        "state_argument_r4": hex(regs[4]),
                        "scene_state_before": client.read_mem(0x8C27CB64, 2).hex(),
                        "roster_machine_state": client.read_mem(ROSTER_STATE_GLOBAL, 4).hex(),
                    }
                elif pc == ROSTER_GAME_REGISTER_CALLSITE:
                    result["hits"][-1]["roster_game_registration"] = {
                        "handler_r4": hex(regs[4]),
                        "task_object_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                    }
                elif pc in (ROSTER_UPSTREAM_LEADER_SELECT,
                            ROSTER_UPSTREAM_EVENT_GATE,
                            ROSTER_UPSTREAM_CHARA_PARENT,
                            ROSTER_UPSTREAM_CHARA_SETUP,
                            ROSTER_UPSTREAM_PLAYER_SELECT,
                            ROSTER_UPSTREAM_PLAYER_SELECT_TASK,
                            ROSTER_UPSTREAM_PLAYER_SELECT_NEXT):
                    result["hits"][-1]["roster_upstream"] = {
                        "stage": ("leader_select_setup"
                                   if pc == ROSTER_UPSTREAM_LEADER_SELECT
                                   else "event_mask_gate"
                                   if pc == ROSTER_UPSTREAM_EVENT_GATE
                                   else "chara_director_parent"
                                   if pc == ROSTER_UPSTREAM_CHARA_PARENT
                                   else "chara_director_setup"
                                   if pc == ROSTER_UPSTREAM_CHARA_SETUP
                                   else "player_select_setup"
                                   if pc == ROSTER_UPSTREAM_PLAYER_SELECT
                                   else "player_select_task"
                                   if pc == ROSTER_UPSTREAM_PLAYER_SELECT_TASK
                                   else "player_select_next"),
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                        "scene_state": client.read_mem(0x8C27CB64, 2).hex(),
                        "roster_machine_state": client.read_mem(ROSTER_STATE_GLOBAL, 4).hex(),
                        "chara_flags": client.read_mem(0x8C369E19, 1).hex(),
                        "scene_byte": client.read_mem(0x8C27CAA4, 1).hex(),
                        "player_select_state": client.read_mem(PLAYER_SELECT_STATE, 1).hex(),
                        "player_select_frame_counter": client.read_mem(0x8C36A320, 4).hex(),
                        "player_select_enable_flag": client.read_mem(0x8C130D71, 1).hex(),
                    }
                elif pc in (ROSTER_UPSTREAM_REGISTER,
                            ROSTER_UPSTREAM_REGISTER_ALT):
                    result["hits"][-1]["roster_upstream_registration"] = {
                        "registrar": ("0x8c07a118"
                                       if pc == ROSTER_UPSTREAM_REGISTER
                                       else "0x8c07a156"),
                        "callback_or_handler_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                    }
                elif pc == SCENE_SELECTOR:
                    result["hits"][-1]["scene_selector"] = {
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                    }
                elif pc == SCENE_TASK_REGISTER:
                    result["hits"][-1]["scene_task_registration"] = {
                        "callback_r4": hex(regs[4]),
                        "task_object_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                    }
                elif pc in (SCENE_TASK_UPDATE, SCENE_PRELOADER):
                    result["hits"][-1]["scene_task"] = {
                        "stage": ("task_update"
                                   if pc == SCENE_TASK_UPDATE else "preloader"),
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                    }
                elif pc in (SCENE_TASK_TRANSITION, SCENE_TASK_SETUP,
                            SCENE_TASK_SETUP_BRANCH,
                            SCENE_TASK_SETUP_REGISTER):
                    result["hits"][-1]["scene_task_setup"] = {
                        "stage": ("transition_callback_entry"
                                   if pc == SCENE_TASK_TRANSITION else
                                   "setup_entry"
                                   if pc == SCENE_TASK_SETUP else
                                   "setup_branch_before_register"
                                   if pc == SCENE_TASK_SETUP_BRANCH else
                                   "setup_register_callsite"),
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                    }
                    if pc == SCENE_TASK_TRANSITION:
                        result["hits"][-1]["scene_transition_globals"] = {
                            "state_0x8c27cb64": client.read_mem(0x8C27CB64, 2).hex(),
                            "count_0x8c27cb90": client.read_mem(0x8C27CB90, 4).hex(),
                            "flags_0x8c35bf24": client.read_mem(0x8C35BF24, 4).hex(),
                            "scene_mode_0x8c27d394": client.read_mem(0x8C27D394, 1).hex(),
                            "scene_flags_0x8c27cba4": client.read_mem(0x8C27CBA4, 1).hex(),
                        }
                elif pc == SCENE_TRANSITION_SETUP:
                    result["hits"][-1]["scene_transition_setup"] = {
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                    }
                elif pc == SCENE_SELECTOR_CALLSITE:
                    result["hits"][-1]["scene_selector_callsite"] = {
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                        "target_pool": hex(0x8C0CBB98),
                    }
                elif pc == SCENE_DISPATCHER:
                    result["hits"][-1]["scene_dispatcher"] = {
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                    }
                elif pc == SCENE_SELECTOR_RESULT:
                    result["hits"][-1]["scene_selector_result"] = {
                        "selector_r0": hex(regs[0] & 0xFFFF),
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                    }
                elif pc in SCENE_DISPATCH_CALLS:
                    result["hits"][-1]["scene_dispatch_call"] = {
                        "case": SCENE_DISPATCH_CALLS[pc],
                        "target_pool": hex({
                            0x8C0CDB02: 0x8C0CDB7C,
                            0x8C0CDB08: 0x8C0CDB7C,
                            0x8C0CDB0E: 0x8C0CDB7C,
                            0x8C0CDB20: 0x8C0CDB7C,
                        }.get(pc, 0x8C0CDAD8)),
                        "argument_r4": hex(regs[4]),
                        "argument_r5": hex(regs[5]),
                        "argument_r6": hex(regs[6]),
                        "argument_r7": hex(regs[7]),
                    }
                elif pc == CATEGORY_CALLSITE:
                    result["hits"][-1]["category_callsite"] = {
                        "category_r4": hex(regs[4] & 0xFF),
                        "parameter_r5": hex(regs[5]),
                        "byte_offset_r6": hex(regs[6]),
                        "mode_r7": hex(regs[7]),
                    }
                elif pc in TRANSITION_FAMILY_CALLERS:
                    result["hits"][-1]["transition_family"] = {
                        "name": TRANSITION_FAMILY_CALLERS[pc],
                        "entry_registers_r0_r7": [hex(value) for value in regs[:8]],
                    }
                if player_state_watch_armed:
                    client.remove_write_watch(PLAYER_SELECT_STATE, 1)
                if transition_state_watches_armed:
                    client.remove_write_watch(SCENE_TRANSITION_STATE, 2)
                    client.remove_write_watch(SCENE_TRANSITION_COUNT, 4)
                if resource_flag_watch_armed:
                    client.remove_write_watch(RESOURCE_READY_FLAG, 1)
                client.step()
                if player_state_watch_armed:
                    client.insert_write_watch(PLAYER_SELECT_STATE, 1)
                if transition_state_watches_armed:
                    client.insert_write_watch(SCENE_TRANSITION_STATE, 2)
                    client.insert_write_watch(SCENE_TRANSITION_COUNT, 4)
                if resource_flag_watch_armed:
                    client.insert_write_watch(RESOURCE_READY_FLAG, 1)
                client.cont()
            pad.send("NEUTRAL")
        client.interrupt()
        result["hit_counts_by_pc"] = {
            hex(address): sum(1 for hit in result["hits"]
                              if int(hit["pc"], 16) == address)
            for address in addresses
        }
        encoded = json.dumps(result, indent=2)
        print(encoded)
        if args.json_output:
            args.json_output.write_text(encoded + "\n", encoding="utf-8")
        return 0
    finally:
        if pad is not None:
            pad.close()
        if tag_pad is not None:
            tag_pad.close()
        if client is not None:
            for address in addresses:
                try:
                    client.remove_exec_breakpoint(address)
                except Exception:
                    pass
            if player_state_watch_armed:
                try:
                    client.remove_write_watch(PLAYER_SELECT_STATE, 1)
                except Exception:
                    pass
            if transition_state_watches_armed:
                try:
                    client.remove_write_watch(SCENE_TRANSITION_STATE, 2)
                    client.remove_write_watch(SCENE_TRANSITION_COUNT, 4)
                except Exception:
                    pass
            if resource_flag_watch_armed:
                try:
                    client.remove_write_watch(RESOURCE_READY_FLAG, 1)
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
