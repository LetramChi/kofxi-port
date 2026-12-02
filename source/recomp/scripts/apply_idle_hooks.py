#!/usr/bin/env python3
"""Insert the idle-skip hooks (recomp/devices/kofxi_idle.cpp) into the translated KOF XI unit.

Runs between dream-translate and split_generated_unit.py. Every insertion point must exist exactly
once inside its function; anything else (a different payload or translator) is a hard error.
"""

import argparse
from pathlib import Path

DECLARATIONS = (
    "bool kofxi_idle_head(dream::sh4::Ctx& c, dream::Memory& m);\n"
    "void kofxi_idle_tick_time(dream::sh4::Ctx& c);\n"
    "void kofxi_idle_tick(dream::sh4::Ctx& c);\n"
    "void kofxi_frame_point(dream::sh4::Ctx& c, dream::Memory& m);\n"
    "void kofxi_idle_unmask(dream::sh4::Ctx& c);\n"
)

# (function, label line, inserted line)
HOOKS = [
    ("fn_8c023240", "L_8c02324c:\n", "    kofxi_idle_head(c, m);\n"),
    ("fn_8c023040", "L_8c02307a:;\n", "    kofxi_idle_tick(c);\n"),
    ("timer_get_ticks", "L_8c021dfe:\n", "    kofxi_idle_tick_time(c);\n"),
    ("fn_8c023128", "L_8c023128:\n", "    kofxi_frame_point(c, m);\n"),
    ("fn_8c023128", "L_8c02314e:;\n", "    kofxi_idle_unmask(c);\n"),
]


def apply(source: str) -> str:
    anchor = "namespace dream::gen {\n"
    if source.count(anchor) != 1:
        raise SystemExit("apply_idle_hooks: namespace anchor not found exactly once")
    if "kofxi_idle_head" in source:
        raise SystemExit("apply_idle_hooks: unit already hooked")
    source = source.replace(anchor, DECLARATIONS + anchor)
    for function, label, line in HOOKS:
        head = f"static void {function}__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {{\n"
        if source.count(head) != 1:
            raise SystemExit(f"apply_idle_hooks: {function} not found exactly once")
        start = source.index(head)
        end = source.index("\n}\n", start)
        body = source[start:end]
        if body.count(label) != 1:
            raise SystemExit(f"apply_idle_hooks: label {label.strip()} not unique in {function}")
        source = source[:start] + body.replace(label, label + line) + source[end:]
    return source


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    result = apply(args.source.read_text())
    if not args.output.exists() or args.output.read_text() != result:
        args.output.write_text(result)


if __name__ == "__main__":
    main()
