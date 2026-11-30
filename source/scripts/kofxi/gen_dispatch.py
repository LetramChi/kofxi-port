#!/usr/bin/env python3
"""Genera la tabla de despacho de direcciones guest de KOF XI.

Paso 3 de docs/plans/plan_port_multiplataforma.md.

El juego guarda direcciones de función como datos y llama a través de ellas
(`jsr @rN` con el registro cargado de una tabla o de una global). Switch y PS4
no permiten generar código en runtime, así que la única forma portable de
resolver eso es una tabla estática ordenada con búsqueda binaria.

El resultado se **commitea**: el port tiene que compilar en toolchains de
consola sin Python ni Ghidra disponibles. `--check` verifica que el archivo en
disco coincide con lo que se generaría, para que no se desincronice.

Tres resultados posibles al resolver una dirección, y la distinción importa
para poder trabajar:

  levantada        -> se llama
  función conocida
  pero sin levantar -> error que la nombra, "todavía no implementada"
  desconocida       -> error duro

Un despacho fallido silencioso en un juego de pelea se manifiesta como un bug
de gameplay imposible de rastrear, así que ninguno de los dos casos malos es
un no-op.

Firmas: las llamadas indirectas del SH-4 pasan argumentos en r4..r7 sin que el
sitio de llamada sepa la firma, así que la tabla se tipa **por firma**, no
globalmente. Hoy solo hace falta `void(void)` (las tablas de init/fini); las
demás se agregan cuando aparezcan.
"""

import argparse
import json
import re
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]

TARGETS = REPO / "docs" / "decomp" / "kofxi" / "call_targets.json"
INCLUDE_DIR = REPO / "decomp" / "kofxi" / "include"
OUT_C = REPO / "decomp" / "kofxi" / "src" / "dispatch_table.c"

# Cabecera de la convención: /* 0x8C010000 | kofxi_start | verified */
HEADER_RE = re.compile(
    r"/\*\s*(0x[0-9A-Fa-f]{8})\s*\|\s*([A-Za-z_][A-Za-z0-9_]*)\s*\|\s*"
    r"(unmapped|analyzed|lifted|verified)\s*\*/"
)
# Declaración justo después: void nombre(void);  (con NORETURN opcional)
DECL_VOID_RE = re.compile(
    r"^\s*void\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(\s*void\s*\)\s*(NORETURN\s*)?;"
)
# Segunda familia: void nombre(uint32_t x);
# Existe porque la mayoría de las funciones del binario reciben argumentos, y
# sin esta familia no se pueden despachar por dirección. La primera que la va
# a necesitar es el handler de registry_dispatch_category.
DECL_U32_RE = re.compile(
    r"^\s*void\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(\s*uint32_t\s+[A-Za-z_][A-Za-z0-9_]*\s*\)\s*;"
)
# Tercera familia: int32_t nombre(uint32_t a, uint32_t b);
# La usa gfx_irq_handler: cada callback por fuente recibe
# (&g_gfx_irq_last_source, arg de la entrada) en r4/r5. El r0 se descarta en
# el sitio de llamada, pero los callbacks lo fijan y el C lo conserva.
DECL_U32_U32_RE = re.compile(
    r"^\s*int32_t\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(\s*uint32_t\s+[A-Za-z_][A-Za-z0-9_]*\s*,"
    r"\s*uint32_t\s+[A-Za-z_][A-Za-z0-9_]*\s*\)\s*;"
)

LIFTED_STATES = ("lifted", "verified")

# Stubs SH-4 que el arranque escribe en RAM baja. No son funciones del binario,
# pero el juego los guarda como punteros por defecto
# (*0x8C1164C8 = 0x8C000000). Los implementa decomp/kofxi/src/dispatch.c.
LOW_RAM_STUBS = {
    "0x8C000000": ("kofxi_stub_halt", "sleep en bucle: vector por defecto"),
    "0x8C000010": ("kofxi_stub_rte", "handler de excepción no-op (rte)"),
    "0x8C000018": ("kofxi_stub_rts", "subrutina no-op (rts)"),
}


