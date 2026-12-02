#!/usr/bin/env python3
"""Cross static Sec3 getter calls with the corpus subtable layout."""
from __future__ import annotations

import argparse
import json
import re
import struct
from collections import Counter
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

CALL_RE = re.compile(r"^([0-9A-Fa-f]+):\s+bsr\s+0x8c0bcf20\s*$")
MOV_R5_RE = re.compile(r"mov\s+#(\d+),r5")

OPERATION_BY_CALLSITE = {
    "0x8C0BCFA4": "lee u16 en base + 2*r6 y devuelve byte alto/bajo según flags",
    "0x8C0BD00E": "selecciona registro base + 18*r6 y despacha campos byte",
    "0x8C0BD294": "lee el primer u16 del payload devuelto",
    "0x8C0BD33A": "devuelve base + 6*r6",
    "0x8C0BD366": "devuelve base + 6*r6",
    "0x8C0BD3FA": "conserva puntero y luego recorre words u16",
    "0x8C0BD40E": "conserva puntero y luego recorre words u16",
    "0x8C0BD422": "conserva puntero y luego recorre words u16",
    "0x8C0BD436": "conserva puntero y luego recorre words u16",
    "0x8C0BD680": "lee límite u16 y copia cinco words del registro acotado",
    "0x8C0BD72C": "lee el primer u16 del registro acotado",
}

GHIDRA_INDIRECT_EVIDENCE = [
    {"index": 2, "caller": "0x8C0A5A80", "operation": "resuelve el registro de tres words y aplica selección/signo/escala para transformar parámetros", "evidence": "Ghidra decompilation of caller; combat_get_parameter_record(param_1, 2)"},
    {"index": 5, "caller": "0x8C07FF10", "operation": "selecciona una de cuatro palabras del registro según flags y compara el umbral contra un valor runtime", "evidence": "Ghidra decompilation of caller; combat_get_parameter_record(object_selector, 5)"},
    {"index": 6, "caller": "0x8C0CF05C", "operation": "lee una tabla de bytes por selector, con fallback a una tabla local", "evidence": "Ghidra decompilation of caller; combat_get_parameter_record(param_1, 6)"},
]

