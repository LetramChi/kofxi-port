# P1 local session checks (15-nov-2026)

## Result

Two Python-only checks passed without launching the emulator or building C++:

```text
TMPDIR=/media/sda1 PYTHONDONTWRITEBYTECODE=1 python3 -B tests/test_arcade_session.py
Ran 22 tests in 0.188s — OK

TMPDIR=/media/sda1 PYTHONDONTWRITEBYTECODE=1 python3 -B scripts/test_recomp_arcade_capture.py
Ran 4 tests in 0.035s — OK
```

The first covers the v2 session schema, button map, settings isolation, converter, and recorded-session metadata. The second checks input-log validation before replay (contiguous frames, field ranges, and malformed rows). Temporary test files used `/media/sda1` rather than the full session-runtime `/` and were cleaned by the tests.

## Limits

These are local schema/input checks only. They do not test a running emulator, produce a Mac recording, verify `events.ndjson` or frame-0 hashes, replay on Linux, or establish cross-platform acceptance. The sole checked-in Arcade capture remains the converted recording without original settings provenance and Mac events/hash. P1 remains in progress.
