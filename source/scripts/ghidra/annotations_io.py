"""Serialización de anotaciones de Ghidra <-> JSON (compartido por export/import).

Formato de `docs/decomp/<target>/ghidra_symbols.json` (todo ordenado por
dirección / ruta para que los diffs de git sean legibles):

    target, program, language, image_base
    memory_blocks: [{name, start, size, initialized, r, w, x, volatile, comment}]
    types:     structs/unions/enums/typedefs/function defs definidos en el programa
    functions: [{addr, name, noreturn, tags, signature?, locals?}]
    labels:    [{addr, name, primary}]            (solo nombres USER_DEFINED/IMPORTED)
    data:      [{addr, type}]                     (globals con nombre o tipo de usuario)
    comments:  [{addr, type, text}]

Referencias a tipos como string: ruta del tipo base ("/uint", "/bios/Foo") con
sufijos " *" (puntero) y "[N]" (array), p. ej. "/bios/Foo *[4]".
"""
import re

TYPE_KINDS = ("struct", "union", "enum", "typedef", "funcdef")


def J(name):
    import jpype
    return jpype.JClass(name)


# ---------------------------------------------------------------- tipos

def type_str(dt):
    Pointer = J("ghidra.program.model.data.Pointer")
    Array = J("ghidra.program.model.data.Array")
    if dt is None:
        return "/void"
    if isinstance(dt, Pointer):
        inner = dt.getDataType()
        return (type_str(inner) if inner is not None else "/void") + " *"
    if isinstance(dt, Array):
        return f"{type_str(dt.getDataType())}[{dt.getNumElements()}]"
    return str(dt.getPathName())


_ARR = re.compile(r"^(.*)\[(\d+)\]$")


def resolve_type(s, dtm):
    """Inverso de type_str. Busca en el DTM del programa y luego en los built-ins."""
    PointerDataType = J("ghidra.program.model.data.PointerDataType")
    ArrayDataType = J("ghidra.program.model.data.ArrayDataType")
    BuiltIn = J("ghidra.program.model.data.BuiltInDataTypeManager")
    DataType = J("ghidra.program.model.data.DataType")
    s = s.strip()
    m = _ARR.match(s)
    if m:
        el = resolve_type(m.group(1), dtm)
        return ArrayDataType(el, int(m.group(2)), el.getLength(), dtm)
    if s.endswith("*"):
        inner = s[:-1].strip()
        base = None if inner == "/void" else resolve_type(inner, dtm)
        return PointerDataType(base, dtm)
    if s == "/undefined":
        return DataType.DEFAULT
    dt = dtm.getDataType(s)
    if dt is None:
        dt = BuiltIn.getDataTypeManager().getDataType(s)
    if dt is None:
        raise KeyError(f"tipo no encontrado: {s}")
    return dt


def user_types(dtm):
    """Tipos definidos en el programa (no built-ins, no punteros/arrays derivados)."""
    Structure = J("ghidra.program.model.data.Structure")
    Union = J("ghidra.program.model.data.Union")
    Enum = J("ghidra.program.model.data.Enum")
    TypeDef = J("ghidra.program.model.data.TypeDef")
    FuncDef = J("ghidra.program.model.data.FunctionDefinition")
    out = []
    for dt in dtm.getAllDataTypes():
        if isinstance(dt, (Structure, Union, Enum, TypeDef, FuncDef)):
            out.append(dt)
    out.sort(key=lambda d: str(d.getPathName()))
    return out