DYNAMIC_RUNTIME_EVIDENCE = {
    "date": "2026-09-23",
    "file": "0004_0000.UNI",
    "character": "Ash",
    "helper": "0x8C0BD30E",
    "decoder": "0x8C07D114",
    "edges": [
        {
            "subtable_index": 0,
            "runtime_subtable_address": "0x8CD2F8DA",
            "reader_pcs": ["0x8C0BD0C8", "0x8C0BD0D8", "0x8C0BD0EE"],
            "caller": "0x8C0BCFEE",
            "call_mode": 0,
            "hits": 7,
            "actions": ["forward", "back", "down", "jump", "close-lk", "close-lp", "heavy-special"],
            "operation": "selects fields from records with stride 0x12 after the runtime parameter resolver",
        },
        {
            "subtable_index": 2,
            "runtime_subtable_address": "0x8CD2FD72",
            "reader_pc": "0x8C0A5AD8",
            "caller": "0x8C0A5A80",
            "call_mode": 2,
            "hits": 14,
            "actions": ["jump", "close-lk", "close-lp", "special", "heavy-special"],
            "operation": "reads the second and third u16 fields of a three-word parameter record after an indirect record resolver",
        },
        {
            "subtable_index": 3,
            "runtime_subtable_address": "0x8CD2FD78",
            "reader_pc": "0x8C0835A0",
            "caller": "0x8C08358E",
            "call_mode": 0,
            "hits": 36,
        },
        {
            "subtable_index": 4,
            "runtime_subtable_address": "0x8CD2FDA8",
            "reader_pc": "0x8C07D436",
            "caller": "0x8C07D42C",
            "call_mode": 1,
            "hits": 4,
        },
        {
            "subtable_index": 5,
            "runtime_subtable_address": "0x8CD2FE08",
            "reader_pc": "0x8C07FFA6",
            "caller": "0x8C07FF10",
            "call_mode": None,
            "hits": 20,
            "operation": "four-u16 threshold selection",
        },
        {
            "subtable_index": 6,
            "runtime_subtable_address": "0x8CD2FE10",
            "reader_pc": "0x8C0CF09E",
            "caller": "0x8C0CF05C",
            "call_mode": None,
            "hits": 20,
            "operation": "signed-byte parameter with selector fallback",
        },
    ],
    "controls": {"sec3_1": 0,
                  "sec3_7": 0, "sec3_8": 0, "sec3_9": 0,
                  "sec3_10": 0, "sec17_base": 0},
    "probe_runs": [
        {
            "slot": 2,
            "positive": [0, 2, 3, 4, 5, 6],
            "negative": [1, 7, 8, 9, 10, 11],
            "capture": "docs/research/runtime/ash-sec3-reads-slot2-sec3-0-2026-09-23.json plus slot2 base probe and docs/research/runtime/ash-sec3-reads-slot2-sec3-1-2026-09-23.json",
        },
        {
            "slot": 3,
            "positive": [],
            "negative": [1, 7, 8, 9, 10, 11],
            "capture": "docs/research/runtime/ash-sec3-reads-slot3-2026-09-23.json",
        },
    ],
    "direct_caller_captures": [
        {
            "slot": 2,
            "capture": "docs/research/runtime/ash-sec3-context-entries-slot2-2026-09-23.json",
            "context_classify": {"hits": 2, "r4": ["0x0"], "r5": ["0x0"], "r6": ["0x10e"]},
            "context_resolve": {"hits": 33, "r4": ["0x8C196D3C", "0x8C19978C"], "r5": ["0x0", "0xFFFFFFFF", "0x10E"]},
            "getter": {"hits": 34, "selectors": ["0x0", "0x1"], "return_callers": ["0x8C0B63BE", "0x8C0B647C"]},
            "tag_or_transition": True,
        },
        {
            "slot": 4,
            "capture": "docs/research/runtime/ash-sec3-context-tag-slot4-2026-09-23.json",
            "context_classify": {"hits": 11, "r4": ["0xD"], "r5": ["0x0"], "r6": ["0x1", "0x2", "0x4", "0x59", "0x5C"]},
            "context_resolve": {"hits": 23, "r4": ["0x8C196D3C", "0x8C19978C"], "r5": ["0x0", "0x1", "0x4", "0x5C", "0xFFFFFFFF"]},
            "getter": {"hits": 33, "selectors": ["0xD"], "return_callers": ["0x8C0B63BE", "0x8C0B647C"]},
            "tag_or_transition": True,
        },
        {
            "slot": 1,
            "capture": "docs/research/runtime/ash-sec3-context-entries-slot1-order-select-2026-09-23.json",
            "context_classify": {"hits": 0},
            "context_resolve": {"hits": 0},
            "getter": {"hits": 0},
            "control": "Order Select no alcanzó callers de contexto Sec3",
        },
        {
            "autoload": False,
            "capture": "docs/research/runtime/ash-sec3-context-boot-attract-2026-09-23.json",
            "context_classify": {"hits": 0},
            "context_resolve": {"hits": 0},
            "getter": {"hits": 0},
            "control": "boot/attract de 25 s desde reset no alcanzó callers de contexto Sec3",
        },
        {
            "slot": 4,
            "capture": "docs/research/runtime/ash-sec3-context-ko-slot4-2026-09-23.json",
            "context_classify": {"hits": 4},
            "context_resolve": {"hits": 16},
            "getter": {"hits": 19, "selectors": ["0xD"]},
            "ko_write": {
                "health_address": "0x8C27CEA0",
                "visible_health_address": "0x8C27CEA2",
                "health_bytes_after_write": "01000100",
            },
            "ko_action_events": 0,
            "control": "KO escrito y verificado; la acción ko-close-lk no alcanzó estos tres breakpoints",
        },
        {
            "slot": 2,
            "capture": "docs/research/runtime/ash-win-sec3-slot2-2026-09-23.json",
            "context_classify": {"hits": 0},
            "context_resolve": {"hits": 30, "r4": ["0x8C196D3C", "0x8C19978C"],
                                 "r5": ["0x0", "0xFFFFFFFF"]},
            "getter": {"hits": 30, "selectors": ["0x0", "0x1"]},
            "ko_write": {
                "health_before": 1,
                "health_after_write": 0,
                "visible_health_after_write": 0,
                "action_after_write": 0,
            },
            "decord_hits": 0,
            "control": "KO forzado y verificado durante 10 s; sólo repitió el caller de contexto y no alcanzó DECORD",
        },
    ],
    "classification": "partial-dynamic-edges; other-indices-unproven",
}

