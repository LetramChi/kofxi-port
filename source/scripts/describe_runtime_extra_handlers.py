#!/usr/bin/env python3
"""Describe the recovered Section 10 handlers.

The low-nibble table is indexed by the xflags word.  The widths below are
recovered from live tables and return values in the SH-4 disassembly.  This is
a provenance aid, not a decoder.
"""
from __future__ import annotations

import struct

HANDLERS = (
    (0x0000, 0, "—", "no payload"),
    (0x0001, 0, "0x8C083966", "clear channel fields; flag 1"),
    (0x0002, 2, "0x8C0839E8", "s16 raw -> +0x28/+0x2c; flag 1"),
    (0x0003, 2, "0x8C083A70", "s16 x256 -> +0x18/+0x1c; flag 1"),
    (0x0004, 4, "0x8C083AFC", "s16 x256 -> +0x18/+0x1c; second s16 x16 -> +0x20/+0x24"),
    (0x0005, 2, "0x8C083B9C", "s16 x16 -> +0x20/+0x24; flag 1"),
    (0x0006, 4, "0x8C083C20", "s16 x256 and u16 x2 -> 0x8C0840FA; flag 2"),
    (0x0007, 2, "0x8C083CF2", "u16 -> salida +0x40/+0x44 según eje"),
    (0x0008, 2, "0x8C083D80", "s16 -> +0x40/+0x44; flag 8"),
    (0x0009, 2, "0x8C083E0E", "arithmetic s16 >>8 -> +0x28/+0x2c; flag 1"),
    (0x000A, 4, "0x8C083EA4", "s16 x256; second s16 >>8 to +0x58/+0x5a; flag 16"),
    (0x000B, 6, "0x8C083F64", "s16 x256, s16 x16, third s16 >>8 to +0x58/+0x5a; flag 16"),
    (0x000C, 0, "0x8C084C14", "no external payload/effects; original stack writes retained by regs API"),
    (0x000D, 0, "0x8C084C2E", "1.0f bits at +0/+4, zero +8/+12 and +16/+20; FPU ABI pending"),
    (0x000E, 2, "0x8C084C86", "u8.8 -> float via initial pool target 0x8C095110; FPU/callee contract pending"),
    (0x000F, 4, "0x8C084D02", "two s16 x4 -> +8/+12 and +16/+20; no helper calls"),
)

HANDLER_WIDTH = {nibble: width for nibble, width, _, _ in HANDLERS}

HANDLER_SEMANTICS = {
    1: "clear selected channel fields; flag 1",
    2: "s16 raw -> +0x28/+0x2c; flag 1",
    3: "s16 x256 -> +0x18/+0x1c; clears +0x28/+0x2c and +0x20/+0x24",
    4: "s16 x256 -> +0x18/+0x1c; second s16 x16 -> +0x20/+0x24",
    5: "s16 x16 -> +0x20/+0x24; flag 1",
    6: "2 u16 -> transformación relativa al actor vía 0x8C0840FA",
    7: "u16 -> salida +0x40/+0x44 según eje",
}

# Recovered from live memory in the current executable.  Addresses identify
# dispatch entries only; contract/acceptance scope is recorded separately in
# docs/research/runtime/uni-nibble*-2026-10-23 reports.
LIVE_TABLES = {
    "primary/continuation": {
        "literal": 0x8C083350, "table": 0x8C12A850,
        "entries": ((0x8C084E7C, 0), (0x8C084E96, 0), (0x8C084EF0, 0),
                    (0x8C084F4A, 0), (0x8C084FA4, 0), (0x8C085000, 2),
                    (0x8C08506C, 2), (0x8C0850D0, 4), (0x8C085160, 4),
                    (0x8C085234, 4), (0x8C0852A2, 6), (0x8C0853D6, 6),
                    (0x8C08544C, 6), (0x8C084E7C, 0), (0x8C084E96, 0),
                    (0x8C084EF0, 0)),
    },
    "low-nibble": {
        "literal": 0x8C0833F4, "table": 0x8C12A7E0,
        "entries": ((0x8C08394C, 0), (0x8C083966, 0), (0x8C0839E8, 2),
                    (0x8C083A70, 2), (0x8C083AFC, 4), (0x8C083B9C, 2),
                    (0x8C083C20, 4), (0x8C083CF2, 2), (0x8C083D80, 2),
                    (0x8C083E0E, 2), (0x8C083EA4, 4), (0x8C083F64, 6),
                    (0x8C084C14, 0), (0x8C084C2E, 0), (0x8C084C86, 2),
                    (0x8C084D02, 4)),
    },
}

