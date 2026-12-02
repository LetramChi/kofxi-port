#!/usr/bin/env python3
"""Build the address-unique KOF XI inventory from tracked Ghidra/C evidence."""
import json
import re
import hashlib
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"
ADDR = re.compile(r"0x[0-9a-fA-F]{8}")
ASM_BYTES = re.compile(r"^\s+[0-9A-Fa-f]{8}\s+([0-9a-fA-F]+)\s+")
MARKER = re.compile(r"/\*\s*(0x[0-9a-fA-F]{8})\s*\|\s*([^|]+)\|\s*(unmapped|analyzed|lifted|verified)[^*]*\*/")


def runtime_acceptance_counts(report, address):
    """Return counters for one explicitly identified runtime-tested address."""
    mapped = report.get("addresses")
    if isinstance(mapped, dict):
        counts = mapped.get(address)
        if not isinstance(counts, dict):
            raise ValueError(f"Runtime report has no explicit counters for {address}")
        entries = counts.get("entries")
        returns = counts.get("returns")
    elif isinstance(mapped, list):
        raise ValueError(f"Runtime report requires addresses: {{address: counters}} mapping for {address}")
    elif report.get("address", "").lower() == address:
        entries = report.get("entries")
        returns = report.get("returns")
    else:
        raise ValueError(f"Runtime report does not identify address {address}")

    if (report.get("passed") is not True or isinstance(entries, bool) or
            not isinstance(entries, int) or entries <= 0 or
            isinstance(returns, bool) or not isinstance(returns, int) or returns != entries or
            not isinstance(report.get("frames"), int) or isinstance(report["frames"], bool) or
            report["frames"] <= 0):
        raise ValueError(f"Incomplete runtime acceptance evidence for {address}")
    return entries, returns


