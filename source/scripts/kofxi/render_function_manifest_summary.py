#!/usr/bin/env python3
"""Render concise progress counts from the address-unique function manifest."""
import json
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"
MANIFEST = DOCS / "function_manifest.json"
GENERATED = DOCS / "function_inventory.generated.json"
OVERLAY = DOCS / "function_status.json"
STALENESS = DOCS / "derived_tables_staleness.json"

# States a tool derives. Order is the order the tracker and summary render.
TOOL_STATES = ("ghidra_analyzed", "ghidra_headless_auto_analysis",
               "headless_boundary_reconstructed", "headless_asm_backed_decoded",
               "headless_unbacked_annotation_decoded", "headless_overmerged_boundary_split",
               "headless_c_start_decoded", "headless_runtime_entry_decoded")
# States and row fields kept by hand in `function_status.json`.
HAND_STATES = ("c_written", "asm_reviewed", "compared", "integrated_runtime",
               "accepted_scenario")
HAND_ROW_FIELDS = ("tier", "meets_tier", "evidence", "bridges", "exclusion")
HAND_FIELDS = HAND_STATES + HAND_ROW_FIELDS


def merge_inventory(generated: dict, overlay: dict) -> dict:
    """Rebuild the merged manifest from generated facts and the hand overlay."""
    statuses = overlay.get("functions", {})
    rows = {}
    for address, fact in generated["functions"].items():
        status = statuses.get(address, {})
        row = {}
        for name, value in fact.items():
            if name == "states":
                states = dict(value)
                for hand_name in HAND_STATES:
                    states[hand_name] = status.get(hand_name)
                row["states"] = states
            else:
                row[name] = value
        for name in HAND_ROW_FIELDS:
            if status.get(name) is not None:
                row[name] = status[name]
        rows[address] = row
    merged = {key: value for key, value in generated.items() if key != "functions"}
    merged["function_count_address_unique"] = len(rows)
    merged["body_size_known_count"] = sum(
        row.get("body_size_bytes") is not None for row in rows.values())
    merged["functions"] = rows
    return merged


def check_inventory(merged: dict, generated: dict, overlay: dict) -> None:
    """Refuse a split that dropped, duplicated or misfiled state."""
    if len(merged["functions"]) != len(generated["functions"]):
        raise ValueError("merged inventory lost addresses")
    unknown = set(overlay.get("functions", {})) - set(generated["functions"])
    if unknown:
        raise ValueError(f"overlay addresses absent from generated facts: {sorted(unknown)[:5]}")
    for address, status in overlay["functions"].items():
        extra = set(status) - set(HAND_FIELDS)
        if extra:
            raise ValueError(f"{address}: overlay field(s) not hand-kept: {sorted(extra)}")
        if "tier" in status:
            if status["tier"] not in {"T1", "T2", "T3"}:
                raise ValueError(f"{address}: unknown tier {status['tier']!r}")
            if type(status.get("meets_tier")) is not bool:
                raise ValueError(f"{address}: tier needs boolean meets_tier")
            evidence = status.get("evidence")
            if not isinstance(evidence, list) or not evidence or any(
                    not isinstance(item, str) or not item for item in evidence):
                raise ValueError(f"{address}: tier needs non-empty evidence links")
        elif "meets_tier" in status:
            raise ValueError(f"{address}: meets_tier without tier")
    for address, fact in generated["functions"].items():
        unknown = set(fact["states"]) - set(TOOL_STATES)
        if unknown:
            raise ValueError(f"{address}: generated states are not tool-derived: {sorted(unknown)}")
        misplaced = set(fact) & set(HAND_FIELDS)
        if misplaced:
            raise ValueError(f"{address}: hand field(s) inside generated facts: {sorted(misplaced)}")


