#!/usr/bin/env python3
"""
KOF XI UNI Data Editor — Web-based editor for PAL+UNI character data.

Expands the Sprite Viewer with the ability to inspect and edit gameplay
data stored in UNI file sections (speeds, damage, hitbox parameters, etc.).

Usage:
    python uni_editor.py [fs_extracted_dir] [host] [port]

Runs a local HTTP server for the editor.
"""

import os
import sys
import json
import glob
import io
import base64
import copy
import struct
import socket
from http.server import HTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs
import webbrowser

from pal_uni_parser import (
    PALFile, UNIFile, Palette, TileDescriptor,
    load_character, render_sprite, get_tile_refs,
    decode_tile_8x8, parse_section_records, parse_frame_table,
    CharacterData, UNISection, FrameEntry, HitboxRect,
    parse_animation_sequences, parse_animation_config,
    AnimSequence, AnimConfig,
    parse_animation_table, parse_compact_sprite_entries, Animation, AnimFrameRecord,
)

# ---------------------------------------------------------------------------
# Character name table (KOF XI roster order by char_index)
# ---------------------------------------------------------------------------
CHAR_NAMES = {
    0x00: "Ash Crimson",
    0x01: "Oswald",
    0x02: "Shen Woo",
    0x03: "Elisabeth Blanctorche",
    0x04: "Duo Lon",
    0x05: "Benimaru Nikaido",
    0x06: "Terry Bogard",
    0x07: "Kim Kaphwan",
    0x08: "Duck King",
    0x09: "Ryo Sakazaki",
    0x0A: "Yuri Sakazaki",
    0x0B: "King",
    0x0C: "B. Jenet",
    0x0D: "Gato",
    0x0E: "Tizoc / The Griffon",
    0x0F: "Ralf Jones",
    0x10: "Clark Still",
    0x11: "Whip",
    0x12: "Athena Asamiya",
    0x13: "Kensou",
    0x14: "Momoko",
    0x15: "Vanessa",
    0x16: "Blue Mary",
    0x17: "Ramon",
    0x18: "Malin",
    0x19: "Kasumi Todoh",
    0x1A: "Eiji Kisaragi",
    0x1B: "K'",
    0x1C: "Kula Diamond",
    0x1D: "Maxima",
    0x1E: "Kyo Kusanagi",
    0x1F: "Iori Yagami",
    0x20: "Shingo Yabuki",
    0x21: "Gai Tendo",
    0x22: "Hayate",
    0x23: "Adel Bernstein",
    0x24: "Silber",
    0x25: "Jyazu",
    0x26: "Shion",
    0x27: "Magaki",
    # The training/runtime roster also exposes these selectable variants.
    # 0x28 is intentionally unused/reserved in the local roster table.
    0x29: "Mai Shiranui",
    0x2A: "Robert Garcia",
    0x2B: "Mr. Big",
    0x2C: "Geese Howard",
    0x2D: "Hotaru Futaba",
    0x2E: "Tung Fu Rue",
    0x2F: "Kyo (EX)",
}

# Section names and descriptions
SECTION_INFO = {
    1:  ("Frame Attributes", "Tabla de atributos de frame — lookups indexados"),
    2:  ("Hitbox Parameters", "Bloque de parámetros de hitbox/colisión — 256 bytes"),
    3:  ("Animation Sequences", "Descriptores de secuencias de animación"),
    4:  ("Move Definitions", "Definiciones de movimientos/comandos del personaje"),
    5:  ("State Machine", "Sub-header + configuración de estados"),
    6:  ("Extended Move Data", "Datos adicionales de movimientos (scaling, knockback)"),
    7:  ("Control Config", "Configuración corta de control"),
    8:  ("Move Parameters", "Parámetros de movimientos (daño, knockback, stun)"),
    9:  ("Control Config 2", "Configuración corta adicional"),
    10: ("Animation Frames", "Tabla de animaciones y registros de frame"),
    11: ("Tile Descriptors", "Metadatos de tiles de sprites"),
    12: ("Sprite Config", "Header de configuración de sprites (paleta/formato)"),
    13: ("SOSB Container 1", "Contenedor SOSB #1 de sprites"),
    14: ("Sprite Coords 1", "Tabla de coordenadas/transformaciones de sprites"),
    15: ("SOSB Container 2", "Contenedor SOSB #2 de sprites"),
    16: ("Sprite Coords 2", "Tabla de coordenadas/transformaciones #2"),
    17: ("Animation Timing", "Datos de timing de animación"),
    18: ("Extended Frames", "Datos extendidos de movimientos/frames"),
    19: ("Animation Config", "Configuraciones adicionales de animación"),
    20: ("Extra Config", "Bloque de configuración pequeño"),
    22: ("Pixel Data (4bpp)", "Datos crudos de píxeles de sprites — 60-70% del archivo"),
}

# Sections that use count+offset record format
RECORD_SECTIONS = {1, 3, 4, 5, 6, 7, 8, 9}


# ---------------------------------------------------------------------------
# Animation grouping helpers
# ---------------------------------------------------------------------------

# Known state_type → human label mapping (PS2 actionCategory correlation)
STATE_TYPE_LABELS = {
    0: "Idle", 1: "Walk Back", 2: "Walk Fwd", 3: "Jumping",
    4: "Crouch/Jump Startup", 5: "Landing", 13: "Super Attack",
    32: "Atk Startup", 33: "Atk Active", 35: "Atk Recovery",
    53: "Special A/C", 57: "Cinematic", 73: "Special B",
    75: "Special D", 120: "Tag Super", 122: "EX/Super",
    128: "State-128 (unmapped)", 255: "Multi-phase",
}

STATE_TYPE_GROUPS = {
    "movement": {0, 1, 2, 3, 4, 5},
    "attack":   {8, 32, 33, 35},
    "special":  {53, 73, 75},
    "super":    {13, 57, 120, 122, 255},
}


def _anim_label(state_types: list) -> str:
    """Infer a human-readable label for an animation from its state types."""
    if not state_types:
        return "State (unknown)"
    labels = [STATE_TYPE_LABELS.get(st, "State %d" % st) for st in state_types]
    if len(labels) == 1:
        return labels[0]
    return " / ".join(labels[:3]) + ("…" if len(labels) > 3 else "")


def _anim_group(state_types: list) -> str:
    """Return the dominant group (movement/attack/special/super) for color coding."""
    for group, members in STATE_TYPE_GROUPS.items():
        if members.intersection(state_types):
            return group
    return "other"


def group_frames_into_animations(frames):
    """Group FrameEntry list into animation sequences delimited by end-frame flag."""
    animations = []
    current = []
    for fr in frames:
        current.append(fr)
        if fr.is_end_frame:
            animations.append(current)
            current = []
    if current:  # trailing unclosed group
        animations.append(current)
    return animations


def _build_frame_dict(fr, td_sprites, header_hex):
    """Build the standard frame dict for API responses."""
    return {
        "index": fr.index,
        "offset": fr.offset,
        "size": fr.size,
        "type": fr.frame_type,
        "flags": fr.flags,
        "grid_w": fr.grid_w,
        "grid_h": fr.grid_h,
        "td_indices": fr.td_indices,
        "sprites": td_sprites,
        "header_hex": header_hex,
        "hitbox_flags": fr.hitbox_flags,
        "hitboxes": [hb.to_dict() for hb in fr.hitboxes],
        "duration": fr.duration,
        "state_type": fr.state_type,
        "sprite_idx": fr.sprite_idx,
        "sprite_bank": fr.sprite_bank,
        "tile_ref": fr.tile_ref,
        "num_sub_entries": fr.num_sub_entries,
        "flags_desc": fr.flags_desc,
        "is_end_frame": fr.is_end_frame,
    }


