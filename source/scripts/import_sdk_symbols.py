#!/usr/bin/env python3
"""Importa los nombres del SDK de Atomiswave (aw-sdk) a una tabla solo de lectura para el port.

Uso:
    python3 scripts/import_sdk_symbols.py <aw-sdk> [--gen <build>/games/kofxi/gen] \
        [--out recomp/devices/kofxi_sdk_names.inc]

Lee del SDK:
  - games/kofxi/modules.tsv: los modulos de las bibliotecas de Sega/CRI/Hitachi ubicados en el programa
    (direccion, tamano, biblioteca, modulo, seccion). Solo los 'exact' y 'near'.
  - games/kofxi/symbols.tsv: el nombre de cada rutina y dato de esos modulos.
  - games/kofxi/sx_symbols.tsv: la direccion exacta de cada rutina publica de los modulos sx_ (la placa).
  - src/lib/MODULES.tsv: el tamano de cada modulo sx_ en KOF XI.
  - src/lib/sx/*.c: las funciones de cada modulo en orden (para las static) y, en SDK viejos sin sx_symbols.tsv,
    la direccion del modulo ("KOF XI 0x8C......"), su tamano ("Code: N bytes") y direcciones sueltas.

Con --gen (la carpeta gen/ de una build: la tabla kTable de kofxi.cpp), ademas nombra una por una las
funciones de un modulo sx_ cuando el traductor encontro dentro del modulo exactamente tantas funciones
como define el .c: SHC las deja en el orden del fuente. Si no coinciden, el modulo queda con su nombre
de modulo nada mas.

Sale un .inc que incluye recomp/devices/kofxi_names.cpp. La tabla es solo para mostrar (crash.txt, logs);
esta fuera de KOFXI_SIM_ID y no cambia la simulacion. Correr de nuevo cuando avance el SDK.
"""
import argparse
import csv
import datetime
import os
import re
import sys

PROGRAM = (0x8C010000, 0x8C010000 + 0x122820)
CODE_SECTIONS = {"P", "PSG", "CSG", "C"}
# Zonas sin modulo del SDK pero ya identificadas (games/kofxi/README.md del SDK).
REGIONS = [
    (0x8C0F0000, 0x8C0F3E4C, "SNK common code (shared with NGBC)", "", 1),
    (0x8C0F3E4C, 0x8C1055DC, "Atomiswave board library (sx_)", "", 1),
]