def main():
    ghidra = json.loads((DOCS / "ghidra_symbols.json").read_text(encoding="utf-8"))
    manifest_path = DOCS / "function_manifest.json"
    existing = json.loads(manifest_path.read_text(encoding="utf-8")) if manifest_path.exists() else None
    progress = {}
    for line in (DOCS / "progress.md").read_text(encoding="utf-8").splitlines():
        if not line.startswith("|") or line.startswith("| addr") or line.startswith("|---"):
            continue
        cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
        if len(cells) < 6:
            continue
        addresses = ADDR.findall(cells[0])
        names = [name.strip() for name in cells[1].split("/")]
        for i, address in enumerate(addresses):
            key = address.lower()
            row = progress.setdefault(key, {"aliases": set(), "module": cells[2],
                "reported_status": cells[3], "source_file": cells[4], "notes": cells[5]})
            if i < len(names) and names[i] != "—":
                row["aliases"].add(names[i])
            if len(addresses) == 1 and names and names[0] != "—":
                row["aliases"].add(names[0])

    c_functions = {}
    for header in (ROOT / "decomp/kofxi/include").glob("*.h"):
        header_lines = header.read_text(encoding="utf-8").splitlines()
        for index, line in enumerate(header_lines):
            match = MARKER.search(line)
            if match:
                declaration = []
                for following in header_lines[index + 1:]:
                    if not following.strip() or following.lstrip().startswith("/*"):
                        continue
                    declaration.append(following.strip())
                    if ";" in following:
                        break
                c_functions[match.group(1).lower()] = {
                    "name": match.group(2).strip(), "state": match.group(3),
                    "header": header.relative_to(ROOT).as_posix(),
                    "prototype": " ".join(declaration).rstrip(";") if declaration else None}

    headless_path = DOCS / "headless_functions.tsv"
    headless = {}
    if headless_path.is_file():
        for line in headless_path.read_text(encoding="utf-8").splitlines():
            if not line or line.startswith("#"):
                continue
            address, name, size = line.split("\t")
            headless[address.lower()] = {"name": name, "size": int(size)}

    reconciliation_path = DOCS / "function_boundary_reconciliation.tsv"
    reconciled = {}
    reconciliation_counts = {}
    reconciliation_classes = {}
    if reconciliation_path.is_file():
        for line in reconciliation_path.read_text(encoding="utf-8").splitlines():
            if not line or line.startswith("#"):
                continue
            address, _name, category, size = line.split("\t")
            reconciliation_counts[category] = reconciliation_counts.get(category, 0) + 1
            reconciliation_classes[address.lower()] = category
            if category in ("restored_annotation_start", "decoded_annotated_start", "decoded_unbacked_annotation_start", "split_overmerged_boundary") and size:
                reconciled[address.lower()] = int(size)
    overmerged_path = DOCS / "overmerged_function_reconciliation.tsv"
    split_functions = {}
    if overmerged_path.is_file():
        for line in overmerged_path.read_text(encoding="utf-8").splitlines():
            if not line or line.startswith("#"):
                continue
            address, _name, size = line.split("\t")
            split_functions[address.lower()] = int(size)
    c_reconciliation_path = DOCS / "c_only_function_reconciliation.tsv"
    c_reconciled = {}
    c_reconciliation_counts = {}
    if c_reconciliation_path.is_file():
        for line in c_reconciliation_path.read_text(encoding="utf-8").splitlines():
            if not line or line.startswith("#"):
                continue
            address, _name, category, size = line.split("\t")
            c_reconciliation_counts[category] = c_reconciliation_counts.get(category, 0) + 1
            if category == "decoded_annotated_start" and size:
                c_reconciled[address.lower()] = int(size)

    runtime_measurement_path = DOCS / "runtime_entry_body_measurements.tsv"
    runtime_measurement_report = ROOT / "docs/research/runtime/uni-extra-ghidra-bodies-2026-10-23.json"
    runtime_measured = {}
    if runtime_measurement_path.is_file():
        evidence = json.loads(runtime_measurement_report.read_text(encoding="utf-8"))
        if evidence.get("passed") is not True or evidence["measurements_sha256"] != hashlib.sha256(runtime_measurement_path.read_bytes()).hexdigest():
            raise ValueError("Runtime-entry measurement evidence differs")
        for line in runtime_measurement_path.read_text(encoding="utf-8").splitlines():
            if not line or line.startswith("#"):
                continue
            address, _name, category, size = line.split("\t")
            if category != "decoded_annotated_start" or int(size) <= 0:
                raise ValueError(f"Incomplete runtime-entry measurement: {address}")
            runtime_measured[address.lower()] = int(size)
        for key, size in runtime_measured.items():
            if key in c_reconciled and c_reconciled[key] != size:
                raise ValueError(f"Conflicting independently measured body size at {key}")

    call_inventory_path = DOCS / "call_site_inventory.tsv"
    call_pending = {}
    call_coverage = set()
    unresolved_call_sites = 0
    no_static_target_sites = 0
    unresolved_targets = set()
    if call_inventory_path.is_file():
        for line in call_inventory_path.read_text(encoding="utf-8").splitlines():
            if not line or line.startswith("#"):
                continue
            row_type, caller, _name, site, kind, target, _resolved, resolution = line.split("\t")
            key = caller.lower()
            if row_type == "function":
                call_coverage.add(key)
                call_pending.setdefault(key, {"unresolved_direct_targets": [],
                    "no_static_target_call_sites": []})
            elif row_type == "call" and resolution == "unresolved":
                unresolved_call_sites += 1
                unresolved_targets.add(target.lower())
                call_pending.setdefault(key, {"unresolved_direct_targets": [],
                    "no_static_target_call_sites": []})["unresolved_direct_targets"].append(target.lower())
            elif row_type == "call" and resolution == "no_static_target":
                no_static_target_sites += 1
                call_pending.setdefault(key, {"unresolved_direct_targets": [],
                    "no_static_target_call_sites": []})["no_static_target_call_sites"].append(site.lower())
        for pending in call_pending.values():
            pending["unresolved_direct_targets"] = sorted(set(pending["unresolved_direct_targets"]))
            pending["no_static_target_call_sites"] = sorted(set(pending["no_static_target_call_sites"]))
    body_union_path = DOCS / "function_body_union.tsv"
    body_union = {}
    if body_union_path.is_file():
        values = body_union_path.read_text(encoding="utf-8").splitlines()[1].split("\t")
        body_union = dict(zip(("functions", "individual_body_bytes_sum",
            "unique_body_address_bytes", "overlap_bytes"), map(int, values)))
    reachability_path = DOCS / "function_reachability_summary.json"
    reachability = json.loads(reachability_path.read_text(encoding="utf-8")) if reachability_path.is_file() else None

    asm_sizes = {}
    for asm in (ROOT / "decomp/_ghidra_export/kofxi").glob("*.asm"):
        try:
            address = int(asm.name[:8], 16)
        except ValueError:
            continue
        size = 0
        for line in asm.read_text(encoding="utf-8", errors="replace").splitlines():
            match = ASM_BYTES.match(line)
            if match:
                size += len(match.group(1)) // 2
        if size:
            asm_sizes[f"0x{address:08x}"] = size

    functions = {}
    ghidra_keys = set()
    for fn in ghidra["functions"]:
        address = int(fn["addr"], 16)
        key = f"0x{address:08x}"
        ghidra_name = fn.get("name") or f"FUN_{address:08x}"
        ghidra_keys.add(key)
        tracked = progress.get(key, {})
        c = c_functions.get(key)
        old = existing.get("functions", {}).get(key, {}) if existing else {}
        headless_fn = headless.get(key)
        aliases = set(tracked.get("aliases", set()))
        if ghidra_name != (c["name"] if c else ghidra_name):
            aliases.add(ghidra_name)
        aliases.discard(c["name"] if c else ghidra_name)
        status = tracked.get("reported_status", "")
        source = tracked.get("source_file", "").strip("`")
        comparison = status.startswith("verified")
        notes = tracked.get("notes", "")
        source_path = ROOT / source if source and source != "—" else None
        if source_path and not source_path.is_file():
            source_path = ROOT / "decomp/kofxi" / source
        c_written = False
        if source_path and source_path.is_file():
            text = source_path.read_text(encoding="utf-8", errors="replace")
            candidate_names = {n for n in aliases if n} | {ghidra_name}
            c_written = any(re.search(r"\b" + re.escape(name) + r"\s*\([^;{}]*\)\s*\{",
                                      text, re.S) for name in candidate_names)
        compared_state = True if comparison else (False if status else None)
        # Historical notes and isolated verifier cases do not prove that the
        # implementation was accepted in an integrated runtime scenario.
        accepted_state = None
        if key in split_functions:
            body_size = split_functions[key]
            body_size_source = "headless-split-overmerged-boundary"
        elif headless_fn:
            body_size = headless_fn["size"]
            body_size_source = "headless-auto-analysis"
        elif key in reconciled:
            body_size = reconciled[key]
            body_size_source = {
                "restored_annotation_start": "headless-restored-annotated-boundary",
                "decoded_annotated_start": "headless-decoded-asm-annotated-boundary",
                "decoded_unbacked_annotation_start": "headless-decoded-unbacked-annotation",
                "split_overmerged_boundary": "headless-split-overmerged-boundary",
            }[reconciliation_classes[key]]
        elif key in c_reconciled:
            body_size = c_reconciled[key]
            body_size_source = "headless-decoded-c-tracked-boundary"
        elif key in reconciliation_classes:
            body_size = None
            body_size_source = None
        else:
            body_size = old.get("body_size_bytes", asm_sizes.get(key))
            body_size_source = "versioned-asm-export" if body_size is not None else None
        if key in runtime_measured:
            if body_size is not None and body_size != runtime_measured[key]:
                raise ValueError(f"Conflicting measured body size at {key}")
            body_size = runtime_measured[key]
            body_size_source = "headless-decoded-runtime-table-entry"
        functions[key] = {
            "canonical_name": c["name"] if c else old.get("canonical_name", ghidra_name),
            "aliases": sorted(n for n in (set(old.get("aliases", [])) | aliases) if n),
            "module": old.get("module", tracked.get("module")),
            "body_size_bytes": body_size,
            "body_size_source": body_size_source,
            "signature_abi": c.get("prototype") if c else old.get("signature_abi"),
            "pending_calls": call_pending.get(key, old.get("pending_calls")) if key in call_coverage else old.get("pending_calls"),
            "provenance": {
                "ghidra_symbols": "docs/decomp/kofxi/ghidra_symbols.json",
                "tracker": old.get("provenance", {}).get("tracker",
                    "docs/decomp/kofxi/progress.md" if tracked else None),
                "c_header": c["header"] if c else old.get("provenance", {}).get("c_header"),
                "c_source": source_path.relative_to(ROOT).as_posix() if source_path and source_path.is_file() else None,
            },
            "states": {
                "ghidra_analyzed": True,
                "ghidra_headless_auto_analysis": headless_fn is not None,
                "headless_boundary_reconstructed": reconciliation_classes.get(key) == "restored_annotation_start",
                "headless_asm_backed_decoded": reconciliation_classes.get(key) == "decoded_annotated_start",
                "headless_unbacked_annotation_decoded": reconciliation_classes.get(key) == "decoded_unbacked_annotation_start",
                "headless_overmerged_boundary_split": key in split_functions,
                "headless_c_start_decoded": key in c_reconciled,
                "headless_runtime_entry_decoded": key in runtime_measured,
                "c_written": (True if c_written or (c and c["state"] in ("lifted", "verified"))
                              else (False if status == "analyzed" else None)),
                "asm_reviewed": old.get("states", {}).get("asm_reviewed"),
                "compared": compared_state,
                "integrated_runtime": old.get("states", {}).get("integrated_runtime"),
                "accepted_scenario": accepted_state,
            },
            "reported_status": old.get("reported_status", status or None),
            "reported_notes": old.get("reported_notes", tracked.get("notes") or None),
        }

    for key, tracked in progress.items():
        if key in functions:
            continue
        name = sorted(tracked["aliases"])[0] if tracked["aliases"] else None
        old = existing.get("functions", {}).get(key, {}) if existing else {}
        status = tracked.get("reported_status", "")
        source = tracked.get("source_file", "").strip("`")
        path = ROOT / source if source and source != "—" else None
        if path and not path.is_file():
            path = ROOT / "decomp/kofxi" / source
        source_text = path.read_text(encoding="utf-8", errors="replace") if path and path.is_file() else ""
        c_written = bool(name and re.search(r"\b" + re.escape(name) + r"\s*\([^;{}]*\)\s*\{",
                                             source_text, re.S))
        c = c_functions.get(key)
        functions[key] = {
            "canonical_name": name or old.get("canonical_name"),
            "aliases": sorted(tracked["aliases"] - ({name} if name else set())),
            "module": tracked.get("module"), "body_size_bytes": runtime_measured.get(key, c_reconciled.get(key)),
            "body_size_source": "headless-decoded-runtime-table-entry" if key in runtime_measured else
                ("headless-decoded-c-tracked-boundary" if key in c_reconciled else None),
            "signature_abi": c.get("prototype") if c else None,
            "pending_calls": call_pending.get(key) if key in call_coverage else None,
            "provenance": {"ghidra_symbols": None,
                "tracker": "docs/decomp/kofxi/progress.md",
                "c_header": c["header"] if c else old.get("provenance", {}).get("c_header"),
                "c_source": path.relative_to(ROOT).as_posix() if path and path.is_file() else None},
            "states": {"ghidra_analyzed": False, "ghidra_headless_auto_analysis": False,
                "headless_boundary_reconstructed": False, "headless_asm_backed_decoded": False,
                "headless_c_start_decoded": key in c_reconciled,
                "headless_runtime_entry_decoded": key in runtime_measured,
                "c_written": True if c_written else
                       (False if status == "analyzed" else None),
                "asm_reviewed": None, "compared": True if status.startswith("verified") else False,
                "integrated_runtime": None, "accepted_scenario": None},
            "reported_status": status or None, "reported_notes": tracked.get("notes") or None,
        }

    for key in runtime_measured:
        if key not in functions:
            raise ValueError(f"Measured runtime entry absent from inventory: {key}")
        functions[key]["provenance"]["runtime_entry_measurement"] = {
            "report": runtime_measurement_report.relative_to(ROOT).as_posix(),
            "sha256": hashlib.sha256(runtime_measurement_report.read_bytes()).hexdigest()}

    # Explicit, content-addressed runtime acceptance evidence applies equally
    # to Ghidra entries and C-only addresses. A verified C marker alone does not
    # establish runtime integration or scenario coverage.
    runtime_index = DOCS / "function_runtime_evidence.json"
    if runtime_index.is_file():
        for key, evidence in json.loads(runtime_index.read_text(encoding="utf-8"))["functions"].items():
            key = key.lower()
            if key not in functions:
                raise ValueError(f"Runtime evidence references unknown function {key}")
            report_path = ROOT / evidence["report"]
            if hashlib.sha256(report_path.read_bytes()).hexdigest() != evidence["sha256"]:
                raise ValueError(f"Runtime evidence hash differs: {report_path}")
            report = json.loads(report_path.read_text(encoding="utf-8"))
            runtime_acceptance_counts(report, key)
            functions[key]["states"]["integrated_runtime"] = True
            functions[key]["states"]["accepted_scenario"] = True
            functions[key]["provenance"]["runtime_acceptance"] = evidence

    out = {
        "schema_version": 1,
        "source_commit": subprocess.check_output(
            ["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
        "submodule_commit": subprocess.check_output(
            ["git", "-C", str(ROOT / "engine"), "rev-parse", "HEAD"],
            cwd=ROOT, text=True).strip(),
        "binary_sha256": hashlib.sha256((ROOT / "decrypted/ax3201p01.fmem1.dec").read_bytes()).hexdigest()
            if (ROOT / "decrypted/ax3201p01.fmem1.dec").is_file() else None,
        "source_ghidra_program": ghidra.get("program"),
        "image_base": ghidra.get("image_base"),
        "ghidra_function_count": len(ghidra_keys),
        "function_count_address_unique": len(functions),
        "body_size_known_count": sum(f["body_size_bytes"] is not None for f in functions.values()),
        "headless_analysis": {"tool_version": "Ghidra 12.1.2",
            "language": "SuperH4:LE:32:default", "ram_block_start": "0x8C00FF00",
            "functions": len(headless),
            "function_body_bytes_sum": sum(f["size"] for f in headless.values()),
            "functions_tsv": "docs/decomp/kofxi/headless_functions.tsv",
            "functions_tsv_sha256": hashlib.sha256(headless_path.read_bytes()).hexdigest() if headless else None},
        "boundary_reconciliation": {
            "source_annotations": "docs/decomp/kofxi/ghidra_symbols.json",
            "results_tsv": "docs/decomp/kofxi/function_boundary_reconciliation.tsv",
            "results_tsv_sha256": hashlib.sha256(reconciliation_path.read_bytes()).hexdigest()
                if reconciliation_path.is_file() else None,
            "classification_counts": reconciliation_counts,
        },
        "c_only_boundary_reconciliation": {
            "results_tsv": "docs/decomp/kofxi/c_only_function_reconciliation.tsv",
            "results_tsv_sha256": hashlib.sha256(c_reconciliation_path.read_bytes()).hexdigest()
                if c_reconciliation_path.is_file() else None,
            "classification_counts": c_reconciliation_counts,
        },
        "runtime_entry_measurements": {
            "tool_version": "Ghidra 12.1.4", "functions": len(runtime_measured),
            "results_tsv": runtime_measurement_path.relative_to(ROOT).as_posix(),
            "results_tsv_sha256": hashlib.sha256(runtime_measurement_path.read_bytes()).hexdigest()
                if runtime_measured else None,
            "combined_body_union_recomputed": False,
        },
        "call_inventory": {
            "results_tsv": "docs/decomp/kofxi/call_site_inventory.tsv",
            "results_tsv_sha256": hashlib.sha256(call_inventory_path.read_bytes()).hexdigest()
                if call_inventory_path.is_file() else None,
            "functions_with_analyzed_bodies": len(call_coverage),
            "call_sites": unresolved_call_sites + no_static_target_sites + sum(
                1 for line in call_inventory_path.read_text(encoding="utf-8").splitlines()
                if line.startswith("call\t") and line.rstrip().endswith("known_function"))
                if call_inventory_path.is_file() else 0,
            "unresolved_direct_call_sites": unresolved_call_sites,
            "unresolved_direct_targets_unique": len(unresolved_targets),
            "calls_without_static_targets": no_static_target_sites,
        },
        "function_body_union": {
            **body_union,
            "results_tsv": "docs/decomp/kofxi/function_body_union.tsv",
            "results_tsv_sha256": hashlib.sha256(body_union_path.read_bytes()).hexdigest()
                if body_union_path.is_file() else None,
        },
        "reachability": reachability,
        "legacy_tracker_seeded": bool(existing is None),
        "functions": functions,
    }
    manifest_path.write_text(json.dumps(out, indent=2, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
    print(f"{len(functions)} direcciones únicas; tamaños de cuerpo conocidos en "
          f"{out['body_size_known_count']}; manifest: docs/decomp/kofxi/function_manifest.json")


if __name__ == "__main__":
    main()