def collect_void_functions():
    """Clasifica las direcciones levantadas por firma C.

    Devuelve (void(void), void(uint32_t), int32_t(uint32_t, uint32_t),
    el resto)."""
    found = {}
    found_u32 = {}
    found_u32_u32 = {}
    others = {}
    for header in sorted(INCLUDE_DIR.glob("*.h")):
        lines = header.read_text().splitlines()
        for i, line in enumerate(lines):
            m = HEADER_RE.search(line)
            if not m:
                continue
            addr, name, state = m.group(1).upper(), m.group(2), m.group(3)
            addr = "0x" + addr[2:].upper()
            if state not in LIFTED_STATES:
                continue
            # La declaración es la siguiente línea no vacía.
            decl = ""
            for nxt in lines[i + 1:]:
                if nxt.strip():
                    decl = nxt
                    break
            d = DECL_VOID_RE.match(decl)
            du = DECL_U32_RE.match(decl)
            duu = DECL_U32_U32_RE.match(decl)
            if d and d.group(1) == name:
                found[addr] = (name, header.name)
            elif du and du.group(1) == name:
                found_u32[addr] = (name, header.name)
            elif duu and duu.group(1) == name:
                found_u32_u32[addr] = (name, header.name)
            else:
                others[addr] = (name, decl.strip())
    return found, found_u32, found_u32_u32, others


def emit_sorted_u32(w, name, addrs, per_line=6):
    w(f"const uint32_t {name}[] = {{")
    ordered = sorted(addrs)
    for i in range(0, len(ordered), per_line):
        chunk = ", ".join(f"0x{a:08X}u" for a in ordered[i:i + per_line])
        w(f"    {chunk},")
    w("};")
    w("")
    w(f"const size_t {name}_count =")
    w(f"    sizeof {name} / sizeof {name}[0];")
    w("")


