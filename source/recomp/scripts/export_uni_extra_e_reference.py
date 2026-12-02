"""Extract unchanged emitted bodies for differential builds (E/helper by default)."""
import argparse
import hashlib
import re
from pathlib import Path


def extract(text, address):
    start = text.index(f"static void fn_{address}__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {{")
    wrapper = f"void fn_{address}(Ctx& c, Memory& m) {{ fn_{address}__resume(c, m, 0); }}"
    end = text.index(wrapper, start) + len(wrapper)
    return text[start:end]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--address", action="append", help="hex address, repeatable; defaults to E/helper")
    parser.add_argument("--namespace", default="extra_e_original")
    args = parser.parse_args()
    raw = args.source.read_bytes()
    text = raw.decode("utf-8")
    addresses = args.address or ["8c095110", "8c084c86"]
    if any(not re.fullmatch(r"[0-9a-fA-F]{8}", a) for a in addresses):
        parser.error("addresses must contain exactly eight hex digits")
    if not re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", args.namespace):
        parser.error("namespace must be a C++ identifier")
    bodies = [extract(text, address.lower()) for address in addresses]
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(
        "// Generated unchanged emitted reference. Source SHA256: "
        + hashlib.sha256(raw).hexdigest()
        + f"\nnamespace {args.namespace} {{\n"
        + "using dream::sh4::Ctx; using dream::Memory; using namespace dream::sh4;\n"
        + "\n".join(bodies) + "\n}\n", encoding="utf-8")


if __name__ == "__main__":
    main()