def ser_type(dt):
    Structure = J("ghidra.program.model.data.Structure")
    Union = J("ghidra.program.model.data.Union")
    Enum = J("ghidra.program.model.data.Enum")
    TypeDef = J("ghidra.program.model.data.TypeDef")
    d = {"path": str(dt.getPathName())}
    desc = dt.getDescription()
    if isinstance(dt, (Structure, Union)):
        d["kind"] = "struct" if isinstance(dt, Structure) else "union"
        d["size"] = int(dt.getLength()) if not dt.isNotYetDefined() else 0
        d["packed"] = bool(dt.isPackingEnabled())
        fields = []
        for c in dt.getDefinedComponents():
            f = {"offset": int(c.getOffset()), "length": int(c.getLength()),
                 "type": type_str(c.getDataType()), "name": c.getFieldName()}
            if c.getComment():
                f["comment"] = str(c.getComment())
            if c.isBitFieldComponent():
                f["bitfield"] = True  # TODO: bitfields no se reimportan exactos
            fields.append(f)
        d["fields"] = fields
    elif isinstance(dt, Enum):
        d["kind"] = "enum"
        d["size"] = int(dt.getLength())
        vals = []
        for n in dt.getNames():
            v = {"name": str(n), "value": int(dt.getValue(n))}
            cm = dt.getComment(n)
            if cm:
                v["comment"] = str(cm)
            vals.append(v)
        vals.sort(key=lambda v: (v["value"], v["name"]))
        d["values"] = vals
    elif isinstance(dt, TypeDef):
        d["kind"] = "typedef"
        d["base"] = type_str(dt.getDataType())
    else:
        d["kind"] = "funcdef"
        d.update(ser_signature(dt))
    if desc and d["kind"] in ("struct", "union", "enum"):  # typedef/funcdef: derivada, no se puede fijar
        d["description"] = str(desc)
    return d


def ser_signature(sig):
    d = {"return": type_str(sig.getReturnType()),
         "params": [{"name": str(p.getName()), "type": type_str(p.getDataType())} for p in sig.getArguments()]}
    if sig.hasVarArgs():
        d["varargs"] = True
    cc = sig.getCallingConventionName()
    if cc and str(cc) not in ("unknown", "default"):
        d["cc"] = str(cc)
    if sig.hasNoReturn():
        d["noreturn"] = True
    return d


def build_funcdef(name, sd, dtm, path=None):
    CategoryPath = J("ghidra.program.model.data.CategoryPath")
    FDT = J("ghidra.program.model.data.FunctionDefinitionDataType")
    PDI = J("ghidra.program.model.data.ParameterDefinitionImpl")
    cat = CategoryPath(path.rsplit("/", 1)[0] or "/") if path else CategoryPath.ROOT
    f = FDT(cat, name, dtm)
    f.setReturnType(resolve_type(sd["return"], dtm))
    f.setArguments([PDI(p["name"], resolve_type(p["type"], dtm), None) for p in sd["params"]])
    f.setVarArgs(bool(sd.get("varargs")))
    if sd.get("cc"):
        f.setCallingConvention(sd["cc"])
    f.setNoReturn(bool(sd.get("noreturn")))
    return f


