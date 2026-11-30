#!/usr/bin/env python3
"""Mide alcanzabilidad en el grafo de llamadas: cuánto código hace falta de verdad.

Responde la pregunta que `docs/reports/distancia-a-la-meta.md` deja abierta:
de las funciones que Ghidra reconoce, ¿cuántas son realmente necesarias?

Calcula en DOS niveles, y reporta conteo y BYTES (los bytes importan: la
función media del binario es casi el doble que las hojas ya levantadas, así
que el conteo de funciones da una impresión optimista):

  directa   alcanzable desde la raíz siguiendo solo llamadas
  vivo      además, toda función cuyo entry aparece guardado como dato
            (tabla de punteros / vtable) se toma como raíz, porque puede
            invocarse por puntero — y lo que ella llame también está vivo
  huérfano  lo que queda fuera de `vivo`: ni llamado ni referenciado

EL SEGUNDO NIVEL NO ES OPCIONAL. La primera versión de este script solo hacía
el cierre desde la raíz y trataba las address-taken como un conjunto aparte,
sin propagar desde ellas. Resultado: una función llamada con `bsr` desde otra
que solo se alcanza por tabla salía como "huérfana". Daba 27,9 % de código sin
referencias; con el cierre correcto son 14,0 %. Caso concreto que lo destapó:
`0x8C01229C` la llama `FUN_8c011e4c`, que es address-taken.

LÍMITE QUE SIGUE EN PIE: esto mide alcanzabilidad ESTÁTICA, no ejecución. Una
función viva puede no ejecutarse jamás en una partida — el menú de debug es
alcanzable y no hace falta para jugar. Es una cota superior, más ajustada que
el inventario crudo pero cota al fin. Para la medida real haría falta traza de
ejecución en flycast, que hoy no tiene registro de PC.

Uso (python del venv de PyGhidra):
    python scripts/ghidra/analyze_reachability.py kofxi --roots 8C010000
    python scripts/ghidra/analyze_reachability.py kofxi --roots 8C010000 --json /tmp/reach.json

Lee una copia del proyecto guardado: guardar en la GUI antes de correrlo.
Ojo: sin --roots no encuentra entry points (el programa no los tiene
registrados en Ghidra) y el resultado sale degenerado.
"""
import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ghidra_common import (DEFAULT_PROJECT, TARGETS, hexa,  # noqa: E402
                           open_project_snapshot, program, start)


def build(prog, roots_hex):
    from ghidra.util.task import ConsoleTaskMonitor

    monitor = ConsoleTaskMonitor()
    fm = prog.getFunctionManager()
    af = prog.getAddressFactory().getDefaultAddressSpace()
    refmgr = prog.getReferenceManager()

    funcs = {}
    for f in fm.getFunctions(True):
        ea = f.getEntryPoint().getOffset()
        body = f.getBody()
        funcs[ea] = {
            "name": str(f.getName()),
            "size": int(body.getNumAddresses()),
            "callees": set(),
        }

    for f in fm.getFunctions(True):
        ea = f.getEntryPoint().getOffset()
        try:
            for c in f.getCalledFunctions(monitor):
                funcs[ea]["callees"].add(c.getEntryPoint().getOffset())
        except Exception:
            pass

    # entries cuyo address aparece como DATA en algún sitio (tablas, vtables)
    addr_taken = set()
    for ea in funcs:
        a = af.getAddress(ea)
        for r in refmgr.getReferencesTo(a):
            if r.getReferenceType().isData():
                addr_taken.add(ea)
                break

    def closure(seeds):
        seen = set(s for s in seeds if s in funcs)
        stack = list(seen)
        while stack:
            cur = stack.pop()
            for c in funcs[cur]["callees"]:
                if c in funcs and c not in seen:
                    seen.add(c)
                    stack.append(c)
        return seen

    roots = [r for r in roots_hex if r in funcs]

    # Nivel 1: solo llamadas directas desde el entry.
    direct = closure(roots)

    # Nivel 2: además, toda función cuyo entry está guardado como dato puede
    # invocarse por puntero, así que es raíz y lo que ella llame está vivo.
    #
    # Sin este segundo cierre el resultado MIENTE: una función llamada con
    # `bsr` desde otra que solo se alcanza por tabla quedaba clasificada como
    # huérfana. Caso real: 0x8C01229C la llama FUN_8c011e4c, que es
    # address-taken; la primera versión de este script las separaba y daba
    # 27,9 % de código "sin referencias", muy inflado.
    live = closure(set(roots) | addr_taken)

    return funcs, direct, live, addr_taken, roots