# ---------------------------------------------------------------------------
# Globals
# ---------------------------------------------------------------------------
FS_DIR = "fs_extracted"
DEFAULT_PORT = 8272
char_cache = {}
MAPPED_DIR = os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
    "docs", "research", "uni-mapped",
)
mapped_cache = {}
mapped_index_cache = None
# Modified UNI data: {char_hex: bytearray}
modified_data = {}


def load_mapped_sidecar(char_hex):
    """Load the compactly-addressed UNI research sidecar for a roster index."""
    global mapped_index_cache
    try:
        roster_index = int(char_hex, 16)
    except (TypeError, ValueError):
        return None
    if roster_index in mapped_cache:
        return mapped_cache[roster_index]
    if not os.path.isdir(MAPPED_DIR):
        return None
    if mapped_index_cache is None:
        index_path = os.path.join(MAPPED_DIR, "corpus-index.json")
        try:
            with open(index_path, "r", encoding="utf-8") as f:
                mapped_index_cache = json.load(f)
        except (OSError, ValueError):
            mapped_index_cache = {"files": []}
    item = next((x for x in mapped_index_cache.get("files", [])
                 if x.get("character", {}).get("roster_index") == roster_index), None)
    if not item:
        mapped_cache[roster_index] = None
        return None
    path = os.path.join(MAPPED_DIR, item.get("sidecar", ""))
    try:
        with open(path, "r", encoding="utf-8") as f:
            data = json.load(f)
    except (OSError, ValueError):
        data = None
    mapped_cache[roster_index] = data
    return data


def mapped_summary(mapped):
    """Return editor-sized metadata without embedding the multi-megabyte sidecar."""
    if not mapped:
        return {"available": False}
    sections = mapped.get("sections", [])
    evidence = mapped.get("ghidra_evidence", {})
    route = evidence.get("combat_damage_route", {})
    sec18 = evidence.get("sec18_runtime_consumer", {})
    native = mapped.get("runtime_evidence", {}).get("native_uni_reads", {})
    contact = mapped.get("runtime_evidence", {}).get("combat_contact", [])
    return {
        "available": True,
        "format": mapped.get("format"),
        "source": mapped.get("source"),
        "source_sha256": mapped.get("source_sha256"),
        "character": mapped.get("character"),
        "coverage": mapped.get("coverage"),
        "sections": [
            {"id": s.get("id"), "file_offset": s.get("file_offset"),
             "size": s.get("size"), "mapping_status": s.get("mapping_status")}
            for s in sections
        ],
        "combat_damage_route": {
            "status": route.get("status"),
            "confidence": route.get("confidence"),
            "formula": route.get("formula"),
            "receiver_descriptor_source": route.get("receiver_descriptor_source"),
            "receiver_damage_observations": route.get("receiver_descriptor_source", {}).get("receiver_damage_observations"),
        },
        "sec18_runtime": {
            "status": sec18.get("status"),
            "consumer": sec18.get("consumer"),
            "getter": sec18.get("table_getter"),
            "stride": sec18.get("record", {}).get("stride"),
            "confidence": sec18.get("confidence"),
        },
        "sidecar": os.path.basename(mapped.get("source", "")) + ".mapped.json",
        "native_uni_reads": {
            "available": bool(native),
            "trace_sha256": native.get("trace_sha256"),
            "traces": [{key: trace.get(key) for key in ("trace_sha256", "window", "counts", "byte_mismatches")}
                       for trace in native.get("traces", [])],
            "window": native.get("window"),
            "counts": native.get("counts"),
            "byte_mismatches": native.get("byte_mismatches"),
            "action_ids": sorted({row["action_id"] for row in native.get("observations", [])}),
            "limitations": native.get("limitations", []),
            "report": native.get("report"),
        },
        "combat_contact": contact,
    }


def get_char_pairs():
    """Scan for PAL+UNI pairs. Searches FS_DIR and subdirectories."""
    pairs = []
    # Collect all PAL and UNI files from FS_DIR and its subdirectories
    pal_files = sorted(set(glob.glob(os.path.join(FS_DIR, "**", "*.PAL"), recursive=True)))
    uni_files_map = {}
    for uni_path in glob.glob(os.path.join(FS_DIR, "**", "*.UNI"), recursive=True):
        uni_files_map[os.path.basename(uni_path)] = uni_path

    seen = set()
    for pal_path in pal_files:
        basename = os.path.basename(pal_path)
        parts = basename.replace(".PAL", "").split("_")
        if len(parts) != 2:
            continue
        file_idx = int(parts[0])
        char_hex = parts[1]
        if char_hex in seen:
            continue
        uni_name = "%04d_%s.UNI" % (file_idx + 1, char_hex)
        # Check same directory first, then any known UNI
        uni_path = os.path.join(os.path.dirname(pal_path), uni_name)
        if not os.path.exists(uni_path):
            uni_path = uni_files_map.get(uni_name)
        if uni_path and os.path.exists(uni_path):
            pairs.append((char_hex, pal_path, uni_path))
            seen.add(char_hex)
    return pairs


def get_character(char_hex):
    """Load character data (cached)."""
    if char_hex not in char_cache:
        pairs = get_char_pairs()
        for ch, pp, up in pairs:
            if ch == char_hex:
                char_cache[char_hex] = load_character(pp, up, int(char_hex, 16))
                break
    return char_cache.get(char_hex)


def get_uni_data(char_hex):
    """Get the current UNI raw data (modified or original)."""
    if char_hex in modified_data:
        return bytes(modified_data[char_hex])
    char = get_character(char_hex)
    if char:
        return char.uni_file.raw_data
    return None


def get_working_uni(char_hex):
    """Get a parsed UNIFile from current working data."""
    data = get_uni_data(char_hex)
    if data:
        return UNIFile.parse(data)
    return None


def sprite_to_base64(td, pixel_data, palette):
    """Render sprite as base64-encoded PNG."""
    img = render_sprite(td, pixel_data, palette)
    if img is None:
        return None
    buf = io.BytesIO()
    img.save(buf, format="PNG")
    return base64.b64encode(buf.getvalue()).decode("ascii")


# ---------------------------------------------------------------------------
# v2 animation model (verified June 2026 — docs/formato_UNI_animaciones.md)
# ---------------------------------------------------------------------------

# Human labels for Section 19 category (state_type) values
CATEGORY_NAMES = {
    0: "idle", 1: "walk back", 2: "walk fwd", 3: "air/jump", 4: "crouch",
    5: "landing", 6: "landing 2", 13: "super attack",
    32: "attack startup", 33: "attack active", 34: "attack", 35: "attack recovery",
    36: "attack", 37: "attack", 38: "attack", 39: "attack",
    53: "special A/C", 57: "cinematic", 73: "special B", 75: "special D",
    97: "knockdown?", 102: "knockdown?", 120: "tag super",
    121: "EX mod", 122: "EX/super",
}

# Known move names per (char_index, actionID).  Crowd-sourced from gameplay
# observation — the UNI does not (yet) expose human move names, so this table
# is filled in manually and grows over time.  See plan §"Etiquetas de moves".
# Notation: numpad inputs (236 = QCF), A/B = light/heavy punch/kick varies
# by KOF convention (A=LP, B=LK, C=HP, D=HK).