DIRECT_GETTER_EVIDENCE = {
    "address": "0x8C0BCA26",
    "descriptor_offset": "0x24",
    "descriptor_table": "0x8C35B1FC",
    "selector_table": "0x8C35B058",
    "row_stride": "0x98",
    "formula": "*(descriptor_table + remap[selector] * 0x98 + 0x24)",
    "reader_pc": "0x8C0BCA44",
    "descriptor_entry": "0x8C35B308",
    "field_address": "0x8C35B32C",
    "hits": 27,
    "capture": "docs/research/runtime/ash-descriptor-sec3-slot2-2026-09-23.json",
    "confidence": "direct-field-read-confirmed; subtable/action association remains open",
}

DIRECT_CALLER_RUNTIME_EVIDENCE = {
    "date": "2026-09-23",
    "file": "0004_0000.UNI",
    "capture": "docs/research/runtime/ash-sec3-context-entries-slot2-2026-09-23.json",
    "breakpoints": {
        "0x8C0B6388": "uni_descriptor_context_classify",
        "0x8C0B6440": "uni_descriptor_context_resolve",
        "0x8C0BCA26": "uni_descriptor_select_sec3_base",
    },
    "observations": [
        {
            "function": "0x8C0B6388",
            "hits": 2,
            "selector_r4": ["0x0"],
            "subindex_r5": ["0x0"],
            "sec1_word0_r6": ["0x10e"],
            "actions": ["start"],
            "interpretation": "Ghidra shows this caller passing the getter result as a Sec3 directory and indexing it with r5; this capture therefore confirms bounded Sec3[0] use in the tested state.",
        },
        {
            "function": "0x8C0B6440",
            "hits": 33,
            "r4_values": ["0x8C196D3C", "0x8C19978C"],
            "r5_values": ["0x0", "0xFFFFFFFF", "0x10E"],
            "r6_values": ["0x0"],
            "interpretation": "This is a second indirect getter caller, but its Ghidra dataflow derives the directory subindex from a per-object table; r5 is retained as a raw context argument and is not labeled as a Sec3 index.",
        },
        {
            "function": "0x8C0BCA26",
            "hits": 34,
            "return_callers": ["0x8C0B63BE", "0x8C0B647C"],
            "selectors": ["0x0", "0x1"],
            "interpretation": "The direct getter is reached through both indirect callers; no direct call to the historical 0x8C0BCF20 route is implied.",
        },
    ],
    "pending_indices": [1, 7, 8, 9, 10, 11, 12],
    "pending_status": "not reached by the tested slot-2 context paths; more transition-specific states are required",
}


def static_calls(disasm: Path) -> list[dict]:
    lines = disasm.read_text(encoding="utf-8", errors="replace").splitlines()
    rows = []
    for index, line in enumerate(lines):
        match = CALL_RE.match(line.strip())
        if not match:
            continue
        constant = None
        source = None
        for previous in range(index - 1, max(-1, index - 10), -1):
            mov = MOV_R5_RE.search(lines[previous])
            if mov:
                constant = int(mov.group(1))
                source = lines[previous].strip()
                break
            if ":" in lines[previous] and "bsr" in lines[previous]:
                break
        callsite = "0x" + match.group(1).upper()
        rows.append({"callsite": callsite,
                     "subtable_index": constant,
                     "evidence": source,
                     "operation": OPERATION_BY_CALLSITE.get(callsite),
                     "resolved_by": "preceding mov #N,r5 within 8 instructions" if constant is not None else None})
    return rows


def corpus_rows(root: Path) -> list[dict]:
    rows = []
    for path in sorted(root.rglob("*.UNI")):
        try:
            uni = UNIFile.parse(path.read_bytes())
        except (ValueError, struct.error):
            continue
        sec = uni.sections.get(3)
        if sec is None or len(sec.data) < 2:
            continue
        data = sec.data
        offsets = []
        for pos in range(0, len(data), 2):
            value = struct.unpack_from("<H", data, pos)[0]
            if value == 0xFFFF:
                break
            offsets.append(value)
        subtables = []
        for index, start in enumerate(offsets):
            end = offsets[index + 1] if index + 1 < len(offsets) else len(data)
            size = end - start if 0 <= start <= end <= len(data) else None
            subtables.append({"index": index, "offset": start, "size": size,
                              "stride6_records": size // 6 if size is not None else None,
                              "stride6_remainder": size % 6 if size is not None else None})
        rows.append({"file": path.relative_to(root).as_posix(), "subtables": subtables})
    return rows