# Direct writes visible in the handler bodies.  These are deliberately coarse:
# some handlers use an indexed offset and one calls a helper, so this is not a
# semantic decoder and does not claim to describe transitive effects.
DIRECT_OUTPUT_FIELDS = {
    "low-nibble 1": (0x8C083966, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble 2": (0x8C0839E8, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble 3": (0x8C083A70, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble 4": (0x8C083AFC, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble 5": (0x8C083B9C, "+32,+36,+40,+44,+52,+56"),
    "low-nibble 6": (0x8C083C20, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble 7": (0x8C083CF2, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble 8": (0x8C083D80, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble 9": (0x8C083E0E, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble A": (0x8C083EA4, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble B": (0x8C083F64, "+24,+28,+32,+36,+40,+44,+52,+56"),
    "low-nibble E": (0x8C084C86, "+8,+12,+16,+20; helper call"),
    "low-nibble F": (0x8C084D02, "+8,+12,+16,+20; two signed16 x4, no helper calls"),
}

# The primary table is different: its handlers populate a compact
# box-shaped output record at r5+1..r5+14.  The exact field meanings and the
# later copy into the player matrix still need runtime confirmation.
PRIMARY_EFFECTS = {
    0: "no-op",
    1: "clear box-shaped output record (variant 1)",
    2: "emit fixed box-shaped template (boxID 1)",
    3: "emit fixed box-shaped template (boxID 2)",
    4: "emit fixed box-shaped template (boxID 3)",
    5: "read u16; emit box-shaped record (boxID 1)",
    6: "read u16; emit box-shaped record (boxID 2)",
    7: "read 2 u16; emit box-shaped record (boxID 3)",
    8: "read 2 u16; emit box-shaped record (boxID 1)",
    9: "read 2 u16; emit box-shaped record (boxID 2)",
    0xA: "read 2 u16; emit box-shaped record (boxID 1)",
    0xB: "read 3 u16; emit box-shaped record (boxID 2)",
    0xC: "read 3 u16; emit box-shaped record (boxID 3)",
    0xD: "alias of primary entry 0",
    0xE: "alias of primary entry 1",
    0xF: "alias of primary entry 2",
}

# High-bit units are separate from the three low-nibble handlers.  Each unit is
# four bytes and the readers CHAIN: the 0x4000 reader repeats while the second
# u16 of the unit just consumed has bit 0x2000 set, and the 0x8000 reader
# repeats while its second u16 has bit 0x8000 set (uni_decode_animation,
# decomp/kofxi/src/uni.c:4019-4037).  The helpers register values in global
# indexed tables; this is not a direct write to player+0x314.
HIGH_UNITS = {
    0x4000: (0x8C08344C, 0x8C082408,
             "two u16 -> 12B queue; chain while second u16 & 0x2000; drained by 0x8C0824B8 -> 0x8C0C6338"),
    0x8000: (0x8C083516, 0x8C082528,
             "two u16 packed -> 8B queue; chain while second u16 & 0x8000; drained by 0x8C08258C -> 0x8C0A2060"),
}


def handler_length(xflags: int) -> int:
    """Return bytes consumed by the two low-nibble handlers.

    The runtime dispatches **two** low nibbles, in this order: bits 4-7
    first, then bits 0-3 (``decomp/kofxi/src/uni.c:4062-4074``).  The bits
    8-11 are NOT a third nibble: 0x4000 and 0x8000 are two independent
    high-bit units with their own readers.
    """
    return (HANDLER_WIDTH[(xflags >> 4) & 0xF] + HANDLER_WIDTH[xflags & 0xF])


def total_length(xflags: int) -> int:
    """Return the minimum recovered total, including the first high-bit units.

    A payload is required to count any continuation units chained after the
    first 0x4000/0x8000 unit, so this is a lower bound; callers that have raw
    bytes should use ``payload_layout``.
    """
    return handler_length(xflags) + sum(
        4 for flag in (0x4000, 0x8000) if xflags & flag)


def payload_layout(xflags: int, payload: bytes | None = None) -> list[tuple[str, int, int, str]]:
    """Return the recovered cursor layout as (unit, offset, size, hex).

    The high-bit readers chain: 0x4000 repeats while the consumed unit's second
    u16 has bit 0x2000, and 0x8000 repeats while its second u16 has bit 0x8000
    (``uni_decode_animation``, ``decomp/kofxi/src/uni.c:4019-4037``).  Each
    chained unit is reported as ``high-0x....-chain``.
    """
    cursor = 0
    layout = []
    # Bits 4-7 first, then bits 0-3: that is the order the runtime uses.
    for shift in (4, 0):
        nibble = (xflags >> shift) & 0xF
        size = HANDLER_WIDTH[nibble]
        if size:
            raw = payload[cursor:cursor + size].hex(" ") if payload is not None else ""
            layout.append((f"nibble-{nibble:X}", cursor, size, raw))
            cursor += size
    for flag, chain_mask in ((0x4000, 0x2000), (0x8000, 0x8000)):
        if not xflags & flag:
            continue
        raw = payload[cursor:cursor + 4].hex(" ") if payload is not None else ""
        layout.append((f"high-0x{flag:04X}", cursor, 4, raw))
        cursor += 4
        if payload is None:
            continue
        # Repeat while the second u16 of the unit just consumed is flagged.
        while cursor + 4 <= len(payload):
            previous = struct.unpack_from("<H", payload, cursor - 2)[0]
            if not (previous & chain_mask):
                break
            raw = payload[cursor:cursor + 4].hex(" ")
            layout.append((f"high-0x{flag:04X}-chain", cursor, 4, raw))
            cursor += 4
    if payload is not None and cursor < len(payload):
        layout.append(("tail", cursor, len(payload) - cursor,
                       payload[cursor:].hex(" ")))
    return layout


def main() -> None:
    print("nibble width entry       conservative effect")
    for nibble, width, entry, description in HANDLERS:
        print(f"  {nibble:X}      {width:>2}   {entry:>10}  {description}")
    print("\nExamples:")
    for xflags in (0x0034, 0x8030, 0x8034, 0x8064, 0xC011):
        low = handler_length(xflags)
        extra = sum(4 for flag in (0x4000, 0x8000) if xflags & flag)
        suffix = f" (low-nibble {low} + high-unit {extra})" if extra else ""
        print(f"  0x{xflags:04X}: total {total_length(xflags)} bytes{suffix}")
    print("\nLive dispatch tables (address provenance; acceptance documented separately):")
    for name, table in LIVE_TABLES.items():
        print(f"  {name}: literal=0x{table['literal']:08X} table=0x{table['table']:08X}")
        for index, (entry, width) in enumerate(table["entries"]):
            print(f"    {index:X}: 0x{entry:08X} -> return width {width}")
    print("\nDirect output-structure writes (not player hitbox matrix writes):")
    for name, (entry, fields) in DIRECT_OUTPUT_FIELDS.items():
        print(f"  {name}: 0x{entry:08X} -> {fields}")
    print("\nPrimary-table output classification (r5+1..r5+14):")
    for index, description in PRIMARY_EFFECTS.items():
        print(f"  {index:X}: {description}")
    print("\nHigh-bit four-byte units:")
    for flag, (caller, helper, description) in HIGH_UNITS.items():
        print(f"  0x{flag:04X}: caller=0x{caller:08X} helper=0x{helper:08X} {description}")
    print("\nKnown Gato 0x8030 layouts:")
    for payload in (bytes.fromhex("00 04 0d 03 00 00"),
                    bytes.fromhex("00 01 0d 03 00 00")):
        print("  " + "; ".join(
            f"{unit}@+{offset}={size}B [{raw}]"
            for unit, offset, size, raw in payload_layout(0x8030, payload)))


if __name__ == "__main__":
    main()
