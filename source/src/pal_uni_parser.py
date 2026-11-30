#!/usr/bin/env python3
"""
KOF XI PAL + UNI file parser.

Parses Atomiswave KOF XI character data:
  - PAL: ARGB1555 palette data (192 sub-palettes x 16 colors)
  - UNI: Character data (sections 1-22 with sprites, animations, moves)
"""
import struct
from dataclasses import dataclass, field
from typing import List, Dict, Optional, Tuple


# ---------------------------------------------------------------------------
# PAL parser
# ---------------------------------------------------------------------------

@dataclass
class Palette:
    """A single 16-color palette in ARGB1555 format."""
    colors_raw: List[int]  # 16 x u16 ARGB1555

    def to_rgba(self) -> List[Tuple[int, int, int, int]]:
        """Convert ARGB1555 to 8-bit RGBA tuples. Index 0 = transparent."""
        out = []
        for i, val in enumerate(self.colors_raw):
            if i == 0:
                out.append((0, 0, 0, 0))
                continue
            r5 = (val >> 10) & 0x1F
            g5 = (val >> 5) & 0x1F
            b5 = val & 0x1F
            r = (r5 << 3) | (r5 >> 2)
            g = (g5 << 3) | (g5 >> 2)
            b = (b5 << 3) | (b5 >> 2)
            out.append((r, g, b, 255))
        return out


@dataclass
class PALFile:
    """Parsed PAL file: a collection of 16-color palettes."""
    palettes: List[Palette]

    @staticmethod
    def parse(data: bytes) -> "PALFile":
        num_palettes = len(data) // 32  # 16 colors x 2 bytes each
        palettes = []
        for i in range(num_palettes):
            colors = []
            for c in range(16):
                val = struct.unpack_from("<H", data, i * 32 + c * 2)[0]
                colors.append(val)
            palettes.append(Palette(colors_raw=colors))
        return PALFile(palettes=palettes)


# ---------------------------------------------------------------------------
# UNI parser
# ---------------------------------------------------------------------------

@dataclass
class UNISection:
    """A section within the UNI file."""
    section_id: int
    offset: int
    size: int
    data: bytes


@dataclass
class SOSPPage:
    """A SOSP sprite page within a SOSB container."""
    index: int
    page_idx: int       # u16 at +4
    data_size: int      # u16 at +6
    extra_offset: int   # u32 at +8
    header: bytes       # full 64-byte SOSP header
    rel_offset: int     # offset relative to SOSB start


@dataclass
class SOSBContainer:
    """A SOSB sprite container (Sections 13 or 15)."""
    version: int
    payload_size: int
    entry_count: int
    pages: List[SOSPPage]
    raw_data: bytes


@dataclass
class TileDescriptor:
    """A sprite tile descriptor from Section 11."""
    index: int
    header: bytes            # 28-byte header
    tile_refs: bytes         # remaining bytes (tile index references)
    # Parsed header fields
    format_byte0: int
    format_byte1: int
    width_units: int         # byte 2
    height_units: int        # byte 3
    flags: int               # bytes 4-7 as u32


@dataclass
class UNIFile:
    """Parsed UNI file with all sections."""
    num_entries: int
    config_offset: Optional[int]
    sections: Dict[int, UNISection]
    # Parsed sub-structures
    sosb_13: Optional[SOSBContainer] = None
    sosb_15: Optional[SOSBContainer] = None
    tile_descriptors: List[TileDescriptor] = field(default_factory=list)
    frame_offsets: List[int] = field(default_factory=list)
    raw_data: bytes = b""

    @staticmethod
    def parse(data: bytes) -> "UNIFile":
        if len(data) < 12:
            raise ValueError("UNI header truncated")
        num_entries = struct.unpack_from("<I", data, 0)[0]
        table_end = 4 + num_entries * 4
        if num_entries > 255 or table_end + 4 > len(data):
            raise ValueError("invalid UNI directory count")

        # The normal roster has an optional section-0 entry pointing to the
        # configuration block. Three system UNI variants omit that entry and
        # begin the section directory immediately at +4. Treat the count as
        # the number of packed entries in both cases; the old reader assumed
        # `u32[1]` was always a config offset and misread those files.
        section_offsets = {}
        config_offset = None
        seen = set()
        for pos in range(4, table_end, 4):
            raw = struct.unpack_from("<I", data, pos)[0]
            sid = (raw >> 24) & 0xFF
            soff = raw & 0x00FFFFFF
            if sid in seen or soff < table_end + 4 or soff > len(data):
                raise ValueError("invalid UNI section directory")
            seen.add(sid)
            if sid == 0:
                config_offset = soff
            else:
                section_offsets[sid] = soff
        if struct.unpack_from("<I", data, table_end)[0] != 0xFFFFFFFF:
            raise ValueError("UNI section directory missing terminator")

        # Calculate section sizes
        sorted_secs = sorted(section_offsets.items(), key=lambda x: x[1])
        sections = {}
        for i, (sid, soff) in enumerate(sorted_secs):
            next_off = sorted_secs[i + 1][1] if i + 1 < len(sorted_secs) else len(data)
            size = next_off - soff
            sections[sid] = UNISection(
                section_id=sid,
                offset=soff,
                size=size,
                data=data[soff:soff + size],
            )

        uni = UNIFile(
            num_entries=num_entries,
            config_offset=config_offset,
            sections=sections,
            raw_data=data,
        )

        # Parse SOSB containers
        if 13 in sections:
            uni.sosb_13 = UNIFile._parse_sosb(data, sections[13].offset)
        if 15 in sections:
            uni.sosb_15 = UNIFile._parse_sosb(data, sections[15].offset)

        # Parse tile descriptors (Section 11)
        if 11 in sections:
            uni.tile_descriptors = UNIFile._parse_tiles(data, sections[11])

        # Parse frame offset table (Section 10).
        # The first u32 value equals table_count * 4 (offset to first frame data),
        # so table_count = first_value // 4.  Only include offsets to valid frames
        # (where the frame's data region is non-empty), matching parse_frame_table().
        if 10 in sections:
            s10 = sections[10]
            sec_data = s10.data
            table_count = 0
            if s10.size >= 8:
                capacity = struct.unpack_from("<I", sec_data, 0)[0]
                table_bytes = 4 + capacity * 4
                if capacity > 0 and table_bytes <= s10.size:
                    table_count = min(capacity, 2048)
            uni.frame_offsets = []
            for i in range(table_count):
                off = struct.unpack_from("<I", sec_data, 4 + i * 4)[0]
                next_off = (struct.unpack_from("<I", sec_data, 4 + (i + 1) * 4)[0]
                            if i + 1 < table_count else len(sec_data))
                if off < len(sec_data) and off < next_off:
                    uni.frame_offsets.append(off)

        return uni

    @staticmethod
    def _parse_sosb(data: bytes, offset: int) -> SOSBContainer:
        magic = data[offset:offset + 4]
        if magic != b"SOSB":
            raise ValueError("Expected SOSB magic at 0x%X, got %s" % (offset, magic))
        version = struct.unpack_from("<I", data, offset + 4)[0]
        payload = struct.unpack_from("<I", data, offset + 8)[0]
        count = struct.unpack_from("<I", data, offset + 12)[0]

        pages = []
        for i in range(count):
            rel_off = struct.unpack_from("<I", data, offset + 16 + i * 4)[0]
            abs_off = offset + rel_off
            page_idx = struct.unpack_from("<H", data, abs_off + 4)[0]
            data_size = struct.unpack_from("<H", data, abs_off + 6)[0]
            extra = struct.unpack_from("<I", data, abs_off + 8)[0]
            header = data[abs_off:abs_off + 64]
            pages.append(SOSPPage(
                index=i,
                page_idx=page_idx,
                data_size=data_size,
                extra_offset=extra,
                header=header,
                rel_offset=rel_off,
            ))

        return SOSBContainer(
            version=version,
            payload_size=payload,
            entry_count=count,
            pages=pages,
            raw_data=data[offset:offset + 16 + payload],
        )

    @staticmethod
    def _parse_tiles(data: bytes, section: UNISection) -> List[TileDescriptor]:
        base = section.offset
        tile_count = struct.unpack_from("<I", data, base)[0]

        # Read offset table
        offsets = []
        for i in range(tile_count):
            offsets.append(struct.unpack_from("<I", data, base + 4 + i * 4)[0])

        tiles = []
        for i in range(tile_count):
            addr = base + offsets[i]
            if i + 1 < len(offsets):
                size = offsets[i + 1] - offsets[i]
            else:
                size = section.size - offsets[i]

            if size < 4:
                continue

            fmt0 = data[addr] if addr < len(data) else 0
            fmt1 = data[addr + 1] if addr + 1 < len(data) else 0
            wu = data[addr + 2] if addr + 2 < len(data) else 0
            hu = data[addr + 3] if addr + 3 < len(data) else 0
            flags = struct.unpack_from("<I", data, addr + 4)[0] if addr + 8 <= len(data) else 0

            # Header = 8 fixed bytes + bitmask values per column
            # fmt1 0x00/0x05/0x07/0x09 use u32 bitmasks (for hu > 16), others use u16
            bitmask_bytes = 4 if fmt1 in (0x00, 0x05, 0x07, 0x09) else 2
            header_size = 8 + wu * bitmask_bytes
            # Align header to 4 bytes (tile refs start at aligned offset)
            aligned_header_size = (header_size + 3) & ~3
            header = data[addr:addr + min(header_size, size)]
            tile_refs = data[addr + aligned_header_size:addr + size] if size > aligned_header_size else b""

            tiles.append(TileDescriptor(
                index=i,
                header=header,
                tile_refs=tile_refs,
                format_byte0=fmt0,
                format_byte1=fmt1,
                width_units=wu,
                height_units=hu,
                flags=flags,
            ))

        return tiles


