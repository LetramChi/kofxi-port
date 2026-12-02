#!/usr/bin/env python3
"""Targeted inventory update for the R03 observed-dispatch opt-in acceptance.

Edits `function_manifest.json` in place (block-scoped string replacements, to
keep the file's custom formatting) and appends the six addresses to
`function_runtime_evidence.json`. Fails closed on any unexpected shape.
"""
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MAN = ROOT / "docs/decomp/kofxi/function_manifest.json"
EVID = ROOT / "docs/decomp/kofxi/function_runtime_evidence.json"
REPORT = "docs/research/runtime/r03-uni-observed-optin-2026-10-28.json"
REPORT_SHA = hashlib.sha256((ROOT / REPORT).read_bytes()).hexdigest()

SCOPE = ("Explicit opt-in only; 3651-frame Duck/Gato replay, {n} entries/returns, "
         "entries==returns; events, per-frame state, WAV and flash byte-identical to "
         "control and reference. Not independent CPU/PVR proof or all UNI paths.")

# address, canonical name, entries, notes
ITEMS = [
    ("0x8c08394c", "uni_extra_noop", 4146,
     "Extras/0 noop: conserva el spill de pila guest original. Contrato de "
     "registros/pila/ciclos transcrito del código emitido; aceptación opt-in en "
     "replay Duck/Gato de 3651 frames con eventos/WAV/flash idénticos a control. "
     "Ver r03-uni-observed-optin-2026-10-28.json"),
    ("0x8c084e7c", "uni_sec10_record_nop", 4111,
     "Primary/0,13 (extras'/12) noop: sin accesos a memoria guest en ningún modo. "
     "Contrato de registros/pila/ciclos y aceptación opt-in en replay Duck/Gato de "
     "3651 frames con eventos/WAV/flash idénticos a control. Ver "
     "r03-uni-observed-optin-2026-10-28.json"),
    ("0x8c084e96", "uni_sec10_record_type0_w0", 5286,
     "Primary/1,14 (extras'/13) type0 con defaults vacíos; orden de escritura no "
     "es orden de campo. Contrato de registros/pila/ciclos y aceptación opt-in en "
     "replay Duck/Gato de 3651 frames con eventos/WAV/flash idénticos a control. "
     "Ver r03-uni-observed-optin-2026-10-28.json"),
    ("0x8c084f4a", "uni_sec10_record_type2_w0", 52,
     "Primary/3,16 (extras'/15) type2 w0. Contrato de registros/pila/ciclos y "
     "aceptación opt-in en replay Duck/Gato de 3651 frames con eventos/WAV/flash "
     "idénticos a control. Ver r03-uni-observed-optin-2026-10-28.json"),
    ("0x8c08506c", "uni_sec10_record_type2_w2", 75,
     "Primary/6,19 type2 w2; usa lecturas _fast sin etiqueta. Contrato de "
     "registros/pila/ciclos y aceptación opt-in en replay Duck/Gato de 3651 frames "
     "con eventos/WAV/flash idénticos a control. Ver "
     "r03-uni-observed-optin-2026-10-28.json"),
    ("0x8c085234", "uni_sec10_record_type2_w4", 357,
     "Primary/9,22 type2 w4; usa lecturas _fast sin etiqueta. Contrato de "
     "registros/pila/ciclos y aceptación opt-in en replay Duck/Gato de 3651 frames "
     "con eventos/WAV/flash idénticos a control. Ver "
     "r03-uni-observed-optin-2026-10-28.json"),
]


def update_manifest() -> None:
    text = MAN.read_text(encoding="utf-8")
    for addr, name, entries, notes in ITEMS:
        head = f'    "{addr}": {{'
        assert text.count(head) == 1, f"{addr}: entry head not unique"
        start = text.index(head)
        end = text.index("\n    },", start) + len("\n    },")
        block = text[start:end]

        old_states = '        "integrated_runtime": null,\n        "accepted_scenario": null'
        assert block.count(old_states) == 1, f"{addr}: states shape"
        block = block.replace(
            old_states,
            '        "integrated_runtime": true,\n        "accepted_scenario": true')
        block = block.replace('        "compared": null,', '        "compared": true,')

        prov_old = '        }\n      },\n      "states": {'
        assert block.count(prov_old) == 1, f"{addr}: provenance shape"
        scope = SCOPE.format(n=entries)
        prov_new = (
            '        },\n        "runtime_acceptance": {\n'
            f'          "report": "{REPORT}",\n'
            f'          "sha256": "{REPORT_SHA}",\n'
            f'          "scope": "{scope}"\n'
            '        }\n      },\n      "states": {')
        block = block.replace(prov_old, prov_new)

        status = f"verified (opt-in aceptado en replay Duck/Gato, {entries} entradas)"
        status_re = re.compile(
            r'      "reported_status": (?:null|"(?:[^"\\]|\\.)*")(,?)')
        m = status_re.search(block)
        assert m, f"{addr}: no reported_status line"
        block = block[:m.start()] + '      "reported_status": ' + json.dumps(
            status, ensure_ascii=False) + m.group(1) + block[m.end():]

        notes_re = re.compile(
            r'      "reported_notes": (null|"(?:[^"\\]|\\.)*")(,?)')
        m = notes_re.search(block)
        assert m, f"{addr}: no reported_notes line"
        existing = None if m.group(1) == "null" else json.loads(m.group(1))
        combined = notes if existing is None else f"{existing} {notes}"
        block = block[:m.start()] + '      "reported_notes": ' + json.dumps(
            combined, ensure_ascii=False) + m.group(2) + block[m.end():]
        assert f'"{status}"' in block, f"{addr}: status not written"
        assert notes in block, f"{addr}: notes not written"
        text = text[:start] + block + text[end:]
    MAN.write_text(text, encoding="utf-8", newline="")
    json.loads(text)  # fail closed if the result is not valid JSON


def update_evidence() -> None:
    raw = EVID.read_bytes()
    tail = b"\r\n  }\r\n}\r\n"
    assert raw.endswith(tail), "evidence file tail changed"
    data = json.loads(raw.decode("utf-8"))["functions"]
    new = b""
    for addr, _name, entries, _notes in ITEMS:
        assert addr not in data, f"{addr}: already in runtime evidence"
        scope = SCOPE.format(n=entries)
        entry = (
            f',\n    "{addr}": {{\n'
            f'      "report": "{REPORT}",\n'
            f'      "sha256": "{REPORT_SHA}",\n'
            f'      "scope": "{scope}"\n'
            "    }")
        new += entry.encode("utf-8")
    EVID.write_bytes(raw[:-len(tail)] + new + tail)
    parsed = json.loads(EVID.read_text(encoding="utf-8"))["functions"]
    for addr, *_ in ITEMS:
        assert addr in parsed and parsed[addr]["sha256"] == REPORT_SHA


def main() -> int:
    print("report sha", REPORT_SHA)
    update_manifest()
    update_evidence()
    print("inventory updated")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
