#!/usr/bin/env python3
"""Exporta las anotaciones hechas en Ghidra a archivos versionables.

Salida:
    docs/decomp/<target>/ghidra_symbols.json   (fuente de verdad, ver annotations_io.py)
    docs/decomp/<target>/types.h               (C legible generado desde los tipos)

Uso (python del venv de PyGhidra):
    python scripts/ghidra/export_annotations.py bios
    python scripts/ghidra/export_annotations.py bios --project /tmp/p/test.gpr --out /tmp/x

Lee una copia del proyecto guardado: guardar en la GUI antes de exportar.
Con --no-snapshot abre el proyecto directamente (tiene que estar cerrado en la GUI).
"""
import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ghidra_common import (DEFAULT_PROJECT, REPO, TARGETS, hexa, open_project_rw,  # noqa: E402
                           open_project_snapshot, program)
import annotations_io as aio  # noqa: E402


def export(prog, target):
    SourceType = aio.J("ghidra.program.model.symbol.SourceType")
    SymbolType = aio.J("ghidra.program.model.symbol.SymbolType")
    Structure = aio.J("ghidra.program.model.data.Structure")
    Union = aio.J("ghidra.program.model.data.Union")
    Enum = aio.J("ghidra.program.model.data.Enum")
    TypeDef = aio.J("ghidra.program.model.data.TypeDef")
    FuncDef = aio.J("ghidra.program.model.data.FunctionDefinition")
    Pointer = aio.J("ghidra.program.model.data.Pointer")
    Array = aio.J("ghidra.program.model.data.Array")
    # (la versión de instancia choca con la sobrecarga estática en JPype)
    VariableStorage = aio.J("ghidra.program.model.listing.VariableStorage")
    user_src = (SourceType.USER_DEFINED, SourceType.IMPORTED)

    dtm = prog.getDataTypeManager()
    listing = prog.getListing()
    st = prog.getSymbolTable()
    mem = prog.getMemory()

    out = {
        "target": target,
        "program": str(prog.getDomainFile().getPathname()),
        "language": str(prog.getLanguageID()),
        "image_base": hexa(prog.getImageBase().getOffset()),
    }

    out["memory_blocks"] = [{
        "name": str(b.getName()), "start": hexa(b.getStart().getOffset()), "size": hexa(b.getSize()),
        "initialized": bool(b.isInitialized()), "r": bool(b.isRead()), "w": bool(b.isWrite()),
        "x": bool(b.isExecute()), "volatile": bool(b.isVolatile()), "comment": str(b.getComment() or ""),
    } for b in mem.getBlocks()]

    udts = aio.user_types(dtm)
    out["types"] = [aio.ser_type(dt) for dt in udts]

    funcs = []
    for f in prog.getFunctionManager().getFunctions(True):
        if f.isExternal():
            continue
        d = {"addr": hexa(f.getEntryPoint().getOffset())}
        sym = f.getSymbol()
        d["name"] = str(f.getName()) if sym.getSource() != SourceType.DEFAULT else None
        if f.hasNoReturn():
            d["noreturn"] = True
        tags = sorted(str(t.getName()) for t in f.getTags())
        if tags:
            d["tags"] = tags
        if f.getSignatureSource() in user_src:
            d["signature"] = aio.ser_signature(f.getSignature())
        locs = []
        for v in f.getLocalVariables():
            if v.getSource() in user_src:
                locs.append({"name": str(v.getName()), "type": aio.type_str(v.getDataType()),
                             "first_use": int(v.getFirstUseOffset()),
                             "storage": str(VariableStorage.getSerializationString(v.getVariableStorage().getVarnodes()))})
        if locs:
            locs.sort(key=lambda v: (v["storage"], v["first_use"], v["name"]))
            d["locals"] = locs
        funcs.append(d)
    out["functions"] = funcs

    labels = []
    for s in st.getAllSymbols(True):
        if s.getSymbolType() != SymbolType.LABEL or s.getSource() not in user_src:
            continue
        if not s.getParentNamespace().isGlobal() or s.isExternal():
            continue
        labels.append({"addr": hexa(s.getAddress().getOffset()), "name": str(s.getName()),
                       "primary": bool(s.isPrimary())})
    labels.sort(key=lambda l: (l["addr"], not l["primary"], l["name"]))
    out["labels"] = labels

    def is_user_type(dt):
        while isinstance(dt, (Pointer, Array)):
            dt = dt.getDataType()
        return isinstance(dt, (Structure, Union, Enum, TypeDef, FuncDef))

    data = []
    for dd in listing.getDefinedData(True):
        sym = st.getPrimarySymbol(dd.getAddress())
        named = sym is not None and sym.getSource() in user_src
        if named or is_user_type(dd.getDataType()):
            data.append({"addr": hexa(dd.getAddress().getOffset()), "type": aio.type_str(dd.getDataType())})
    out["data"] = data

    comments = []
    it = listing.getCommentAddressIterator(mem, True)
    while it.hasNext():
        a = it.next()
        for name, key in aio.comment_types():
            txt = listing.getComment(key, a)
            if txt:
                comments.append({"addr": hexa(a.getOffset()), "type": name, "text": str(txt)})
    out["comments"] = comments
    return out, udts


def dump(obj):
    return json.dumps(obj, indent=1, ensure_ascii=False) + "\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("target", choices=sorted(TARGETS))
    ap.add_argument("--project", type=Path, default=DEFAULT_PROJECT)
    ap.add_argument("--out", type=Path, help="directorio (default docs/decomp/<target>)")
    ap.add_argument("--no-snapshot", action="store_true")
    args = ap.parse_args()

    outdir = args.out or REPO / "docs" / "decomp" / args.target
    outdir.mkdir(parents=True, exist_ok=True)
    opener = open_project_rw if args.no_snapshot else open_project_snapshot
    with opener(args.project) as proj, program(proj, TARGETS[args.target]["program"]) as prog:
        data, udts = export(prog, args.target)
        (outdir / "ghidra_symbols.json").write_text(dump(data))
        aio.write_types_h(prog.getDataTypeManager(), udts, outdir / "types.h",
                          f"/* Generado por scripts/ghidra/export_annotations.py ({args.target}). No editar a mano. */\n")
    print(f"{args.target}: {len(data['functions'])} funciones, {len(data['labels'])} labels, "
          f"{len(data['types'])} tipos, {len(data['data'])} datos, {len(data['comments'])} comentarios -> {outdir}")


if __name__ == "__main__":
    main()