# ---------------------------------------------------------------------------
# Gameplay section parsing (Sections 1-9)
# ---------------------------------------------------------------------------

@dataclass
class SectionRecord:
    """A single record within a count+offset table section."""
    index: int
    offset: int       # offset within section data
    size: int
    data: bytes


def parse_section_records(section_data: bytes) -> List[SectionRecord]:
    """
    Parse a section that uses count(u16) + offset_table(u16[]) + records format.
    Sections 1, 3, 4, 5, 6, 7, 8, 9 use this pattern.
    Returns list of SectionRecord.
    """
    if len(section_data) < 4:
        return []
    count = struct.unpack_from("<H", section_data, 0)[0]
    MAX_SECTION_RECORDS = 10000  # safety limit for record count
    if count == 0 or count > MAX_SECTION_RECORDS:
        return []

    table_end = 2 + count * 2
    if table_end > len(section_data):
        return []

    offsets = []
    for i in range(count):
        off = struct.unpack_from("<H", section_data, 2 + i * 2)[0]
        offsets.append(off)

    records = []
    for i in range(count):
        rec_start = offsets[i]
        rec_end = offsets[i + 1] if i + 1 < count else len(section_data)
        if rec_start >= len(section_data):
            rec_start = len(section_data)
        if rec_end > len(section_data):
            rec_end = len(section_data)
        records.append(SectionRecord(
            index=i,
            offset=rec_start,
            size=max(0, rec_end - rec_start),
            data=section_data[rec_start:rec_end],
        ))
    return records


# ---------------------------------------------------------------------------
# Hitbox rectangle parsing (from PS2 runtime structs and UNI frame data)
# ---------------------------------------------------------------------------

# Box type ID mapping from lua/game/pcsx2/kof_xi/boxtypes.lua.
# Maps the boxID byte (0x00-0xFF) to a semantic category.
# These categories match the PS2 emulator hitbox viewer types.
BOXTYPES = [
    #     +00h       +01h         +02h         +03h          +04h         +05h         +06h         +07h
    "dummy",    "vulnerable", "vulnerable", "counterVuln", "counterVuln", "vulnerable", "counterVuln", "vulnerable",  # 00h-07h
    "vulnerable", "vulnerable", "vulnerable", "vulnerable", "vulnerable", "vulnerable", "dummy",    "projVuln",      # 08h-0Fh
    "projVuln", "projVuln",   "projVuln",   "projVuln",    "projVuln",   "projVuln",   "projVuln",   "projVuln",     # 10h-17h
    "projVuln", "projVuln",   "projVuln",   "projVuln",    "guard",      "guard",      "guard",      "vulnerable",   # 18h-1Fh
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 20h-27h
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 28h-2Fh
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 30h-37h
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 38h-3Fh
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 40h-47h
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 48h-4Fh
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 50h-57h
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 58h-5Fh
    "attack",   "vulnerable", "vulnerable", "vulnerable",  "vulnerable", "vulnerable", "vulnerable", "dummy",        # 60h-67h
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "attack",     "attack",       # 68h-6Fh
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 70h-77h
    "attack",   "attack",     "attack",     "attack",      "attack",     "attack",     "attack",     "attack",       # 78h-7Fh
    "clash",    "clash",      "clash",      "clash",       "dummy",      "dummy",      "dummy",      "dummy",        # 80h-87h
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # 88h-8Fh
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # 90h-97h
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # 98h-9Fh
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # A0h-A7h
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # A8h-AFh
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # B0h-B7h
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # B8h-BFh
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "vulnerable",   # C0h-C7h
    "vulnerable","vulnerable","dummy",      "dummy",       "vulnerable","vulnerable","vulnerable","vulnerable",     # C8h-CFh
    "vulnerable","vulnerable","vulnerable","vulnerable",   "dummy",      "dummy",      "dummy",      "vulnerable",   # D0h-D7h
    "vulnerable","dummy",      "vulnerable","vulnerable",  "dummy",      "dummy",      "dummy",      "dummy",        # D8h-DFh
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # E0h-E7h
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # E8h-EFh
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # F0h-F7h
    "dummy",    "dummy",      "dummy",      "dummy",       "dummy",      "dummy",      "dummy",      "dummy",        # F8h-FFh
]


# Categorias del MOTOR de Dreamcast, no las de PS2.
#
# La tabla vive en RAM en 0x8C12C114 (256 bytes, indice = box_id) y se leyo de
# una captura real del runtime
# (artifacts/uni-decomp/ash-versus/f3-contact-entry-capture-2026-10-09/uni-probe/entry-8c0b4c86.ram).
# El dispatcher de 0x8C0B27F4 la consulta para decidir si una caja puede
# iniciar un contacto (build/recomp/games/kofxi/gen/kofxi_part_10.cpp:36380).
#
# Las dos tablas NO coinciden: la de PS2 (BOXTYPES, arriba) marca 0x6E como
# "attack" y las cajas 0x01-0x06 como tres tipos distintos, mientras que el
# motor DC las agrupa todas en la categoria 1 (cuerpo) y pone 0x6E en la
# categoria 7, que devuelve -1 y NUNCA inicia un contacto.
MOTOR_BOX_CATEGORY = [
    0, 1, 1, 1, 1, 1, 1, 2, 3, 4, 5, 2, 3, 4, 5, 11,  # 0x00-0x0F
    11, 11, 11, 12, 12, 12, 12, 13, 14, 14, 14, 14, 6, 6, 6, 6,  # 0x10-0x1F
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,  # 0x20-0x2F
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,  # 0x30-0x3F
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,  # 0x40-0x4F
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,  # 0x50-0x5F
    8, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 7, 10,  # 0x60-0x6F
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,  # 0x70-0x7F
    15, 16, 17, 18, 0, 0, 0, 0, 19, 20, 21, 22, 23, 24, 25, 26,  # 0x80-0x8F
    27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42,  # 0x90-0x9F
    43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58,  # 0xA0-0xAF
    59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74,  # 0xB0-0xBF
    75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90,  # 0xC0-0xCF
    91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 0, 0, 0, 0,  # 0xD0-0xDF
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  # 0xE0-0xEF
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  # 0xF0-0xFF
]