def require_declared_staleness(manifest: dict, declaration: dict | None) -> str | None:
    """Gate the summary on one address set.

    Return `None` when the derived call/reachability tables cover exactly the
    inventory addresses. Otherwise every declared count must match what the
    files hold and the declaration must carry a reason and its evidence, so a
    stale table can never be rendered silently.
    """
    inventory = len(manifest["functions"])
    derived = (manifest.get("reachability") or {}).get("functions")
    if derived == inventory:
        if declaration is not None:
            raise ValueError("derived_tables_staleness.json is declared but the tables "
                             f"cover all {inventory} addresses; delete the declaration")
        return None
    if declaration is None:
        raise ValueError(f"derived tables cover {derived} addresses, inventory has "
                         f"{inventory}; declare the difference in {STALENESS}")
    for field, expected in (("inventory_addresses", inventory), ("derived_addresses", derived)):
        if declaration.get(field) != expected:
            raise ValueError(f"{STALENESS}: {field} is {declaration.get(field)!r}, "
                             f"the data now says {expected}")
    if not declaration.get("reason"):
        raise ValueError(f"{STALENESS}: a declared stale table needs a reason")
    return declaration["reason"]


def main():
    generated = json.loads(GENERATED.read_text(encoding="utf-8"))
    overlay = json.loads(OVERLAY.read_text(encoding="utf-8"))
    manifest = merge_inventory(generated, overlay)
    check_inventory(manifest, generated, overlay)
    declaration = json.loads(STALENESS.read_text(encoding="utf-8")) if STALENESS.is_file() else None
    stale_reason = require_declared_staleness(manifest, declaration)
    MANIFEST.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n",
                        encoding="utf-8", newline="\n")
    funcs = manifest["functions"]
    state_names = ("ghidra_analyzed", "ghidra_headless_auto_analysis", "headless_boundary_reconstructed", "headless_asm_backed_decoded", "headless_unbacked_annotation_decoded", "headless_overmerged_boundary_split", "headless_c_start_decoded", "c_written", "asm_reviewed", "compared",
                   "integrated_runtime", "accepted_scenario", "headless_runtime_entry_decoded")
    state_counts = {name: {value: sum(f["states"].get(name) is value for f in funcs.values())
                           for value in (True, False, None)} for name in state_names}
    fresh_sizes = sum(f["body_size_source"] == "headless-auto-analysis" for f in funcs.values())
    restored_sizes = sum(f["body_size_source"] == "headless-restored-annotated-boundary" for f in funcs.values())
    decoded_sizes = sum(f["body_size_source"] == "headless-decoded-asm-annotated-boundary" for f in funcs.values())
    split_sizes = sum(f["body_size_source"] == "headless-split-overmerged-boundary" for f in funcs.values())
    unbacked_decoded_sizes = sum(f["body_size_source"] == "headless-decoded-unbacked-annotation" for f in funcs.values())
    c_decoded_sizes = sum(f["body_size_source"] == "headless-decoded-c-tracked-boundary" for f in funcs.values())
    runtime_sizes = sum(f["body_size_source"] == "headless-decoded-runtime-table-entry" for f in funcs.values())
    recomp_table_sizes = sum(f["body_size_source"] == "recomp-function-table-rts-boundary" for f in funcs.values())
    legacy_sizes = sum(f["body_size_source"] == "versioned-asm-export" for f in funcs.values())
    unknown_sizes = sum(f.get("body_size_bytes") is None for f in funcs.values())
    headless = manifest.get("headless_analysis", {})
    modules = Counter(f["module"] or "sin asignar" for f in funcs.values())
    calls = manifest.get("call_inventory", {})
    reachability = manifest.get("reachability") or {}
    live_percent = f"{reachability['live_body_percent']:.1f}" if isinstance(reachability.get("live_body_percent"), (int, float)) else "desconocido"
    not_reached_percent = f"{reachability['not_reached_body_percent']:.1f}" if isinstance(reachability.get("not_reached_body_percent"), (int, float)) else "desconocido"
    lines = ["# Resumen generado del inventario KOF XI", "",
        "Fuente: [`function_manifest.json`](function_manifest.json). Una fila del manifiesto "
        "representa una dirección original única; los aliases no aumentan el conteo.", "",
        f"Funciones en el export Ghidra versionado: **{manifest['ghidra_function_count']}**.",
        f"Funciones detectadas por análisis headless fresco: **{headless.get('functions', 0)}**, "
        f"cuerpos sumados: **{headless.get('function_body_bytes_sum', 0):,} bytes**.",
        f"El análisis fresco no volvió a detectar **{manifest['ghidra_function_count'] - headless.get('functions', 0)}** límites del export versionado; "
        f"el manifiesto agrega además **{len(funcs) - manifest['ghidra_function_count']}** direcciones rastreadas desde C o tablas runtime fuera del export Ghidra.",
        f"La reconciliación midió **{restored_sizes}** límites anotados sin instrucción automática y "
        f"desensambló **{decoded_sizes}** inicios respaldados por ASM versionado. "
        f"Clasificaciones: `{manifest.get('boundary_reconciliation', {}).get('classification_counts', {})}`.",
        f"Se separaron **{split_sizes}** funciones de dos cuerpos headless sobreextendidos. Se decodificaron **{unbacked_decoded_sizes}** inicios anotados que carecían de ASM versionado. También se midieron **{state_counts['headless_c_start_decoded'][True]}** inicios C rastreados fuera de ambos exports Ghidra; pueden tener una medición runtime posterior como procedencia preferida.",
        f"Tamaños disponibles por procedencia: **{fresh_sizes}** del análisis automático, **{restored_sizes}** de límites anotados restaurados, **{decoded_sizes}** de inicios ASM decodificados, **{c_decoded_sizes}** de inicios C decodificados, **{unbacked_decoded_sizes}** inicios anotados decodificados sin ASM versionado, **{split_sizes}** cuerpos reconstruidos tras separar funciones sobreextendidas, **{legacy_sizes}** del export ASM versionado, "
        f"**{runtime_sizes}** entradas de tabla runtime medidas independientemente, "
        f"**{recomp_table_sizes}** límites de la tabla de funciones del recompilador confirmados con `rts`+delay "
        f"y **{unknown_sizes}** desconocidos.",
        f"Unión del proyecto base medida por Ghidra: **{manifest.get('function_body_union', {}).get('functions', 'desconocido')}** funciones, "
        f"**{manifest.get('function_body_union', {}).get('unique_body_address_bytes', 'desconocido'):,} bytes únicos**, "
        f"solapamiento **{manifest.get('function_body_union', {}).get('overlap_bytes', 'desconocido')} bytes**.",
        "La unión conjunta con las mediciones independientes de entradas runtime sigue pendiente; no se suman sus bytes como si ya se hubiera comprobado ausencia de solapamiento global.", "",
        f"Cobertura estática de llamadas: **{calls.get('call_sites', 0)}** instrucciones de llamada en **{calls.get('functions_with_analyzed_bodies', 0)}** cuerpos; "
        f"**{calls.get('unresolved_direct_call_sites', 0)}** referencias directas sin cuerpo de destino (**{calls.get('unresolved_direct_targets_unique', 0)} direcciones únicas**) y "
        f"**{calls.get('calls_without_static_targets', 0)}** sitios sin destino estático (llamadas calculadas o referencias no resueltas).",
        f"Alcanzabilidad estática calculada en {reachability.get('functions', 'desconocido')} cuerpos desde `{', '.join(reachability.get('roots', []))}`: **{reachability.get('direct_functions', 'desconocido')}** función alcanzada por llamadas directas; **{reachability.get('live_functions', 'desconocido')}** potencialmente vivas al añadir entradas referenciadas como datos (**{live_percent} % de los bytes**). **{reachability.get('not_reached_functions', 'desconocido')}** funciones / **{not_reached_percent} % de los bytes** no aparecen en ese cierre; son candidatas de revisión, no funciones probadamente muertas.",
        "La cobertura estática no resuelve destinos indirectos de tablas/callbacks ni demuestra que sean inalcanzables.", "",
        "| Estado | Evidencia positiva | Explícitamente no | Sin determinar |",
        "|---|---:|---:|---:|"]
    if stale_reason is not None:
        lines.insert(len(lines) - 5,
            f"Aviso declarado: el manifiesto tiene **{len(funcs)}** direcciones, pero las tablas "
            f"derivadas de llamadas/alcanzabilidad siguen calculadas sobre "
            f"**{reachability.get('functions')}**. Motivo: {stale_reason} "
            "Ver [`derived_tables_staleness.json`](derived_tables_staleness.json).")
    labels = {"ghidra_analyzed": "En el export Ghidra versionado", "ghidra_headless_auto_analysis": "Redetectadas automáticamente por headless", "headless_boundary_reconstructed": "Límite anotado restaurado en headless", "headless_asm_backed_decoded": "Inicio ASM versionado decodificado en headless", "headless_unbacked_annotation_decoded": "Inicio anotado sin ASM decodificado", "headless_overmerged_boundary_split": "Límite recuperado al separar cuerpo sobreextendido", "headless_c_start_decoded": "Inicio C rastreado decodificado en headless", "c_written": "C escrito",
        "asm_reviewed": "Revisadas contra ASM", "compared": "Comparadas",
        "integrated_runtime": "Integradas en runtime", "accepted_scenario": "Aceptadas por escenario",
        "headless_runtime_entry_decoded": "Entradas de tabla runtime decodificadas en proyecto independiente"}
    lines += [f"| {labels[name]} | {state_counts[name][True]} | {state_counts[name][False]} | "
              f"{state_counts[name][None]} |" for name in labels]
    lines += ["", "`Explícitamente no` solo se usa cuando el inventario fuente declara una etapa "
        "previa (`analyzed`/`lifted`) o no reconoce el límite de función. `Sin determinar` "
        "significa que la fuente no aporta evidencia para decidir.", "", "## Funciones por módulo", "",
        "| Módulo | Direcciones |", "|---|---:|"]
    lines += [f"| {name} | {count} |" for name, count in sorted(modules.items())]
    lines += [""]
    (DOCS / "function_manifest_summary.md").write_text("\n".join(lines), encoding="utf-8", newline="\n")
    tracker_columns = ("address", "canonical_name", "aliases", "body_size_bytes",
        "body_size_source", "module", "signature_abi", "pending_calls",
        "ghidra_analyzed", "ghidra_headless_auto_analysis", "c_written",
        "asm_reviewed", "compared", "integrated_runtime", "accepted_scenario",
        "provenance")
    tracker_lines = ["\t".join(tracker_columns)]
    for address, function in sorted(funcs.items(), key=lambda item: int(item[0], 16)):
        pending_calls = function.get("pending_calls")
        if isinstance(pending_calls, list):
            pending_calls = ",".join(str(call) for call in pending_calls)
        values = {
            "address": address,
            "canonical_name": function.get("canonical_name") or "",
            "aliases": ",".join(function.get("aliases") or []),
            "body_size_bytes": "" if function.get("body_size_bytes") is None else str(function["body_size_bytes"]),
            "body_size_source": function.get("body_size_source") or "",
            "module": function.get("module") or "",
            "signature_abi": function.get("signature_abi") or "",
            "pending_calls": "" if pending_calls is None else str(pending_calls),
            **{name: "unknown" if function["states"].get(name) is None else
               ("yes" if function["states"][name] else "no") for name in state_names},
            "provenance": json.dumps(function.get("provenance", {}), ensure_ascii=False, sort_keys=True),
        }
        tracker_lines.append("\t".join(values[column].replace("\t", " ").replace("\n", " ")
            for column in tracker_columns))
    (DOCS / "function_manifest_tracker.tsv").write_text("\n".join(tracker_lines) + "\n", encoding="utf-8", newline="\n")
    print(f"Resumen generado para {len(funcs)} direcciones.")


if __name__ == "__main__":
    main()
