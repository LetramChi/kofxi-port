# Quick-win progress: C0, P3 and C1 (13-nov-2026)

## C0 task 3: runtime evidence address maps

Five multi-address A029 reports now expose `addresses` as an explicit
`address -> {entries, returns}` map. Their 13 indexed function references carry
updated report SHA-256 values. Counter assignments are explicit in the reports:
address-suffixed counter names map directly; the unsuffixed context counter is
anchored by the report's selected override log; the event-dispatch report also
identifies the `0A2060` dispatcher call site. No counter validation was relaxed.

`generate_function_manifest.py` now requires the explicit map for multi-address
reports, selects the exact address row, and keeps the flat single-address schema
for older reports. Five new tests cover exact selection, missing addresses,
ambiguous legacy lists, invalid counters and the single-address form. A direct
validation checked all 22 indexed evidence references, each digest and each
counter record. The existing split-inventory tests cover that the generated plus
hand overlay merge reproduces `function_manifest.json`; the full inventory
generator was not run in this session.

C0 task 3 is complete. C0 task 4 (reconciled Ghidra export) remains; C0's full
acceptance still requires a complete generator run and overlay byte-identity
check.

## P3 task 1: no-interpreter presets

Added Linux x86-64, Windows x86-64 and macOS arm64 no-interpreter configure and
build presets. Each inherits its platform's existing release preset, sets
`DREAM_DEV_INTERPRETER=OFF`, and uses a separate build directory. Python parsed
the preset file and checked all three inheritance/flag/build-preset pairs.

CMake is not installed on this workstation, so CMake's own preset listing,
configuration and build were not exercised. P3 runtime acceptance (hard unresolved
target errors and the three-platform corpus) remains open. Package state is
preparation, not done.

## C1: evidence readiness audit

The hand overlay contains 349 `c_written` functions: 298 marked `compared`, 47
`integrated_runtime`, and 22 `accepted_scenario`; none has a tier or per-function
evidence field assigned. The generated inventory sample records unresolved call
sites, but does not itself establish IRQ poll points, blocking calls, non-local
returns, or which verifier checks were exercised. Assigning T1/T2/T3 from these
aggregate counts would invent coverage. Tier assignment remains open pending an
address-level join between function properties and existing verifier evidence.

## P1 replay isolation finding

The recorder isolates `KOFXI_SAVE_DIR`, but the launcher command includes neither
`--mode` nor `--settings`. The patched boot parser loads `settings.txt` from the
per-user default path unless `--settings` is supplied; the loaded mode can affect
the launcher when `--mode` is absent. The converted v1 session did not record
those settings, so its original effective mode cannot be recovered from the
session metadata. Do not claim hermetic replay or silently substitute defaults;
P1 task 1 must recover the intended initial mode/settings or a new controlled
recording must establish them before task 5 can be verified.

## Verification and limits

- `python3 -m unittest discover -s tests -p 'test_runtime_evidence_schema.py' -v`: 6 passed.
- `python3 -m unittest discover -s tests -q`: 132 passed, 3 skipped.
- Direct check: all 22 runtime index records match report SHA-256 and address-specific counters.
- Preset JSON/inheritance/build-pair assertions: passed.
- CMake configuration/build not run: CMake is not installed on this workstation.