# Categorias cuyo handler del lado atacante puede iniciar un contacto.
# Los handlers estan en las tablas 0x8C12C24C (atacante) y 0x8C12C3E8
# (defensor); el de la categoria 1 (0x8C0B29E8) devuelve -1 y las categorias
# 0, 2-7 y 19-102 usan el mismo, asi que jamas inician un contacto.
MOTOR_OFFENSIVE_CATEGORIES = frozenset({8, 9, 10, 15, 16, 17, 18})


def motor_box_category(box_id: int) -> int:
    """La categoria del box_id segun la tabla del motor de Dreamcast."""
    if 0 <= box_id < len(MOTOR_BOX_CATEGORY):
        return MOTOR_BOX_CATEGORY[box_id]
    return 0


def motor_box_can_hit(box_id: int) -> bool:
    """Si el motor puede iniciar un contacto con esta caja."""
    return motor_box_category(box_id) in MOTOR_OFFENSIVE_CATEGORIES


def boxtype_name(box_id: int) -> str:
    """Return the semantic hitbox category for a boxID byte."""
    if box_id < len(BOXTYPES):
        return BOXTYPES[box_id]
    return "dummy"


# Slot-based semantics (from PS2 runtime: lua/game/pcsx2/kof_xi/types.lua)
# BOXCOUNT = 7 slots, each with a fixed semantic role:
#   Slot 0 = attackBox    (+314h)
#   Slot 1 = vulnBox1     (+31Eh)
#   Slot 2 = vulnBox2     (+328h)
#   Slot 3 = vulnBox3     (+332h)
#   Slot 4 = grabBox      (+33Ch)  — throw/grab hitbox
#   Slot 5 = hb6          (+34Ch)  — unused / unknown
#   Slot 6 = collisionBox (+350h)  — pushbox / position box
SLOT_TYPES = ["attack", "vulnerable", "vulnerable", "vulnerable",
              "throw", "unused", "collision"]


def slot_type(slot: int) -> str:
    """Return the semantic box type based on the hitbox slot position."""
    if 0 <= slot < len(SLOT_TYPES):
        return SLOT_TYPES[slot]
    return "unknown"


@dataclass
class HitboxRect:
    """A hitbox rectangle extracted from a UNI frame header.

    Layout in the 32-byte frame header (bytes 20-31) stores two 6-byte
    hitbox definitions.  Each hitbox is encoded as:

        +0  u8   visual_param (NOT collision width; render/range parameter)
        +1  u8   box_id       (type; see BOXTYPES / boxtypes.lua)
        +2  u8   y_center     (vertical position: position.y = y_center × 2)
        +3  s8   x_center     (horizontal position offset, signed)
        +4  u8   collision_half_h  (TRUE collision half-height from PS2 runtime)
        +5  u8   collision_half_w  (TRUE collision half-width from PS2 runtime)

    Confirmed by cross-referencing PS2 runtime hitbox struct
    (lua/game/pcsx2/kof_xi/types.lua) with actual NDJSON capture data.
    See docs/analisis_hitbox_mapping.md for full evidence.

    Legacy field names (half_width, half_height, y_offset, extra1, extra2)
    are preserved as aliases for backward compatibility.
    """
    half_width: int      # byte 0: visual_param (NOT collision half-width)
    box_id: int          # byte 1: type; masked & 0x7F for slots 0-3 (runtime)
    half_height: int     # byte 2: y_center (position.y = value * 2)
    y_offset: int        # byte 3: x_center (signed horizontal offset)
    extra1: int          # byte 4: collision_half_h (TRUE half-height)
    extra2: int          # byte 5: collision_half_w (TRUE half-width)
    slot: int = -1       # hitbox slot (0-6); -1 if unassigned (legacy path)

    # --- Corrected semantic properties ---

    @property
    def visual_param(self) -> int:
        """Byte 0: render/range parameter (NOT collision width)."""
        return self.half_width

    @property
    def y_center(self) -> int:
        """Byte 2: vertical center position (position.y = y_center * 2)."""
        return self.half_height

    @property
    def x_center(self) -> int:
        """Byte 3: horizontal center offset (signed)."""
        return self.y_offset

    @property
    def collision_half_h(self) -> int:
        """Byte 4: TRUE collision half-height (confirmed via PS2 runtime)."""
        return self.extra1

    @property
    def collision_half_w(self) -> int:
        """Byte 5: TRUE collision half-width (confirmed via PS2 runtime)."""
        return self.extra2

    @property
    def collision_width(self) -> int:
        """Full collision width = collision_half_w * 2."""
        return self.extra2 * 2

    @property
    def collision_height(self) -> int:
        """Full collision height = collision_half_h * 2."""
        return self.extra1 * 2

    @property
    def box_type(self) -> str:
        return boxtype_name(self.box_id)

    @property
    def slot_type_name(self) -> str:
        """Semantic type based on slot position (from PS2 runtime layout)."""
        return slot_type(self.slot)

    @property
    def eff_width(self) -> int:
        return self.half_width * 2

    @property
    def eff_height(self) -> int:
        return self.half_height * 2

    def to_dict(self) -> dict:
        return {
            # Legacy fields (preserved for backward compatibility)
            "half_width": self.half_width,
            "half_height": self.half_height,
            "eff_width": self.eff_width,
            "eff_height": self.eff_height,
            "box_id": self.box_id,
            "box_type": self.box_type,
            "y_offset": self.y_offset,
            "extra1": self.extra1,
            "extra2": self.extra2,
            # Corrected fields (from PS2 runtime cross-reference)
            "visual_param": self.visual_param,
            "y_center": self.y_center,
            "x_center": self.x_center,
            "collision_half_h": self.collision_half_h,
            "collision_half_w": self.collision_half_w,
            "collision_width": self.collision_width,
            "collision_height": self.collision_height,
            # Slot-based semantics (from PS2 runtime hitbox layout)
            "slot": self.slot,
            "slot_type": self.slot_type_name,
        }


def parse_hitboxes(raw_header: bytes) -> List[HitboxRect]:
    """Extract hitbox rectangles from a 32-byte frame header.

    Bytes 20-31 of the header contain two 6-byte hitbox definitions.
    Returns a list of up to 2 HitboxRect objects (skipping boxes with
    half_width == 0 and half_height == 0 as they are empty).
    """
    if len(raw_header) < 32:
        return []

    hitboxes = []
    for start in (20, 26):
        hw = raw_header[start]
        bid = raw_header[start + 1]
        hh = raw_header[start + 2]
        y_offset = struct.unpack_from("b", raw_header, start + 3)[0]
        extra1 = raw_header[start + 4]
        extra2 = raw_header[start + 5]

        if hw == 0 and hh == 0:
            continue

        hitboxes.append(HitboxRect(
            half_width=hw,
            box_id=bid,
            half_height=hh,
            y_offset=y_offset,
            extra1=extra1,
            extra2=extra2,
        ))

    return hitboxes


# ---------------------------------------------------------------------------
# Animation frame parsing (Section 10)
# ---------------------------------------------------------------------------