def c_str(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def read_tsv(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def gen_entries(gen_dir):
    """Direcciones de entrada de las funciones traducidas (kTable de gen/kofxi.cpp)."""
    entries = set()
    pat = re.compile(r"^\s*\{0x([0-9a-f]{8})u, &")
    with open(os.path.join(gen_dir, "kofxi.cpp"), encoding="utf-8", errors="replace") as f:
        for line in f:
            m = pat.match(line)
            if m:
                entries.add(int(m.group(1), 16))
    return sorted(entries)


def kofxi_build(src):
    """El fuente tal como lo compila KOF XI: desde aw-sdk_9 los .c traen variantes de otros juegos en bloques
    #if (SXD_GAME_FOTNS, SXD_GAME_ISUKA, SXD_SYSTEMX, SXD_SX_2003...). En la build de KOF XI no se define ninguna
    macro SXD_; el resto de las condiciones se toman por ciertas (salvo un #if 0)."""
    def cond(expr):
        e = expr.split("//")[0].strip()
        e = re.sub(r"defined\s*\(\s*(\w+)\s*\)|defined\s+(\w+)",
                   lambda m: "False" if (m.group(1) or m.group(2)).startswith("SXD_") else "True", e)
        e = e.replace("&&", " and ").replace("||", " or ")
        e = re.sub(r"!(?!=)", " not ", e)
        e = re.sub(r"\bSXD_\w+\b", "0", e)
        try:
            return bool(eval(e, {"__builtins__": {}}, {"True": True, "False": False}))
        except Exception:
            return True
    out, stack = [], []  # stack: (activo, ya hubo una rama cierta, padre activo)
    active = True
    for line in src.splitlines():
        d = line.strip()
        m = re.match(r"#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)", d)
        if not m:
            if active:
                out.append(line)
            continue
        kind, rest = m.group(1), m.group(2)
        if kind in ("ifdef", "ifndef", "if"):
            if kind == "if":
                c = cond(rest)
            else:
                name = rest.split()[0] if rest.split() else ""
                c = (not name.startswith("SXD_")) if kind == "ifdef" else name.startswith("SXD_")
            stack.append((active, c))
            active = active and c
        elif kind == "elif" and stack:
            parent, taken = stack[-1]
            c = not taken and cond(rest)
            stack[-1] = (parent, taken or c)
            active = parent and c
        elif kind == "else" and stack:
            parent, taken = stack[-1]
            stack[-1] = (parent, True)
            active = parent and not taken
        elif kind == "endif" and stack:
            active = stack.pop()[0]
    return "\n".join(out)


def sx_modules(sdk):
    """(nombre, base, tamano, [funciones en orden], {nombre: direccion}) de cada src/lib/sx/*.c."""
    out = []
    folder = os.path.join(sdk, "src", "lib", "sx")
    for name in sorted(os.listdir(folder)):
        if not name.endswith(".c"):
            continue
        src = open(os.path.join(folder, name), encoding="utf-8", errors="replace").read()
        head = src[: src.find("*/") + 2]
        flat = " ".join(head.replace("*", " ").split())
        base = re.search(r"KOF XI (?:is )?0x([0-9A-Fa-f]{8})", flat)
        size = re.search(r"Code: (\d+) bytes", flat)
        points = {}
        for m in re.finditer(r"\b(sx\w+|[A-Z]\w+) (?:is )?0x(8C[0-9A-Fa-f]{6})\b", flat):
            if m.group(1) in ("XI",):
                continue
            points[m.group(1)] = int(m.group(2), 16)
        body = re.sub(r"/\*.*?\*/", "", kofxi_build(src), flags=re.S)
        funcs = re.findall(r"^(?:static\s+)?[A-Za-z_][\w\s\*]*?\b(\w+)\s*\([^;{)]*\)\s*\{?\s*$", body, re.M)
        funcs = [f for f in funcs if f not in ("if", "while", "for", "switch", "return")]
        out.append((name[:-2], int(base.group(1), 16) if base and size else None,
                    int(size.group(1)) if base and size else 0, funcs, points))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("sdk")
    ap.add_argument("--gen")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "..", "recomp", "devices",
                                                  "kofxi_sdk_names.inc"))
    a = ap.parse_args()
    game = os.path.join(a.sdk, "games", "kofxi")

    modules = []   # (addr, size, lib, module, code)
    mod_rows = []
    for r in read_tsv(os.path.join(game, "modules.tsv")):
        # twin: dos modulos de la biblioteca con los mismos bytes; va con los dos nombres ("a | b") y sin rutinas.
        if r["verdict"] not in ("exact", "near", "twin"):
            continue
        mod_rows.append(r)
        modules.append((int(r["address"], 16), int(r["size"]), r["library"], r["module"],
                        1 if r["section"] in CODE_SECTIONS else 0))

    symbols = {}   # addr -> (name, lib, module); en una direccion gana el de un modulo exacto
    mod_keys = {(m[2], m[3]) for m in modules}
    for r in read_tsv(os.path.join(game, "symbols.tsv")):
        if (r["library"], r["module"]) not in mod_keys:
            continue
        addr = int(r["address"], 16)
        name = r["symbol"][1:] if r["symbol"].startswith("_") else r["symbol"]
        symbols.setdefault(addr, (name, r["library"], r["module"]))
    # Modulos sin nombres en symbols.tsv (las secciones de R10 y R11): al menos su primera rutina, si es codigo.
    with_names = {(v[1], v[2]) for v in symbols.values()}
    for r in mod_rows:
        if (r["library"], r["module"]) in with_names or r["section"] not in CODE_SECTIONS or not r.get("first_symbol"):
            continue
        fs = r["first_symbol"][1:] if r["first_symbol"].startswith("_") else r["first_symbol"]
        symbols.setdefault(int(r["address"], 16), (fs, r["library"], r["module"]))

    entries = gen_entries(a.gen) if a.gen else None
    report = []
    lib_sx = "sx (board library)"
    # 0.9.24: games/kofxi/sx_symbols.tsv (si esta) trae la direccion exacta de cada rutina publica de los modulos sx_
    # ya decompilados; el tamano del modulo sale de src/lib/MODULES.tsv ("kofxi (N bytes)").
    exact = {}  # modulo -> {direccion: nombre}
    sx_path = os.path.join(game, "sx_symbols.tsv")
    if os.path.exists(sx_path):
        with open(sx_path, encoding="utf-8") as f:
            for line in f:
                parts = line.rstrip("\n").split("\t")
                if len(parts) >= 3 and re.fullmatch(r"[0-9A-Fa-f]{8}", parts[0]):
                    exact.setdefault(parts[2], {})[int(parts[0], 16)] = parts[1]
    sizes = {}
    mod_list = os.path.join(a.sdk, "src", "lib", "MODULES.tsv")
    if os.path.exists(mod_list):
        for r in read_tsv(mod_list):
            st = r.get("state", "")
            m = re.search(r"kofxi[^;]*?\((\d+) bytes", st)
            if m and "code matches" in st:
                sizes[r["module"]] = int(m.group(1))
            elif "KOF XI" in st and (m := re.search(r"(\d[\d,]*) bytes", st)):
                sizes[r["module"].rstrip("_")] = int(m.group(1).replace(",", ""))
    for name, base, size, funcs, points in sx_modules(a.sdk):
        known = exact.get(name, {})
        start = base or (min(known) if known else None)
        if base and known and min(known) < base:
            start = min(known)
        size = sizes.get(name, size)
        if not start or not size:
            for fn, addr in points.items():
                symbols.setdefault(addr, (fn, lib_sx, ""))
            report.append(f"{name}: no address in KOF XI yet")
            continue
        modules.append((start, size, lib_sx, name, 1))
        for addr, fn in known.items():
            symbols[addr] = (fn, lib_sx, name)
        named = len(known)
        # Las static no estan en sx_symbols: si el traductor encontro dentro del modulo tantas entradas como funciones
        # define el .c, van por orden del fuente (SHC no las reordena), y solo si eso coincide con las exactas.
        if entries is not None:
            inside = [e for e in entries if start <= e < start + size]
            if len(inside) == len(funcs) and all(known.get(e, fn) == fn for e, fn in zip(inside, funcs)):
                for e, fn in zip(inside, funcs):
                    if e not in known:
                        symbols[e] = (fn, lib_sx, name)
                        named += 1
                report.append(f"{name}: {named} names ({len(known)} exact, the rest in source order)")
                continue
        report.append(f"{name}: {named} exact names" + (f" (module {len(funcs)} functions, {len(inside)} translated)"
                                                       if entries is not None else ""))
        for fn, addr in points.items():
            symbols.setdefault(addr, (fn, lib_sx, ""))

    # src/lib/shinobi_aw: modulos de Shinobi que la placa agrega ("Matches KOF XI (0x8C......, N bytes)"). Sus
    # funciones van por orden del fuente sobre las entradas traducidas, si son la misma cantidad.
    aw_exact = {}  # games/kofxi/aw_symbols.tsv: rutinas publicas de shinobi_aw
    aw_path = os.path.join(game, "aw_symbols.tsv")
    if os.path.exists(aw_path):
        with open(aw_path, encoding="utf-8") as f:
            for line in f:
                parts = line.rstrip("\n").split("\t")
                if len(parts) >= 3 and re.fullmatch(r"[0-9A-Fa-f]{8}", parts[0]):
                    aw_exact.setdefault(parts[2], {})[int(parts[0], 16)] = parts[1]
    aw_dir = os.path.join(a.sdk, "src", "lib", "shinobi_aw")
    if os.path.isdir(aw_dir):
        for fname in sorted(os.listdir(aw_dir)):
            if not fname.endswith(".c"):
                continue
            src = open(os.path.join(aw_dir, fname), encoding="utf-8", errors="replace").read()
            head = " ".join(src[: src.find("*/") + 2].replace("*", " ").split())
            m = re.search(r"[Mm]atches KOF XI \(0x([0-9A-Fa-f]{8})(?:, ([\d,]+) bytes)?\)", head)
            r2 = re.search(r"KOF XI 0x([0-9A-Fa-f]{8})-0x([0-9A-Fa-f]{8})", head)  # "KOF XI 0x...-0x... (N bytes"
            if not m and not r2:
                continue
            name = fname[:-2]
            if m:
                start = int(m.group(1), 16)
                size = int(m.group(2).replace(",", "")) if m.group(2) else sizes.get(name, 0)
            else:
                start, size = int(r2.group(1), 16), int(r2.group(2), 16) - int(r2.group(1), 16)
            if not size:
                continue
            lib_aw = "Shinobi for AtomisWave"
            modules.append((start, size, lib_aw, name, 1))
            body = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
            funcs = [f for f in re.findall(r"^(?:static\s+)?[A-Za-z_][\w\s\*]*?\b(\w+)\s*\([^;{)]*\)\s*\{?\s*$", body, re.M)
                     if f not in ("if", "while", "for", "switch", "return")]
            known = aw_exact.get(name, {})
            for addr, fn in known.items():
                symbols[addr] = (fn, lib_aw, name)
            inside = [e for e in entries if start <= e < start + size] if entries is not None else []
            if funcs and len(inside) == len(funcs) and all(known.get(e, fn) == fn for e, fn in zip(inside, funcs)):
                for e, fn in zip(inside, funcs):
                    symbols.setdefault(e, (fn, lib_aw, name))
                report.append(f"{name}: {len(funcs)} names ({len(known)} exact, the rest in source order)")
            elif not known and funcs and start in inside:
                # Sin direcciones exactas: al menos la primera funcion del fuente, que SHC deja al inicio del modulo.
                symbols.setdefault(start, (funcs[0], lib_aw, name))
                report.append(f"{name}: first function only ({funcs[0]})")
            else:
                report.append(f"{name}: {len(known)} exact names")

    for lo, hi, label, lib, code in REGIONS:
        modules.append((lo, hi - lo, lib, label, code))
    # Primero las zonas grandes y despues los modulos que caen dentro: la busqueda toma el ultimo que contiene.
    modules.sort(key=lambda m: (m[0], -m[1]))

    strings = {}

    def sid(s):
        if s not in strings:
            strings[s] = len(strings)
        return strings[s]

    mod_rows = [(m[0], m[1], sid(m[2]), sid(m[3]), m[4]) for m in modules]
    sym_rows = []
    for addr in sorted(symbols):
        name, lib, mod = symbols[addr]
        sym_rows.append((addr, sid(name)))

    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Generado por scripts/import_sdk_symbols.py desde aw-sdk (games/kofxi y src/lib/sx). No editar a mano.\n")
        f.write(f"// {datetime.date.today().isoformat()}: {len(mod_rows)} modulos y zonas, {len(sym_rows)} nombres.\n")
        for line in report:
            f.write(f"//   {line}\n")
        f.write("// Solo para mostrar: fuera de KOFXI_SIM_ID.\n\n")
        f.write(f"#define KOFXI_SDK_NAMES_INFO {c_str(f'aw-sdk {datetime.date.today().isoformat()}, {len(sym_rows)} names')}\n\n")
        f.write("static const char* const kSdkStrings[] = {\n")
        for s in sorted(strings, key=strings.get):
            f.write(f"    {c_str(s)},\n")
        f.write("};\n\n")
        f.write("// direccion, tamano, biblioteca, modulo, 1 si es codigo. Por direccion.\n")
        f.write("static const SdkModule kSdkModules[] = {\n")
        for r in mod_rows:
            f.write(f"    {{0x{r[0]:08X}u, {r[1]}u, {r[2]}, {r[3]}, {r[4]}}},\n")
        f.write("};\n\n")
        f.write("// direccion, nombre. Por direccion.\n")
        f.write("static const SdkSymbol kSdkSymbols[] = {\n")
        for r in sym_rows:
            f.write(f"    {{0x{r[0]:08X}u, {r[1]}}},\n")
        f.write("};\n")
    print(f"{a.out}: {len(mod_rows)} modules/regions, {len(sym_rows)} names, {len(strings)} strings")
    for line in report:
        print("  " + line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
