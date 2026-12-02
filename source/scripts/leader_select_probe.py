#!/usr/bin/env python3
"""Prueba controlada del selector de líder.

Lanza una sola sesión de Flycast-GDB, la pausa tras cargar el savestate,
espera confirmación humana, ejecuta DOWN + A, espera un segundo, vuelve a
pausar y guarda la tabla de slots. Los procesos creados por este script se
cierran en el bloque ``finally``.

Uso (desde flycast-debugger o ajustando --flycast-dir):
    python3 scripts/leader_select_probe.py --slot 1
"""
from __future__ import annotations

import argparse
import os
import pathlib
import socket
import struct
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD = DEBUGGER / "pad.py"
GDB_PORT = 3263
TABLE = 0x8C217FD0
PLAYER_BASES = (0x8C196D3C, 0x8C197B40, 0x8C198944,
                0x8C19978C, 0x8C19A590, 0x8C19B394)

sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402


def wait_gdb(timeout: float = 15.0) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", GDB_PORT), timeout=0.3):
                return
        except OSError:
            time.sleep(0.1)
    raise TimeoutError("GDB no abrió el puerto 3263")


def port_pids() -> set[int]:
    """Return processes holding the GDB TCP listener, if visible."""
    result = subprocess.run(
        ["fuser", "-n", "tcp", str(GDB_PORT)],
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
        text=True, check=False,
    )
    # fuser prints the port followed by one or more PIDs (possibly with
    # whitespace/newlines); only retain numeric tokens.
    return {int(token) for token in result.stdout.split() if token.isdigit()}


def require_gdb_free() -> None:
    # fuser can briefly report a PID that is exiting.  Require both a live
    # owner and an accepting socket, with a short stabilization window.
    last_owners: set[int] = set()
    for _ in range(5):
        last_owners = port_pids()
        if not last_owners:
            return
        try:
            with socket.create_connection(("127.0.0.1", GDB_PORT), timeout=0.15):
                raise RuntimeError(
                    f"GDB port {GDB_PORT} already occupied by PID(s): "
                    + ", ".join(str(pid) for pid in sorted(last_owners)))
        except ConnectionRefusedError:
            time.sleep(0.1)
    if last_owners:
        raise RuntimeError(
            f"GDB port {GDB_PORT} has unstable owner(s): "
            + ", ".join(str(pid) for pid in sorted(last_owners)))


