#!/usr/bin/env python3
"""Build the Ash combat frame-data matrix with explicit confidence fields.

Timing columns are static candidates derived from explicit attack boxes in
Sec10. A small set of controlled runtime measurements is applied below when
the historical probe identifies the actionID and the exact health delta.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path


PROJECTILE_CLASH_OBSERVATION = {
    "topic": "projectile_contact_and_neutralization",
    "action_id": 188,
    "action_name": "Ventose LP",
    "opponent_character_id": 31,
    "opponent_action_id": 191,
    "status": "confirmed_specific_pair_contact_and_neutralization",
    "observation": (
        "Two reciprocal contacts between projectile boxes of type 0x10 are "
        "accepted at fight frame 88. At frame 89 Ash's projectile changes "
        "action 0 to 1 and clears its active boxes; Iori's projectile leaves "
        "the object table. Both fighters retain 112 health for 180 frames. "
        "With aligned input timing, Ash alone reduces Iori to 103 health, "
        "and Iori alone reduces Ash to 100 health."
    ),
    "limitations": [
        "Iori actionID 191 has no confirmed move name.",
        "This does not establish universal projectile priority or durability rules.",
        "Exact source geometry matches in Sec10 do not establish instruction-level UNI read attribution.",
    ],
    "evidence": "projectile-clash-ash-iori-2026-10-10.json",
    "manual_c_equivalence": {
        "status": "confirmed_for_clash_and_aligned_controls",
        "frames_per_scenario": 180,
        "scope": "Player fields, live-object membership and 0x600 object bytes, accepted contact pairs and box bytes; damage effect entered in controls.",
        "reports": ["f4-projectile-clash-far-cycles-2026-10-10.json",
                    "f4-projectile-ash-far-cycles-2026-10-10.json",
                    "f4-projectile-iori-far-cycles-2026-10-10.json"],
        "limits": "CPU context, global RAM and device state are not claimed equivalent.",
    },
    "uni_geometry": {
        "section": 10, "animation_id": 137,
        "section_offset": 21600, "file_offset": 36160,
        "raw_bytes": "3f101c001e10", "runtime_box_type": 16,
        "runtime_box_slot": 1,
        "status": "exact_raw_geometry_match_without_read_attribution",
        "parser_limitation": "Effect animation 137 has frame-word high nibble 6; the current record signature accepts only 0/1.",
    },
    "artifacts": [
        "artifacts/versus/projectile-clash-contact-repeat-20261010",
        "artifacts/versus/projectile-control-ash-contact-20261010",
        "artifacts/versus/projectile-control-iori-contact-20261010",
    ],
}
PROJECTILE_STRONG_OBSERVATION = {
    "topic": "strong_projectile_two_contacts",
    "action_id": 189,
    "opponent_character_id": 31,
    "status": "confirmed_specific_scenario_manual_c_equivalence",
    "frames": 180,
    "action_start_frame": 72,
    "accepted_contact_frames": [119, 120],
    "health_sample_changes": [
        {"fight_frame": 121, "from": 112, "to": 103},
        {"fight_frame": 122, "from": 103, "to": 96},
    ],
    "scope": "Player fields, live-object membership and all 0x600 object bytes, accepted contact pairs and box bytes; C damage calculation entered twice.",
    "evidence": "f4-projectile-ash-strong-manual-c-2026-10-10.json",
    "limitations": ["Damage is specific to these initial conditions and Iori as receiver.",
                    "Does not prove universal priority, follow-up vulnerability or global CPU/device equivalence."],
}
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402

try:
    from audit_sec4_action_links import parse_sec4, parse_sec5
except ModuleNotFoundError:
    from scripts.audit_sec4_action_links import parse_sec4, parse_sec5

try:
    from uni_editor import ACTION_LABELS, CATEGORY_NAMES, COMMON_ACTION_LABELS
except ModuleNotFoundError:
    from src.uni_editor import ACTION_LABELS, CATEGORY_NAMES, COMMON_ACTION_LABELS


UNKNOWN = {"value": None, "status": "unknown", "evidence": None}


RUNTIME_EVIDENCE = {
    0: {"action_name": "Idle", "input": "neutral", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    1: {"action_name": "Walk forward", "input": "F", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    2: {"action_name": "Walk back", "input": "B", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    5: {"action_name": "Crouch", "input": "D", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    89: {"action_name": "Standing LP (far)", "input": "LP", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    90: {"action_name": "Crouching LP", "input": "D+LP", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §19.1"},
    92: {"action_name": "Standing LK (far)", "input": "LK", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    93: {"action_name": "Crouching LK", "input": "D+LK", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    95: {"action_name": "Standing HP (far)", "input": "HP", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    96: {"action_name": "Crouching HP", "input": "D+HP", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    98: {"action_name": "Standing HK (far)", "input": "HK", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    99: {"action_name": "Crouching HK (sweep)", "input": "D+HK", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    160: {"action_name": "Standing E (Blow-Off)", "input": "RB/BTN_TR", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.16"},
    186: {"action_name": "Floreal", "input": "B+LK", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    187: {"action_name": "Prairial", "input": "B+HK", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    188: {"action_name": "Ventose LP", "input": "charge B→F+LP", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.16"},
    190: {"action_name": "Nivose LK", "input": "charge D→U+LK (simultaneous)", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    191: {"action_name": "Nivose HK", "input": "charge D→U+HK (simultaneous)", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    193: {"action_name": "Thermidor", "input": "QCF×2+P", "confidence": "confirmed-runtime", "anchor": "plan_debugging_runtime.md §8.17"},
    88: {
        "action_name": "Standing close LP",
        "input": "LP (cerca)",
        "confidence": "candidate-recomp",
        "source": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
        "anchor": "triada headless del 19 de octubre de 2026",
        "observed": "Golpe controlado contra Kim a 44 frames de aproximacion: la accion 88 conecta y el rival pierde 3 de vida y 5 de stun; bloqueado pierde 3 de guardia.",
        "recomp_observations": {
            "hit_damage": 3, "hitstun": 5, "blockstun": 3,
            "status": "candidate-recomp",
            "evidence": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
            "limits": "Recomp, no original. El dano lleva una tirada de +-4 % pero es determinista (cinco semillas dan el mismo 3), asi que el valor es exacto para estas condiciones; el stun y el bloqueo coinciden con el original para la 5B cercana.",
        },
    },
    89: {
        "action_name": "Standing LP",
        "input": "LP (lejana)",
        "confidence": "candidate-recomp",
        "source": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
        "anchor": "triada headless del 19 de octubre de 2026",
        "observed": "Version lejana a 34 frames de aproximacion: 6 de vida y 8 de stun; bloqueada, 5 de guardia.",
        "recomp_observations": {
            "hit_damage": 6, "hitstun": 8, "blockstun": 5,
            "status": "candidate-recomp",
            "evidence": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
            "limits": "Recomp, no original. El dano es determinista para estas condiciones (el LGC avanza con la logica del juego).",
        },
    },
    92: {
        "action_name": "Standing LK",
        "input": "LK (lejana)",
        "confidence": "candidate-recomp",
        "source": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
        "anchor": "triada headless del 19 de octubre de 2026",
        "observed": "Version lejana a 34 frames: 8 de vida y 8 de stun; bloqueada, 5 de guardia.",
        "recomp_observations": {
            "hit_damage": 8, "hitstun": 8, "blockstun": 5,
            "status": "candidate-recomp",
            "evidence": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
            "limits": "Recomp, no original. El dano es determinista para estas condiciones (el LGC avanza con la logica del juego).",
        },
    },
    94: {
        "action_name": "Standing close HP",
        "input": "HP (cerca)",
        "confidence": "candidate-recomp",
        "source": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
        "anchor": "triada headless del 19 de octubre de 2026",
        "observed": "A 44 frames de aproximacion la accion 94 ya sale (el alcance del HP es mayor que el del LK): 11 de vida y 13 de stun; bloqueado, 9 de guardia.",
        "recomp_observations": {
            "hit_damage": 11, "hitstun": 13, "blockstun": 9,
            "status": "candidate-recomp",
            "evidence": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
            "limits": "Recomp, no original. El dano es determinista para estas condiciones (el LGC avanza con la logica del juego).",
        },
    },
    95: {
        "action_name": "Standing HP",
        "input": "HP (lejana)",
        "confidence": "candidate-recomp",
        "source": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
        "anchor": "triada headless del 19 de octubre de 2026",
        "observed": "A 34 frames la accion es 95: bloqueada pierde 10 de guardia (la version cercana 94 pierde 9).",
        "recomp_observations": {
            "blockstun": 10,
            "status": "candidate-recomp",
            "evidence": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
            "limits": "Solo el bloqueo medido: el golpe contra Kim salio con la accion 94 (el alcance del HP no cambia con la distancia).",
        },
    },
    97: {
        "action_name": "Standing close HK",
        "input": "HK (cerca)",
        "confidence": "candidate-recomp",
        "source": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
        "anchor": "triada headless del 19 de octubre de 2026",
        "observed": "A 44 frames de aproximacion la accion 97 conecta: 11 de vida y 13 de stun; bloqueado, 9 de guardia.",
        "recomp_observations": {
            "hit_damage": 11, "hitstun": 13, "blockstun": 9,
            "status": "candidate-recomp",
            "evidence": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
            "limits": "Recomp, no original. El dano es determinista para estas condiciones (el LGC avanza con la logica del juego).",
        },
    },
    98: {
        "action_name": "Standing HK",
        "input": "HK (lejana)",
        "confidence": "candidate-recomp",
        "source": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
        "anchor": "triada headless del 19 de octubre de 2026",
        "observed": "A 34 frames la accion es 98: bloqueada pierde 10 de guardia (la version cercana 97 pierde 9).",
        "recomp_observations": {
            "blockstun": 10,
            "status": "candidate-recomp",
            "evidence": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
            "limits": "Solo el bloqueo medido: el golpe contra Kim salio con la accion 97.",
        },
    },
    91: {
        "action_name": "Standing close LK",
        "input": "LK, close range",
        "confidence": "confirmed-runtime",
        "source": "docs/plans/plan_debugging_runtime.md",
        "anchor": "§10.7",
        "observed": "Standing close LK connected; defender health changed 112→106 and the controlled hit produced reaction actionID 304.",
        "capture": "docs/research/runtime/ash-close-lk-trial-2026-09-21.json",
        "capture_observation": "Single-Flycast capture: baseline health 112, actionID 91 became active, reaction actionID 304 appeared at the health transition, and health reached 106 without refill during the trial.",
        "reaction_action_id": 304,
        "hit_damage": {"value": 6, "status": "confirmed", "evidence": "Controlled hit: defender health 112→106."},
        "damage_reference": {"value": 7, "status": "external-reference", "evidence": "Wiki value supplied by the user; likely base damage before receiver scaling."},
        "receiver": "Oswald",
        "receiver_damage_samples": [
            {"receiver_char_id": "0x01", "receiver": "Oswald", "damage": 6, "status": "confirmed", "capture": "docs/research/runtime/ash-close-lk-oswald-2026-09-21.json"},
            {"receiver_char_id": "0x05", "receiver": "Benimaru Nikaido", "damage": 4, "status": "confirmed", "capture": "docs/research/runtime/ash-close-lk-slot3-2026-09-21.json"},
            {"receiver_char_id": "0x0D", "receiver": "Gato", "damage": 5, "status": "confirmed", "capture": "docs/research/runtime/ash-close-lk-slot4-2026-09-21.json"},
        ],
        "receiver_scaling_hypothesis": {"formula": "7 → 6", "status": "candidate", "evidence": "Observed against Oswald; static route 0x8C0A5378→0x8C0A784E applies runtime parameter tables."},
        "cancel_flags": {"value": ["action:184"], "status": "confirmed", "evidence": "§8.23 and §10.7: Standing close LK actionID 91 canceled into Messidor actionID 184."},
        "hitstun": {
            "value": 8,
            "status": "confirmed",
            "evidence": "Original: the defender's stun counter goes 112->104 on the controlled hit against Oswald and against Gato (ash-close-lk-oswald-2026-09-21.json, ash-close-lk-slot4-2026-09-21.json).",
        },
        "blockstun": {
            "value": None,
            "status": "unknown",
            "evidence": "Six original block trials (ash-close-lk-block-*, 2026-09-21/23) show the defender in action 39 (standing guard) with the health, the stun and the guard counter all unmoved: the block registers no counter change in the sampled fields, so no blockstun value can be read from them.",
        },
        "recomp_observations": {
            "hit_damage": 7,
            "hitstun": 8,
            "status": "candidate-recomp",
            "evidence": "docs/research/runtime/ash-frame-data-triads-2026-10-19.md",
            "limits": "The recomp gives 7 health and 8 stun against every receiver measured (Oswald, Kim, Benimaru, Gato). The original measured 6 (Oswald), 4 (Benimaru) and 5 (Gato) with the same 8 stun for Oswald and Gato, so the recomp reproduces two of the three hits (the damage differs by the random term of +-4 percent). The third, with a different stun of -5, was a different kind of hit and stays unexplained. The receiver's parameter record is the character's own Sec3 sequence 1 and carries no damage factor, so the 6/4/5 spread looks like three situational measurements rather than a per character factor.",
        },
    },
    184: {
        "action_name": "Messidor (overhead)",
        "input": "F+LP",
        "confidence": "confirmed-runtime",
        "source": "docs/plans/plan_debugging_runtime.md",
        "anchor": "§10.7",
        "observed": "Messidor connected after the close LK cancel; defender health changed 106→95 and reaction actionID became 308.",
        "reaction_action_id": 308,
        "hit_damage": {"value": 9, "status": "confirmed", "evidence": "Controlled hit: defender health 106→95."},
        "damage_reference": {"value": 10, "status": "external-reference", "evidence": "Wiki value supplied by the user; likely base damage before receiver scaling."},
        "receiver": "Oswald",
        "receiver_damage_samples": [
            {"receiver_char_id": "0x01", "receiver": "Oswald", "damage": 9, "status": "confirmed", "capture": "docs/plans/plan_debugging_runtime.md §10.7"},
            {"receiver_char_id": "0x0D", "receiver": "Gato", "observed_delta": 15, "status": "observed-delta-only", "capture": "docs/research/runtime/ash-messidor-slot4-2026-09-21.json", "reaction_action_id": 305, "notes": "One health transition 112→97; retain as raw receiver delta until hit/effect components are isolated."},
        ],
        "receiver_scaling_hypothesis": {"formula": "10 → 9 against Oswald; 10 → 15 observed against Gato", "status": "candidate", "evidence": "Oswald is confirmed; the Gato trial is a single raw health delta and is not promoted to canonical hit damage. Static route 0x8C0A5378→0x8C0A784E applies runtime parameter tables."},
    },
    195: {
        "action_name": "Sans-Culottes",
        "input": "A→B→C→D sequence",
        "confidence": "confirmed-runtime",
        "source": "docs/plans/plan_debugging_runtime.md",
        "anchor": "§12.12",
        "observed": "Sans-Culottes installed and held actionID 195 before the Germinal input.",
        "reaction_action_id": None,
    },
    208: {
        "action_name": "Germinal",
        "input": "QCF×2+E after Sans-Culottes",
        "confidence": "confirmed-runtime",
        "source": "docs/plans/plan_debugging_runtime.md",
        "anchor": "§12.12",
        "observed": "Germinal reached actionID 208, connected, then transitioned to actionID 209; defender entered actionIDs 37, 403 and 380.",
        "reaction_action_id": 37,
    },
    209: {
        "action_name": "Germinal follow-up",
        "input": "automatic post-impact phase",
        "confidence": "confirmed-runtime",
        "source": "docs/plans/plan_debugging_runtime.md",
        "anchor": "§12.12",
        "observed": "Germinal impact follow-up actionID 209 was reached after the confirmed hit and produced the sustained opponent debuff state 380.",
        "reaction_action_id": 380,
    },
}


def _apply_runtime_evidence(row: dict) -> None:
    evidence = RUNTIME_EVIDENCE.get(row["action_id"])
    if not evidence:
        return
    row["evidence"]["runtime"] = {
        "source": evidence.get("source", "docs/plans/plan_debugging_runtime.md"),
        "anchor": evidence.get("anchor"),
        "observed": evidence.get("observed", f"Runtime movelist identifies actionID {row['action_id']} as {evidence.get('action_name', 'an observed action')} via {evidence.get('input', 'recorded input')} ."),
        "reaction_action_id": evidence.get("reaction_action_id"),
        "control": "same controlled session; no health refill during the impact window",
    }
    if evidence.get("capture"):
        row["evidence"]["runtime"]["capture"] = evidence["capture"]
        row["evidence"]["runtime"]["capture_observation"] = evidence.get("capture_observation")
    if "action_name" in evidence:
        row["runtime_action"] = {
            "name": evidence["action_name"],
            "input": evidence.get("input"),
            "status": evidence.get("confidence", "runtime-observed"),
            "anchor": evidence.get("anchor"),
        }
    for field in ("hit_damage", "block_damage", "hitstun", "blockstun", "cancel_flags"):
        if field in evidence:
            row[field] = dict(evidence[field])
    for field in ("damage_reference", "receiver", "receiver_damage_samples", "receiver_scaling_hypothesis",
                  "recomp_observations"):
        if field in evidence:
            value = evidence[field]
            row[field] = value if isinstance(value, (str, list)) else dict(value)


def parse_sec19(data: bytes, count: int) -> list[list[int]]:
    if len(data) < 2:
        return [[] for _ in range(count)]
    base = int.from_bytes(data[:2], "little")
    out = []
    for action in range(count):
        p = base + 2 + action * 2
        if p + 2 > len(data):
            out.append([])
            continue
        target = base + int.from_bytes(data[p:p + 2], "little")
        values = []
        while target < len(data) and len(values) < 32 and data[target] != 0xFF:
            values.append(data[target])
            target += 1
        out.append(values)
    return out


def _action_name(action_id: int) -> str:
    return ACTION_LABELS.get(0, {}).get(action_id) or COMMON_ACTION_LABELS.get(action_id) or ""


def _timing(records: list) -> dict:
    """Return candidate timing from explicit attack boxes only."""
    startup = active = recovery = 0
    active_parts = []
    phase = "startup"
    current = 0
    explicit_active_records = 0
    for record in records:
        ticks = max(1, record.duration)
        has_attack = any(hb.box_type == "attack" or hb.slot == 4
                         for hb in record.hitboxes)
        if has_attack:
            explicit_active_records += 1
            if phase == "startup":
                startup = current
                current = 0
            elif phase == "gap":
                active_parts.append(f"[{current}]")
                current = 0
            phase = "active"
            current += ticks
        else:
            if phase == "active":
                active_parts.append(str(current))
                current = 0
                phase = "gap"
            current += ticks
    if phase == "active":
        active_parts.append(str(current))
    else:
        recovery = current
    active_values = [int(part.strip("[]")) for part in active_parts
                     if part.strip("[]").isdigit() and not part.startswith("[")]
    return {
        "startup": startup,
        "active": sum(active_values),
        "active_formula": "+".join(active_parts) if active_parts else "0",
        "recovery": recovery,
        "explicit_active_records": explicit_active_records,
        "status": "candidate-static-hitbox" if explicit_active_records else "unknown",
    }


def audit(path: Path) -> dict:
    uni = UNIFile.parse(path.read_bytes())
    required = {4, 5, 10, 19}
    if not required <= uni.sections.keys():
        return {"file": path.name, "status": "missing_section"}
    scripts = parse_sec4(uni.sections[4].data)
    dispatch = parse_sec5(uni.sections[5].data)
    categories = parse_sec19(uni.sections[19].data, len(dispatch))
    animations = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}
    sec4_count = int.from_bytes(uni.sections[4].data[:2], "little")
    sec4_base = 2 + sec4_count * 2
    sec4_offsets = [sec4_base + int.from_bytes(uni.sections[4].data[2 + i * 2:4 + i * 2], "little")
                    for i in range(sec4_count)]
    sec19_base = int.from_bytes(uni.sections[19].data[:2], "little")
    rows = []
    for item in dispatch:
        action_id = item["action_id"]
        action_name = _action_name(action_id)
        entry = item["sec4_entry"]
        words = scripts[entry] if entry < len(scripts) else []
        anim_ids = [words[i + 1] for i, word in enumerate(words[:-1])
                    if word == 0xA001]
        records = [record for anim_id in anim_ids
                   for record in (animations[anim_id].records
                                  if anim_id in animations else [])]
        timing = _timing(records)
        sec4_offset = sec4_offsets[entry] if entry < len(sec4_offsets) else None
        anim_offsets = [animations[anim_id].offset for anim_id in anim_ids
                        if anim_id in animations]
        record_offsets = [record.offset for record in records]
        row = {
            "action_id": action_id,
            "name": action_name or f"actionID {action_id} (unclassified)",
            "name_status": "labelled" if action_name else "unclassified-id",
            "sec4_entry": entry,
            "sec4_entry_valid": entry < len(scripts),
            "type": item["type"], "slot": item["slot"],
            "categories": categories[action_id] if action_id < len(categories) else [],
            "category_names": [CATEGORY_NAMES.get(v, f"cat {v}")
                               for v in (categories[action_id] if action_id < len(categories) else [])],
            "anim_ids": anim_ids,
            "timing": timing,
            "hit_damage": dict(UNKNOWN),
            "block_damage": dict(UNKNOWN),
            "hitstun": dict(UNKNOWN),
            "blockstun": dict(UNKNOWN),
            "cancel_flags": dict(UNKNOWN),
            "evidence": {
                "static": {
                    "dispatch": {"section": 5, "offset": 0x16 + action_id * 4,
                                  "type": "u16 sec4_entry + u8 type + u8 slot"},
                    "sec4": {"section": 4, "offset": sec4_offset,
                             "type": "u16 opcode/operand stream"},
                    "sec10": {"section": 10, "offsets": anim_offsets,
                              "record_offsets": record_offsets,
                              "type": "frame records; explicit attack boxes"},
                    "sec19": {"section": 19, "offset": sec19_base + 2 + action_id * 2,
                              "type": "u16 category offset + byte categories"},
                },
                "runtime": None,
            },
        }
        _apply_runtime_evidence(row)
        rows.append(row)
    return {
        "file": path.name, "status": "analyzed",
        "scope": "Ash combat frame-data matrix",
        "confidence_policy": {
            "candidate-static-hitbox": "timing from explicit Sec10 attack boxes; not runtime-confirmed",
            "unknown": "no confirmed value",
            "confirmed": "reserved for consumer or controlled runtime evidence",
            "candidate-recomp": "counter observed in a controlled recomp triad; the original is not proven equivalent (EQ-01) and the recomp damage is not stable between builds",
        },
        "rows": rows,
        "runtime_observations": [PROJECTILE_CLASH_OBSERVATION, PROJECTILE_STRONG_OBSERVATION],
        "summary": {
            "actions": len(rows),
            "timing_candidates": sum(r["timing"]["status"] == "candidate-static-hitbox" for r in rows),
            "timing_unknown": sum(r["timing"]["status"] == "unknown" for r in rows),
            "damage_confirmed": sum(r["hit_damage"]["status"] == "confirmed" or r["block_damage"]["status"] == "confirmed" for r in rows),
            "stun_confirmed": sum(r["hitstun"]["status"] == "confirmed" or r["blockstun"]["status"] == "confirmed" for r in rows),
            "cancel_confirmed": sum(r["cancel_flags"]["status"] == "confirmed" for r in rows),
            "recomp_triads": sum("recomp_observations" in r for r in rows),
        },
    }


def report(result: dict) -> str:
    s = result.get("summary", {})
    lines = ["# Matriz de frame data de combate de Ash", "",
             "Esta tabla prioriza datos de combate. Los tiempos derivados de",
             "cajas explícitas en Sec10 son candidatos estáticos; no se llaman",
             "confirmados hasta compararlos con runtime. Los campos sin captura",
             "controlada permanecen `unknown`.", "",
             f"Acciones: **{s.get('actions', 0)}**; tiempos candidatos: **{s.get('timing_candidates', 0)}**; "
             f"tiempos desconocidos: **{s.get('timing_unknown', 0)}**.", "",
             "Interacción runtime confirmada para Ash actionID 188 (Ventose LP) "
             "e Iori actionID 191: contactos recíprocos de cajas tipo 0x10 en +88; "
             "en +89 Ash desactiva las cajas de su proyectil e Iori retira el suyo. "
             "La vida permanece 112/112; ambos controles individuales sí dañan. "
             "Las reglas universales de prioridad/resistencia quedan pendientes. "
             "Ver [evidencia del contacto](projectile-clash-ash-iori-2026-10-10.md).", "",
             "La acción 189 pasa un control C-vs-SH-4 de 180 frames: dos contactos "
             "en +119/+120 y vida de Iori 112→103→96 en +121/+122. "
             "Ver [proyectil fuerte](f4-ash-strong-projectile-2026-10-10.md).", "",
             "**Triadas medidas en el recomp (19-oct-2026).** Las acciones 88 y 91 "
             "tienen contadores observados en golpes controlados del recomp "
             "(whiff/hit/bloqueo). El **stun** y el **blockstun** son estables. El "
             "**daño lleva un término aleatorio de ±4 %** y además el recomp no "
             "reproduce la dependencia del receptor: da 7 contra cualquiera para la "
             "91 donde el original medía 6/4/5 (Oswald/Benimaru/Gato). Hasta "
             "cerrar ese hueco de datos, el daño del recomp no sube a `confirmed`. "
             "Ver [triadas de frame data](ash-frame-data-triads-2026-10-19.md).", "",
             "| actionID | Movimiento | Sec4 | animID | Startup | Active | Recovery | Daño hit | Daño block | Hitstun | Blockstun | Cancel |",
             "|---:|---|---:|---|---:|---|---:|---|---|---|---|---|"]
    for row in result.get("rows", []):
        t = row["timing"]
        timing = (f"{t['startup']}?" if t["status"] != "unknown" else "?")
        active = (f"{t['active_formula']}?" if t["status"] != "unknown" else "?")
        recovery = (f"{t['recovery']}?" if t["status"] != "unknown" else "?")
        def cell(field):
            value = row[field]
            if value["status"] == "unknown":
                return "unknown"
            return f"{value['value']} ({value['status']})"
        display_name = (row.get("runtime_action") or {}).get("name") or row["name"] or "—"
        lines.append(f"| {row['action_id']} | {display_name} | {row['sec4_entry']} | "
                     f"`{row['anim_ids']}` | {timing} | {active} | {recovery} | "
                     f"{cell('hit_damage')} | {cell('block_damage')} | {cell('hitstun')} | "
                     f"{cell('blockstun')} | {cell('cancel_flags')} |")
    lines += ["", "Sufijo `?` = candidato estático derivado de Sec10; no es una medición",
              "de startup/active/recovery en el motor. La matriz no infiere daño,",
              "stun o cancelabilidad por tamaño, xflags o correlación estadística.", ""]
    return "\n".join(lines)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--focus", default="0004_0000.UNI")
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args()
    selected = next((audit(path) for path in sorted(args.source.glob("*.UNI"))
                     if path.name == args.focus), None)
    args.json.write_text(json.dumps(selected or {"status": "missing_focus"},
                                    indent=2, ensure_ascii=False) + "\n",
                         encoding="utf-8")
    args.report.write_text(report(selected or {}), encoding="utf-8")
    print(f"focus={args.focus}; status={selected.get('status') if selected else 'missing_focus'}")


if __name__ == "__main__":
    main()