# Acts 0-176 are universal across all characters (system state machine).
# The jump/air-attack layout below was verified on all 40 catalogued
# characters (same Sec4 script shape and same A01C landing operands):
#   8-10   jump startup N/F/B
#   11-13  normal jump N/F/B        (35F tier)
#   14-16  small hop N/F/B          (24F tier)
#   17-19  hyper hop / long jump N/F/B (24F tier)
#   20-22  super/high jump N/F/B    (35F tier)
#   23-25  landing N/F/B
#   100-147 air normals: j.* / sj.* / lj.* / hj.* x A-D x N/F/B
#   161-166 jump E: normal+super share 161-163; hop+hyper share 164-166
COMMON_ACTION_LABELS = {
    0: "idle",
    1: "walk fwd",
    2: "walk back",
    3: "taunt",
    4: "crouch (from standing)",
    5: "crouch idle",
    7: "idle (alt)",
    **{a: f"jump startup ({d})" for a, d in [
        (8, "N"), (9, "F"), (10, "B"),
    ]},
    **{a: f"jump normal ({d})" for a, d in [
        (11, "N"), (12, "F"), (13, "B"),
    ]},
    **{a: f"jump small ({d})" for a, d in [
        (14, "N"), (15, "F"), (16, "B"),
    ]},
    **{a: f"jump hyper ({d})" for a, d in [
        (17, "N"), (18, "F"), (19, "B"),
    ]},
    **{a: f"jump super ({d})" for a, d in [
        (20, "N"), (21, "F"), (22, "B"),
    ]},
    **{a: f"landing ({d})" for a, d in [
        (23, "N"), (24, "F"), (25, "B"),
    ]},
    27: "roll fwd",
    28: "roll back",
    30: "run",
    35: "backdash",
    40: "blockstun stand",
    42: "blockstun stand end",
    43: "blockstun crouch",
    66: "tag out",
    89: "5A (far)",
    90: "2A (crouch A)",
    91: "5B (close)",
    92: "5B (far)",
    93: "2B (crouch B)",
    94: "5C (close)",
    95: "5C (far)",
    96: "2C (crouch C)",
    97: "5D (close)",
    98: "5D (far)",
    99: "2D (crouch D)",
    **{a: f"j.A ({d})" for a, d in [
        (100, "N"), (101, "F"), (102, "B"),
    ]},
    **{a: f"j.B ({d})" for a, d in [
        (103, "N"), (104, "F"), (105, "B"),
    ]},
    **{a: f"j.C ({d})" for a, d in [
        (106, "N"), (107, "F"), (108, "B"),
    ]},
    **{a: f"j.D ({d})" for a, d in [
        (109, "N"), (110, "F"), (111, "B"),
    ]},
    **{a: f"sj.A ({d})" for a, d in [
        (112, "N"), (113, "F"), (114, "B"),
    ]},
    **{a: f"sj.B ({d})" for a, d in [
        (115, "N"), (116, "F"), (117, "B"),
    ]},
    **{a: f"sj.C ({d})" for a, d in [
        (118, "N"), (119, "F"), (120, "B"),
    ]},
    **{a: f"sj.D ({d})" for a, d in [
        (121, "N"), (122, "F"), (123, "B"),
    ]},
    **{a: f"lj.A ({d})" for a, d in [
        (124, "N"), (125, "F"), (126, "B"),
    ]},
    **{a: f"lj.B ({d})" for a, d in [
        (127, "N"), (128, "F"), (129, "B"),
    ]},
    **{a: f"lj.C ({d})" for a, d in [
        (130, "N"), (131, "F"), (132, "B"),
    ]},
    **{a: f"lj.D ({d})" for a, d in [
        (133, "N"), (134, "F"), (135, "B"),
    ]},
    # hj = super/high jump.  The exported sidecar label table stopped at 135,
    # so these slots were "unclassified"; the runtime mapping is the same
    # A/B/C/D x N/F/B grid as j.* (see the jump study, 2026-11-10).
    **{a: f"hj.{b} ({d})" for b, base in [("A", 136), ("B", 139), ("C", 142), ("D", 145)]
       for a, d in [(base, "N"), (base + 1, "F"), (base + 2, "B")]},
    160: "5E",
    # Jump E is shared across tiers: normal+super use 161-163, hop+hyper 164-166.
    **{a: f"j.E (normal/super {d})" for a, d in [
        (161, "N"), (162, "F"), (163, "B"),
    ]},
    **{a: f"j.E (hop/hyper {d})" for a, d in [
        (164, "N"), (165, "F"), (166, "B"),
    ]},
    171: "recovery roll",
    176: "throw C (hit)",
}

# Per-character labels for specials, supers, command normals, etc.
# Falls back to COMMON_ACTION_LABELS for acts 0-176.
ACTION_LABELS = {
    0x02: {  # Shen Woo
        205: "cmd grab (throw)",
    },
    0x00: {  # Ash Crimson
        184: "6A (overhead)",
        185: "6A (cancelled)",
        186: "4B (advancing)",
        187: "4D (retreating)",
        188: "[4]6+A (proj ly)",
        189: "[4]6+C (proj hy)",
        190: "[2]8+B (phys ly)",
        191: "[2]8+D (phys hy)",
        192: "426+C (cmd grab)",
        193: "236236P (Thermidor)",
        194: "236236K (super kicks)",
        195: "Sans-Culottes (install)",
        196: "SC recovery",
        197: "SC [4]6+A",
        198: "SC [4]6+C",
        199: "SC [2]8+B",
        200: "SC [2]8+D",
        201: "SC grab connect",
        202: "SC 6A (overhead)",
        203: "SC 6A (cancelled)",
        204: "SC 4B",
        205: "SC 4D",
        206: "SC 236236P",
        207: "SC 236236K",
        208: "236236E (Germinal)",
        209: "Germinal (impact follow-up)",
    },
}

v2_cache = {}


def parse_sec5_dispatch(s5):
    """Section 5 dispatch table: actionID -> (sec4_entry, type, slot)."""
    out = []
    n = (len(s5) - 0x16) // 4
    for act in range(n):
        off = 0x16 + act * 4
        entry = struct.unpack_from("<H", s5, off)[0]
        out.append((entry, s5[off + 2], s5[off + 3]))
    return out


def parse_sec4_animids(s4):
    """Section 4: list per entry of animIDs (args of opcode 0xA001)."""
    count = struct.unpack_from("<H", s4, 0)[0]
    base = 2 + count * 2
    offs = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]
    entries = []
    for i in range(count):
        end = offs[i + 1] if i + 1 < count else len(s4)
        ids = []
        p = offs[i]
        while p + 4 <= min(end, len(s4)):
            if struct.unpack_from("<H", s4, p)[0] == 0xA001:
                ids.append(struct.unpack_from("<H", s4, p + 2)[0])
                p += 4
            else:
                p += 2
        entries.append(ids)
    return entries


def parse_sec19_categories(s19, num_actions):
    """Section 19: actionID -> list of category bytes (terminated by 0xFF)."""
    if len(s19) < 0x14:
        return []
    base = struct.unpack_from("<H", s19, 0)[0]
    cats = []
    for act in range(num_actions):
        toff = base + 2 + act * 2
        if toff + 2 > len(s19):
            cats.append([])
            continue
        roff = base + struct.unpack_from("<H", s19, toff)[0]
        rec = []
        i = roff
        while 0 <= i < len(s19) and len(rec) < 8:
            b = s19[i]
            if b == 0xFF:
                break
            rec.append(b)
            i += 1
        cats.append(rec)
    return cats


