#!/usr/bin/env python3
"""Reaplica docs/decomp/<target>/ghidra_symbols.json sobre un proyecto Ghidra.

Si el programa no existe en el proyecto, lo importa desde el binario del target
(lenguaje, base y bloques de memoria según el JSON). Pensado para una máquina
nueva o un proyecto limpio; el proyecto NO puede estar abierto en la GUI.

Uso (python del venv de PyGhidra):
    python scripts/ghidra/import_annotations.py bios --project ~/otro/proyecto.gpr --create
    python scripts/ghidra/import_annotations.py bios --project ... --analyze   # autoanálisis antes de aplicar
    python scripts/ghidra/import_annotations.py bios --json /ruta/ghidra_symbols.json ...

No borra nada que no esté en el JSON (funciones, labels o comentarios extra quedan).
"""
import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ghidra_common import REPO, TARGETS, open_project_rw, program, start  # noqa: E402
import annotations_io as aio  # noqa: E402


def import_binary(proj, tgt, ann):
    pyghidra = start()
    J = aio.J
    File = J("java.io.File")
    BinaryLoader = J("ghidra.app.util.opinion.BinaryLoader")
    ProgramLoader = J("ghidra.app.util.importer.ProgramLoader")
    TaskMonitor = J("ghidra.util.task.TaskMonitor")
    path = tgt["program"]
    folder, name = path.rsplit("/", 1)
    with ProgramLoader.builder() \
            .source(File(str(tgt["binary"]))) \
            .project(proj) \
            .projectFolderPath(folder or "/") \
            .name(name) \
            .loaders(BinaryLoader) \
            .language(ann["language"]) \
            .monitor(TaskMonitor.DUMMY) \
            .load() as results:
        results.save(TaskMonitor.DUMMY)
    return pyghidra


def ensure_blocks(prog, ann):
    mem = prog.getMemory()
    space = prog.getAddressFactory().getDefaultAddressSpace()
    base = int(ann["image_base"], 16)
    if prog.getImageBase().getOffset() != base:
        prog.setImageBase(space.getAddress(base), True)
    TaskMonitor = aio.J("ghidra.util.task.TaskMonitor")
    for b in ann["memory_blocks"]:
        start = space.getAddress(int(b["start"], 16))
        blk = mem.getBlock(start)
        if blk is None:
            if b["initialized"]:
                raise SystemExit(f"bloque inicializado {b['name']} no existe tras importar el binario")
            blk = mem.createUninitializedBlock(b["name"], start, int(b["size"], 16), False)
        elif str(blk.getName()) != b["name"]:
            blk.setName(b["name"])
        blk.setRead(b["r"]); blk.setWrite(b["w"]); blk.setExecute(b["x"])
        blk.setVolatile(b["volatile"]); blk.setComment(b["comment"] or None)


def apply(prog, ann):
    J = aio.J
    SourceType = J("ghidra.program.model.symbol.SourceType")
    TaskMonitor = J("ghidra.util.task.TaskMonitor")
    DisassembleCommand = J("ghidra.app.cmd.disassemble.DisassembleCommand")
    CreateFunctionCmd = J("ghidra.app.cmd.function.CreateFunctionCmd")
    ApplySig = J("ghidra.app.cmd.function.ApplyFunctionSignatureCmd")
    VariableStorage = J("ghidra.program.model.listing.VariableStorage")
    LocalVariableImpl = J("ghidra.program.model.listing.LocalVariableImpl")
    USER = SourceType.USER_DEFINED

    space = prog.getAddressFactory().getDefaultAddressSpace()
    A = lambda s: space.getAddress(int(s, 16))  # noqa: E731
    dtm = prog.getDataTypeManager()
    listing = prog.getListing()
    fm = prog.getFunctionManager()
    st = prog.getSymbolTable()

    aio.import_types(ann["types"], dtm)

    for fd in ann["functions"]:
        a = A(fd["addr"])
        f = fm.getFunctionAt(a)
        if f is None:
            if prog.getMemory().getBlock(a).isInitialized() and listing.getInstructionAt(a) is None:
                DisassembleCommand(a, None, True).applyTo(prog, TaskMonitor.DUMMY)
            CreateFunctionCmd(a).applyTo(prog, TaskMonitor.DUMMY)
            f = fm.getFunctionAt(a)
            if f is None:
                print(f"AVISO: no se pudo crear la función en {fd['addr']}")
                continue
        if fd.get("name"):
            f.setName(fd["name"], USER)
        if "signature" in fd:
            sig = aio.build_funcdef(fd.get("name") or str(f.getName()), fd["signature"], dtm)
            ApplySig(a, sig, USER).applyTo(prog, TaskMonitor.DUMMY)
        f.setNoReturn(bool(fd.get("noreturn")))
        for t in fd.get("tags", []):
            f.addTag(t)
        for v in fd.get("locals", []):
            stor = VariableStorage.deserialize(prog, v["storage"])
            lv = LocalVariableImpl(v["name"], v["first_use"], aio.resolve_type(v["type"], dtm), stor, prog)
            existing = [x for x in f.getLocalVariables() if x.getVariableStorage().equals(stor)
                        and x.getFirstUseOffset() == v["first_use"]]
            for x in existing:
                f.removeVariable(x)
            f.addLocalVariable(lv, USER)

    for lb in ann["labels"]:
        a = A(lb["addr"])
        s = st.getGlobalSymbol(lb["name"], a)
        if s is None:
            s = st.createLabel(a, lb["name"], USER)
        if lb["primary"]:
            s.setPrimary()

    for dd in ann["data"]:
        a = A(dd["addr"])
        dt = aio.resolve_type(dd["type"], dtm)
        cur = listing.getDataAt(a)
        if cur is not None and aio.type_str(cur.getDataType()) == dd["type"]:
            continue
        listing.clearCodeUnits(a, a.add(max(dt.getLength(), 1) - 1), False)
        listing.createData(a, dt)

    keys = dict(aio.comment_types())
    for c in ann["comments"]:
        listing.setComment(A(c["addr"]), keys[c["type"]], c["text"])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("target", choices=sorted(TARGETS))
    ap.add_argument("--project", type=Path, required=True, help="proyecto destino (.gpr o dir/nombre)")
    ap.add_argument("--create", action="store_true", help="crear el proyecto si no existe")
    ap.add_argument("--json", type=Path)
    ap.add_argument("--analyze", action="store_true", help="autoanálisis antes de aplicar")
    args = ap.parse_args()

    tgt = TARGETS[args.target]
    ann = json.loads((args.json or REPO / "docs" / "decomp" / args.target / "ghidra_symbols.json").read_text())
    with open_project_rw(args.project, create=args.create) as proj:
        if proj.getProjectData().getFile(tgt["program"]) is None:
            print(f"importando {tgt['binary']} como {tgt['program']}")
            import_binary(proj, tgt, ann)
        pyghidra = start()
        with program(proj, tgt["program"]) as prog:
            with pyghidra.transaction(prog):
                ensure_blocks(prog, ann)
            if args.analyze:
                pyghidra.analyze(prog)
            with pyghidra.transaction(prog):
                apply(prog, ann)
            prog.save("import_annotations", aio.J("ghidra.util.task.TaskMonitor").DUMMY)
    print(f"{args.target}: aplicadas {len(ann['functions'])} funciones, {len(ann['labels'])} labels, "
          f"{len(ann['types'])} tipos, {len(ann['data'])} datos, {len(ann['comments'])} comentarios")


if __name__ == "__main__":
    main()
