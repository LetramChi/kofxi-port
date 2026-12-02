#!/usr/bin/env python3
"""Inspecciona la región estática que prepara las tareas de escena UNI.

Lee una copia snapshot del proyecto Ghidra, por lo que no modifica el proyecto
abierto ni requiere cerrar la GUI. Está pensado para comparar las funciones y
los pools de punteros alrededor de 0x8C0CB790.
"""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ghidra_common import DEFAULT_PROJECT, TARGETS, open_project_snapshot, program


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", type=Path, default=DEFAULT_PROJECT)
    ap.add_argument("--start", type=lambda x: int(x, 0), default=0x8C0CB780)
    ap.add_argument("--end", type=lambda x: int(x, 0), default=0x8C0CBA70)
    ap.add_argument("--decompile", action="store_true")
    ap.add_argument("--force-entry", type=lambda x: int(x, 0), default=0x8C0CB790,
                    help="entrada temporal para --decompile")
    ap.add_argument("--force-end", type=lambda x: int(x, 0), default=0x8C0CB960,
                    help="fin temporal exclusivo para --decompile")
    ap.add_argument("--refs", action="store_true",
                    help="muestra referencias a los globals del gate UNI")
    args = ap.parse_args()

    with open_project_snapshot(args.project) as proj, program(
        proj, TARGETS["kofxi"]["program"]
    ) as prog:
        listing = prog.getListing()
        fm = prog.getFunctionManager()
        memory = prog.getMemory()
        if args.decompile:
            from ghidra.program.model.address import AddressSet
            from ghidra.program.model.symbol import SourceType

            entry = prog.getAddressFactory().getDefaultAddressSpace().getAddress(args.force_entry)
            if fm.getFunctionAt(entry) is None:
                tx = prog.startTransaction("temporary scene function")
                try:
                    fm.createFunction(
                        "temporary_region_%08X" % args.force_entry,
                        entry,
                        AddressSet(entry, prog.getAddressFactory().getDefaultAddressSpace().getAddress(args.force_end)),
                        SourceType.USER_DEFINED,
                    )
                finally:
                    prog.endTransaction(tx, True)
        print(f"region 0x{args.start:08X}-0x{args.end:08X}")
        for f in fm.getFunctions(True):
            ep = f.getEntryPoint().getOffset()
            if args.start <= ep < args.end:
                print(f"FUNCTION 0x{ep:08X} {f.getName()} {f.getSignature().getPrototypeString()}")
        addr = prog.getAddressFactory().getDefaultAddressSpace().getAddress(args.start)
        for cu in listing.getCodeUnits(addr, True):
            a = cu.getAddress().getOffset()
            if a >= args.end:
                break
            raw = bytes((b & 0xFF) for b in cu.getBytes()).hex()
            print(f"ASM 0x{a:08X} {raw:<12} {cu}")
        print("POINTERS")
        for p in [
            0x8C0D93E8,
            0x8C0950F8, 0x8C0950FC, 0x8C095100,
            0x8C0D9D04, 0x8C0D9D08, 0x8C0D9D0C, 0x8C0D9D10,
            0x8C0D9D14, 0x8C0D9D18, 0x8C0D9D1C, 0x8C0D9D20,
            0x8C0D9D24, 0x8C0D9D28, 0x8C0D9D2C, 0x8C0D9D30,
            0x8C0D9D34, 0x8C0D9D38, 0x8C0D9D3C, 0x8C0D9D40,
            0x8C0D9D44, 0x8C0D9D48,
            0x8C0D9EC0, 0x8C0D9EC4, 0x8C0D9EC8, 0x8C0D9ECC,
            0x8C0D9ED0, 0x8C0D9ED4, 0x8C0D9ED8, 0x8C0D9EDC,
            0x8C0D9EE0, 0x8C0D9EE4, 0x8C0D9EE8, 0x8C0D9EEC,
            0x8C0D9EF0, 0x8C0D9EF4, 0x8C0D9EF8, 0x8C0D9EFC,
            0x8C0D9F00, 0x8C0D9F04,
            0x8C0D64F0, 0x8C0D64F4, 0x8C0D64F8,
            0x8C0CDAD4, 0x8C0CDADC, 0x8C0CDAEC, 0x8C0CDAF0,
            0x8C0CDB78, 0x8C0CDB88, 0x8C0CDB8C, 0x8C0CDB94,
            0x8C0CB82C, 0x8C0CB830, 0x8C0CB83C, 0x8C0CB840,
            0x8C0CB970, 0x8C0CB974, 0x8C0CB9D8, 0x8C0CB9DC,
            0x8C0CB9E8, 0x8C0CB9F8, 0x8C0CBA54, 0x8C0CBA60,
            0x8C0CBAB0, 0x8C0CBABC, 0x8C0CBB88, 0x8C0CBB98,
            0x8C0CBBA0, 0x8C0CBBA4, 0x8C0CBBA8,
        ]:
            a = prog.getAddressFactory().getDefaultAddressSpace().getAddress(p)
            try:
                v = memory.getInt(a) & 0xFFFFFFFF
                print(f"PTR 0x{p:08X} -> 0x{v:08X}")
            except Exception as exc:
                print(f"PTR 0x{p:08X} ERROR {exc}")
        if args.refs:
            print("REFERENCES")
            refman = prog.getReferenceManager()
            for p in (0x8C27CB64, 0x8C27CB90, 0x8C217540, 0x8C217544,
                      0x8C35BF24,
                      0x8C27D394, 0x8C27CBA4,
                      0x8C0950CC, 0x8C09525C, 0x8C0D9C58, 0x8C0D9E30,
                      0x8C0CB596, 0x8C0CB790,
                      0x8C0C9FB8, 0x8C0CA038, 0x8C0CD9C4,
                      0x8C0699BC, 0x8C06E0F2, 0x8C079B32,
                      0x8C07A118, 0x8C07A156, 0x8C066992, 0x8C0669EE,
                      0x8C081BE8, 0x8C0EA218, 0x8C0D93DA, 0x8C0D93E8,
                      0x8C369956, 0x8C0EA364):
                a = prog.getAddressFactory().getDefaultAddressSpace().getAddress(p)
                print(f"REF_TARGET 0x{p:08X}")
                for ref in refman.getReferencesTo(a):
                    src = ref.getFromAddress().getOffset()
                    f = fm.getFunctionContaining(ref.getFromAddress())
                    fname = str(f.getName()) if f is not None else "<no-function>"
                    print(f"REF 0x{src:08X} {ref.getReferenceType()} {fname}")
                    if str(ref.getReferenceType()).endswith("CALL") or "CALL" in str(ref.getReferenceType()):
                        before = ref.getFromAddress().subtract(0x10)
                        for cu in listing.getCodeUnits(before, True):
                            ca = cu.getAddress().getOffset()
                            if ca > src:
                                break
                            print(f"CTX 0x{ca:08X} {cu}")
                            if p == 0x8C0950CC and "mov.w" in str(cu):
                                for literal in re.findall(r"0x[0-9a-fA-F]{8}", str(cu)):
                                    la = prog.getAddressFactory().getDefaultAddressSpace().getAddress(int(literal, 16))
                                    try:
                                        print(f"CTX_POOL 0x{int(literal, 16):08X} {memory.getShort(la) & 0xFFFF:04X}")
                                    except Exception:
                                        pass
        if args.decompile:
            from ghidra.app.decompiler import DecompInterface, DecompileOptions
            from ghidra.util.task import ConsoleTaskMonitor

            ifc = DecompInterface()
            ifc.setOptions(DecompileOptions())
            ifc.openProgram(prog)
            mon = ConsoleTaskMonitor()
            for f in fm.getFunctions(True):
                ep = f.getEntryPoint().getOffset()
                if args.start <= ep < args.end and not f.isExternal() and not f.isThunk():
                    res = ifc.decompileFunction(f, 60, mon)
                    print(f"DECOMP 0x{ep:08X} {f.getName()}")
                    if res and res.decompileCompleted():
                        print(res.getDecompiledFunction().getC())
                    else:
                        print("<decompilation failed>")
            ifc.dispose()


if __name__ == "__main__":
    main()