@dataclass
class FrameEntry:
    """A parsed animation frame from Section 10.

    Frame header layout (32 bytes) — correlated with PS2 runtime analysis:

        +00  u8   duration       Duration in game ticks (~60fps). Corresponds to
                                 PS2 animFrameIndex tick rate (~5 game frames per
                                 animation frame, but variable per action).
        +01  u8   flags          Frame flags: 0x20=normal, 0x60=special, 0xA0=end
        +02  u8   state_type     Animation state category. Maps to PS2 actionCategory
                                 (+204h): 0-5=basic movement, 32-35=attack phases,
                                 53/73/75/122=special moves.
        +03  u8   unknown_03     Usually 0x00.
        +04  u8   unknown_04     Usually 0x07.
        +05  u8   unknown_05     Usually 0x00.
        +06  u8   unknown_06     Usually 0x00.
        +07  u8   hitbox_flags   Bitmask of active hitboxes (matches PS2 hitboxesActive
                                 at +39Eh).
        +08  u8   grid_w         Sprite grid columns (tile units).
        +09  u8   grid_h         Sprite grid rows (tile units).
        +10  u8   sprite_flags0  Sprite-related flags.
        +11  u8   sprite_flags1  Sprite-related flags.
        +12  u16  tile_ref       Tile Descriptor reference (LE). Links to Section 11.
        +13       (high byte of tile_ref)
        +14  u8   unknown_14     May encode Y-related dimension.
        +15  u8   unknown_15     Usually 0x00.
        +16  u8   sprite_idx     Sprite sequence index (increments per frame within
                                 an action). Correlates with PS2 animFrameIndex (+2A4h).
        +17  u8   sprite_bank    Usually 0x10 or 0x11. May relate to sprite/anim bank
                                 selection (cf. PS2 charBankSelector +226h).
        +18  u8   unknown_18     Additional data.
        +19  u8   unknown_19     Additional data.
        +20-25    hitbox_1       First hitbox rectangle (6 bytes, see HitboxRect).
        +26-31    hitbox_2       Second hitbox rectangle (6 bytes, see HitboxRect).
    """
    index: int
    offset: int          # offset within section 10 data
    size: int
    frame_type: int      # byte 0: duration in game ticks
    flags: int           # byte 1: frame flags
    grid_w: int          # byte 8
    grid_h: int          # byte 9
    td_indices: List[int]  # tile descriptor indices from sub-entries
    raw_header: bytes    # first 32 bytes
    hitbox_flags: int = 0       # byte 7: hitbox active-state bitmask
    hitboxes: List[HitboxRect] = field(default_factory=list)
    # New fields from PS2 runtime correlation
    state_type: int = 0         # byte 2: animation state category
    sprite_idx: int = 0         # byte 16: sprite sequence index
    sprite_bank: int = 0        # byte 17: sprite/anim bank selector
    tile_ref: int = 0           # bytes 12-13: tile descriptor reference (u16 LE)
    num_sub_entries: int = 0    # count of 20-byte sub-entries following header

    @property
    def duration(self) -> int:
        """Duration in game ticks (byte 0). Same as frame_type for compat."""
        return self.frame_type

    @property
    def is_end_frame(self) -> bool:
        """Whether this is an end-of-sequence frame (flags & 0x80)."""
        return bool(self.flags & 0x80)

    @property
    def is_special(self) -> bool:
        """Whether this frame has special flags (flags & 0x40)."""
        return bool(self.flags & 0x40)

    @property
    def flags_desc(self) -> str:
        """Human-readable flags description."""
        parts = []
        if self.flags & 0x80:
            parts.append("END")
        if self.flags & 0x40:
            parts.append("SPECIAL")
        if self.flags & 0x20:
            parts.append("NORMAL")
        return "+".join(parts) if parts else "NONE"


# ---------------------------------------------------------------------------
# Animation sequence parsing (Section 3) — decoded via RAM analysis
# ---------------------------------------------------------------------------

# El motor copia dos tablas del UNI a RAM al arrancar y las consulta en cada
# golpe y en cada transición.  Se leen estáticamente desde el propio fichero:
#
# 1. La **tabla de clases por acción**: un byte por acción dentro del bloque de
#    configuración (sección 0).  El nibble alto del byte indexa la tabla global
#    `0x8C111630` y da la clase de contexto de la acción.
# 2. La **tabla de parámetros de 18 bytes**: la Sec3 secuencia 0 del personaje
#    (64 registros).  El campo 2 es el daño base y el campo 6 menos uno el
#    hitstun.  La tabla de Sec17 (segunda tabla) dice qué registro usa cada
#    acción.
#
# Ver docs/research/runtime/uni-combat-tables-static-2026-10-20.md y
# docs/research/runtime/uni-hitstun-static-2026-10-20.md.

# Tabla global del motor (0x8C111630): nibble alto -> clase de contexto.
NIBBLE_TO_CONTEXT_CLASS = {
    0x0: 0x00, 0x1: 0x10, 0x2: 0x20, 0x3: 0x30,
    0x4: 0x40, 0x5: 0x50, 0x6: 0x60, 0x7: 0x10,
    0x8: 0x10, 0x9: 0x00, 0xA: 0x10, 0xB: 0x10,
    0xC: 0x00, 0xD: 0x00, 0xE: 0x00, 0xF: 0x00,
}

CLASS_TABLE_OFFSET = 80      # la clase de la acción está en base + 80 + acción
PARAM_RECORD_SIZE = 18       # registros de la tabla de parámetros


@dataclass
class AnimSequence:
    """A parsed animation sequence from Section 3.

    Section 3 uses a u16 offset table (terminated by 0xFFFF) pointing
    to frame index chains within the section data. Each sequence defines
    a chain of animFrameIndex values that make up one animation.

    Decoded from RAM analysis: the engine reads these sequences directly
    from the UNI data loaded verbatim in RAM.
    """
    index: int
    offset: int           # byte offset within Section 3
    size: int
    frame_indices: List[int]  # animFrameIndex values (indices into Sec 10)
    raw_data: bytes


# ---------------------------------------------------------------------------
# Tablas de combate que el motor copia del UNI
# ---------------------------------------------------------------------------


def _config_block(uni: "UNIFile") -> int:
    """Offset del bloque de configuración (sección 0) del UNI."""
    if uni.config_offset is None:
        raise ValueError("UNI sin bloque de configuración")
    return uni.config_offset


def _class_table_base(uni: "UNIFile", variant: int = 0) -> int:
    """Offset (en el fichero) de la tabla de clases por acción.

    El runtime copia el bloque de configuración a RAM y resuelve un doble
    indirección: `base = config + u16(config + variante*2)` y después
    `base += u16(base)`.  La clase de la acción está en `base + 80 + acción`.
    """
    config = _config_block(uni)
    data = uni.raw_data
    offset = struct.unpack_from("<H", data, config + (variant & 0xFF) * 2)[0]
    if offset == 0xFFFF:
        offset = struct.unpack_from("<H", data, config)[0]
    base = config + offset
    base += struct.unpack_from("<H", data, base)[0]
    return base


def class_table(uni: "UNIFile", variant: int = 0) -> bytes:
    """Un byte por acción: el nibble alto indexa la clase de contexto."""
    base = _class_table_base(uni, variant)
    return uni.raw_data[base + CLASS_TABLE_OFFSET:]


def context_classes(uni: "UNIFile", variant: int = 0) -> List[int]:
    """La clase de contexto de cada acción (0x00..0x60)."""
    return [NIBBLE_TO_CONTEXT_CLASS[byte >> 4] for byte in class_table(uni, variant)]


def damage_record_table(uni: "UNIFile") -> bytes:
    """Un byte por acción: el registro de parámetros que usa esa acción.

    Es la segunda tabla de la Sec17 (la de daño); la primera es un índice por
    acción con otra semántica.
    """
    data = uni.sections[17].data
    runs = []
    index = 0
    while index < len(data):
        if data[index] != 0xFF:
            end = index
            while end < len(data) and data[end] != 0xFF:
                end += 1
            if end - index > 100:
                runs.append((index, end))
            index = end
        else:
            index += 1
    if len(runs) < 2:
        raise ValueError("Sec17 sin la tabla de registro de daño")
    start, end = runs[-1]
    return data[start:end]


