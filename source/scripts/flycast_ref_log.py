#!/usr/bin/env python3
"""Referencia del ROM original de KOF XI en Flycast (Windows).

Lee la RAM del SH-4 desde el proceso de Flycast con ReadProcessMemory y
registra, por muestra, el word de escena y el estado de equipos/orden con las
mismas direcciones que usa el recomp (ver docs/research/runtime/).  Sirve de
referencia independiente para los frentes F1/F2/F4: nombra pantallas, confirma
si un orden entra en combate y permite comparar la cadena de escena y las
banderas de resultado.

No carga Lua ni toca el emulador: solo lee memoria.  Requiere Flycast
(flycast.exe) con KOF XI cargado y, para encontrar la base, la firma de la
imagen del juego (constante, presente desde el arranque).

Uso en vivo (Flycast abierto con KOF XI):
    python scripts/flycast_ref_log.py --seconds 600 --out artifacts/flycast-ref/run1
    python scripts/flycast_ref_log.py --seconds 600 --out artifacts/flycast-ref/run1 \
        --dump-ram-on-scene        # guarda un volcado de 16 MB por cambio de escena

Modo offline (comprueba el parseo sobre un volcado de 16 MB):
    python scripts/flycast_ref_log.py --snapshot memorysnapshots/snapshots/char_select_ash.bin

Salida: events.ndjson (una linea por muestra; eventos kind=scene aparte),
transiciones de escena por stdout y, opcionalmente, RAM en cada cambio.
"""
from __future__ import annotations

import argparse
import ctypes
import ctypes.wintypes as wt
import json
import struct
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

# ---------------------------------------------------------------------------
# Direcciones guest (offset crudo en RAM; BASE = 0x0C000000 al leer con Flycast)
# Mismas que recomp/devices/versus.cpp y docs/architecture/runtime/runtime-globals.md
# ---------------------------------------------------------------------------
SCENE = 0x27CB64          # u32 (anterior << 16) | actual
SCENE_COUNTER = 0x27CB90  # u32
CLOCK = 0x27CB78          # u16 segundos de ronda que corre el reloj real
RESULT_SIDES = 0x27CA8A   # u16 banderas de lado (testadas con & 3)
RESULT_RANK = 0x27CA9C    # u8  rango (ramas de victoria escriben 1..5)
RESULT_GATE = 0x369E19    # u8  compuerta (bit 2)
SEL_PHASE = 0x18F184      # u8  == 17 durante la rejilla de seleccion
ORDER_PHASE = 0x18F1FE    # u8  == 4 durante el menu de orden
TEAMS = (0x27CB54, 0x27CD4C)  # P1, P2 (stride 0x1F8)
TEAM_STRIDE = 0x1F8
COUNTERS = (0x27CBA4, 0x27CD9C)  # base de contadores por lado (stride 0x1F8)

# Bloque contiguo que cubre el area de equipos/camara/escena/resultado.  Se lee
# de una sola vez para reducir llamadas al sistema.
BLOCK_START = 0x27CA00
BLOCK_SIZE = 0x600

# Firma de la imagen del juego en RAM: cadena del menu de debug en
# EPR/file 0x100050 -> RAM 0x100050 + 0xFF00 = 0x10FF50.  Unica en el volcado.
SIG_OFFSET = 0x10FF50
SIG = b"MUTEKI      :\x00\x00\x00No Life     :\x00\x00\x00"

PROCESS_VM_READ = 0x0010
PROCESS_QUERY_INFORMATION = 0x0400
PROCESS_QUERY_LIMITED_INFORMATION = 0x1000
MEM_COMMIT = 0x1000
PAGE_READABLE = (0x02, 0x04, 0x08, 0x20, 0x40, 0x80)  # R, RW, WC, ER, ERW, EWC

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)


class MEMORY_BASIC_INFORMATION(ctypes.Structure):
    _fields_ = [
        ("BaseAddress", ctypes.c_void_p),
        ("AllocationBase", ctypes.c_void_p),
        ("AllocationProtect", wt.DWORD),
        ("RegionSize", ctypes.c_size_t),
        ("State", wt.DWORD),
        ("Protect", wt.DWORD),
        ("Type", wt.DWORD),
    ]


def _resolve(*names):
    for name in names:
        func = getattr(kernel32, name, None)
        if func is not None:
            return func
    raise OSError(f"kernel32 no exporta ninguna de {names}")


_enum_processes = None
_query_image = None


