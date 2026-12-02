# P1 session schema: local regression check (14-nov-2026)

## Recipe and result

```sh
python3 tests/test_arcade_session.py
```

Result: **22 tests passed** in 0.065 s. The suite exercises the session runner's settings snapshot/isolation helpers, v1-to-v2 conversion, session-v2 validation and the tracked converted session's metadata.

## Limits

This is a Python-only schema/helper test; it did not launch `kofxi_boot`, replay inputs, inspect a Mac event/hash capture, or build C++. It does not implement P1 task 3 (`expected.json`) or establish P1 cross-platform replay. The tracked v1 session still lacks recorded settings provenance and Mac `events.ndjson`/frame-0 hashes, as detailed in the [current prerequisite review](p1-linux-scene0-prereq-2026-11-14.md). Tasks 1, 3, 6 and 7 remain open.
