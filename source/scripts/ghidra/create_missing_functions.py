#!/usr/bin/env python3
"""Crea en el proyecto Ghidra las funciones que las anotaciones no traen.

Motivo (C0 tarea 4, [recheck](../../docs/research/runtime/c0-ghidra-rebuild-recheck-2026-11-14.md)):
`ghidra_symbols.json` solo contiene 2 de los 10 cuerpos EC94 y ninguno de los
vecinos `0C5DA4`, `0C6056`, `0C613C`. Sin crearlos, el inventario de llamadas y
la alcanzabilidad salen con 3791 direcciones en vez de 3801
([blocker](../../docs/reports/manifest-regeneration-blocker-2026-11-10.md)).

Usa la misma lógica que `import_annotations.apply`: desensambla si hace falta y
crea la función. No cambia el JSON de anotaciones (es la fuente exportada).

Uso (python del venv de PyGhidra; ver ghidra_common.py):
    python scripts/ghidra/create_missing_functions.py kofxi --project /ruta/kofxi_atomis
"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ghidra_common import TARGETS, open_project_rw, program, start  # noqa: E402
import annotations_io as aio  # noqa: E402

# 10 cuerpos EC94 (C1 report, EC94 handlers) y 3 vecinos del C0 tarea 4.
EC94 = ["0x8C0C5854", "0x8C0C4ACE", "0x8C0C5B42", "0x8C0C5238", "0x8C0C53E0",
        "0x8C0C5588", "0x8C0C56F4", "0x8C0C59E0", "0x8C0C4C32", "0x8C0C5C38"]
NEIGHBOURS = ["0x8C0C5DA4", "0x8C0C6056", "0x8C0C613C"]


def create(prog, addresses):
    J = aio.J
    DisassembleCommand = J("ghidra.app.cmd.disassemble.DisassembleCommand")
    CreateFunctionCmd = J("ghidra.app.cmd.function.CreateFunctionCmd")
    TaskMonitor = J("ghidra.util.task.TaskMonitor")
    space = prog.getAddressFactory().getDefaultAddressSpace()
    fm, listing = prog.getFunctionManager(), prog.getListing()
    created, existing, failed = [], [], []
    for text in addresses:
        a = space.getAddress(int(text, 16))
        if fm.getFunctionAt(a) is not None:
            existing.append(text)
            continue
        if prog.getMemory().getBlock(a).isInitialized() and listing.getInstructionAt(a) is None:
            DisassembleCommand(a, None, True).applyTo(prog, TaskMonitor.DUMMY)
        CreateFunctionCmd(a).applyTo(prog, TaskMonitor.DUMMY)
        (created if fm.getFunctionAt(a) is not None else failed).append(text)
    return created, existing, failed


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("target", choices=sorted(TARGETS))
    ap.add_argument("--project", type=Path, required=True)
    args = ap.parse_args()
    tgt = TARGETS[args.target]
    start()
    with open_project_rw(args.project) as proj:
        import pyghidra
        with program(proj, tgt["program"]) as prog:
            with pyghidra.transaction(prog):
                created, existing, failed = create(prog, EC94 + NEIGHBOURS)
            prog.save("create_missing_functions", aio.J("ghidra.util.task.TaskMonitor").DUMMY)
    print(f"creadas {len(created)}: {' '.join(created)}")
    print(f"ya existían {len(existing)}: {' '.join(existing)}")
    if failed:
        raise SystemExit(f"no se pudieron crear: {' '.join(failed)}")


if __name__ == "__main__":
    main()