def _setup_prototypes() -> None:
    global _enum_processes, _query_image
    _enum_processes = _resolve("K32EnumProcesses", "EnumProcesses")
    _enum_processes.argtypes = [ctypes.POINTER(wt.DWORD), wt.DWORD, ctypes.POINTER(wt.DWORD)]
    _enum_processes.restype = wt.BOOL
    _query_image = _resolve("K32QueryFullProcessImageNameW", "QueryFullProcessImageNameW")
    _query_image.argtypes = [wt.HANDLE, wt.DWORD, wt.LPWSTR, ctypes.POINTER(wt.DWORD)]
    _query_image.restype = wt.BOOL
    kernel32.OpenProcess.argtypes = [wt.DWORD, wt.BOOL, wt.DWORD]
    kernel32.OpenProcess.restype = wt.HANDLE
    kernel32.CloseHandle.argtypes = [wt.HANDLE]
    kernel32.CloseHandle.restype = wt.BOOL
    kernel32.VirtualQueryEx.argtypes = [wt.HANDLE, ctypes.c_void_p,
                                        ctypes.POINTER(MEMORY_BASIC_INFORMATION), ctypes.c_size_t]
    kernel32.VirtualQueryEx.restype = ctypes.c_size_t
    kernel32.ReadProcessMemory.argtypes = [wt.HANDLE, ctypes.c_void_p, ctypes.c_void_p,
                                           ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    kernel32.ReadProcessMemory.restype = wt.BOOL


def list_pids() -> list[int]:
    count = 4096
    arr = (wt.DWORD * count)()
    needed = wt.DWORD()
    if not _enum_processes(arr, ctypes.sizeof(arr), ctypes.byref(needed)):
        return []
    return list(arr[: needed.value // ctypes.sizeof(wt.DWORD)])


def process_name(handle: int) -> str:
    buf = ctypes.create_unicode_buffer(32768)
    size = wt.DWORD(len(buf))
    if _query_image(handle, 0, buf, ctypes.byref(size)):
        return buf.value
    return ""


def find_flycast() -> int | None:
    for pid in list_pids():
        handle = kernel32.OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, False, pid)
        if not handle:
            continue
        try:
            name = process_name(handle).lower()
        finally:
            kernel32.CloseHandle(handle)
        if name.endswith("flycast.exe"):
            return pid
    return None


def read_mem(handle: int, addr: int, size: int) -> bytes | None:
    buf = ctypes.create_string_buffer(size)
    read = ctypes.c_size_t(0)
    if not kernel32.ReadProcessMemory(handle, ctypes.c_void_p(addr), buf, size, ctypes.byref(read)):
        return None
    return buf.raw[: read.value]


def iter_regions(handle: int):
    mbi = MEMORY_BASIC_INFORMATION()
    addr = 0
    while True:
        if kernel32.VirtualQueryEx(handle, ctypes.c_void_p(addr), ctypes.byref(mbi),
                                   ctypes.sizeof(mbi)) == 0:
            break
        base = mbi.BaseAddress or 0
        size = mbi.RegionSize
        if size == 0:
            break
        yield base, size, mbi.State, mbi.Protect
        addr = base + size
        if addr <= base:
            break


def find_ram_base(handle: int, verbose: bool = False) -> int | None:
    """Devuelve la base de los 16 MB de RAM del SH-4, o None."""
    for base, size, state, protect in iter_regions(handle):
        if state != MEM_COMMIT or (protect & 0x100):  # PAGE_GUARD
            continue
        if (protect & 0xFF) not in PAGE_READABLE:
            continue
        if size < 0x800000:  # la RAM son 16 MB; evita escanear regiones pequenas
            continue
        # Lee en trozos de 4 MB por si alguna pagina falla a mitad de region.
        chunk = 0x400000
        pos = base
        end = base + size
        carry = b""
        while pos < end:
            n = min(chunk, end - pos)
            data = read_mem(handle, pos, n)
            if data is None:
                # Reintenta por paginas de 64 KB.
                pos += chunk
                carry = b""
                continue
            scan = carry + data
            idx = scan.find(SIG)
            if idx >= 0:
                hit = pos - len(carry) + idx
                candidate = hit - SIG_OFFSET
                if validate_base(handle, candidate):
                    return candidate
                if verbose:
                    print(f"  firma en {hit:#x} -> base {candidate:#x} no valida", file=sys.stderr)
            carry = scan[-(len(SIG) - 1):] if len(SIG) > 1 else b""
            pos += n
    return None


def validate_base(handle: int, base: int) -> bool:
    """Comprueba invariantes con la base propuesta."""
    if base < 0 or base > (1 << 63):
        return False
    scene = read_mem(handle, base + SCENE, 4)
    if not scene:
        return False
    value = struct.unpack("<I", scene)[0]
    cur, prev = value & 0xFFFF, value >> 16
    if cur > 0x030D or prev > 0x030D:
        return False
    sel = read_mem(handle, base + SEL_PHASE, 1)
    order = read_mem(handle, base + ORDER_PHASE, 1)
    if sel and sel[0] > 0x40:
        return False
    if order and order[0] > 0x20:
        return False
    return True


# ---------------------------------------------------------------------------
# Parseo del estado
# ---------------------------------------------------------------------------
def parse_block(block: bytes, block_start: int):
    def u8(off): return block[off - block_start]
    def u16(off): return struct.unpack_from("<H", block, off - block_start)[0]
    def u32(off): return struct.unpack_from("<I", block, off - block_start)[0]

    scene = u32(SCENE)
    out = {
        "scene": scene,
        "scene_cur": scene & 0xFFFF,
        "scene_prev": scene >> 16,
        "scene_counter": u32(SCENE_COUNTER),
        "clock": u16(CLOCK),
        "result": {"side_bits": u16(RESULT_SIDES), "rank": u8(RESULT_RANK)},
    }
    for side in range(2):
        team = TEAMS[side]
        counters = COUNTERS[side]
        chars = []
        for slot in range(3):
            base = team + 0x150 + slot * 0x20
            chars.append({
                "char_id": u8(base),
                "health": u16(base + 4),
                "stun": u16(base + 8),
                "guard": u16(base + 0xA),
                "flags": u8(team + 0x15C + slot * 0x20),
            })
        out[f"p{side + 1}"] = {
            # Miembro activo real: team+0x53 (= 0x27CBA4+3), el byte que el motor lee y escribe
            # (ver kPoint en recomp/devices/versus.cpp). team+0x03 no lo referencia el juego.
            "point": u8(team + 0x53),
            # El lider es el bit 0x80 de las flags del miembro (team+0x15C+slot*0x20), el mismo
            # que usa la confirmacion del orden. team+0x01 no lo referencia el juego; se conserva
            # el byte crudo por trazabilidad.
            "leader": next((i for i, c in enumerate(chars) if c["flags"] & 0x80), 255),
            "leader_byte": u8(team + 0x01),
            "size": u8(team + 0x55),
            "human": u8(team + 0x5A),
            "order": [u8(team + 0x78 + i) for i in range(3)],
            "chars": chars,
            "counters": {
                "p20": u16(counters + 0x20), "p22": u16(counters + 0x22),
                "p24": u16(counters + 0x24), "p26": u16(counters + 0x26),
                "b1": u8(counters + 1), "b2b": u8(counters + 0x2B),
            },
        }
    return out


def parse_sample(block: bytes, block_start: int, handle, base: int) -> dict:
    sample = parse_block(block, block_start)
    sample["sel_phase"] = (read_mem(handle, base + SEL_PHASE, 1) or b"\x00")[0]
    sample["order_phase"] = (read_mem(handle, base + ORDER_PHASE, 1) or b"\x00")[0]
    sample["gate"] = (read_mem(handle, base + RESULT_GATE, 1) or b"\xff")[0]
    return sample


# ---------------------------------------------------------------------------
# Modo offline (volcado de 16 MB): reutiliza el mismo parseo.
# ---------------------------------------------------------------------------
def run_snapshot(path: Path) -> int:
    data = path.read_bytes()
    if len(data) < 0x1000000:
        print(f"ERROR: {path} mide {len(data)} < 16 MB", file=sys.stderr)
        return 2
    idx = data.find(SIG)
    if idx < 0:
        print("ERROR: no se encontro la firma de la imagen en el volcado", file=sys.stderr)
        return 2
    base = idx - SIG_OFFSET
    print(f"volcado {path.name}: firma en {idx:#x} -> base {base:#x}")

    class FH:
        def __init__(self, buf): self.buf = buf
        def read(self, base, off, size): return self.buf[base + off: base + off + size]

    fh = FH(data)
    block = fh.read(base, BLOCK_START, BLOCK_SIZE)
    sample = parse_block(block, BLOCK_START)
    sample["sel_phase"] = fh.read(base, SEL_PHASE, 1)[0]
    sample["order_phase"] = fh.read(base, ORDER_PHASE, 1)[0]
    sample["gate"] = fh.read(base, RESULT_GATE, 1)[0]
    print(json.dumps(sample, indent=2))
    return 0


# ---------------------------------------------------------------------------
# Modo en vivo
# ---------------------------------------------------------------------------
def run_live(args) -> int:
    pid = find_flycast()
    if pid is None:
        print("ERROR: no hay flycast.exe en ejecucion.", file=sys.stderr)
        return 1
    handle = kernel32.OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, False, pid)
    if not handle:
        print(f"ERROR: no pude abrir flycast.exe (PID {pid}); error {ctypes.get_last_error()}",
              file=sys.stderr)
        return 1
    print(f"Conectado a flycast.exe (PID {pid}); buscando RAM del SH-4...", flush=True)
    base = None
    for attempt in range(60):
        base = find_ram_base(handle)
        if base is not None:
            break
        time.sleep(1)
    if base is None:
        print("ERROR: no se encontro la RAM del SH-4 (¿el juego esta cargado y en un menu/pelea?)",
              file=sys.stderr)
        kernel32.CloseHandle(handle)
        return 1
    print(f"RAM base en {base:#x} (guest). Escena actual "
          f"{(read_mem(handle, base + SCENE, 4) or b'')[::-1].hex()}", flush=True)

    out = args.out
    out.mkdir(parents=True, exist_ok=True)
    events = (out / "events.ndjson").open("w", encoding="utf-8")
    header = {
        "kind": "header", "version": 1, "mode": "flycast-original",
        "pid": pid, "ram_base": base, "interval": args.interval,
        "started": datetime.now(timezone.utc).isoformat(),
    }
    events.write(json.dumps(header) + "\n")
    events.flush()

    last_scene = None
    n = 0
    t0 = time.perf_counter()
    try:
        while True:
            if args.seconds and (time.perf_counter() - t0) >= args.seconds:
                break
            block = read_mem(handle, base + BLOCK_START, BLOCK_SIZE)
            if block is None or len(block) < BLOCK_SIZE:
                time.sleep(args.interval)
                continue
            sample = parse_sample(block, BLOCK_START, handle, base)
            sample["kind"] = "sample"
            sample["n"] = n
            sample["t"] = round(time.perf_counter() - t0, 3)
            events.write(json.dumps(sample) + "\n")
            if sample["scene"] != last_scene:
                if last_scene is not None:
                    print(f"[{sample['t']:8.2f}s n={n:6d}] escena "
                          f"{sample['scene_prev']:#06x} -> {sample['scene_cur']:#06x} "
                          f"sel={sample['sel_phase']} order={sample['order_phase']}", flush=True)
                    events.write(json.dumps({
                        "kind": "scene", "n": n, "t": sample["t"],
                        "prev": sample["scene_prev"], "cur": sample["scene_cur"],
                        "sel_phase": sample["sel_phase"], "order_phase": sample["order_phase"],
                    }) + "\n")
                    if args.dump_ram_on_scene:
                        ram = read_mem(handle, base, 0x1000000)
                        if ram:
                            name = f"ram-{n:06d}-{sample['scene_prev']:04x}2{sample['scene_cur']:04x}.bin"
                            (out / name).write_bytes(ram)
                last_scene = sample["scene"]
            if n % 30 == 0:
                events.flush()
            n += 1
            time.sleep(args.interval)
    except KeyboardInterrupt:
        print("Interrumpido por el usuario.", file=sys.stderr)
    finally:
        events.write(json.dumps({"kind": "end", "n": n,
                                 "t": round(time.perf_counter() - t0, 3)}) + "\n")
        events.close()
        kernel32.CloseHandle(handle)
    print(f"Listo: {n} muestras -> {out / 'events.ndjson'}")
    return 0


def main() -> int:
    _setup_prototypes()
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--seconds", type=float, default=600.0,
                        help="duracion de la captura en vivo (0 = sin limite)")
    parser.add_argument("--interval", type=float, default=0.016,
                        help="segundos entre muestras (~60 Hz por defecto)")
    parser.add_argument("--out", type=Path, default=Path("artifacts/flycast-ref/run"),
                        help="directorio de salida (events.ndjson [+ RAM por escena])")
    parser.add_argument("--dump-ram-on-scene", action="store_true",
                        help="guarda un volcado de 16 MB en cada cambio de escena")
    parser.add_argument("--snapshot", type=Path,
                        help="analiza un volcado de 16 MB en disco (modo offline)")
    args = parser.parse_args()
    if args.snapshot:
        return run_snapshot(args.snapshot)
    return run_live(args)


if __name__ == "__main__":
    raise SystemExit(main())