def get_v2_model(char_hex):
    """Build (and cache) the verified animation model for a character."""
    if char_hex in v2_cache:
        return v2_cache[char_hex]
    char = get_character(char_hex)
    if not char:
        return None
    uni = get_working_uni(char_hex) or char.uni_file
    s10 = uni.sections.get(10)
    s4 = uni.sections.get(4)
    s5 = uni.sections.get(5)
    s19 = uni.sections.get(19)
    if not s10:
        return None

    anims = parse_animation_table(s10.data)
    anim_by_id = {a.anim_id: a for a in anims}

    dispatch = parse_sec5_dispatch(s5.data) if s5 else []
    entry_animids = parse_sec4_animids(s4.data) if s4 else []
    categories = parse_sec19_categories(s19.data, len(dispatch)) if s19 else []

    # actions: only real ones (type != 0)
    char_labels = ACTION_LABELS.get(char.char_index, {})
    actions = []
    anim_used_by = {}
    for act, (entry, typ, slot) in enumerate(dispatch):
        if typ == 0:
            continue
        ids = entry_animids[entry] if entry < len(entry_animids) else []
        cats = categories[act] if act < len(categories) else []
        cat_label = " + ".join(CATEGORY_NAMES.get(c, "cat %d" % c) for c in cats) or "?"

        # Name: char-specific first, then common (acts 0-176), else category label
        name = char_labels.get(act) or COMMON_ACTION_LABELS.get(act, "")

        # Compute frame data: startup / active / recovery (slot 0 = attack box)
        all_records = []
        for aid in ids:
            a = anim_by_id.get(aid)
            if a:
                all_records.extend(a.records)
        n_frames = len(all_records)

        startup_ticks = 0
        active_ticks = 0
        recovery_ticks = 0
        active_parts = []
        phase = "startup"
        cur_ticks = 0
        for r in all_records:
            has_atk = any(hb.box_type == "attack" or hb.slot == 4 for hb in r.hitboxes)
            if has_atk:
                if phase == "startup":
                    startup_ticks = cur_ticks
                    cur_ticks = 0
                elif phase == "gap":
                    active_parts.append("[" + str(cur_ticks) + "]")
                    cur_ticks = 0
                phase = "active"
                cur_ticks += max(1, r.duration)
            else:
                if phase == "active":
                    active_parts.append(str(cur_ticks))
                    cur_ticks = 0
                    phase = "gap"
                cur_ticks += max(1, r.duration)
        if phase == "active":
            active_parts.append(str(cur_ticks))
            cur_ticks = 0
        else:
            recovery_ticks = cur_ticks
        active_ticks = sum(int(p.strip("[]")) for p in active_parts if p.strip("[]").isdigit())
        active_formula = ",".join(active_parts) if active_parts else "0"
        total_ticks = startup_ticks + active_ticks + recovery_ticks

        actions.append({
            "act": act, "sec4_entry": entry, "type": typ, "slot": slot,
            "anim_ids": ids, "categories": cats, "label": cat_label,
            "name": name,
            "startup_ticks": startup_ticks, "active_ticks": active_ticks,
            "recovery_ticks": recovery_ticks, "total_ticks": total_ticks,
            "active_formula": active_formula,
            "n_frames": n_frames,
        })
        for aid in ids:
            anim_used_by.setdefault(aid, []).append(act)

    model = {
        "uni": uni, "char": char,
        "anims": anims, "anim_by_id": anim_by_id,
        "actions": actions, "anim_used_by": anim_used_by,
    }
    v2_cache[char_hex] = model
    return model