def audit(disasm: Path, root: Path) -> dict:
    calls = static_calls(disasm)
    corpus = corpus_rows(root)
    used = sorted({row["subtable_index"] for row in calls if row["subtable_index"] is not None})
    sizes = {}
    for index in range(13):
        values = [sub["size"] for row in corpus for sub in row["subtables"] if sub["index"] == index]
        sizes[str(index)] = {str(k): v for k, v in sorted(Counter(values).items())}
    indirect_indices = sorted({row["index"] for row in GHIDRA_INDIRECT_EVIDENCE})
    return {"getter": "0x8C0BCF20",
            "getter_classification": "historical-runtime-parameter-route; not-general-sec3-proof",
            "direct_sec3_getter": DIRECT_GETTER_EVIDENCE,
            "direct_caller_runtime_evidence": DIRECT_CALLER_RUNTIME_EVIDENCE,
            "calls": calls, "resolved_indices": used,
            "ghidra_indirect_evidence": GHIDRA_INDIRECT_EVIDENCE,
            "dynamic_runtime_evidence": DYNAMIC_RUNTIME_EVIDENCE,
            "resolved_indices_with_ghidra": sorted(set(used) | set(indirect_indices)),
            "unresolved_calls": sum(row["subtable_index"] is None for row in calls),
            "direct_indices_without_call_0_to_12": [i for i in range(13) if i not in used],
            "indices_without_direct_or_ghidra_evidence_0_to_12": [i for i in range(13) if i not in used and i not in indirect_indices],
            "corpus_files": len(corpus), "subtable_size_distribution": sizes,
            "caveat": "El getter directo 0x8C0BCA26 lee descriptor+0x24 con stride 0x98; la asociación de cada subtabla con una acción sigue abierta. La proximidad de mov #N,r5 al bsr es evidencia estática local, no una prueba de alcanzabilidad runtime. Las aristas dinámicas [0] y [2–6] son positivas sólo para Ash y sus ventanas observadas; no generalizan a los demás índices. El nuevo probe confirma Sec3[0] por el caller 0x8C0B6388, pero los índices [1] y [7–12] aún no fueron alcanzados."}


