#!/usr/bin/env python3
"""Cold-boot runtime probe for every known Atomiswave BIOS Block X entry.

The probe owns exactly one Flycast-GDB child and one persistent GDB connection.
It starts from a cold reset with GDB waiting for that connection, arms every
known function entry plus a known boot-path positive control before
continuing, and only treats a no-hit result as evidence after the control fires
and a paused progress sample proves that the game executes from its loaded RAM
image.

Examples:
    python3 scripts/probe_bios_block_x.py --duration 60
    python3 scripts/probe_bios_block_x.py --duration 60 --log /tmp/block-x.jsonl

Exit status:
    0  game execution was observed and no Block X entry hit in the window
    10 a Block X target hit (positive evidence)
    11 game execution was not observed before --entry-timeout (inconclusive)
    12 startup, GDB, or probe failure (not negative evidence)
"""
from __future__ import annotations

import argparse
import json
import pathlib
import shlex
import socket
import subprocess
import sys
import time
from typing import Any


ROOT = pathlib.Path(__file__).resolve().parent.parent
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
FLYCAST = DEBUGGER / "flycast-gdb"
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
GDB_HOST = "127.0.0.1"
GDB_PORT = 3263

BOOT_CONTROL = 0x0000005C
# The game entry's physical address is 0x0C010000.  It is used only to classify
# stopped progress samples.  No breakpoint is placed in the GD-DMA destination.
GAME_ENTRY = 0x0C010000
BIOS_PHYSICAL_LIMIT = 0x00020000
GAME_CODE_PHYSICAL_START = 0x0C010000
GAME_CODE_PHYSICAL_END = 0x0C140000

# The patched local Flycast implements GDB Z1 as a logical execution breakpoint
# checked before opcode fetch.  It compares pc & 0x1fffffff, so one breakpoint
# covers P0/P1/P2 aliases without writing guest memory.  The 0x5C control proves
# that this mechanism actually fires on the read-only Atomiswave BIOS before a
# no-hit result can be accepted.
BLOCK_X_ENTRIES = (
    0x00009E34, 0x00009E50, 0x00009E68, 0x00009FBC,
    0x0000A116, 0x0000A144, 0x0000A158, 0x0000A15E,
    0x0000A16A, 0x0000A1D4, 0x0000A1DA, 0x0000A1F4,
    0x0000A354, 0x0000A370, 0x0000A3A0, 0x0000A4D8,
    0x0000A4F8, 0x0000A588, 0x0000A5C8, 0x0000A5E0,
    0x0000A5F0, 0x0000A620, 0x0000A630, 0x0000A640,
)
BIOS_BREAKPOINTS = tuple(
    (addr, f"block_x_0x{addr:08X}_all_aliases") for addr in BLOCK_X_ENTRIES
)
CONTROL_BREAKPOINT = (BOOT_CONTROL, "boot_readsweep_positive_control")

EXIT_NO_HIT = 0
EXIT_HIT = 10
EXIT_INCONCLUSIVE = 11
EXIT_FAILURE = 12

sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402


class Inconclusive(RuntimeError):
    """The required game-execution prerequisite was not established."""


class EvidenceLog:
    """Emit deterministic JSON-lines evidence to stdout and an optional file."""

    def __init__(self, path: pathlib.Path | None) -> None:
        self._start = time.monotonic()
        self._file = path.open("w", encoding="utf-8") if path else None

    def emit(self, event: str, **fields: Any) -> None:
        record = {
            "event": event,
            "elapsed_s": round(time.monotonic() - self._start, 3),
            **fields,
        }
        line = json.dumps(record, sort_keys=True, separators=(",", ":"))
        print(line, flush=True)
        if self._file is not None:
            self._file.write(line + "\n")
            self._file.flush()

    def close(self) -> None:
        if self._file is not None:
            self._file.close()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--duration", type=float, default=60.0,
                        help="seconds to observe after game execution is established (default: 60)")
    parser.add_argument("--entry-timeout", type=float, default=120.0,
                        help="maximum cold-boot seconds to wait for game execution (default: 120)")
    parser.add_argument("--heartbeat-every", type=float, default=10.0,
                        help="seconds between no-hit evidence records (default: 10)")
    parser.add_argument("--startup-timeout", type=float, default=20.0,
                        help="seconds to wait for Flycast's GDB port (default: 20)")
    parser.add_argument("--log", type=pathlib.Path,
                        help="optional JSON-lines evidence file; it must be below /tmp")
    args = parser.parse_args()
    for name in ("duration", "entry_timeout", "heartbeat_every", "startup_timeout"):
        if getattr(args, name) <= 0:
            parser.error(f"--{name.replace('_', '-')} must be greater than zero")
    if args.log is not None:
        args.log = args.log.resolve()
        tmp = pathlib.Path("/tmp").resolve()
        if tmp not in args.log.parents:
            parser.error("--log must name a file below /tmp")
    return args