def param_records(uni: "UNIFile") -> bytes:
    """Los 64 registros de 18 bytes: la Sec3 secuencia 0 del personaje."""
    sec3 = uni.sections[3].data
    offsets = []
    pos = 0
    while pos + 2 <= len(sec3):
        value = struct.unpack_from("<H", sec3, pos)[0]
        if value == 0xFFFF:
            break
        offsets.append(value)
        pos += 2
    if not offsets:
        raise ValueError("Sec3 sin directorio")
    start = offsets[0]
    end = offsets[1] if len(offsets) > 1 else len(sec3)
    return sec3[start:end]


def _record_byte(records: bytes, record: int, index: int) -> int:
    """El byte `index` del registro, con el intercambio de bytes del runtime.

    El accessor lee el campo `f` en el byte `f ^ 1`; el byte 3 es el campo 2
    (daño base) y el byte 7 el campo 6 (hitstun).
    """
    return records[record * PARAM_RECORD_SIZE + index]


def base_damage_per_action(uni: "UNIFile") -> List[int | None]:
    """El daño base de cada acción (campo 2 del registro, category 0)."""
    records = param_records(uni)
    table = damage_record_table(uni)
    out: List[int | None] = []
    for record in table:
        if record * PARAM_RECORD_SIZE + 3 >= len(records):
            out.append(None)
            continue
        out.append(_record_byte(records, record, 3))
    return out


def hitstun_per_action(uni: "UNIFile") -> List[int | None]:
    """El hitstun efectivo de cada acción (campo 6 del registro menos uno)."""
    records = param_records(uni)
    table = damage_record_table(uni)
    out: List[int | None] = []
    for record in table:
        if record * PARAM_RECORD_SIZE + 7 >= len(records):
            out.append(None)
            continue
        out.append(_record_byte(records, record, 7) - 1)
    return out


def counter_hit_damage_per_action(uni: "UNIFile") -> List[int | None]:
    """El daño en Counter Hit de cada acción (campo 3 del registro, category 1).

    Confirmado por comparación estática contra la Short List del wiki
    (characters/Ralf.txt): coincide byte a byte con la columna "C-Dmg" del
    Conqueror's Guide, incluido el caso extremo 236236E (record 51:
    byte2=120, byte3=65 -> instant K.O. on counter hit, HP=112).
    """
    records = param_records(uni)
    table = damage_record_table(uni)
    out: List[int | None] = []
    for record in table:
        if record * PARAM_RECORD_SIZE + 2 >= len(records):
            out.append(None)
            continue
        out.append(_record_byte(records, record, 2))
    return out


def guard_damage_per_action(uni: "UNIFile") -> List[int | None]:
    """El daño de bloqueo de cada acción (campo 8 del registro, category 2).

    Verificado en runtime contra Ash 88 vs. Oswald (block-medido-2026-10-21.md):
    category=2 lee este campo, valor 0 en ese caso -> 0 de daño al bloquear.
    """
    records = param_records(uni)
    table = damage_record_table(uni)
    out: List[int | None] = []
    for record in table:
        if record * PARAM_RECORD_SIZE + 9 >= len(records):
            out.append(None)
            continue
        out.append(_record_byte(records, record, 9))
    return out


def parse_animation_sequences(section3_data: bytes) -> List[AnimSequence]:
    """
    Parse Section 3 animation sequence descriptors.

    Format (confirmed via RAM analysis of Atomiswave):
      - Table of u16 LE offsets at start of section
      - Terminated by 0xFFFF
      - Each offset points to a sequence of bytes within the section
      - Sequences contain frame index values that index into Section 10
    """
    if len(section3_data) < 4:
        return []

    # Read offset table until 0xFFFF terminator
    offsets = []
    pos = 0
    while pos + 2 <= len(section3_data):
        val = struct.unpack_from("<H", section3_data, pos)[0]
        if val == 0xFFFF:
            break
        offsets.append(val)
        pos += 2

    if not offsets:
        return []

    sequences = []
    for i, off in enumerate(offsets):
        # Determine end of this sequence
        if i + 1 < len(offsets):
            end = offsets[i + 1]
        else:
            end = len(section3_data)

        if off >= len(section3_data):
            continue
        end = min(end, len(section3_data))

        raw = section3_data[off:end]

        # Extract frame indices (each byte is a potential animFrameIndex)
        frame_indices = list(raw)

        sequences.append(AnimSequence(
            index=i,
            offset=off,
            size=end - off,
            frame_indices=frame_indices,
            raw_data=raw,
        ))

    return sequences


# ---------------------------------------------------------------------------
# Animation config parsing (Section 19) — decoded via RAM analysis
# ---------------------------------------------------------------------------

@dataclass
class AnimConfig:
    """A parsed animation configuration from Section 19.

    Section 19 is the target of animDataPtr (+0x200) in the player struct.
    Contains animation configuration data with patterns like:
      val FF val FF val FF... (indices to Sec 3 sequences)

    The header has a u16 offset_base and u16 total_size, followed by
    0xFF padding, then a table of paired bytes.
    """
    offset_base: int        # first u16: offset to data start
    data_size: int          # second u16: total data size
    entries: List[dict]     # parsed config entries
    raw_data: bytes


def parse_animation_config(section19_data: bytes) -> Optional[AnimConfig]:
    """
    Parse Section 19 animation configuration.

    Format (from RAM analysis):
      +0x00: u16 offset_base (offset to data table start within section)
      +0x02: u16 data_size
      +0x04: 0xFF padding (12 bytes)
      +offset_base: paired byte table
    """
    if len(section19_data) < 16:
        return None

    offset_base = struct.unpack_from("<H", section19_data, 0)[0]
    data_size = struct.unpack_from("<H", section19_data, 2)[0]

    # Parse the paired byte table starting at offset_base
    entries = []
    pos = offset_base
    entry_idx = 0
    while pos < len(section19_data):
        # Read pairs of bytes
        b = section19_data[pos]
        entries.append({
            "index": entry_idx,
            "offset": pos,
            "value": b,
        })
        entry_idx += 1
        pos += 1

    return AnimConfig(
        offset_base=offset_base,
        data_size=data_size,
        entries=entries,
        raw_data=section19_data,
    )


