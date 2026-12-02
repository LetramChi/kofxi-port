#!/usr/bin/env python3
"""Assert that resolver verifier detects return, access-trace, and state faults."""
import argparse
import os
import subprocess
import sys


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verifier", required=True)
    parser.add_argument("--rom", required=True)
    parser.add_argument("--fixture")
    args = parser.parse_args()
    command = [args.verifier, args.rom]
    if args.fixture:
        command.append(args.fixture)

    for fault in ("return", "access", "state"):
        env = os.environ.copy()
        env["KOFXI_VERIFY_FAULT"] = fault
        result = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, check=False)
        if result.returncode == 0 or "SELFTEST injected " + fault not in result.stdout or "RESULT FAIL" not in result.stdout:
            print(f"FAIL fault={fault} returncode={result.returncode}\n{result.stdout}", file=sys.stderr)
            return 1
        print(f"PASS detected fault={fault} returncode={result.returncode}")
    print("RESULT PASS fault_modes=3")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