def markdown(report: dict) -> str:
    out = ["# Consumidores históricos y evidencia dinámica de Sec3", "",
           "Cruce histórico de `0x8C0BCF20` con la tabla de offsets de Sec3. Ghidra lo clasifica actualmente como ruta de parámetros runtime; el getter directo es `0x8C0BCA26` y las aristas positivas se documentan por separado.",
           "El índice 12 se conserva aunque el corpus lo representa como el centinela `0xFFFF`.", "",
           "## Getter directo del descriptor", "",
           "`0x8C0BCA26` remapea el selector con `0x8C35B058`, usa filas de `0x98` bytes en `0x8C35B1FC` y carga `descriptor+0x24`. La captura de Ash confirmó la lectura en `0x8C0BCA44` sobre `0x8C35B32C`.", "",
           "## Llamadas directas", "",
           "| Call site | Índice pasado en `r5` | Operación observada | Evidencia local |", "|---|---:|---|---|"]
    for row in report["calls"]:
        out.append(f"| `{row['callsite']}` | {row['subtable_index'] if row['subtable_index'] is not None else 'no resuelto'} | "
                   f"{row['operation'] or 'no clasificada'} | `{row['evidence'] or '—'}` |")
    out += ["", f"Índices resueltos por llamadas directas: **{report['resolved_indices']}**.",
            f"Índices 0–12 sin llamada directa observada: **{report['direct_indices_without_call_0_to_12']}**.",
            "", "## Callers indirectos confirmados por Ghidra", "",
            "| Índice | Caller | Operación | Evidencia |", "|---:|---|---|---|"]
    for row in report["ghidra_indirect_evidence"]:
        out.append(f"| {row['index']} | `{row['caller']}` | {row['operation']} | {row['evidence']} |")
    out += [f"Índices con evidencia directa o Ghidra: **{report['resolved_indices_with_ghidra']}**.",
            f"Índices 0–12 sin evidencia directa ni Ghidra: **{report['indices_without_direct_or_ghidra_evidence_0_to_12']}**.",
            "", "## Evidencia dinámica", "",
            "En Ash, Sec3[2] en `0x8CD2FD72` produjo 14 lecturas en `0x8C0A5AD8`, dentro de `0x8C0A5A80`; Sec3[3] en `0x8CD2FD78` fue leída 36 veces por `0x8C0835A0`; Sec3[4] en `0x8CD2FDA8` fue leída 4 veces por `0x8C07D436`; Sec3[5]/[6] en `0x8CD2FE08`/`0x8CD2FE10` produjeron 20 lecturas cada una en `0x8C07FFA6`/`0x8C0CF09E`.",
            "La evidencia es positiva para Sec3[0] y [2–6] en Ash; no convierte el helper en getter general de Sec3. Los controles [1] y [7–11] produjeron cero hits con cobertura completa en los slots 2/3 observados.",
            "La captura de callers indirectos (`ash-sec3-context-entries-slot2-2026-09-23.json`) añadió una prueba más fuerte para Sec3[0]: `0x8C0B6388` llamó al getter y pasó `r5=0`, mientras Ghidra muestra que ese `r5` indexa el directorio Sec3. El segundo caller `0x8C0B6440` también llegó al getter, pero su subíndice se deriva de una tabla por objeto y sus argumentos se conservan sin renombrarlos.",
            "La sonda separada de entradas de consumidores (`ash-sec3-consumer-entries-slot2-2026-09-23.json`) alcanzó `0x8C0BD39E`, pero Ghidra confirma que esa función usa `0x8C0BCF20` y por sí sola no prueba consumo de Sec3.",
            "Dos capturas de callers indirectos ampliaron el control: slot 2 con transición y slot 4 con tag-out. En ambos, el clasificador `0x8C0B6388` sólo indexó Sec3[0] (`r5=0`); el tag produjo más eventos, pero no alcanzó Sec3[1] ni [7–12]. El slot 4 usó selector `0xD`, útil para separar selector de personaje de subíndice de payload.",
            "El control KO de slot 4 (`ash-sec3-context-ko-slot4-2026-09-23.json`) escribió y verificó `01 00 01 00` en `0x8C27CEA0`, pero la acción `ko-close-lk` produjo cero eventos nuevos en los tres breakpoints. Es un negativo acotado: no prueba ausencia global de UNI en victoria.",
            "La sonda de victoria forzada (`ash-win-sec3-slot2-2026-09-23.json`) confirmó `health=1 → 0`, `visibleHealth=0` y `actionID=0` después de la escritura; en 10 s hubo 30 pares resolver/getter Sec3 con selectores 0/1, cero `DECORD` y ningún subíndice distinto de `0/0xFFFFFFFF`. Esto confirma actividad de contexto alrededor del estado forzado, pero no una ruta de recurso o una entrada Sec3 de victoria.",
            "", "## Tamaños por índice", "",
            "| Índice | Distribución de tamaños (bytes) |", "|---:|---|"]
    for index, values in report["subtable_size_distribution"].items():
        out.append(f"| {index} | `{values}` |")
    out += ["", "## Lectura", "",
            "El getter común permite afirmar qué índices tienen callers directos en el ejecutable examinado. La ausencia de una llamada directa no demuestra que el índice sea inútil: puede llegar por tablas, saltos indirectos u otra imagen.",
            "El índice 4 tiene 96 bytes en los archivos compatibles y coincide con 16 registros de 6 bytes; los índices 0, 1, 3, 7–11 tienen payloads de tamaños distintos y requieren consumidores propios.",
            "", "## Límite", "", report["caveat"], ""]
    return "\n".join(out)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("disasm", type=Path)
    ap.add_argument("root", type=Path)
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args()
    result = audit(args.disasm, args.root)
    args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(markdown(result).rstrip() + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in result.items() if k not in ("calls", "subtable_size_distribution")}, indent=2))


if __name__ == "__main__":
    main()
