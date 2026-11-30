#!/usr/bin/env python3
"""Split one dream-translate C++ unit into compile-sized pieces."""

import argparse
from pathlib import Path
import re


FUNCTION = re.compile(
    r"(?m)^(?:static )?void (\w+)\(Ctx& c, Memory& m"
    r"(?:, std::uint32_t resume_pc)?\)(?: \{.*)?$"
)
TABLE = re.compile(r"(?m)^const FunctionEntry kTable\[\] = \{\n")
TABLE_ROW = re.compile(r"^\s*\{[^,]+,\s*&([A-Za-z_]\w*),")


def split(source_path: Path, prefix: Path, count: int) -> None:
    source = source_path.read_text()
    functions = list(FUNCTION.finditer(source))
    if not functions or len(functions) % 2:
        raise ValueError("unexpected generated function layout")

    table_match = TABLE.search(source)
    if table_match is None:
        raise ValueError("generated function table not found")
    table_end = source.find("\n};", table_match.end())
    if table_end < 0:
        raise ValueError("generated function table is unterminated")

    # emit_unit writes one resume implementation followed by its public wrapper.
    groups = []
    for i in range(0, len(functions), 2):
        resume, wrapper = functions[i:i + 2]
        name = resume.group(1)
        if not name.endswith("__resume") or wrapper.group(1) != name[:-8]:
            raise ValueError(f"unexpected generated function pair: {name}")
        end = functions[i + 2].start() if i + 2 < len(functions) else table_match.start()
        groups.append((wrapper.group(1), source[resume.start():end]))

    # Balance contiguous function ranges by generated source size.
    parts = [[] for _ in range(count)]
    weights = [0] * count
    total = sum(len(body) for _, body in groups)
    part = 0
    for index, group in enumerate(groups):
        name, body = group
        remaining_parts = count - part
        remaining_groups = len(groups) - index
        target = (total - sum(weights[:part])) / remaining_parts
        if part < count - 1 and parts[part] and weights[part] >= target and remaining_groups >= remaining_parts:
            part += 1
        parts[part].append(group)
        weights[part] += len(body)

    table_body = source[table_match.end():table_end]
    rows_by_name = {}
    for row in table_body.splitlines(keepends=True):
        if not row.strip():
            continue
        match = TABLE_ROW.match(row)
        if match is None:
            raise ValueError("unexpected generated function table row")
        rows_by_name.setdefault(match.group(1), []).append(row)

    prologue = source[:functions[0].start()]
    suffix = source[table_end + len("\n};"):]
    prefix.parent.mkdir(parents=True, exist_ok=True)
    for part_index, groups_in_part in enumerate(parts):
        names = [name for name, _ in groups_in_part]
        resume_names = {f"{name}__resume" for name in names}
        part_prologue = "".join(
            line for line in prologue.splitlines(keepends=True)
            if not line.startswith("static void ")
            or line.split("static void ", 1)[1].split("(", 1)[0] in resume_names
        )
        rows = [row for name in names for row in rows_by_name.pop(name, [])]
        if not groups_in_part or not rows:
            raise ValueError(f"empty generated part {part_index}")
        bodies = [body for _, body in groups_in_part]
        if part_index == count - 1 and bodies[-1].endswith("\nnamespace {\n"):
            bodies[-1] = bodies[-1][:-len("\nnamespace {\n")]
        output = prefix.parent / f"{prefix.name}_{part_index:02d}.cpp"
        output.write_text(
            part_prologue
            + "".join(bodies)
            + "\nnamespace {\nconst FunctionEntry kTable[] = {\n"
            + "".join(rows)
            + "\n};"
            + suffix
        )
    if rows_by_name:
        raise ValueError(f"function table entries not assigned: {sorted(rows_by_name)[:4]}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("prefix", type=Path)
    parser.add_argument("--parts", type=int, default=16)
    args = parser.parse_args()
    if args.parts < 1:
        parser.error("--parts must be positive")
    try:
        split(args.source, args.prefix, args.parts)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