def kib(n):
    return "%.1f KiB" % (n / 1024.0)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("target", choices=sorted(TARGETS))
    ap.add_argument("--project", type=Path, default=DEFAULT_PROJECT)
    ap.add_argument("--roots", nargs="*", default=None,
                    help="entradas extra en hex (por defecto: el entry point del programa)")
    ap.add_argument("--json", type=Path, default=None)
    args = ap.parse_args()

    start()
    with open_project_snapshot(args.project) as proj, \
            program(proj, TARGETS[args.target]["program"]) as prog:
        roots_hex = []
        if args.roots:
            roots_hex = [int(r, 16) for r in args.roots]
        else:
            st = prog.getSymbolTable()
            for s in st.getExternalEntryPointIterator():
                roots_hex.append(s.getOffset())
            if not roots_hex:
                roots_hex = [prog.getImageBase().getOffset()]

        funcs, direct, live, addr_taken, roots = build(prog, roots_hex)

    total_n = len(funcs)
    total_b = sum(v["size"] for v in funcs.values())
    direct_b = sum(funcs[a]["size"] for a in direct)
    ind = live - direct
    ind_b = sum(funcs[a]["size"] for a in ind)
    orphan = set(funcs) - live
    orp_b = sum(funcs[a]["size"] for a in orphan)
    live_b = direct_b + ind_b

    print("raices usadas: %s" % ", ".join(hexa(r) for r in roots))
    print()
    print("%-38s %6s  %12s   %s" % ("conjunto", "func.", "bytes", "% bytes"))
    print("-" * 74)
    for label, n, b in (("total reconocido", total_n, total_b),
                        ("  alcanzable por llamada directa", len(direct), direct_b),
                        ("  vivo solo via puntero/tabla", len(ind), ind_b),
                        ("VIVO (union de las dos)", len(live), live_b),
                        ("huerfano (ni llamado ni referenciado)", len(orphan), orp_b)):
        print("%-38s %6d  %8d (%9s)  %5.1f%%" % (label, n, b, kib(b), 100.0 * b / total_b))
    print()
    print("El conjunto VIVO es la cota superior honesta de 'hace falta':")
    print("   %d funciones, %d bytes (%s), %.1f%% del codigo reconocido"
          % (len(live), live_b, kib(live_b), 100.0 * live_b / total_b))
    print()
    print("codigo sin ninguna referencia: %.1f%% de los bytes" % (100.0 * orp_b / total_b))

    if args.json:
        args.json.write_text(json.dumps({
            "roots": [hexa(r) for r in roots],
            "total": {"n": total_n, "bytes": total_b},
            "direct": {"n": len(direct), "bytes": direct_b},
            "live": {"n": len(live), "bytes": live_b,
                     "addrs": [hexa(a) for a in sorted(live)]},
            "indirect_only": {"n": len(ind), "bytes": ind_b,
                              "addrs": [hexa(a) for a in sorted(ind)]},
            "orphan": {"n": len(orphan), "bytes": orp_b,
                       "addrs": [hexa(a) for a in sorted(orphan)]},
        }, indent=1))
        print("\njson -> %s" % args.json)


if __name__ == "__main__":
    main()
