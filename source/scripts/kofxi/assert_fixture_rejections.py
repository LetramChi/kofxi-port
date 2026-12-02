#!/usr/bin/env python3
"""Check that malformed captured fixtures fail closed in the resolver verifier."""
import argparse
import shutil
import subprocess
import tempfile
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verifier", required=True)
    parser.add_argument("--rom", required=True)
    parser.add_argument("--fixture", required=True)
    args = parser.parse_args()
    source = Path(args.fixture)
    original = (source / "fixture.txt").read_text()
    cases = {
        "missing-object": "\n".join(line for line in original.splitlines()
                                  if not line.startswith("object ")) + "\n",
        "duplicate-object": original + next(line + "\n" for line in original.splitlines()
                                             if line.startswith("object ")),
        "unknown-directive": original + "unexpected 1 2 3\n",
        "missing-section": "\n".join(line for line in original.splitlines()
                                    if not line.startswith("section 19 ")) + "\n",
    }
    with tempfile.TemporaryDirectory(prefix="kofxi-fixture-reject-") as tmp:
        root = Path(tmp)
        for name, contents in cases.items():
            target = root / name
            shutil.copytree(source, target)
            (target / "fixture.txt").write_text(contents)
            result = subprocess.run([args.verifier, args.rom, str(target)],
                                    text=True, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, check=False)
            if result.returncode == 0 or "fixture:" not in result.stdout:
                raise SystemExit(f"FAIL malformed={name} returncode={result.returncode}\n{result.stdout}")
            print(f"PASS rejected malformed={name}")
    print(f"RESULT PASS rejected={len(cases)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
