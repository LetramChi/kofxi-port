#!/usr/bin/env python3
"""Exporta un .c (decompilado) y un .asm (listado) por función.

Salida: decomp/_ghidra_export/<target>/<ADDR>_<nombre>.{c,asm}
(no se commitea; es para que los agentes hagan grep sin saturar el MCP).

Uso (con el python del venv de PyGhidra, ver ghidra_common.py):
    python scripts/ghidra/export_decomp.py bios
    python scripts/ghidra/export_decomp.py kofxi --only 0x8C01BAE0,0x8C01BB40
    python scripts/ghidra/export_decomp.py bios --project /ruta/proyecto.gpr

Lee una copia del proyecto guardado (la GUI puede seguir abierta).
"""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ghidra_common import DEFAULT_PROJECT, REPO, TARGETS, open_project_snapshot, program  # noqa: E402


def safe(name: str) -> str:
    return re.sub(r"[^A-Za-z0-9_.-]", "_", name)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("target", choices=sorted(TARGETS))
    ap.add_argument("--project", type=Path, default=DEFAULT_PROJECT)
    ap.add_argument("--out", type=Path)
    ap.add_argument("--only", help="lista de direcciones separadas por coma")
    ap.add_argument("--timeout", type=int, default=60)
    args = ap.parse_args()

    tgt = TARGETS[args.target]
    out = args.out or REPO / "decomp" / "_ghidra_export" / args.target
    out.mkdir(parents=True, exist_ok=True)
    only = {int(a, 16) for a in args.only.split(",")} if args.only else None

    with open_project_snapshot(args.project) as proj, program(proj, tgt["program"]) as prog:
        from ghidra.app.decompiler import DecompInterface, DecompileOptions
        from ghidra.util.task import ConsoleTaskMonitor

        mon = ConsoleTaskMonitor()
        ifc = DecompInterface()
        ifc.setOptions(DecompileOptions())
        if not ifc.openProgram(prog):
            raise SystemExit("no se pudo iniciar el decompilador: " + str(ifc.getLastMessage()))
        listing = prog.getListing()
        n_ok = n_fail = 0
        for f in prog.getFunctionManager().getFunctions(True):
            ep = f.getEntryPoint().getOffset()
            if only is not None and ep not in only:
                continue
            if f.isExternal() or f.isThunk():
                continue
            blk = prog.getMemory().getBlock(f.getEntryPoint())
            if blk is None or not blk.isInitialized():
                continue  # stubs en RAM (código cargado en runtime, sin bytes)
            stem = out / f"{ep:08X}_{safe(f.getName())}"

            lines = [f"; {f.getName()} @ 0x{ep:08X}  sig: {f.getSignature().getPrototypeString()}"]
            for ins in listing.getCodeUnits(f.getBody(), True):
                a = ins.getAddress()
                lbl = ins.getLabel()
                if lbl and a.getOffset() != ep:
                    lines.append(f"{lbl}:")
                eol = ins.getComment(ins.EOL_COMMENT)
                raw = bytes((b & 0xFF) for b in ins.getBytes()).hex()
                lines.append(f"  {a.getOffset():08X}  {raw:<8}  {ins}" + (f"   ; {eol}" if eol else ""))
            stem.with_suffix(".asm").write_text("\n".join(lines) + "\n")

            res = ifc.decompileFunction(f, args.timeout, mon)
            if res is not None and res.decompileCompleted():
                code = res.getDecompiledFunction().getC()
                n_ok += 1
            else:
                code = f"/* decompilación falló: {res.getErrorMessage() if res else 'sin resultado'} */\n"
                n_fail += 1
            stem.with_suffix(".c").write_text(f"/* 0x{ep:08X} | {f.getName()} */\n" + str(code))
        ifc.dispose()
    print(f"{args.target}: {n_ok} decompiladas, {n_fail} fallidas -> {out}")


if __name__ == "__main__":
    main()
