#!/usr/bin/env python3
"""Solo para test_roundtrip.sh --seed: crea una anotación de cada clase sobre un
proyecto de prueba (nunca sobre el proyecto real) para ejercitar export/import."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ghidra_common import TARGETS, open_project_rw, program, start  # noqa: E402
import annotations_io as aio  # noqa: E402


def main():
    target, proj_path = sys.argv[1], Path(sys.argv[2])
    pyghidra = start()
    J = aio.J
    SourceType = J("ghidra.program.model.symbol.SourceType")
    CategoryPath = J("ghidra.program.model.data.CategoryPath")
    SDT = J("ghidra.program.model.data.StructureDataType")
    EDT = J("ghidra.program.model.data.EnumDataType")
    TDT = J("ghidra.program.model.data.TypedefDataType")
    PDT = J("ghidra.program.model.data.PointerDataType")
    ADT = J("ghidra.program.model.data.ArrayDataType")
    H = J("ghidra.program.model.data.DataTypeConflictHandler").REPLACE_HANDLER
    ApplySig = J("ghidra.app.cmd.function.ApplyFunctionSignatureCmd")
    TaskMonitor = J("ghidra.util.task.TaskMonitor")
    LocalVariableImpl = J("ghidra.program.model.listing.LocalVariableImpl")
    USER = SourceType.USER_DEFINED

    with open_project_rw(proj_path) as proj, program(proj, TARGETS[target]["program"]) as prog:
        with pyghidra.transaction(prog):
            dtm = prog.getDataTypeManager()
            sp = prog.getAddressFactory().getDefaultAddressSpace()
            cat = CategoryPath("/" + target)
            u32 = aio.resolve_type("/uint", dtm)
            u16 = aio.resolve_type("/ushort", dtm)
            e = EDT(cat, "TestMode", 1)
            e.add("MODE_A", 0, "primero"); e.add("MODE_B", 5, None)
            e = dtm.addDataType(e, H)
            s = SDT(cat, "TestHeader", 0x20, dtm)
            s.replaceAtOffset(0, u32, 4, "magic", "SYSTEM_X")
            s.replaceAtOffset(4, u16, 2, "unk_0x04", None)
            s.replaceAtOffset(6, e, 1, "mode", None)
            s.replaceAtOffset(8, ADT(u32, 4, 4, dtm), 16, "table", None)
            s = dtm.addDataType(s, H)
            s.replaceAtOffset(0x18, PDT(s, dtm), 4, "next", None)  # auto-referencia
            td = dtm.addDataType(TDT(cat, "TestHeaderPtr", PDT(s, dtm), dtm), H)
            fdef = aio.build_funcdef("test_cb", {"return": "/void", "params": [
                {"name": "hdr", "type": "/" + target + "/TestHeader *"}]}, dtm, "/" + target + "/test_cb")
            dtm.addDataType(fdef, H)

            f = prog.getFunctionManager().getFunctions(True).next()
            a = f.getEntryPoint()
            f.setName("test_func", USER)
            sig = aio.build_funcdef("test_func", {"return": "/int", "params": [
                {"name": "hdr", "type": "/" + target + "/TestHeaderPtr"}, {"name": "n", "type": "/uint"}]}, dtm)
            ApplySig(a, sig, USER).applyTo(prog, TaskMonitor.DUMMY)
            f.setNoReturn(True)
            f.addTag("TEST_TAG")
            f.addLocalVariable(LocalVariableImpl("local_counter", u32, -8, prog), USER)

            ram = [b for b in prog.getMemory().getBlocks() if not b.isInitialized()]
            base = ram[0].getStart() if ram else a.add(0x100)
            st = prog.getSymbolTable()
            st.createLabel(base, "g_test_header", USER)
            st.createLabel(base, "g_test_alias", USER)
            prog.getListing().createData(base, s)
            st.createLabel(base.add(0x40), "g_test_counter", USER)
            prog.getListing().createData(base.add(0x40), u32)
            lst = prog.getListing()
            for name, key in aio.comment_types():
                lst.setComment(a, key, f"comentario {name} con acentos: ñandú")
        prog.save("seed", TaskMonitor.DUMMY)
    print("seed aplicado")


if __name__ == "__main__":
    main()
