#!/usr/bin/env python3
"""Cross native read events with exact UNI bytes and the existing mapped sidecar."""
from __future__ import annotations
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile


def analyze(run: Path, mapped: Path):
    meta = json.loads((run / "metadata.json").read_text())
    raw = Path(meta["uni"]).read_bytes()
    if hashlib.sha256(raw).hexdigest() != meta["uni_sha256"]:
        raise ValueError("UNI changed since capture")
    uni = UNIFile.parse(raw)
    sidecar = json.loads(mapped.read_text())
    if sidecar["source_sha256"] != meta["uni_sha256"]:
        raise ValueError("sidecar does not match captured UNI")
    actions = {a["action_id"]: a for a in sidecar["maps"]["action_dispatch"]["actions"]}
    scripts = {a["entry"]: a for a in sidecar["maps"]["sec4"]["entries"]}
    animations = sidecar["maps"]["sec10"]["animations"]
    descriptors = sidecar["maps"]["sec11"]["descriptors"]
    record_spans = []
    sec2_spans = sidecar.get("maps", {}).get("sec2", {}).get("spans", [])
    sec3_sequences = sidecar.get("maps", {}).get("sec3", {}).get("sequences", [])
    for anim in animations:
        for idx, record in enumerate(anim["records"]):
            end = (anim["records"][idx+1]["offset"] if idx+1 < len(anim["records"])
                   else anim["offset"]+anim["size"])
            record_spans.append((record["offset"], end, anim["anim_id"], record["index"]))
    counts, samples, mappings, contexts, exact_pcs = Counter(), Counter(), set(), Counter(), Counter()
    action_reads, examples, object_links = Counter(), {}, Counter()
    mismatches = []
    for line in (run / "events.ndjson").open():
        e = json.loads(line)
        counts[e["kind"]] += 1
        if e["kind"] == "mapping":
            mappings.add((e["section"],e["ram_offset"],e["length"]))
        elif e["kind"] == "sample":
            for p in e["players"]:
                samples[(p["object"],p["char_selector"],p["actionID"])]+=1
        elif e["kind"] == "read":
            sid, off, size = e["section"],e["section_offset"],e["size"]
            expected = int.from_bytes(uni.sections[sid].data[off:off+size],"little")
            if expected != e["value"]:
                mismatches.append({"seq":e["seq"],"section":sid,"offset":off})
            contexts[(sid,e["pc_context"],e["pr"])]+=1
            if e.get("read_pc"): exact_pcs[(sid,e["read_pc"])]+=1
            # Co-occurrence is preserved, not presented as proof of which object caused a read.
            for p in e["players"]:
                if p["char_selector"] != sidecar["character"]["roster_index"]: continue
                action = actions.get(p["actionID"])
                if action is None: continue
                target = None
                if sid == 4:
                    script = scripts.get(action["sec4_entry"])
                    if script and script["offset"] <= off < script["offset"]+script["size"]:
                        target = f"Sec4 entry {script['entry']}"
                elif sid == 2:
                    for span in sec2_spans:
                        if span["offset"] <= off < span["offset"]+span["size"]:
                            target = f"Sec2 block {span['index']}"
                            break
                elif sid == 3:
                    for seq in sec3_sequences:
                        if seq["offset"] <= off < seq["offset"]+seq["size"]:
                            target = f"Sec3 sequence {seq['index']}"
                            break
                elif sid == 10:
                    for lo, hi, anim, index in record_spans:
                        if lo <= off < hi and anim in action["anim_ids"]:
                            target = f"Sec10 anim {anim} record {index}"
                            break
                elif sid == 11:
                    descriptor_ids = {d for link in action.get("animation_links",[]) for d in link.get("descriptor_ids",[])}
                    absolute = uni.sections[11].offset+off
                    for descriptor in descriptors:
                        if descriptor["index"] in descriptor_ids and descriptor["file_offset"] <= absolute < descriptor["file_offset"]+descriptor["size"]:
                            target=f"Sec11 descriptor {descriptor['index']}"
                            break
                if target:
                    key = (p["object"],p["actionID"],target)
                    action_reads[key]+=1
                    examples.setdefault(key,dict(e,file_offset=uni.sections[sid].offset+off))
                    if sid==10 and 0x8C082D78 <= e.get("read_pc",0) <= 0x8C08349A and e.get("r4")==p["object"]+0x268 and e.get("r7")==p["object"]:
                        object_links[key]+=1
                    elif sid==4 and e.get("read_pc")==0x8C097E7C and e.get("r5")==p["object"]+0x268:
                        object_links[key]+=1
    return {"run":str(run),"source":Path(meta["uni"]).name,"source_sha256":meta["uni_sha256"],
        "trace_sha256":hashlib.sha256((run/"events.ndjson").read_bytes()).hexdigest(),
        "capture_returncode":meta.get("returncode"),"window":[meta["first"],meta["last"]],
        "counts":dict(counts),"byte_mismatches":mismatches,
        "mappings":[{"section":s,"guest_base":hex(0x8C000000+b),"length":n} for s,b,n in sorted(mappings)],
        "samples":[{"object":hex(o),"char_selector":c,"actionID":a,"frames":n} for (o,c,a),n in samples.most_common()],
        "contexts":[{"section":s,"pc_context":hex(pc),"pr":hex(pr),"reads":n} for (s,pc,pr),n in contexts.most_common(50)],
        "exact_read_pcs":[{"section":s,"read_pc":hex(pc),"reads":n} for (s,pc),n in exact_pcs.most_common()],
        "action_correlations":[{"object":hex(o),"actionID":a,"target":t,"reads":n,
            "object_argument_linked_reads":object_links[o,a,t],"first_event":examples[o,a,t]}
                               for (o,a,t),n in action_reads.most_common()],
        "observed_action_exports":[{"action":actions[a],"script":scripts.get(actions[a]["sec4_entry"]),
            "section_file_offsets":{sid:uni.sections[sid].offset for sid in (4,5,10,11,19)},
            "note":"Static structure plus runtime co-occurrence; causal caller identity must be established separately."}
            for a in sorted({key[1] for key in action_reads})],
        "limitations":["pc_context is context; read_pc is exact only when nonzero (tagged translated consumers).",
                        "An active object/action co-occurring with a section read does not prove caller identity.",
                        "Scheduler samples on frame change are not guaranteed to coincide with VBlank."]}


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("run",type=Path)
    ap.add_argument("--mapped",type=Path,default=ROOT/"docs/research/uni-mapped/0004_0000.UNI.mapped.json")
    args=ap.parse_args()
    result=analyze(args.run,args.mapped)
    path=args.run/"analysis.json"
    path.write_text(json.dumps(result,indent=2)+"\n")
    print(json.dumps({k:result[k] for k in ("counts","mappings","samples")},indent=2))
    print(f"Byte mismatches: {len(result['byte_mismatches'])}; correlations: {len(result['action_correlations'])}; {path}")


if __name__=="__main__": main()