def parse_frame_table(section10_data: bytes, max_td_index: int = 0xFFFF) -> List[FrameEntry]:
    """
    DEPRECATED — superseded by parse_animation_table() (June 2026).

    This legacy parser misinterprets Section 10: the offset table starts at
    byte 0 (not 4) and each entry is an ANIMATION (sequence of 20-byte frame
    records), not a single frame.  Kept only for backward compatibility with
    the existing viewer.  See docs/formato_UNI_animaciones.md.

    Parse Section 10 frame offset table and extract frame data.

    Section 10 layout (confirmed via raw data analysis):
      Byte 0-3:   u32 offset to start of frame data region (e.g. 0x400)
      Byte 4-N:   u32 offset table (entries = first_offset // 4)
      Byte first_offset+: frame data (32-byte header + 20-byte sub-entries)

    Each frame has a 32-byte header followed by 20-byte sub-entries.
    Sub-entries contain a tile descriptor index at offset +16 (u16 LE).

    The last 12 bytes of the header (bytes 20-31) contain two 6-byte
    hitbox rectangle definitions, identified by cross-referencing the
    PS2 runtime hitbox struct with the UNI frame data.
    """
    ENTRY_SIZE = 4  # u32 offset per entry
    # Safety limit to prevent excessive memory allocation from malformed data
    MAX_FRAME_ENTRIES = 2048

    if len(section10_data) < 8:
        return []

    # Byte 0-3: offset to frame data region (NOT a frame offset itself)
    first_data_offset = struct.unpack_from("<I", section10_data, 0)[0]
    if first_data_offset == 0 or first_data_offset % ENTRY_SIZE != 0:
        return []

    # Offset table starts at byte 4, entries count derived from first value
    table_entries = first_data_offset // ENTRY_SIZE
    if table_entries > MAX_FRAME_ENTRIES:
        table_entries = MAX_FRAME_ENTRIES

    frames = []
    for fi in range(table_entries):
        # Read offset from table (starts at byte 4)
        off = struct.unpack_from("<I", section10_data, 4 + fi * ENTRY_SIZE)[0]
        if fi + 1 < table_entries:
            next_off = struct.unpack_from("<I", section10_data, 4 + (fi + 1) * ENTRY_SIZE)[0]
        else:
            next_off = len(section10_data)

        if off >= len(section10_data):
            continue

        # Allow duplicate offsets (alias frames pointing to same data)
        if off >= next_off:
            # Find the actual data by looking forward to the next different offset
            actual_end = next_off
            for fj in range(fi + 1, table_entries):
                fwd_off = struct.unpack_from("<I", section10_data, fj * ENTRY_SIZE)[0]
                if fwd_off > off:
                    actual_end = fwd_off
                    break
            else:
                actual_end = len(section10_data)
            if off >= actual_end:
                # Truly empty entry — create a minimal stub
                frames.append(FrameEntry(
                    index=fi, offset=off, size=0,
                    frame_type=0, flags=0, grid_w=0, grid_h=0,
                    td_indices=[], raw_header=b'\x00' * 32,
                    hitbox_flags=0, hitboxes=[], duration=0, state_type=0,
                ))
                continue
            fsize = actual_end - off
        else:
            fsize = next_off - off
        frame_data = section10_data[off:off + fsize]

        if len(frame_data) < 32:
            continue

        frame_type = frame_data[0]     # byte 0: duration in game ticks
        flags = frame_data[1]           # byte 1: frame flags
        state_type = frame_data[2]      # byte 2: animation state category
        hitbox_flags = frame_data[7]    # byte 7: active hitbox bitmask
        grid_w = frame_data[8]          # byte 8: sprite grid columns
        grid_h = frame_data[9]          # byte 9: sprite grid rows
        tile_ref = struct.unpack_from("<H", frame_data, 12)[0]  # bytes 12-13
        sprite_idx = frame_data[16]     # byte 16: sprite sequence index
        sprite_bank = frame_data[17]    # byte 17: sprite/anim bank
        raw_header = bytes(frame_data[:32])

        # Sub-entries at offset 32+, each 20 bytes, TD index at +16
        td_indices = []
        pos = 32
        sub_count = 0
        while pos + 20 <= len(frame_data):
            td_idx = struct.unpack_from("<H", frame_data, pos + 16)[0]
            if td_idx < max_td_index:
                td_indices.append(td_idx)
            pos += 20
            sub_count += 1

        hitboxes = parse_hitboxes(raw_header)

        frames.append(FrameEntry(
            index=fi,
            offset=off,
            size=fsize,
            frame_type=frame_type,
            flags=flags,
            grid_w=grid_w,
            grid_h=grid_h,
            td_indices=td_indices,
            raw_header=raw_header,
            hitbox_flags=hitbox_flags,
            hitboxes=hitboxes,
            state_type=state_type,
            sprite_idx=sprite_idx,
            sprite_bank=sprite_bank,
            tile_ref=tile_ref,
            num_sub_entries=sub_count,
        ))

    return frames


# ---------------------------------------------------------------------------
# Animation table parsing (Section 10) — VERIFIED MODEL (June 2026)
#
# Section 10 is NOT a flat frame pool.  Layout (see
# docs/formato_UNI_animaciones.md, verified 138/142 runtime episodes):
#
#   u32[0]      = 0x400 (capacity 1024, constant)
#   u32[1..1024]= offset of ANIMATION k at table[k+1] (monotonic, aliases)
#   0x1004..    = animation data
#
# Each animation is a sequence of 20-byte frame records followed by a
# variable hitbox block (6 bytes x popcount(record[8])) and optional extra
# blocks.  Record signature: byte[+4] & 7 == 7.
# ---------------------------------------------------------------------------

@dataclass
class AnimFrameRecord:
    """One visual frame inside a Section 10 animation."""
    offset: int            # offset within section 10
    duration: int          # game ticks (~60fps)
    flags: int             # 0x20 first/key, 0x80 = last frame of animation
    state: int             # byte +2 (0/1/2)
    flags2: int            # u16 +4 (low 3 bits always 7)
    hb_extra: int          # byte +7
    hitbox_mask: int       # byte +8: slots DEFINED by this record
    hitbox_active: int     # byte +9: slots ACTIVE (== runtime hitboxesActive)
    flags3: int            # u16 +10
    tile_ref: int          # u16 +12: descriptor 0 x word; the runtime keeps
                           # bits 0-9 as a signed draw offset (draw_x)
    unknown14: int         # u16 +14: descriptor 0 y word (draw_y)
    frame_id: int          # u16 +16 bits 0-9: sprite/TD index in Section 11
                           # (runtime slot+8; the runtime masks with 0x3FF)
    fid_flags: int         # u16 +16 bits 10-11 (runtime slot+0x15 bits 0-1)
    xflags: int            # u16 after the descriptors+boxes: presence of extra
    hitboxes: List["HitboxRect"] = field(default_factory=list)
    extra: bytes = b""     # handler payload after the descriptors' own extras
                           # (low-nibble handlers + 0x4000/0x8000 units)
    descriptor_index: int = 0   # u16 +16 bits 12-15: index in the primary table
                                # used by descriptor 0's own extra (second_extras)
    descriptor_extras: bytes = b""  # second_extras bytes of every active
                                    # descriptor, in slot order
    length: int = 0             # bytes consumed by the whole record

    @property
    def is_last(self) -> bool:
        return bool(self.flags & 0x80)


@dataclass
class Animation:
    """A complete animation sequence from Section 10."""
    anim_id: int
    offset: int
    size: int
    records: List[AnimFrameRecord] = field(default_factory=list)

    @property
    def frame_ids(self) -> List[int]:
        return [r.frame_id for r in self.records]

    @property
    def total_ticks(self) -> int:
        return sum(r.duration for r in self.records)


def parse_compact_sprite_entries(extra: bytes) -> List[dict]:
    """Find the compact 8-byte sprite candidates found after frame records.

    These entries are intentionally exposed as *candidates*, not silently
    promoted to ordinary frames: their position/transform word is not fully
    decoded yet.  The layout observed in the corpus is::

        u16 tile_word (often TD | 0x400), u16 aux,
        u16 frame_id, u16 flags

    Scanning on u16 boundaries lets the viewer show useful evidence without
    pretending that every byte in ``extra`` is a sprite reference.
    """
    entries = []
    for pos in range(0, max(0, len(extra) - 7), 2):
        tile_word, aux, frame_word, flags = struct.unpack_from("<4H", extra, pos)
        frame_id = frame_word & 0x0FFF
        tile_index = tile_word & 0x03FF
        if not (tile_word & 0x0400) or frame_id >= 0x0400:
            continue
        entries.append({
            "offset": pos,
            "tile_word": tile_word,
            "tile_index": tile_index,
            "aux": aux,
            "frame_id": frame_id,
            "frame_word": frame_word,
            "flags": flags,
            "raw": extra[pos:pos + 8].hex(" "),
        })
    return entries