def render(void_fns: dict, u32_fns: dict, u32_u32_fns: dict, known: dict, stubs: dict, probable: dict) -> str:
    out = []
    w = out.append
    w("/*")
    w(" * dispatch_table.c — GENERADO por scripts/kofxi/gen_dispatch.py.")
    w(" * No editar a mano: se regenera y se verifica con --check.")
    w(" *")
    w(" * Tabla de despacho de direcciones guest a funciones C, para las")
    w(" * llamadas indirectas del original. Ver")
    w(" * docs/plans/plan_port_multiplataforma.md.")
    w(" *")
    w(" * Se commitea a propósito: el port debe compilar en toolchains de")
    w(" * consola sin Python ni Ghidra disponibles.")
    w(" */")
    w("")
    w('#include "dispatch.h"')
    w("")
    headers = sorted({src for _, src in void_fns.values()} |
                     {src for _, src in u32_fns.values()} |
                     {src for _, src in u32_u32_fns.values()})
    for h in headers:
        w(f'#include "{h}"')
    w("")

    # IMPRESCINDIBLE que salga ordenada por dirección: kofxi_resolve_void hace
    # búsqueda binaria. Los stubs de RAM baja (0x8C000000...) van ANTES que las
    # funciones del binario (0x8C010000...), así que se mezclan y se ordenan
    # juntos, no se concatenan.
    merged = {}
    for addr, (name, _src) in void_fns.items():
        merged[int(addr, 16)] = (name, None)
    for addr, (name, why) in stubs.items():
        merged[int(addr, 16)] = (name, why)

    w("/*")
    w(" * Funciones void(void) ya levantadas, más los stubs de RAM baja.")
    w(" * ORDENADA POR DIRECCIÓN: kofxi_resolve_void hace búsqueda binaria.")
    w(" */")
    w("const KofxiDispatchVoid g_kofxi_dispatch_void[] = {")
    for key in sorted(merged):
        name, why = merged[key]
        comment = f"   /* {why} */" if why else ""
        w(f"    {{ 0x{key:08X}u, {name} }},{comment}")
    w("};")
    w("")
    w("const size_t g_kofxi_dispatch_void_count =")
    w("    sizeof g_kofxi_dispatch_void / sizeof g_kofxi_dispatch_void[0];")
    w("")

    w("/*")
    w(" * Funciones void(uint32_t) ya levantadas. Misma regla: ORDENADA POR")
    w(" * DIRECCION, la busqueda es binaria.")
    w(" *")
    w(" * Puede estar vacia: el array lleva un centinela para que sea C99")
    w(" * valido igualmente (un array vacio no lo es).")
    w(" */")
    w("const KofxiDispatchU32 g_kofxi_dispatch_u32[] = {")
    for key in sorted(int(a2, 16) for a2 in u32_fns):
        name = u32_fns["0x%08X" % key][0]
        w(f"    {{ 0x{key:08X}u, {name} }},")
    w("    { 0u, NULL }   /* centinela: no se cuenta */")
    w("};")
    w("")
    w("const size_t g_kofxi_dispatch_u32_count =")
    w(f"    {len(u32_fns)}u;")
    w("")

    w("/*")
    w(" * Funciones int32_t(uint32_t, uint32_t) ya levantadas: los callbacks")
    w(" * por fuente de gfx_irq_handler. ORDENADA POR DIRECCION, con centinela.")
    w(" */")
    w("const KofxiDispatchU32U32 g_kofxi_dispatch_u32_u32[] = {")
    for key in sorted(int(a2, 16) for a2 in u32_u32_fns):
        name = u32_u32_fns["0x%08X" % key][0]
        w(f"    {{ 0x{key:08X}u, {name} }},")
    w("    { 0u, NULL }   /* centinela: no se cuenta */")
    w("};")
    w("")
    w("const size_t g_kofxi_dispatch_u32_u32_count =")
    w(f"    {len(u32_u32_fns)}u;")
    w("")

    w("/*")
    w(" * Direcciones que SON funciones del binario pero todavía no están")
    w(" * levantadas. Sirven para que un despacho a una de ellas diga")
    w(" * \"conocida, sin levantar\" en vez de \"desconocida\": son dos problemas")
    w(" * distintos y el mensaje ahorra tiempo.")
    w(" *")
    w(" * Salen de docs/decomp/kofxi/call_targets.json (confianza A: son")
    w(" * entries que Ghidra reconoce y que aparecen guardadas como dato en la")
    w(" * imagen). Ordenada: la búsqueda también es binaria.")
    w(" */")
    unlifted = [int(a, 16) for a in known if int(a, 16) not in merged]
    emit_sorted_u32(w, "g_kofxi_known_unlifted", unlifted)

    w("/*")
    w(" * Candidatas que el escaneo detectó como entrada de función probable")
    w(" * (están guardadas como puntero en la imagen y vienen precedidas por")
    w(" * `rts`/`rte` + delay slot) pero que Ghidra NO reconoce. Confianza M.")
    w(" *")
    w(" * Un despacho a una de éstas no es un puntero corrupto: es una función")
    w(" * real que falta crear en Ghidra y levantar. El primer caso que apareció")
    w(" * fue 0x8C05D0D0, el único constructor de la tabla de init 1, que")
    w(" * resultó ser un instalador de vtables.")
    w(" */")
    emit_sorted_u32(w, "g_kofxi_probable_unmapped",
                    [int(a, 16) for a in probable if int(a, 16) not in merged])
    return "\n".join(out).rstrip("\n") + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true",
                    help="no escribe; falla si el archivo en disco está desfasado")
    args = ap.parse_args()

    if not TARGETS.exists():
        print(f"falta {TARGETS.relative_to(REPO)}")
        print("  correr primero: scripts/kofxi/scan_call_targets.py")
        return 1

    targets = json.loads(TARGETS.read_text())
    known = targets["callable"]
    probable = targets["probable_new_entries"]
    void_fns, u32_fns, u32_u32_fns, others = collect_void_functions()
    text = render(void_fns, u32_fns, u32_u32_fns, known, LOW_RAM_STUBS, probable)

    if args.check:
        if not OUT_C.exists():
            print(f"FALTA {OUT_C.relative_to(REPO)}")
            return 1
        if OUT_C.read_text() != text:
            print(f"DESFASADO: {OUT_C.relative_to(REPO)}")
            print("  regenerar con: python3 scripts/kofxi/gen_dispatch.py")
            return 1
        print(f"OK: {OUT_C.relative_to(REPO)} al día "
              f"({len(void_fns)} void(void) + {len(LOW_RAM_STUBS)} stubs)")
        return 0

    OUT_C.write_text(text)
    print(f"void(void) levantadas : {len(void_fns)}")
    print(f"stubs de RAM baja     : {len(LOW_RAM_STUBS)}")
    print(f"conocidas sin levantar: {len(known) - len(void_fns)}")
    print(f"candidatas sin mapear : {len(probable)}")
    if others:
        print(f"levantadas con otra firma (no van a esta tabla): {len(others)}")
        for addr, (name, decl) in sorted(others.items()):
            print(f"  {addr} {name}: {decl}")
    print(f"-> {OUT_C.relative_to(REPO)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
