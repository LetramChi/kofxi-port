#!/usr/bin/env python3
"""Run the isolated Flycast session for probe_gato_extra_reader.py."""
from __future__ import annotations

import subprocess
import sys
import time
import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEBUGGER = Path("/home/tortita/flycast-debugger")
ROM = Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
FLYCAST = DEBUGGER / "flycast-gdb"
PAD = DEBUGGER / "virtual_pad_daemon.py"
sys.path.insert(0, str(ROOT / "scripts"))
from leader_select_probe import require_gdb_free, wait_gdb_owned  # noqa: E402


def wait_pad_socket(side: str, timeout: float = 3.0) -> None:
    """Wait until the named uinput pad has created its command socket."""
    socket_path = Path(f"/tmp/kof_pad_{side.lower()}.sock")
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if socket_path.exists():
            return
        time.sleep(0.01)
    raise RuntimeError(f"pad socket did not appear: {socket_path}")


def wait_input_device(side: str, timeout: float = 3.0) -> None:
    """Wait until Linux has registered the named uinput device."""
    needle = f"KOF Virtual Pad {side}"
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            devices = Path("/proc/bus/input/devices").read_text()
        except OSError:
            devices = ""
        if needle in devices:
            return
        time.sleep(0.01)
    raise RuntimeError(f"input device did not appear: {needle}")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seconds", type=float, default=8.0)
    ap.add_argument("--hits", type=int, default=80)
    ap.add_argument("--probe", choices=("reader", "dispatch", "super-writer"), default="reader")
    ap.add_argument("--arm-delay", type=float, default=0.0)
    ap.add_argument("--probe-high", action="store_true",
                    help="en dispatch: observar helpers/drenajes de bits altos")
    ap.add_argument("--probe-transform", action="store_true",
                    help="en dispatch: observar transformación de coordenadas")
    ap.add_argument("--exact-read", action="store_true",
                    help="en reader: filtrar la lectura al record objetivo")
    ap.add_argument("--trace-handlers", action="store_true",
                    help="en reader: capturar handlers después del record objetivo")
    ap.add_argument("--motion", choices=("214214", "236236", "backdash", "button", "jump", "sans-coulottes", "sequence-236236"), default="236236")
    ap.add_argument("--slot", type=int, default=4,
                    help="slot del savestate; debe corresponder a --uni")
    ap.add_argument("--uni", type=Path,
                    default=ROOT / "fs_extracted/0030_000D.UNI",
                    help="UNI del personaje P1 que se está probando")
    ap.add_argument("--anim-id", type=int, default=144)
    ap.add_argument("--seq", type=int, default=5)
    ap.add_argument("--expected-xflags", type=lambda s: int(s, 0), default=0x8034)
    ap.add_argument("--button", default="BTN_NORTH")
    args = ap.parse_args()
    children: list[subprocess.Popen] = []
    try:
        require_gdb_free()
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD), side], cwd=DEBUGGER,
                start_new_session=True))
            wait_pad_socket(side)
            wait_input_device(side)
        config = ("config:Debug.GDBEnabled=yes,"
                  "config:Debug.GDBWaitForConnection=no,"
                  "config:Dreamcast.AutoLoadState=yes,"
                  f"config:Dreamcast.SavestateSlot={args.slot}")
        fly = subprocess.Popen([str(FLYCAST), "-config", config, str(ROM)],
                               cwd=DEBUGGER, start_new_session=True)
        children.append(fly)
        wait_gdb_owned(fly)
        time.sleep(5.0)
        probe_name = (
            "probe_gato_handler_dispatch.py" if args.probe == "dispatch"
            else "probe_gato_super_box_writer.py" if args.probe == "super-writer"
            else "probe_gato_extra_reader.py")
        probe_args = [sys.executable, str(ROOT / "scripts" / probe_name),
                      "--seconds", str(args.seconds)]
        if args.probe in ("reader", "dispatch"):
            probe_args += ["--hits", str(args.hits)]
        if args.probe == "dispatch" and args.arm_delay:
            probe_args += ["--arm-delay", str(args.arm_delay)]
        if args.probe == "dispatch" and args.probe_high:
            probe_args += ["--probe-high"]
        if args.probe == "dispatch" and args.probe_transform:
            probe_args += ["--probe-transform"]
        if args.probe == "reader" and args.exact_read:
            probe_args += ["--exact-read"]
        if args.probe == "reader" and args.trace_handlers:
            probe_args += ["--trace-handlers"]
        if args.probe in ("dispatch", "super-writer", "reader"):
            probe_args += ["--motion", args.motion, "--button", args.button]
        if args.probe == "reader":
            probe_args += ["--anim-id", str(args.anim_id),
                           "--seq", str(args.seq),
                           "--expected-xflags", hex(args.expected_xflags),
                           "--uni", str(args.uni)]
        result = subprocess.run(probe_args,
            cwd=ROOT, check=False)
        return result.returncode
    finally:
        for proc in reversed(children):
            if proc.poll() is None:
                proc.terminate()
        for proc in reversed(children):
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait(timeout=3)


if __name__ == "__main__":
    raise SystemExit(main())