def wait_gdb_owned(proc: subprocess.Popen, timeout: float = 15.0) -> None:
    """Wait for GDB and reject a listener belonging to another process."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            raise RuntimeError(
                f"Flycast terminó antes de abrir GDB (exit={proc.returncode})")
        owners = port_pids()
        if proc.pid in owners:
            return
        time.sleep(0.1)
    raise TimeoutError(
        f"GDB no quedó asociado al Flycast recién lanzado (PID {proc.pid}); "
        f"dueños observados: {sorted(port_pids())}")


def send_pad(player: str, *args: str) -> None:
    subprocess.run([sys.executable, str(PAD), player, *args],
                   cwd=DEBUGGER, check=True)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--slot", type=int, default=1,
                    help="SavestateSlot de Flycast (default: 1)")
    ap.add_argument("--no-autoload", action="store_true",
                    help="arrancar desde reset sin cargar savestate")
    ap.add_argument("--player", default="P1",
                    choices=("P1", "P2"), help="lado lógico que se moverá")
    ap.add_argument("--leader-slot", type=int, choices=(0, 1, 2), default=1,
                    help="slot de líder para ambos lados: 0, 1 o 2 (default: 1)")
    ap.add_argument("--patch-leader-index", type=lambda x: int(x, 0), default=None,
                    help="sobrescribir índice líder en ambos bloques (0..255) en Order Select")
    ap.add_argument("--patch-final-team-leader", type=lambda x: int(x, 0), default=None,
                    help="sobrescribir team.leader (+1) al pausar al final")
    ap.add_argument("--pad-player", default=None, choices=("P1", "P2"),
                    help="daemon físico; usarlo cuando SDL invierte P1/P2")
    ap.add_argument("--order", default="ABC", choices=("ABC", "ACB", "BAC", "BCA", "CAB", "CBA"),
                    help="orden a seleccionar en la segunda pantalla")
    ap.add_argument("--wait-after", type=float, default=1.0,
                    help="segundos entre A y la pausa final")
    ap.add_argument("--order-delay", type=float, default=1.0,
                    help="segundos tras reanudar Order Select antes de A/B/C")
    ap.add_argument("--no-confirm", action="store_true",
                    help="no esperar ENTER en las dos pausas interactivas")
    ap.add_argument("--capture-full", action="store_true",
                    help="guardar RAM completa en cada pausa (lento, 16 MiB)")
    ap.add_argument("--watch-leader", action="store_true",
                    help="armar watchpoints de escritura en campos candidatos")
    ap.add_argument("--watch-leader-read", action="store_true",
                    help="armar sólo watchpoints de lectura sobre índices de líder")
    ap.add_argument("--watch-combat-flag", action="store_true",
                    help="observar lecturas del bit de validez +0x50 desde Order Select")
    ap.add_argument("--startup-wait", type=float, default=5.0,
                    help="segundos después de abrir GDB para que cargue el state")
    ap.add_argument("--load-only", action="store_true",
                    help="cargar el savestate y no enviar inputs de selección")
    ap.add_argument("--runtime-mode", choices=("show", "none", "none-hard", "follow", "all"),
                    default="show",
                    help="con --load-only: observar, borrar líder o seguir team.point")
    ap.add_argument("--runtime-seconds", type=float, default=20.0,
                    help="duración del parche runtime con --load-only")
    ap.add_argument("--follow-interval", type=float, default=0.25,
                    help="segundos entre escrituras del modo follow")
    ap.add_argument("--run-before", type=float, default=0.0,
                    help="segundos de ejecución tras cargar antes de leer/parchear")
    ap.add_argument("--probe-consumer", action="store_true",
                    help="con --load-only, detener la rutina runtime del líder")
    ap.add_argument("--probe-count", type=int, default=8,
                    help="cantidad de hits de --probe-consumer")
    ap.add_argument("--probe-leader-read", action="store_true",
                    help="con --load-only, observar lecturas runtime de team.leader")
    ap.add_argument("--probe-branch", action="store_true",
                    help="registrar la rama líder/no-líder tras el parche runtime")
    ap.add_argument("--max-bars", action="store_true",
                    help="con --load-only, llenar super (3 barras) y skill stock (2)")
    ap.add_argument("--leave-running", action="store_true",
                    help="con --load-only, continuar la pelea y mantener la sesión abierta")
    args = ap.parse_args()
    pad_player = args.pad_player or args.player
    order_buttons = {"A": "BTN_NORTH", "B": "BTN_SOUTH", "C": "BTN_WEST"}

    def capture_full(client, label):
        if not args.capture_full:
            return
        data = bytearray()
        for a in range(0, 0x1000000, 0x10000):
            data += client.read_mem(0x8C000000 + a, 0x10000)
        out = pathlib.Path("/tmp") / f"leader_{label}_{time.strftime('%Y%m%d_%H%M%S')}.bin"
        out.write_bytes(data)
        print(f"RAM completa guardada en {out}", flush=True)
        # Las texturas descomprimidas pueden desaparecer de RAM tras el DMA y
        # quedar únicamente en la VRAM P2 del Dreamcast (0xA4000000).
        vram = bytearray()
        for a in range(0, 0x800000, 0x10000):
            vram += client.read_mem(0xA4000000 + a, 0x10000)
        vout = pathlib.Path("/tmp") / f"leader_vram_{label}_{time.strftime('%Y%m%d_%H%M%S')}.bin"
        vout.write_bytes(vram)
        print(f"VRAM completa guardada en {vout}", flush=True)

    commands = []
    try:
        # Fail before creating pads or an emulator if another session owns the
        # single supported GDB listener.  This closes the TOCTOU window that
        # previously allowed a visually loaded but un-debuggable instance.
        require_gdb_free()
        for script in ("virtual_pad_daemon.py", "virtual_pad_daemon.py",
                       "reporter_service.py"):
            side = "P1" if script.endswith("P1") else None
            if script == "virtual_pad_daemon.py":
                side = "P1" if not any("P1" in str(x.args) for x in commands) else "P2"
                cmd = [sys.executable, script, side]
            else:
                cmd = [sys.executable, script]
            commands.append(subprocess.Popen(cmd, cwd=DEBUGGER,
                                             start_new_session=True))
        autoload = "no" if args.no_autoload else "yes"
        # Permite probar un binario alternativo sin reemplazar un ejecutable
        # que pudiera estar bloqueado por el sistema (ETXTBSY).
        fly_bin = os.environ.get("KOFXI_FLYCAST_BIN", str(DEBUGGER / "flycast-gdb"))
        fly = [fly_bin,
               "-config", "config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,"
               f"config:Dreamcast.AutoLoadState={autoload},config:Dreamcast.SavestateSlot="
               f"{args.slot}", str(ROM)]
        fly_proc = subprocess.Popen(fly, cwd=DEBUGGER,
                                    start_new_session=True)
        commands.append(fly_proc)
        wait_gdb_owned(fly_proc)
        # No hacer una conexión de sondeo al puerto: en este build cualquier
        # cliente GDB pausa el emulador automáticamente. Esperar antes de
        # abrir la conexión real para que el savestate termine de cargarse.
        time.sleep(args.startup_wait)
        client = GdbClient()
        client.interrupt()
        print("PAUSADO tras cargar el savestate. Revisa la pantalla.", flush=True)
        capture_full(client, "leader_select")
        if args.load_only:
            # Reutiliza el lanzador estable, pero no toca selección ni manda
            # botones; el parche se aplica directamente durante la pelea.
            if args.run_before > 0:
                client.cont()
                time.sleep(args.run_before)
                client.interrupt()
                print(f"PAUSADO después de ejecutar {args.run_before:.2f}s", flush=True)
                capture_full(client, "runtime")
            if args.probe_consumer:
                probe_pc = 0x8C06B22C
                client.insert_breakpoint(probe_pc)
                print(f"breakpoint consumidor 0x{probe_pc:08X} armado", flush=True)
                for n in range(args.probe_count):
                    client.cont()
                    try:
                        reply = client.wait_stop(timeout=5.0)
                    except Exception as exc:
                        print(f"probe detenido sin hit {n + 1}: {exc}", flush=True)
                        break
                    regs = client.read_regs()
                    vals = " ".join(f"r{i}=0x{regs[i]:08X}" for i in range(4))
                    print(f"CONSUMER hit {n + 1}: {reply} PC=0x{regs[16]:08X} {vals}", flush=True)
                try:
                    client.remove_breakpoint(probe_pc)
                except Exception:
                    pass
                print("PAUSADO tras probe consumidor.", flush=True)
                print("Pulsa ENTER para cerrar esta sesión.", flush=True)
                input()
                client.close()
                return 0
            if args.probe_leader_read:
                watch_addrs = (0x8C27CBA5, 0x8C27CD9D)
                for addr in watch_addrs:
                    client.insert_read_watch(addr, 1)
                print("watchpoints de lectura runtime armados", flush=True)
                for n in range(args.probe_count):
                    client.cont()
                    try:
                        reply = client.wait_stop(timeout=5.0)
                    except Exception as exc:
                        print(f"leader read sin hit {n + 1}: {exc}", flush=True)
                        break
                    regs = client.read_regs()
                    print(f"LEADER READ hit {n + 1}: {reply} PC=0x{regs[16]:08X} "
                          + " ".join(f"r{i}=0x{regs[i]:08X}" for i in range(4)), flush=True)
                    # Avanzar una sola instrucción con los watches retirados
                    # evita quedar atrapado siempre en el mismo MOV y permite
                    # descubrir otros consumidores del byte.
                    for addr in watch_addrs:
                        try:
                            client.remove_read_watch(addr, 1)
                        except Exception:
                            pass
                    try:
                        client.step(timeout=2.0)
                    except Exception:
                        pass
                    for addr in watch_addrs:
                        try:
                            client.insert_read_watch(addr, 1)
                        except Exception:
                            pass
                for addr in watch_addrs:
                    try:
                        client.remove_read_watch(addr, 1)
                    except Exception:
                        pass
                print("PAUSADO tras lecturas runtime.", flush=True)
                print("Pulsa ENTER para cerrar esta sesión.", flush=True)
                input()
                client.close()
                return 0
            if args.runtime_mode == "all":
                # En la rutina 0x8C0A675C/0x8C0A6786 el resultado de
                # cmp/eq (líder == teamPosition) se descarta con BF. NOPear
                # ambos BF fuerza el camino de líder para cualquier slot.
                for addr in (0x8C0A6764, 0x8C0A678A):
                    client.write_mem(addr, b"\x09\x00")
                print("comparaciones runtime parcheadas: todos líderes", flush=True)
            elif args.runtime_mode == "none-hard":
                # BRA incondicional a las ramas no-líder evita que otro
                # subsistema restaure team.leader antes de la comparación.
                client.write_mem(0x8C0A6764, b"\x03\xA0")
                client.write_mem(0x8C0A678A, b"\x13\xA0")
                print("comparaciones runtime parcheadas: ningún líder", flush=True)
            if args.max_bars:
                for base in (0x8C27CBA4, 0x8C27CD9C):
                    # La escala observada es 0x70 por barra: 3 power bars y
                    # 2 stocks de skill en KOF XI.
                    client.write_mem(base + 0x38, (0x150).to_bytes(4, "little"))
                    client.write_mem(base + 0x3C, (0x0E0).to_bytes(4, "little"))
                print("barras llenas: super=3, skill stock=2 en ambos equipos", flush=True)
            if args.leave_running:
                client.cont()
                print("PELEA REANUDADA con el parche activo; ENTER para detener y cerrar.", flush=True)
                input()
                client.interrupt()
                client.close()
                return 0
            branch_bps = ((0x8C0A6766,) if args.runtime_mode == "all"
                          else (0x8C0A676E,))
            if args.probe_branch:
                for addr in branch_bps:
                    client.insert_breakpoint(addr)
                print("breakpoints de ramas runtime armados", flush=True)
            deadline = time.monotonic() + args.runtime_seconds
            branch_hits = 0
            while True:
                if args.probe_branch and args.runtime_mode != "show":
                    if branch_hits >= args.probe_count:
                        break
                    client.cont()
                    try:
                        reply = client.wait_stop(timeout=3.0)
                        regs = client.read_regs()
                        pc = regs[16]
                        print(f"BRANCH hit: {reply} PC=0x{pc:08X} "
                              + " ".join(f"r{i}=0x{regs[i]:08X}" for i in range(4)), flush=True)
                        branch_hits += 1
                    except Exception as exc:
                        print(f"branch sin hit: {exc}", flush=True)
                    continue
                vals = []
                table_now = client.read_mem(TABLE, 48)
                print("playerTable=" + table_now.hex(), flush=True)
                try:
                    tptrs = struct.unpack("<12I", table_now)
                    print("actions=" + ",".join(
                        f"{client.read_mem(p + 0xEC, 4).hex()}" for p in tptrs[:6] if p), flush=True)
                    for p in tptrs[:6]:
                        if not p:
                            continue
                        raw = client.read_mem(p, 0x300)
                        refs = []
                        for off in range(0, len(raw) - 3, 4):
                            v = struct.unpack_from("<I", raw, off)[0]
                            if 0x8C000000 <= v < 0x8D000000:
                                refs.append(f"+{off:03x}=0x{v:08x}")
                        print(f"player 0x{p:08x} refs: " + " ".join(refs[:20]), flush=True)
                        q = struct.unpack_from("<I", raw, 0x9c)[0]
                        if 0x8C000000 <= q < 0x8D000000:
                            print(f"  subrecord 0x{q:08x}: {client.read_mem(q, 0x30).hex()}", flush=True)
                except Exception:
                    pass
                for base in (0x8C27CBA4, 0x8C27CD9C):
                    leader = client.read_mem(base + 1, 1)[0]
                    point = client.read_mem(base + 3, 1)[0]
                    vals.append((leader, point))
                    if args.runtime_mode != "show" and args.runtime_mode != "all":
                        value = point if args.runtime_mode == "follow" else 0xFF
                        client.write_mem(base + 1, bytes([value]))
                print("runtime P1 leader/point=%02x/%02x P2 leader/point=%02x/%02x" %
                      (vals[0][0], vals[0][1], vals[1][0], vals[1][1]), flush=True)
                if args.runtime_mode == "show" or time.monotonic() >= deadline:
                    break
                client.cont()
                time.sleep(args.follow_interval)
                client.interrupt()
            if args.probe_branch:
                for addr in branch_bps:
                    try:
                        client.remove_breakpoint(addr)
                    except Exception:
                        pass
            print("PAUSADO tras modo runtime. La ejecución queda detenida.", flush=True)
            print("Pulsa ENTER para cerrar esta sesión.", flush=True)
            input()
            client.close()
            return 0
        watch_addrs = [0x8C27CBA5, 0x8C27CBF4, 0x8C27CDEC]
        def patch_leader_index():
            if args.patch_leader_index is None:
                return
            value = args.patch_leader_index & 0xFF
            for addr in (0x8C27CBA5, 0x8C27CD9D):
                client.write_mem(addr, bytes([value]))
            if value == 0xFF:
                for addr in (0x8C27CBF4, 0x8C27CDEC):
                    # Valor normal previo a la confirmación: bit 0x02 limpio.
                    client.write_mem(addr, b"\x09")
            print(f"índice líder parcheado a 0x{value:02X} en P1/P2", flush=True)
        if args.watch_leader:
            for addr in watch_addrs:
                try:
                    client.insert_write_watch(addr, 1)
                    print(f"watch write 0x{addr:08X} armado", flush=True)
                except Exception as exc:
                    print(f"watch 0x{addr:08X} no disponible: {exc}", flush=True)
        if args.watch_leader or args.watch_leader_read:
            for addr in (0x8C27CBA5, 0x8C27CD9D):
                try:
                    client.insert_read_watch(addr, 1)
                    print(f"watch read 0x{addr:08X} armado", flush=True)
                except Exception as exc:
                    print(f"watch read 0x{addr:08X} no disponible: {exc}", flush=True)
        if not args.no_confirm:
            print("Pulsa ENTER para continuar.", flush=True)
            input()
        client.cont()
        other_pad = "P1" if pad_player == "P2" else "P2"
        # Elegir el mismo slot en ambos lados. Cada DOWN avanza una posición;
        # neutralizar después evita que quede latched durante la transición.
        for side in (pad_player, other_pad):
            for _ in range(args.leader_slot):
                send_pad(side, "hat", "DOWN")
                time.sleep(0.08)
                send_pad(side, "hat", "NEUTRAL")
                time.sleep(0.08)
            send_pad(side, "press", "BTN_SOUTH")
            send_pad(side, "hat", "NEUTRAL")
        # Parchear inmediatamente tras la confirmación, antes de que el juego
        # copie el índice a las estructuras de transición.
        if args.patch_leader_index is not None:
            if args.watch_leader_read:
                try:
                    client.wait_stop(timeout=3.0)
                except Exception:
                    client.interrupt()
            else:
                client.interrupt()
            patch_leader_index()
            client.cont()
        if args.watch_leader or args.watch_leader_read:
            try:
                for _ in range(4):
                    reply = client.wait_stop(timeout=1.0)
                    regs = client.read_regs()
                    pc = regs[16] if len(regs) > 16 else 0
                    r2 = regs[2] if len(regs) > 2 else 0
                    r3 = regs[3] if len(regs) > 3 else 0
                    target = (r2 + 0x50) & 0xFFFFFFFF
                    before = client.read_mem(target, 1).hex()
                    print(f"WATCH líder: {reply} PC=0x{pc:08X} r2=0x{r2:08X} "
                          f"target=0x{target:08X} byte={before}", flush=True)
                    if args.patch_leader_index is not None and pc == 0x8C06B3E6:
                        value = args.patch_leader_index & 0xFF
                        client.write_mem((r3 + 1) & 0xFFFFFFFF, bytes([value]))
                        print(f"índice copiado parcheado a 0x{value:02X} en "
                              f"0x{(r3 + 1) & 0xFFFFFFFF:08X}", flush=True)
                    client.cont()
            except Exception as exc:
                print(f"sin hit de watchpoint de líder: {exc}", flush=True)
            if args.watch_leader:
                for addr in watch_addrs:
                    try:
                        client.remove_write_watch(addr, 1)
                    except Exception:
                        pass
            for addr in (0x8C27CBA5, 0x8C27CD9D):
                try:
                    client.remove_read_watch(addr, 1)
                except Exception:
                    pass
        time.sleep(3.0)
        client.interrupt()
        print("PAUSADO en la transición/Order Select. Revisa ambos lados.", flush=True)
        capture_full(client, "order_select")
        combat_watches = (0x8C27CBF4, 0x8C27CDEC)
        if args.watch_combat_flag:
            for addr in combat_watches:
                client.insert_read_watch(addr, 1)
                print(f"watch combat flag read 0x{addr:08X} armado", flush=True)
        if not args.no_confirm:
            print("Pulsa ENTER para elegir los órdenes.", flush=True)
            input()
        patch_leader_index()
        client.cont()
        time.sleep(args.order_delay)
        for button in args.order:
            send_pad(pad_player, "press", order_buttons[button])
            time.sleep(0.08)
        for button in args.order:
            send_pad(other_pad, "press", order_buttons[button])
            time.sleep(0.08)
        if args.watch_combat_flag:
            try:
                for _ in range(8):
                    reply = client.wait_stop(timeout=1.0)
                    regs = client.read_regs()
                    pc = regs[16] if len(regs) > 16 else 0
                    print(f"WATCH flag combate: {reply} PC=0x{pc:08X}", flush=True)
                    client.cont()
            except Exception as exc:
                print(f"fin de lecturas flag combate: {exc}", flush=True)
            for addr in combat_watches:
                try:
                    client.remove_read_watch(addr, 1)
                except Exception:
                    pass
        # Durante el loading la tabla puede seguir en cero. Muestrear sin
        # pausar definitivamente hasta que aparezca al menos un descriptor.
        deadline = time.monotonic() + args.wait_after
        table = b"\x00" * 48
        while time.monotonic() < deadline:
            time.sleep(0.5)
            client.interrupt()
            table = client.read_mem(TABLE, 48)
            active_idle = all(client.read_mem(p + 0xEC, 4) == b"\x00\x00\x00\x00"
                              for p in (PLAYER_BASES[0], PLAYER_BASES[3]))
            if any(table) and active_idle:
                break
            client.cont()
        else:
            client.interrupt()
        if args.patch_final_team_leader is not None:
            value = args.patch_final_team_leader & 0xFF
            for addr in (0x8C27CBA5, 0x8C27CD9D):
                client.write_mem(addr, bytes([value]))
            print(f"team.leader final parcheado a 0x{value:02X} en P1/P2", flush=True)
        capture_full(client, "fight")
        stamp = time.strftime("%Y%m%d_%H%M%S")
        out = pathlib.Path("/tmp") / f"leader_probe_{stamp}.bin"
        out.write_bytes(table)
        ptrs = struct.unpack("<12I", table)
        print("PAUSADO tras la prueba. Tabla:", " ".join(f"{p:#010x}" for p in ptrs), flush=True)
        print(f"Dump guardado en {out}", flush=True)
        print("La ejecución queda pausada. Pulsa ENTER para cerrar esta sesión.", flush=True)
        input()
        client.close()
    finally:
        for proc in reversed(commands):
            if proc.poll() is None:
                proc.terminate()
        for proc in reversed(commands):
            try:
                proc.wait(timeout=2)
            except subprocess.TimeoutExpired:
                proc.kill()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