def port_is_occupied() -> bool:
    try:
        with socket.create_connection((GDB_HOST, GDB_PORT), timeout=0.25):
            return True
    except OSError:
        return False


def connect_owned_child(proc: subprocess.Popen[bytes], timeout: float) -> GdbClient:
    """Connect once the child opens GDB, without creating a probe-side second client."""
    deadline = time.monotonic() + timeout
    last_error: OSError | None = None
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            raise RuntimeError(f"Flycast child exited before opening GDB (exit={proc.returncode})")
        try:
            return GdbClient()
        except OSError as exc:
            last_error = exc
            time.sleep(0.2)
    detail = f": {last_error}" if last_error else ""
    raise RuntimeError(f"Flycast child did not open GDB port {GDB_PORT} within {timeout:.0f}s{detail}")


def physical_pc(pc: int) -> int:
    """Normalize SH-4 P0/P1/P2 aliases for comparison only."""
    return pc & 0x1FFFFFFF


def same_pc(actual: int, expected: int) -> bool:
    return actual == expected or physical_pc(actual) == physical_pc(expected)


def registers(client: GdbClient) -> dict[str, Any]:
    values = client.read_regs()
    return {
        "pc": f"0x{values[16]:08X}",
        "registers_u32": [f"0x{value:08X}" for value in values],
        "register_count": len(values),
    }


def target_name(pc: int) -> str | None:
    for addr in BLOCK_X_ENTRIES:
        if same_pc(pc, addr):
            return f"block_x_0x{addr:08X}"
    return None


def is_control_breakpoint(pc: int) -> bool:
    return same_pc(pc, BOOT_CONTROL)


def is_game_entry(pc: int) -> bool:
    return same_pc(pc, GAME_ENTRY)


def pc_classification(pc: int) -> str:
    """Classify stopped progress samples used to establish runtime progress."""
    if target_name(pc) is not None:
        return target_name(pc)  # type: ignore[return-value]
    if is_game_entry(pc):
        return "game_entry"
    physical = physical_pc(pc)
    if physical < BIOS_PHYSICAL_LIMIT:
        return "bios_rom"
    if GAME_CODE_PHYSICAL_START <= physical < GAME_CODE_PHYSICAL_END:
        return "ram_game_code_elsewhere"
    if 0x0C000000 <= physical < GAME_CODE_PHYSICAL_START:
        return "ram_pre_game_or_bios_helper"
    return "other"


def safe_remove(client: GdbClient, installed: set[int], addr: int,
                evidence: EvidenceLog) -> None:
    if addr not in installed:
        return
    try:
        client.remove_exec_breakpoint(addr)
        installed.remove(addr)
        evidence.emit("breakpoint_removed", address=f"0x{addr:08X}")
    except Exception as exc:  # Cleanup must not hide the actual outcome.
        evidence.emit("cleanup_breakpoint_remove_failed", address=f"0x{addr:08X}",
                      error=repr(exc))


def require_bios_breakpoints(installed: set[int]) -> None:
    """Keep the negative-result invariant explicit at the game-start boundary."""
    missing = [f"0x{addr:08X}" for addr, _ in BIOS_BREAKPOINTS if addr not in installed]
    if missing:
        raise RuntimeError(
            "cannot start post-game observation: BIOS target breakpoints are missing: "
            + ", ".join(missing))