# =======================================================================
# Section 10 record layout, mirroring ``uni_decode_animation`` exactly
# (decomp/kofxi/src/uni.c:3912-4040).  A record is **not** delimited by a byte
# signature: its size is fully determined by the flags it carries, so the
# parser walks it the same way the game does.  The old heuristic required
# ``(byte+4 & 0x30) == 0`` and a 12-bit ``fid < 1024`` and therefore dropped
# real records (and whole animations) whose fid carries bits 10-11.
#
# Low-nibble handler widths, indexed by ``(xflags >> 4) & 0xF`` and
# ``xflags & 0xF`` (runtime table 0x8C12A7E0; recovered in
# ``scripts/describe_runtime_extra_handlers.py``).
_LOW_NIBBLE_WIDTH = (0, 0, 2, 2, 4, 2, 4, 2, 2, 2, 4, 6, 0, 0, 2, 4)
# Per-descriptor extras (runtime primary table 0x8C12A850), indexed by
# ``(word3 >> 12) & 0xF`` of each active descriptor (runtime ``slot+0x18``).
_PRIMARY_WIDTH = (0, 0, 0, 0, 0, 2, 2, 4, 4, 4, 6, 6, 6, 0, 0, 0)
_MIN_RECORD = 20          # 12 fixed + descriptor 0 (6) + xflags (2)


def _u16(data: bytes, pos: int, limit: int | None = None) -> int:
    """Tolerant ``u16`` read: a truncated record reads as 0, never raises."""
    if limit is None:
        limit = len(data)
    if pos < 0 or pos + 2 > limit:
        return 0
    return struct.unpack_from("<H", data, pos)[0]


def _decode_record(data: bytes, pos: int, end: int) -> "AnimFrameRecord":
    """Decode one record at ``pos`` exactly as ``uni_decode_animation``.

    Returns ``(record, next_pos)``.  No read crosses the animation end: a
    record truncated by the table (see the last slot of some files) decodes
    with zeros instead of leaking bytes from the next animation.
    """
    limit = min(len(data), end)
    body = data[pos + 2:min(pos + 12, limit)].ljust(10, b"\x00")
    cursor = pos + 12
    # 1-3 descriptors of 6 bytes: slot 0 always; bits 4/5 of body[8] add slots
    active = 1
    if body[8] & 0x10:
        active = 3
    if body[8] & 0x20:
        active |= 4
    slots = []
    for index in range(3):
        if active & (1 << index):
            slots.append(data[cursor:min(cursor + 6, limit)])
            cursor += 6
    xflags = _u16(data, cursor, limit)
    cursor += 2
    # boxes: 6 bytes per set bit 0-5 of body[6] (runtime state+0x1C)
    hitboxes = []
    for index in range(6):
        if body[6] & (1 << index):
            hb = data[cursor:min(cursor + 6, limit)]
            if len(hb) == 6:
                # Boxes 0-3 share the id byte with flags, so the runtime reads
                # it masked (`(word >> 8) & 0x7F`); boxes 4-5 take the whole
                # byte.  Mirror that here or the id differs from runtime.
                box_id = hb[1] & 0x7F if index < 4 else hb[1]
                hitboxes.append(HitboxRect(
                    half_width=hb[0], box_id=box_id, half_height=hb[2],
                    y_offset=hb[3] if hb[3] < 128 else hb[3] - 256,
                    extra1=hb[4], extra2=hb[5], slot=index))
            cursor += 6
    # per-descriptor extras (primary table), in slot order
    descriptor_extras = []
    for slot in slots:
        width = _PRIMARY_WIDTH[(_u16(slot, 4) >> 8) >> 4 & 0xF]
        descriptor_extras.append(data[cursor:min(cursor + width, limit)])
        cursor += width
    # low-nibble handlers: bits 4-7 first, then bits 0-3.  ``extra`` starts
    # here: it is exactly what ``payload_layout(xflags, extra)`` splits.
    handler_start = cursor
    cursor += _LOW_NIBBLE_WIDTH[(xflags >> 4) & 0xF]
    cursor += _LOW_NIBBLE_WIDTH[xflags & 0xF]
    # 0x4000 reader repeats while the consumed unit's second u16 has 0x2000
    if xflags & 0x4000:
        while True:
            value = _u16(data, cursor + 2, limit)
            cursor += 4
            if not value & 0x2000:
                break
    # 0x8000 reader repeats while the consumed unit's second u16 has 0x8000
    if xflags & 0x8000:
        while True:
            word = _u16(data, cursor + 2, limit)
            cursor += 4
            if not word & 0x8000:
                break
    slot0 = slots[0] if slots else b"\x00" * 6
    fid_word = _u16(slot0, 4)
    length = min(cursor, limit) - pos
    return AnimFrameRecord(
        offset=pos, duration=data[pos], flags=data[pos + 1], state=body[0],
        flags2=_u16(data, pos + 4), hb_extra=body[5],
        hitbox_mask=body[6], hitbox_active=body[7],
        flags3=_u16(data, pos + 10),
        tile_ref=_u16(slot0, 0), unknown14=_u16(slot0, 2),
        frame_id=fid_word & 0x3FF, fid_flags=(fid_word >> 10) & 0x3,
        xflags=xflags, hitboxes=hitboxes,
        extra=data[handler_start:min(cursor, limit)],
        descriptor_index=(fid_word >> 12) & 0xF,
        descriptor_extras=b"".join(descriptor_extras),
        length=length,
    ), pos + length


def parse_animation_table(section10_data: bytes) -> List[Animation]:
    """
    Parse Section 10 as an animation table (verified model).

    Record boundaries come from the runtime walk (``_decode_record``), not from
    a byte signature.  Returns the list of animations with actual data (aliased
    / empty table slots are skipped).  Animation k corresponds to the 0xA001
    bytecode argument (animID) in Section 4 action scripts.
    """
    if len(section10_data) < 8:
        return []
    limit = len(section10_data)
    capacity = struct.unpack_from("<I", section10_data, 0)[0]
    table_bytes = 4 + capacity * 4
    if capacity == 0 or capacity > 2048 or table_bytes > limit:
        return []
    table = [struct.unpack_from("<I", section10_data, i * 4)[0]
             for i in range(capacity + 1)]
    anims = []
    for k in range(0, capacity):
        off = table[k + 1]
        end = table[k + 2] if k + 2 < len(table) else limit
        if end <= off or off < 0x1004 or off >= limit:
            continue
        end = min(end, limit)
        records: List[AnimFrameRecord] = []
        pos = off
        while pos + _MIN_RECORD <= end:
            record, next_pos = _decode_record(section10_data, pos, end)
            if (section10_data[pos] == 0xFF
                    and all(b == 0xFF for b in section10_data[pos:next_pos])):
                # Relleno de alineacion al final de la seccion (14 slots de
                # cola en el corpus): no es un registro.
                break
            records.append(record)
            pos = next_pos
            if record.flags & 0x80 or pos > end:
                break
        if not records:
            continue
        # Una cola corta final (< _MIN_RECORD bytes, no cabe otro registro) no
        # pertenece a ningun handler: queda fuera de los registros y el
        # auditor de cobertura la cuenta como extra opaco de la animacion.
        anims.append(Animation(anim_id=k, offset=off, size=end - off,
                               records=records))
    return anims


# ---------------------------------------------------------------------------
# Sprite rendering
# ---------------------------------------------------------------------------

def decode_tile_8x8(pixel_data: bytes, tile_index: int) -> List[List[int]]:
    """
    Decode one 8x8 tile from 4bpp twiddled data.
    Pixels are stored in Morton/Z-curve order (Y in even bits, X in odd bits),
    lo-nibble first within each byte. 32 bytes per tile.
    Returns 8x8 grid of palette indices [row][col].
    """
    off = tile_index * 32
    grid = [[0] * 8 for _ in range(8)]
    for ni in range(64):
        byte_i = ni // 2
        idx = off + byte_i
        b = pixel_data[idx] if idx < len(pixel_data) else 0
        pv = b & 0xF if ni % 2 == 0 else (b >> 4) & 0xF
        y = ((ni >> 0) & 1) | (((ni >> 2) & 1) << 1) | (((ni >> 4) & 1) << 2)
        x = ((ni >> 1) & 1) | (((ni >> 3) & 1) << 1) | (((ni >> 5) & 1) << 2)
        grid[y][x] = pv
    return grid