# ---------------------------------------------------------------------------
# HTTP Handler
# ---------------------------------------------------------------------------
class EditorHandler(BaseHTTPRequestHandler):

    def log_message(self, format, *args):
        pass

    def _json(self, obj, status=200):
        body = json.dumps(obj).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.end_headers()
        self.wfile.write(body)

    def _png(self, data):
        self.send_response(200)
        self.send_header("Content-Type", "image/png")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def _html(self, html):
        body = html.encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _static(self, filepath):
        """Serve a file from the editor_static/ directory."""
        ext_map = {
            ".html": "text/html; charset=utf-8",
            ".css": "text/css; charset=utf-8",
            ".js": "application/javascript; charset=utf-8",
            ".png": "image/png",
            ".svg": "image/svg+xml",
        }
        ext = os.path.splitext(filepath)[1].lower()
        content_type = ext_map.get(ext, "application/octet-stream")

        static_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "editor_static")
        full_path = os.path.realpath(os.path.join(static_dir, filepath))
        if not full_path.startswith(os.path.realpath(static_dir)):
            self.send_response(403)
            self.end_headers()
            return
        if not os.path.isfile(full_path):
            self.send_response(404)
            self.end_headers()
            return

        with open(full_path, "rb") as f:
            data = f.read()
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def _binary(self, data, filename):
        self.send_response(200)
        self.send_header("Content-Type", "application/octet-stream")
        self.send_header("Content-Disposition", "attachment; filename=%s" % filename)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_OPTIONS(self):
        self.send_response(200)
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.end_headers()

    # ------------------------------------------------------------------
    # GET handlers
    # ------------------------------------------------------------------
    def do_GET(self):
        parsed = urlparse(self.path)
        path = parsed.path
        params = parse_qs(parsed.query)

        if path == "/":
            self._static("index.html")

        elif path == "/anims":
            self._static("anims.html")

        elif path.startswith("/editor_static/"):
            self._static(path[len("/editor_static/"):])

        elif path == "/api/v2/animations":
            ch = params.get("char", [None])[0]
            model = get_v2_model(ch) if ch else None
            if not model:
                self._json({"error": "Character not found"}, 404)
                return
            anims = []
            for a in model["anims"]:
                anims.append({
                    "anim_id": a.anim_id,
                    "offset": a.offset,
                    "n_frames": len(a.records),
                    "total_ticks": a.total_ticks,
                    "frame_ids": a.frame_ids,
                    "n_hitboxes": sum(len(r.hitboxes) for r in a.records),
                    "used_by": model["anim_used_by"].get(a.anim_id, []),
                    "states": sorted(set(r.state for r in a.records)),
                    "extra_frames": sum(bool(r.extra) for r in a.records),
                })
            self._json({
                "animations": anims,
                "actions": model["actions"],
                "total_anims": len(anims),
                "total_actions": len(model["actions"]),
            })

        elif path == "/api/v2/anim_frames":
            ch = params.get("char", [None])[0]
            anim_id = int(params.get("anim", ["0"])[0])
            pal_idx = int(params.get("pal", ["0"])[0])
            model = get_v2_model(ch) if ch else None
            if not model:
                self._json({"error": "Character not found"}, 404)
                return
            anim = model["anim_by_id"].get(anim_id)
            if anim is None:
                self._json({"error": "Animation not found"}, 404)
                return
            uni = model["uni"]
            char = model["char"]
            s22 = uni.sections.get(22)
            if pal_idx >= len(char.pal_file.palettes):
                pal_idx = 0
            pal = char.pal_file.palettes[pal_idx]

            frames = []
            sprite_cache = {}
            for i, r in enumerate(anim.records):
                # The normal frame_id is the best available TD candidate.
                # Compact entries are exposed separately because their
                # transform/role is not decoded well enough to render safely.
                sprite = None
                if 0 <= r.frame_id < len(uni.tile_descriptors) and s22:
                    if r.frame_id not in sprite_cache:
                        td = uni.tile_descriptors[r.frame_id]
                        sprite_cache[r.frame_id] = {
                            "td_index": r.frame_id,
                            "wu": td.width_units, "hu": td.height_units,
                            "image": sprite_to_base64(td, s22.data, pal),
                        }
                    sprite = sprite_cache[r.frame_id]
                hitboxes = []
                for hb in r.hitboxes:
                    hitboxes.append({
                        "box_id": hb.box_id,
                        "box_type": hb.box_type,
                        "slot": hb.slot,
                        "slot_type": hb.slot_type_name,
                        "x_center": hb.x_center,
                        "y_center": hb.y_center,
                        "half_w": hb.collision_half_w,
                        "half_h": hb.collision_half_h,
                        "visual_param": hb.visual_param,
                    })
                velocity = None
                if (r.xflags & 0x20) and len(r.extra) >= 2:
                    velocity = struct.unpack_from("<h", r.extra, 0)[0]
                compact = parse_compact_sprite_entries(r.extra)
                sprite_candidates = [
                    {
                        "kind": "compact",
                        "td_index": e["frame_id"],
                        "tile_index": e["tile_index"],
                        "frame_word": e["frame_word"],
                        "aux": e["aux"],
                        "flags": e["flags"],
                        "offset": e["offset"],
                        "raw": e["raw"],
                        "renderable": 0 <= e["frame_id"] < len(uni.tile_descriptors),
                    }
                    for e in compact
                ]
                frames.append({
                    "index": i,
                    "offset": r.offset,
                    "duration": r.duration,
                    "flags": r.flags,
                    "is_last": r.is_last,
                    "state": r.state,
                    "frame_id": r.frame_id,
                    "fid_flags": r.fid_flags,
                    "hitbox_mask": r.hitbox_mask,
                    "hitbox_active": r.hitbox_active,
                    "tile_ref": r.tile_ref,
                    "draw_y": r.unknown14,
                    "xflags": r.xflags,
                    "velocity": velocity,
                    "extra_hex": r.extra.hex(" ") if r.extra else "",
                    "sprite": sprite,
                    "sprite_candidates": sprite_candidates,
                    "sprite_count": 1 + len(sprite_candidates),
                    "hitboxes": hitboxes,
                })
            self._json({
                "anim_id": anim.anim_id,
                "total_ticks": anim.total_ticks,
                "used_by": model["anim_used_by"].get(anim.anim_id, []),
                "frames": frames,
            })

        elif path == "/api/characters":
            pairs = get_char_pairs()
            chars = []
            for ch, pp, up in pairs:
                idx = int(ch, 16)
                name = CHAR_NAMES.get(idx, "Character 0x%s" % ch.upper())
                chars.append({"hex": ch, "index": idx, "name": name})
            self._json(chars)

        elif path == "/api/character_info":
            ch = params.get("char", [None])[0]
            if not ch:
                self._json({"error": "Missing char param"}, 400)
                return
            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            uni = get_working_uni(ch) or char.uni_file
            # Compute exact frame count via parse_frame_table (matches Frames tab pagination)
            s10_ci = uni.sections.get(10)
            if s10_ci:
                num_frames_exact = len(parse_frame_table(s10_ci.data, len(uni.tile_descriptors)))
            else:
                num_frames_exact = 0
            info = {
                "char_hex": ch,
                "char_index": char.char_index,
                "name": CHAR_NAMES.get(char.char_index, "Unknown"),
                "num_palettes": len(char.pal_file.palettes),
                "num_tiles": len(uni.tile_descriptors),
                "num_frames": num_frames_exact,
                "modified": ch in modified_data,
                "sections": {str(sid): {
                    "offset": s.offset,
                    "size": s.size,
                    "name": SECTION_INFO.get(sid, ("Section %d" % sid, ""))[0],
                    "desc": SECTION_INFO.get(sid, ("", ""))[1],
                    "has_records": sid in RECORD_SECTIONS,
                } for sid, s in sorted(uni.sections.items())},
                "tiles_summary": [
                    {
                        "index": td.index,
                        "wu": td.width_units,
                        "hu": td.height_units,
                        "fmt0": td.format_byte0,
                        "fmt1": td.format_byte1,
                        "num_refs": len(get_tile_refs(td)),
                    }
                    for td in uni.tile_descriptors
                ],
                "mapped": mapped_summary(load_mapped_sidecar(ch)),
            }
            self._json(info)

        elif path == "/api/mapped_info":
            ch = params.get("char", [None])[0]
            if not ch:
                self._json({"error": "Missing char param"}, 400)
                return
            mapped = load_mapped_sidecar(ch)
            if not mapped:
                self._json({"available": False, "char_hex": ch})
                return
            result = mapped_summary(mapped)
            result["char_hex"] = ch
            action_param = params.get("action", [None])[0]
            if action_param is not None:
                try:
                    action_id = int(action_param, 0)
                except ValueError:
                    self._json({"error": "Invalid action param"}, 400)
                    return
                rows = mapped.get("maps", {}).get("combat_frame_data", {}).get("rows", [])
                row = next((r for r in rows if r.get("action_id") == action_id), None)
                if row is None:
                    dispatch = mapped.get("maps", {}).get("action_dispatch", {}).get("actions", [])
                    row = next((r for r in dispatch if r.get("action_id") == action_id), None)
                if row is None:
                    self._json({"error": "Action not found"}, 404)
                    return
                result["action"] = row
                result["combat_contact"] = [entry for entry in
                    result.get("combat_contact", [])
                    if action_id in entry.get("action_ids", [])]
                entry_id = row.get("sec4_entry")
                script = next((entry for entry in mapped.get("maps", {}).get("sec4", {}).get("entries", [])
                               if entry.get("entry") == entry_id), None)
                result["script"] = script
                native = mapped.get("runtime_evidence", {}).get("native_uni_reads", {})
                result["native_uni_reads"]["observations"] = [
                    observation for observation in native.get("observations", [])
                    if observation.get("action_id") == action_id
                ]
            self._json(result)

        elif path == "/api/sprite":
            ch = params.get("char", [None])[0]
            td_idx = int(params.get("td", ["0"])[0])
            pal_param = params.get("pal", ["auto"])[0]
            scale = int(params.get("scale", ["2"])[0])
            scale = max(1, min(scale, 8))

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            uni = get_working_uni(ch) or char.uni_file
            if td_idx < 0 or td_idx >= len(uni.tile_descriptors):
                self._json({"error": "Invalid tile descriptor index"}, 400)
                return

            td = uni.tile_descriptors[td_idx]
            if pal_param == "auto":
                pal_idx = td.format_byte0
            else:
                pal_idx = int(pal_param)
            if pal_idx < 0 or pal_idx >= len(char.pal_file.palettes):
                pal_idx = 0
            s22 = uni.sections.get(22)
            if not s22:
                self._json({"error": "No pixel data section"}, 500)
                return

            img = render_sprite(td, s22.data, char.pal_file.palettes[pal_idx])
            if img is None:
                self._json({"error": "Could not render sprite"}, 404)
                return

            if scale > 1:
                from PIL import Image
                img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)

            buf = io.BytesIO()
            img.save(buf, format="PNG")
            self._png(buf.getvalue())

        elif path == "/api/sprite_sheet":
            ch = params.get("char", [None])[0]
            pal_param = params.get("pal", ["auto"])[0]
            start = int(params.get("start", ["0"])[0])
            count = int(params.get("count", ["50"])[0])
            count = min(count, 200)

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return

            uni = get_working_uni(ch) or char.uni_file
            s22 = uni.sections.get(22)
            if not s22:
                self._json({"error": "No pixel data"}, 500)
                return

            use_auto_pal = (pal_param == "auto")
            if not use_auto_pal:
                fixed_pal_idx = int(pal_param)
                if fixed_pal_idx >= len(char.pal_file.palettes):
                    fixed_pal_idx = 0

            tds = uni.tile_descriptors[start:start + count]
            sprites = []
            for td in tds:
                if use_auto_pal:
                    pi = td.format_byte0 if td.format_byte0 < len(char.pal_file.palettes) else 0
                else:
                    pi = fixed_pal_idx
                pal = char.pal_file.palettes[pi]
                b64 = sprite_to_base64(td, s22.data, pal)
                sprites.append({
                    "index": td.index,
                    "wu": td.width_units,
                    "hu": td.height_units,
                    "fmt1": td.format_byte1,
                    "image": b64,
                })
            self._json({"sprites": sprites, "total": len(uni.tile_descriptors)})

        elif path == "/api/palette_preview":
            ch = params.get("char", [None])[0]
            pal_idx = int(params.get("pal", ["0"])[0])

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            if pal_idx >= len(char.pal_file.palettes):
                pal_idx = 0

            colors = char.pal_file.palettes[pal_idx].to_rgba()
            hex_colors = []
            for r, g, b, a in colors:
                if a == 0:
                    hex_colors.append("transparent")
                else:
                    hex_colors.append("#%02x%02x%02x" % (r, g, b))
            self._json({"palette_index": pal_idx, "colors": hex_colors})

        elif path == "/api/section_hex":
            ch = params.get("char", [None])[0]
            sid = int(params.get("section", ["1"])[0])
            offset = int(params.get("offset", ["0"])[0])
            length = int(params.get("length", ["512"])[0])
            length = min(length, 4096)

            uni = get_working_uni(ch)
            if not uni or sid not in uni.sections:
                self._json({"error": "Section not found"}, 404)
                return

            sec = uni.sections[sid]
            chunk = sec.data[offset:offset + length]
            hex_pairs = ["%02X" % b for b in chunk]
            self._json({
                "section_id": sid,
                "section_offset": sec.offset,
                "section_size": sec.size,
                "view_offset": offset,
                "view_length": len(chunk),
                "hex": hex_pairs,
                "name": SECTION_INFO.get(sid, ("Section %d" % sid, ""))[0],
            })

        elif path == "/api/section_records":
            ch = params.get("char", [None])[0]
            sid = int(params.get("section", ["4"])[0])

            uni = get_working_uni(ch)
            if not uni or sid not in uni.sections:
                self._json({"error": "Section not found"}, 404)
                return

            sec = uni.sections[sid]
            records = parse_section_records(sec.data)
            result = []
            for rec in records:
                hex_str = " ".join("%02X" % b for b in rec.data[:64])
                result.append({
                    "index": rec.index,
                    "offset": rec.offset,
                    "size": rec.size,
                    "hex": hex_str,
                    "bytes": ["%02X" % b for b in rec.data],
                })
            self._json({
                "section_id": sid,
                "name": SECTION_INFO.get(sid, ("Section %d" % sid, ""))[0],
                "record_count": len(records),
                "records": result,
            })

        elif path == "/api/frames":
            ch = params.get("char", [None])[0]
            pal_idx = int(params.get("pal", ["0"])[0])
            start = int(params.get("start", ["0"])[0])
            count = int(params.get("count", ["20"])[0])
            count = min(count, 50)

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            uni = get_working_uni(ch) or char.uni_file
            s10 = uni.sections.get(10)
            s22 = uni.sections.get(22)
            if not s10 or not s22:
                self._json({"error": "Missing section 10 or 22"}, 500)
                return
            if pal_idx >= len(char.pal_file.palettes):
                pal_idx = 0
            pal = char.pal_file.palettes[pal_idx]

            frames = parse_frame_table(s10.data, len(uni.tile_descriptors))
            total = len(frames)
            page_frames = frames[start:start + count]

            result = []
            for fr in page_frames:
                # Render sprite thumbnails for each referenced TD
                td_sprites = []
                seen_tds = set()
                for td_idx in fr.td_indices:
                    if td_idx in seen_tds:
                        continue
                    seen_tds.add(td_idx)
                    if 0 <= td_idx < len(uni.tile_descriptors):
                        td = uni.tile_descriptors[td_idx]
                        b64 = sprite_to_base64(td, s22.data, pal)
                        td_sprites.append({
                            "td_index": td_idx,
                            "wu": td.width_units,
                            "hu": td.height_units,
                            "image": b64,
                        })
                header_hex = " ".join("%02X" % b for b in fr.raw_header)
                result.append(_build_frame_dict(fr, td_sprites, header_hex))
            self._json({"frames": result, "total": total})

        elif path == "/api/animations":
            ch = params.get("char", [None])[0]

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            uni = get_working_uni(ch) or char.uni_file
            s10 = uni.sections.get(10)
            if not s10:
                self._json({"error": "No section 10"}, 500)
                return

            frames = parse_frame_table(s10.data, len(uni.tile_descriptors))
            anim_groups = group_frames_into_animations(frames)

            result = []
            for anim_idx, anim_frames in enumerate(anim_groups):
                state_types = sorted(set(f.state_type for f in anim_frames))
                total_dur = sum(f.duration for f in anim_frames)
                result.append({
                    "index": anim_idx,
                    "frame_count": len(anim_frames),
                    "frame_indices": [f.index for f in anim_frames],
                    "start_frame": anim_frames[0].index,
                    "end_frame": anim_frames[-1].index,
                    "state_types": state_types,
                    "total_duration": total_dur,
                    "label": _anim_label(state_types),
                    "group": _anim_group(state_types),
                    "is_complete": anim_frames[-1].is_end_frame,
                })
            self._json({"animations": result, "total": len(result)})

        elif path == "/api/animation_frames":
            ch = params.get("char", [None])[0]
            anim_idx = int(params.get("anim_idx", ["0"])[0])
            pal_idx = int(params.get("pal", ["0"])[0])

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            uni = get_working_uni(ch) or char.uni_file
            s10 = uni.sections.get(10)
            s22 = uni.sections.get(22)
            if not s10 or not s22:
                self._json({"error": "Missing section 10 or 22"}, 500)
                return

            if pal_idx >= len(char.pal_file.palettes):
                pal_idx = 0
            pal = char.pal_file.palettes[pal_idx]

            frames = parse_frame_table(s10.data, len(uni.tile_descriptors))
            anim_groups = group_frames_into_animations(frames)

            if anim_idx < 0 or anim_idx >= len(anim_groups):
                self._json({"error": "Animation index out of range"}, 400)
                return

            anim_frames = anim_groups[anim_idx]
            result = []
            for fr in anim_frames:
                td_sprites = []
                seen_tds = set()
                for td_idx in fr.td_indices:
                    if td_idx in seen_tds:
                        continue
                    seen_tds.add(td_idx)
                    if 0 <= td_idx < len(uni.tile_descriptors):
                        td = uni.tile_descriptors[td_idx]
                        b64 = sprite_to_base64(td, s22.data, pal)
                        td_sprites.append({
                            "td_index": td_idx,
                            "wu": td.width_units,
                            "hu": td.height_units,
                            "image": b64,
                        })
                header_hex = " ".join("%02X" % b for b in fr.raw_header)
                result.append(_build_frame_dict(fr, td_sprites, header_hex))
            self._json({"frames": result, "total": len(result),
                        "anim_idx": anim_idx})

        elif path == "/api/runtime_animations":
            """Load runtime animation capture data and correlate with Section 10."""
            ch = params.get("char", [None])[0]
            if not ch:
                self._json({"error": "Missing char param"}, 400)
                return

            # Find anim_log.ndjson for this character
            # For now, use the Oswald capture (0x0001)
            # TODO: Make this configurable or search by char hex
            anim_log_path = os.path.join(
                os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                "memorysnapshots", "sessions",
                "anim_20260408_192027", "anim_log.ndjson"
            )

            if not os.path.exists(anim_log_path):
                self._json({"error": "No runtime capture found"}, 404)
                return

            import json as json_mod
            with open(anim_log_path) as f:
                anim_frames = [json_mod.loads(line) for line in f]

            # Group by action
            from collections import defaultdict
            action_sequences = defaultdict(list)
            for fr in anim_frames:
                action_sequences[fr['action']].append(fr)

            # Get character UNI data
            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return

            uni = get_working_uni(ch) or char.uni_file
            s10 = uni.sections.get(10)
            s22 = uni.sections.get(22)
            if not s10 or not s22:
                self._json({"error": "Missing sections"}, 500)
                return

            pal_idx = int(params.get("pal", ["0"])[0])
            if pal_idx >= len(char.pal_file.palettes):
                pal_idx = 0
            pal = char.pal_file.palettes[pal_idx]

            frames = parse_frame_table(s10.data, len(uni.tile_descriptors))

            # Build response
            result_actions = {}
            for action_id in sorted(action_sequences.keys()):
                seq = action_sequences[action_id]
                unique_anim_frames = sorted(set(fr['animFrame'] for fr in seq))
                sample = seq[0]

                action_data = {
                    'game_frames': len(seq),
                    'animFrame_indices': unique_anim_frames,
                    'spriteOffsetX': sample.get('spriteOffsetX'),
                    'spriteOffsetY': sample.get('spriteOffsetY'),
                    'hitboxesActive': sample.get('hitboxesActive'),
                    'animPropertyA': sample.get('animPropertyA'),
                    'animPropertyB': sample.get('animPropertyB'),
                }

                # Add sprite previews for first animFrame
                s10_frames = []
                for afi in unique_anim_frames[:5]:  # First 5 frames
                    if afi < len(frames):
                        fr = frames[afi]
                        td_sprites = []
                        for td_idx in fr.td_indices[:3]:  # Max 3 sprites
                            if 0 <= td_idx < len(uni.tile_descriptors):
                                td = uni.tile_descriptors[td_idx]
                                b64 = sprite_to_base64(td, s22.data, pal)
                                td_sprites.append({
                                    'td_index': td_idx,
                                    'wu': td.width_units,
                                    'hu': td.height_units,
                                    'image': b64,
                                })
                        s10_frames.append({
                            'animFrameIndex': afi,
                            'duration': fr.frame_type,
                            'flags': fr.flags,
                            'state_type': fr.state_type,
                            'sprites': td_sprites,
                        })
                action_data['section10_frames'] = s10_frames

                result_actions[str(action_id)] = action_data

            self._json({
                'character': f'0x{ch.upper()}',
                'source': 'anim_20260408_192027',
                'total_frames_captured': len(anim_frames),
                'total_actions': len(result_actions),
                'actions': result_actions,
            })

        elif path == "/api/download_uni":
            ch = params.get("char", [None])[0]
            data = get_uni_data(ch)

            if not data:
                self._json({"error": "No data"}, 404)
                return
            char = get_character(ch)
            basename = os.path.basename(char.uni_path) if char else "modified.UNI"
            name = "modified_%s" % basename
            self._binary(data, name)

        else:
            self.send_response(404)
            self.end_headers()

    # ------------------------------------------------------------------
    # POST handlers
    # ------------------------------------------------------------------
    def do_POST(self):
        parsed = urlparse(self.path)
        path = parsed.path

        content_len = int(self.headers.get("Content-Length", 0))
        body = self.rfile.read(content_len) if content_len > 0 else b""

        try:
            payload = json.loads(body) if body else {}
        except json.JSONDecodeError:
            self._json({"error": "Invalid JSON"}, 400)
            return

        if path == "/api/update_bytes":
            ch = payload.get("char")
            sid = payload.get("section")
            offset = payload.get("offset", 0)
            hex_values = payload.get("bytes", [])

            if not ch or sid is None:
                self._json({"error": "Missing char or section"}, 400)
                return

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return

            # Initialize modified data from original if needed
            if ch not in modified_data:
                modified_data[ch] = bytearray(char.uni_file.raw_data)

            # Find section offset in file
            uni = UNIFile.parse(bytes(modified_data[ch]))
            if sid not in uni.sections:
                self._json({"error": "Section not found"}, 404)
                return

            sec = uni.sections[sid]
            abs_offset = sec.offset + offset

            # Validate bounds
            new_bytes = []
            for h in hex_values:
                try:
                    val = int(h, 16) if isinstance(h, str) else int(h)
                    if val < 0 or val > 255:
                        self._json({"error": "Byte value out of range: %s" % h}, 400)
                        return
                    new_bytes.append(val)
                except (ValueError, TypeError):
                    self._json({"error": "Invalid hex value: %s" % h}, 400)
                    return

            end = abs_offset + len(new_bytes)
            if end > len(modified_data[ch]):
                self._json({"error": "Write would exceed file bounds"}, 400)
                return

            # Apply changes
            for i, b in enumerate(new_bytes):
                modified_data[ch][abs_offset + i] = b

            self._json({
                "ok": True,
                "section": sid,
                "offset": offset,
                "abs_offset": abs_offset,
                "bytes_written": len(new_bytes),
            })

        elif path == "/api/update_hitbox":
            ch = payload.get("char")
            frame_index = payload.get("frame_index")
            hitbox_index = payload.get("hitbox_index")
            half_width = payload.get("half_width")
            half_height = payload.get("half_height")
            y_offset = payload.get("y_offset")
            box_id = payload.get("box_id")

            if not ch or frame_index is None or hitbox_index is None:
                self._json({"error": "Missing char, frame_index, or hitbox_index"}, 400)
                return
            if hitbox_index not in (0, 1):
                self._json({"error": "hitbox_index must be 0 or 1"}, 400)
                return

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return

            # Initialize modified data from original if needed
            if ch not in modified_data:
                modified_data[ch] = bytearray(char.uni_file.raw_data)

            uni = UNIFile.parse(bytes(modified_data[ch]))
            s10 = uni.sections.get(10)
            if not s10:
                self._json({"error": "Section 10 not found"}, 404)
                return

            frames = parse_frame_table(s10.data, len(uni.tile_descriptors))
            target = None
            for fr in frames:
                if fr.index == frame_index:
                    target = fr
                    break
            if not target:
                self._json({"error": "Frame %d not found" % frame_index}, 404)
                return

            # Hitbox bytes are at header offset 20 + (hitbox_index * 6)
            hb_offset_in_frame = 20 + hitbox_index * 6
            abs_offset = s10.offset + target.offset + hb_offset_in_frame

            if abs_offset + 6 > len(modified_data[ch]):
                self._json({"error": "Write would exceed file bounds"}, 400)
                return

            # Validate ranges
            vals = {"half_width": half_width, "half_height": half_height, "box_id": box_id}
            for name, v in vals.items():
                if v is not None:
                    try:
                        v = int(v)
                    except (ValueError, TypeError):
                        self._json({"error": "%s must be a number" % name}, 400)
                        return
                    if v < 0 or v > 255:
                        self._json({"error": "%s must be 0-255" % name}, 400)
                        return
            if y_offset is not None:
                try:
                    y_offset = int(y_offset)
                except (ValueError, TypeError):
                    self._json({"error": "y_offset must be a number"}, 400)
                    return
                if y_offset < -128 or y_offset > 127:
                    self._json({"error": "y_offset must be -128..127"}, 400)
                    return

            # Apply changes to the 6-byte hitbox block
            if half_width is not None:
                modified_data[ch][abs_offset + 0] = int(half_width) & 0xFF
            if box_id is not None:
                modified_data[ch][abs_offset + 1] = int(box_id) & 0xFF
            if half_height is not None:
                modified_data[ch][abs_offset + 2] = int(half_height) & 0xFF
            if y_offset is not None:
                modified_data[ch][abs_offset + 3] = struct.pack("b", int(y_offset))[0]

            self._json({
                "ok": True,
                "frame_index": frame_index,
                "hitbox_index": hitbox_index,
                "abs_offset": abs_offset,
            })

        elif path == "/api/add_hitbox":
            ch = payload.get("char")
            frame_offset = payload.get("frame_offset")
            slot = payload.get("slot")

            if not ch or frame_offset is None or slot is None:
                self._json({"error": "Missing char, frame_offset, or slot"}, 400)
                return
            try:
                frame_offset = int(frame_offset)
                slot = int(slot)
            except (ValueError, TypeError):
                self._json({"error": "frame_offset and slot must be integers"}, 400)
                return
            if slot < 0 or slot > 6:
                self._json({"error": "slot must be 0-6"}, 400)
                return

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            if ch not in modified_data:
                modified_data[ch] = bytearray(char.uni_file.raw_data)

            uni = UNIFile.parse(bytes(modified_data[ch]))
            s10 = uni.sections.get(10)
            if not s10:
                self._json({"error": "Section 10 not found"}, 404)
                return

            data = modified_data[ch]
            s10_start = s10.offset
            rec_abs = s10_start + frame_offset
            if rec_abs + 20 > len(data):
                self._json({"error": "Frame offset out of bounds"}, 400)
                return

            mask = data[rec_abs + 8]
            if mask & (1 << slot):
                self._json({"error": "Slot %d already defined" % slot}, 400)
                return

            bits_below = bin(mask & ((1 << slot) - 1)).count("1")
            insert_pos = rec_abs + 20 + bits_below * 6
            data[rec_abs + 8] = mask | (1 << slot)
            new_hb = bytearray([63, 1, 48, 0, 12, 12])
            data[insert_pos:insert_pos] = new_hb

            capacity = struct.unpack_from("<I", data, s10_start)[0]
            table_end = min(1024, capacity)
            for k in range(1, table_end + 1):
                off = struct.unpack_from("<I", data, s10_start + k * 4)[0]
                if off > frame_offset:
                    struct.pack_into("<I", data, s10_start + k * 4, off + 6)
            s10.size = s10.size + 6
            struct.pack_into("<I", data, s10_start - 8, s10.size)
            v2_cache.pop(ch, None)
            self._json({"ok": True, "frame_offset": frame_offset, "slot": slot})

        elif path == "/api/update_hitbox_v2":
            ch = payload.get("char")
            frame_offset = payload.get("frame_offset")
            slot = payload.get("slot")

            if not ch or frame_offset is None or slot is None:
                self._json({"error": "Missing char, frame_offset, or slot"}, 400)
                return
            try:
                frame_offset = int(frame_offset)
                slot = int(slot)
            except (ValueError, TypeError):
                self._json({"error": "frame_offset and slot must be integers"}, 400)
                return

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            if ch not in modified_data:
                modified_data[ch] = bytearray(char.uni_file.raw_data)

            uni = UNIFile.parse(bytes(modified_data[ch]))
            s10 = uni.sections.get(10)
            if not s10:
                self._json({"error": "Section 10 not found"}, 404)
                return

            data = modified_data[ch]
            s10_start = s10.offset
            rec_abs = s10_start + frame_offset
            if rec_abs + 20 > len(data):
                self._json({"error": "Frame offset out of bounds"}, 400)
                return

            mask = data[rec_abs + 8]
            if not (mask & (1 << slot)):
                self._json({"error": "Slot %d not defined in this frame" % slot}, 400)
                return

            bits_below = bin(mask & ((1 << slot) - 1)).count("1")
            hb_abs = rec_abs + 20 + bits_below * 6
            if hb_abs + 6 > len(data):
                self._json({"error": "Hitbox offset out of bounds"}, 400)
                return

            fields = {
                "vp": 0, "box_id": 1, "yc": 2, "xc": 3, "hh": 4, "hw": 5,
            }
            for field, pos in fields.items():
                val = payload.get(field)
                if val is not None:
                    try:
                        val = int(val)
                    except (ValueError, TypeError):
                        continue
                    if pos == 1:  # box_id: u8
                        data[hb_abs + pos] = val & 0xFF
                    elif pos == 3:  # x_center: s8
                        data[hb_abs + pos] = struct.pack("b", max(-128, min(127, val)))[0]
                    else:  # others: u8
                        data[hb_abs + pos] = max(0, min(255, val)) & 0xFF

            v2_cache.pop(ch, None)
            self._json({"ok": True, "frame_offset": frame_offset, "slot": slot, "hb_abs": hb_abs})

        elif path == "/api/reset_changes":
            ch = payload.get("char")
            if ch and ch in modified_data:
                del modified_data[ch]
            self._json({"ok": True, "reset": ch})

        else:
            self._json({"error": "Unknown endpoint"}, 404)



# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    global FS_DIR

    if len(sys.argv) > 1:
        FS_DIR = sys.argv[1]

    if not os.path.isdir(FS_DIR):
        print("Error: Directory '%s' not found." % FS_DIR)
        print("Usage: python uni_editor.py [fs_extracted_dir] [host] [port]")
        print("\nYou can also use sample files:")
        print("  python uni_editor.py rom_samples")
        sys.exit(1)

    host = sys.argv[2] if len(sys.argv) > 2 else os.environ.get("KOFXI_HOST", "0.0.0.0")
    port = int(sys.argv[3]) if len(sys.argv) > 3 else DEFAULT_PORT

    pairs = get_char_pairs()
    print("Found %d character pairs in %s" % (len(pairs), FS_DIR))

    server = HTTPServer((host, port), EditorHandler)
    server.socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    url = "http://%s:%d" % (host, port)
    print("Starting UNI editor at %s" % url)
    print("Press Ctrl+C to stop.\n")

    open_browser = os.environ.get("KOFXI_OPEN_BROWSER", "0").lower() in ("1", "true", "yes")
    if open_browser:
        open_url = "http://127.0.0.1:%d" % port if host == "0.0.0.0" else url
        try:
            webbrowser.open(open_url)
        except Exception:
            pass

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopping.")
        server.server_close()


if __name__ == "__main__":
    main()