def import_types(types, dtm):
    """Crea/actualiza los tipos. Dos pasadas: placeholders de composites y luego contenido."""
    CategoryPath = J("ghidra.program.model.data.CategoryPath")
    SDT = J("ghidra.program.model.data.StructureDataType")
    UDT = J("ghidra.program.model.data.UnionDataType")
    EDT = J("ghidra.program.model.data.EnumDataType")
    TDT = J("ghidra.program.model.data.TypedefDataType")
    H = J("ghidra.program.model.data.DataTypeConflictHandler")
    REPLACE = H.REPLACE_HANDLER

    def cat_name(path):
        c, n = path.rsplit("/", 1)
        return CategoryPath(c or "/"), n

    # 1) placeholders de structs/unions
    for t in types:
        if t["kind"] in ("struct", "union") and dtm.getDataType(t["path"]) is None:
            c, n = cat_name(t["path"])
            ph = SDT(c, n, t["size"], dtm) if t["kind"] == "struct" else UDT(c, n, dtm)
            dtm.addDataType(ph, REPLACE)
    # 2) enums
    for t in types:
        if t["kind"] == "enum":
            c, n = cat_name(t["path"])
            e = EDT(c, n, t["size"], dtm)
            for v in t["values"]:
                e.add(v["name"], v["value"], v.get("comment"))
            if t.get("description"):
                e.setDescription(t["description"])
            dtm.addDataType(e, REPLACE)
    # 3) typedefs y funcdefs (reintenta hasta resolver dependencias)
    pending = [t for t in types if t["kind"] in ("typedef", "funcdef")]
    while pending:
        rest = []
        for t in pending:
            c, n = cat_name(t["path"])
            try:
                if t["kind"] == "typedef":
                    nd = TDT(c, n, resolve_type(t["base"], dtm), dtm)
                else:
                    nd = build_funcdef(n, t, dtm, t["path"])
            except KeyError:
                rest.append(t)
                continue
            dtm.addDataType(nd, REPLACE)
        if len(rest) == len(pending):
            raise KeyError("dependencias de tipos sin resolver: " + ", ".join(t["path"] for t in rest))
        pending = rest
    # 4) contenido de structs/unions
    for t in types:
        if t["kind"] not in ("struct", "union"):
            continue
        c, n = cat_name(t["path"])
        if t["kind"] == "struct":
            nd = SDT(c, n, 0 if t["packed"] else t["size"], dtm)
            if t["packed"]:
                nd.setPackingEnabled(True)
                for f in t["fields"]:
                    nd.add(resolve_type(f["type"], dtm), f["length"], f["name"], f.get("comment"))
            else:
                for f in t["fields"]:
                    nd.replaceAtOffset(f["offset"], resolve_type(f["type"], dtm), f["length"],
                                       f["name"], f.get("comment"))
        else:
            nd = UDT(c, n, dtm)
            for f in t["fields"]:
                nd.add(resolve_type(f["type"], dtm), f["length"], f["name"], f.get("comment"))
            if t["packed"]:
                nd.setPackingEnabled(True)
        if t.get("description"):
            nd.setDescription(t["description"])
        dtm.getDataType(t["path"]).replaceWith(nd)


def write_types_h(dtm, dts, path, header):
    """Escribe los tipos como C legible (para humanos y para el c-lifter)."""
    StringWriter = J("java.io.StringWriter")
    DataTypeWriter = J("ghidra.program.model.data.DataTypeWriter")
    TaskMonitor = J("ghidra.util.task.TaskMonitor")
    sw = StringWriter()
    DataTypeWriter(dtm, sw).write(J("java.util.ArrayList")(dts), TaskMonitor.DUMMY)
    # DataTypeWriter agrega typedefs de undefinedN según lo que tenga cargado el
    # DTM (no determinista entre proyectos): se quitan y se usa un preámbulo fijo.
    body = [ln for ln in str(sw.toString()).splitlines()
            if not re.match(r"^typedef\s+.*\bundefined\d*;\s*$", ln)]
    pre = ("typedef unsigned char undefined;\ntypedef unsigned char undefined1;\n"
           "typedef unsigned short undefined2;\ntypedef unsigned int undefined4;\n"
           "typedef unsigned long long undefined8;\n")
    path.write_text(header + pre + "\n".join(body).strip("\n") + "\n")


# ---------------------------------------------------------------- comentarios

def comment_types():
    """[(nombre, clave)] con la API que tenga esta versión de Ghidra."""
    try:
        CT = J("ghidra.program.model.listing.CommentType")
        return [(n, getattr(CT, n)) for n in ("PLATE", "PRE", "EOL", "POST", "REPEATABLE")]
    except Exception:
        CU = J("ghidra.program.model.listing.CodeUnit")
        return [("PLATE", CU.PLATE_COMMENT), ("PRE", CU.PRE_COMMENT), ("EOL", CU.EOL_COMMENT),
                ("POST", CU.POST_COMMENT), ("REPEATABLE", CU.REPEATABLE_COMMENT)]