def main() -> int:
    args = parse_args()
    evidence = EvidenceLog(args.log)
    proc: subprocess.Popen[bytes] | None = None
    client: GdbClient | None = None
    installed: set[int] = set()
    control_seen = False
    running = False
    result = EXIT_FAILURE

    config = ("config:Debug.GDBEnabled=yes,"
              "config:Debug.GDBWaitForConnection=yes,"
              "config:Dreamcast.AutoLoadState=no")
    command = [str(FLYCAST), "-config", config, str(ROM)]
    try:
        if not FLYCAST.is_file():
            raise RuntimeError(f"Flycast-GDB binary does not exist: {FLYCAST}")
        if not ROM.is_file():
            raise RuntimeError(f"cold-boot ROM does not exist: {ROM}")
        if port_is_occupied():
            raise RuntimeError(
                f"GDB port {GDB_PORT} is already occupied; refusing to attach to an unowned "
                "Flycast-GDB process")

        evidence.emit("launching_child", command=shlex.join(command),
                      cold_boot=True, gdb_wait_for_connection=True,
                      autoload_state=False)
        proc = subprocess.Popen(command, cwd=DEBUGGER, start_new_session=True,
                                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        client = connect_owned_child(proc, args.startup_timeout)
        initial = registers(client)
        initial_pc = int(initial["pc"], 16)
        evidence.emit("gdb_connected_while_waiting", **initial)

        # A game/RAM PC here would mean that WaitForConnection did not leave us
        # at a pre-BIOS stop.  Continuing would make a negative result invalid.
        if physical_pc(initial_pc) >= BIOS_PHYSICAL_LIMIT:
            raise RuntimeError(
                "Debug.GDBWaitForConnection did not provide a pre-BIOS paused target: "
                f"initial PC was {initial['pc']}")

        for addr, label in (*BIOS_BREAKPOINTS, CONTROL_BREAKPOINT):
            try:
                client.insert_exec_breakpoint(addr)
            except Exception as exc:
                raise RuntimeError(
                    "required logical execution breakpoint could not be armed; "
                    f"refusing to weaken evidence ({label} at 0x{addr:08X}): {exc}") from exc
            installed.add(addr)
            evidence.emit("breakpoint_installed", address=f"0x{addr:08X}", label=label)

        evidence.emit("breakpoints_armed_before_continue")
        client.cont()
        running = True
        entry_deadline = time.monotonic() + args.entry_timeout
        next_progress = time.monotonic() + 30.0

        # Any Block X hit before game execution is positive evidence.  A timeout
        # here cannot be called a no-hit result because its prerequisite is absent.
        while True:
            remaining = entry_deadline - time.monotonic()
            if remaining <= 0:
                raise Inconclusive(
                    f"game execution at/after 0x{GAME_ENTRY:08X} was not observed within "
                    f"{args.entry_timeout:.1f}s")
            try:
                reply = client.wait_stop(timeout=min(10.0, remaining,
                                                    max(0.1, next_progress - time.monotonic())))
                running = False
            except socket.timeout:
                if time.monotonic() < next_progress:
                    evidence.emit("awaiting_game_entry",
                                  remaining_s=round(max(0.0, entry_deadline - time.monotonic()), 3))
                    continue
                # Do not remove or change a breakpoint before interrupting.  If
                # a breakpoint stop raced this timeout, the stopped PC below is
                # still classified as its target before the target is resumed.
                client.interrupt()
                running = False
                snapshot = registers(client)
                pc = int(snapshot["pc"], 16)
                classification = pc_classification(pc)
                evidence.emit("pre_entry_progress", classification=classification, **snapshot)
                hit = target_name(pc)
                if hit is not None:
                    evidence.emit("block_x_hit", target=hit,
                                  source="pre_entry_progress", **snapshot)
                    result = EXIT_HIT
                    return result
                if is_control_breakpoint(pc):
                    control_seen = True
                    evidence.emit("control_breakpoint_hit", source="pre_entry_progress",
                                  purpose="prove logical BIOS execution breakpoints fire",
                                  **snapshot)
                    safe_remove(client, installed, BOOT_CONTROL, evidence)
                    client.cont()
                    running = True
                    next_progress = time.monotonic() + 30.0
                    continue
                if is_game_entry(pc):
                    if not control_seen:
                        raise RuntimeError(
                            "game execution observed without the required BIOS control hit")
                    evidence.emit("game_entry_observed", source="pre_entry_progress", **snapshot)
                    require_bios_breakpoints(installed)
                    evidence.emit("game_started", evidence_source="exact_entry_progress_sample",
                                  source="pre_entry_progress", **snapshot)
                    break
                if classification == "ram_game_code_elsewhere":
                    # This stopped-PC sample establishes game execution, while
                    # All logical BIOS targets have remained armed continuously
                    # since the pre-BIOS stop, without modifying guest memory.
                    require_bios_breakpoints(installed)
                    if not control_seen:
                        raise RuntimeError(
                            "game execution observed without the required BIOS control hit")
                    evidence.emit(
                        "game_code_observed",
                        evidence_source="pre_entry_progress",
                        explanation="game code PC observed after BIOS GD-DMA",
                        **snapshot)
                    evidence.emit("game_started", evidence_source="game_code_observed",
                                  source="pre_entry_progress", **snapshot)
                    break
                client.cont()
                running = True
                next_progress = time.monotonic() + 30.0
                continue
            snapshot = registers(client)
            pc = int(snapshot["pc"], 16)
            hit = target_name(pc)
            if hit is not None:
                evidence.emit("block_x_hit", target=hit, stop_reply=reply, **snapshot)
                result = EXIT_HIT
                return result
            if is_control_breakpoint(pc):
                control_seen = True
                evidence.emit("control_breakpoint_hit", stop_reply=reply,
                              purpose="prove logical BIOS execution breakpoints fire",
                              **snapshot)
                safe_remove(client, installed, BOOT_CONTROL, evidence)
                client.cont()
                running = True
                continue
            if is_game_entry(pc):
                if not control_seen:
                    raise RuntimeError(
                        "game execution observed without the required BIOS control hit")
                evidence.emit("game_entry_observed", stop_reply=reply, **snapshot)
                require_bios_breakpoints(installed)
                evidence.emit("game_started", evidence_source="exact_entry_stop",
                              stop_reply=reply, **snapshot)
                break
            evidence.emit("unexpected_stop_before_entry", stop_reply=reply, **snapshot)
            client.cont()
            running = True

        observation_start = time.monotonic()
        deadline = observation_start + args.duration
        evidence.emit("post_entry_observation_started", duration_s=args.duration,
                      targets=[f"0x{addr:08X}" for addr, _ in BIOS_BREAKPOINTS])
        client.cont()
        running = True
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                evidence.emit("post_entry_window_complete", elapsed_s=round(args.duration, 3),
                              block_x_hit=False)
                result = EXIT_NO_HIT
                return result
            try:
                reply = client.wait_stop(timeout=min(args.heartbeat_every, remaining))
                running = False
            except socket.timeout:
                elapsed = time.monotonic() - observation_start
                evidence.emit("post_entry_elapsed", elapsed_s=round(elapsed, 3),
                              duration_s=args.duration,
                              block_x_hit=False)
                continue
            snapshot = registers(client)
            pc = int(snapshot["pc"], 16)
            hit = target_name(pc)
            if hit is not None:
                evidence.emit("block_x_hit", target=hit, stop_reply=reply,
                              post_entry_elapsed_s=round(time.monotonic() - observation_start, 3),
                              **snapshot)
                result = EXIT_HIT
                return result
            evidence.emit("unexpected_stop_post_entry", stop_reply=reply, **snapshot)
            client.cont()
            running = True
    except Inconclusive as exc:
        evidence.emit("inconclusive", reason=str(exc))
        result = EXIT_INCONCLUSIVE
    except Exception as exc:
        evidence.emit("probe_failure", error=repr(exc))
        result = EXIT_FAILURE
    finally:
        if client is not None:
            if running:
                try:
                    evidence.emit("cleanup_interrupting_running_target")
                    client.interrupt()
                    running = False
                except Exception as exc:
                    evidence.emit("cleanup_interrupt_failed", error=repr(exc))
            for addr in tuple(installed):
                safe_remove(client, installed, addr, evidence)
            try:
                client.close()
                evidence.emit("gdb_client_closed")
            except Exception as exc:
                evidence.emit("cleanup_client_close_failed", error=repr(exc))
        if proc is not None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
                evidence.emit("child_terminated", exit_code=proc.returncode, forced=False)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
                evidence.emit("child_terminated", exit_code=proc.returncode, forced=True)
        evidence.emit("probe_result", exit_status=result)
        evidence.close()
    return result


if __name__ == "__main__":
    raise SystemExit(main())