def _tile_slot_count(td: TileDescriptor) -> int:
    """Count occupied cells described by the column bitmasks."""
    use_u32 = td.format_byte1 in (0x00, 0x05, 0x07, 0x09)
    mask_size = 4 if use_u32 else 2
    total = 0
    for column in range(td.width_units):
        offset = 8 + column * mask_size
        if offset + mask_size > len(td.header):
            break
        mask = int.from_bytes(td.header[offset:offset + mask_size], "little")
        total += mask.bit_count()
    return total


def get_tile_refs(td: TileDescriptor) -> List[int]:
    """Extract tile reference indices from a tile descriptor."""
    fmt = td.format_byte1
    refs = []
    use_u32 = fmt in (0x00, 0x05, 0x07, 0x09)
    if fmt in (0x00, 0x01):
        # Sequential tile indices starting from flags (base offset)
        wu = td.width_units
        hu = td.height_units
        bitmask = []
        for j in range(wu):
            if use_u32:
                off = 8 + j * 4
                if off + 4 <= len(td.header):
                    bitmask.append(struct.unpack_from("<I", td.header, off)[0])
                elif off + 2 <= len(td.header):
                    bitmask.append(struct.unpack_from("<H", td.header, off)[0])
                else:
                    bitmask.append(0)
            else:
                off = 8 + j * 2
                if off + 2 <= len(td.header):
                    bitmask.append(struct.unpack_from("<H", td.header, off)[0])
                else:
                    bitmask.append(0)
        total = sum(bin(m).count('1') for m in bitmask)
        base = td.flags  # bytes 4-7: base tile index
        refs = list(range(base, base + total))
    elif fmt in (0x09, 0x0A, 0x0C):
        # Byte refs with base offset from flags
        refs = [b + td.flags for b in td.tile_refs]
    elif fmt in (0x02, 0x05, 0x06, 0x07, 0x08):
        # u16 absolute tile refs
        for j in range(0, len(td.tile_refs) - 1, 2):
            refs.append(struct.unpack_from("<H", td.tile_refs, j)[0])
        # The payload may be padded to an aligned size. Only occupied cells
        # in the header masks are consumed by render_sprite; discard trailing
        # words that do not correspond to a cell (e.g. Ash descriptor 892).
        slots = _tile_slot_count(td)
        if slots < len(refs):
            refs = refs[:slots]
    return refs


def render_sprite(
    td: TileDescriptor,
    pixel_data: bytes,
    palette: Palette,
) -> Optional["Image.Image"]:
    """
    Render a single sprite from its tile descriptor.
    Uses bitmask grid in header bytes 8-27 to place 8x8 tiles.
    Returns a PIL Image or None on failure.
    """
    from PIL import Image

    wu = td.width_units   # number of tile columns (bitmask entries)
    hu = td.height_units  # max tile rows per column

    # Parse bitmask: one value per tile column
    # fmt1 0x00/0x07/0x09 use u32 bitmasks (for grids taller than 16 rows)
    use_u32 = (td.format_byte1 in (0x00, 0x05, 0x07, 0x09))
    bitmask = []
    for j in range(wu):
        if use_u32:
            off = 8 + j * 4
            if off + 4 <= len(td.header):
                val = struct.unpack_from("<I", td.header, off)[0]
            elif off + 2 <= len(td.header):
                val = struct.unpack_from("<H", td.header, off)[0]
            else:
                val = 0
        else:
            off = 8 + j * 2
            if off + 2 <= len(td.header):
                val = struct.unpack_from("<H", td.header, off)[0]
            else:
                val = 0
        bitmask.append(val)

    refs = get_tile_refs(td)
    if not refs:
        if wu > 0 and hu > 0:
            return Image.new("RGBA", (wu * 8, hu * 8), (0, 0, 0, 0))
        return Image.new("RGBA", (1, 1), (0, 0, 0, 0))

    rgba_pal = palette.to_rgba()
    img_w = wu * 8
    img_h = hu * 8
    img = Image.new("RGBA", (img_w, img_h), (0, 0, 0, 0))

    ref_idx = 0
    for col in range(wu):
        mask = bitmask[col] if col < len(bitmask) else 0
        for row in range(hu):
            if mask & (1 << row):
                if ref_idx < len(refs):
                    tile_grid = decode_tile_8x8(pixel_data, refs[ref_idx])
                    for py in range(8):
                        for px in range(8):
                            ci = tile_grid[py][px]
                            x = col * 8 + px
                            y = row * 8 + py
                            if x < img_w and y < img_h:
                                img.putpixel((x, y), rgba_pal[ci])
                    ref_idx += 1

    return img


def render_sprite_png(
    td: TileDescriptor,
    pixel_data: bytes,
    palette: Palette,
) -> Optional[bytes]:
    """Render a sprite as PNG bytes."""
    import io
    img = render_sprite(td, pixel_data, palette)
    if img is None:
        return None
    buf = io.BytesIO()
    img.save(buf, format="PNG")
    return buf.getvalue()


# ---------------------------------------------------------------------------
# Character pair helper
# ---------------------------------------------------------------------------

@dataclass
class CharacterData:
    """Combined PAL + UNI data for one character."""
    char_index: int
    pal_file: PALFile
    uni_file: UNIFile
    pal_path: str
    uni_path: str


def load_character(pal_path: str, uni_path: str, char_index: int = 0) -> CharacterData:
    """Load a character's PAL + UNI pair."""
    with open(pal_path, "rb") as f:
        pal_data = f.read()
    with open(uni_path, "rb") as f:
        uni_data = f.read()

    return CharacterData(
        char_index=char_index,
        pal_file=PALFile.parse(pal_data),
        uni_file=UNIFile.parse(uni_data),
        pal_path=pal_path,
        uni_path=uni_path,
    )


if __name__ == "__main__":
    import sys

    pal_path = sys.argv[1] if len(sys.argv) > 1 else "fs_extracted/0003_0000.PAL"
    uni_path = sys.argv[2] if len(sys.argv) > 2 else "fs_extracted/0004_0000.UNI"

    char = load_character(pal_path, uni_path)
    pal = char.pal_file
    uni = char.uni_file

    print("=== PAL File ===")
    print("  Palettes: %d" % len(pal.palettes))
    print("  Palette 0 colors (RGBA):")
    for i, c in enumerate(pal.palettes[0].to_rgba()):
        print("    Color %2d: R=%3d G=%3d B=%3d A=%3d" % (i, c[0], c[1], c[2], c[3]))

    print("\n=== UNI File ===")
    print("  Size: %d bytes" % len(uni.raw_data))
    print("  Sections: %d" % len(uni.sections))
    for sid in sorted(uni.sections):
        s = uni.sections[sid]
        print("    Section %2d: offset=0x%06X size=%d" % (sid, s.offset, s.size))

    if uni.sosb_13:
        print("  SOSB 13: %d pages" % uni.sosb_13.entry_count)
    if uni.sosb_15:
        print("  SOSB 15: %d pages" % uni.sosb_15.entry_count)
    print("  Tile descriptors: %d" % len(uni.tile_descriptors))
    print("  Frame offsets: %d" % len(uni.frame_offsets))

    # Render first few sprites
    if 22 in uni.sections and uni.tile_descriptors:
        s22 = uni.sections[22]
        print("\n  Rendering first sprites from %d tile descriptors..." % len(uni.tile_descriptors))
        rendered = 0
        for td in uni.tile_descriptors[:8]:
            img = render_sprite(td, s22.data, pal.palettes[0])
            if img:
                out_path = "sprite_td%04d.png" % td.index
                img.save(out_path)
                print("    TD %d: %dx%d -> %s" % (td.index, img.width, img.height, out_path))
                rendered += 1
        print("  Rendered %d sprites." % rendered)
