# P1: credit event in the Arcade session schema (15-nov-2026)

**Artifacts:** recipe only. No runtime was built or run, and no new capture was made.

## Why

The `credit_accepted` anchor of the bounded P1 capture is `not_observed`: `events.ndjson` had no credit field, so `check_arcade_expected.py --require-complete-anchors` would fail even on a full-fight capture. The fix had to land before the new manual macOS recording, so that recording does not have to be repeated ([audit](../../reports/auditoria-plan-maestro-2026-11-15.md), finding 7).

## Change

1. **Runtime (`recomp/devices/versus.cpp`, Arcade frame event).** Each `kind:"frame"` row gains a read-only field:
   `"credits":{"p1":u16@0x8C369660,"p2":u16@0x8C369662,"slot3":u16@0x8C369664,"source":[u16@0x8C38C542,u16@0x8C38C544,u16@0x8C38C546]}`.
   The `source` counters are the authoritative ones. `fn_8c0d4784` → `fn_8c0f6f24` copies the block at `0x8C38C538` to `0x8C369656` every frame, so `p1`, `p2` and `slot3` are copies, and `slot3` = `0x0300 | credits`. The addresses and the copy relation were measured in [rematch observations §1](rematch-menu-observaciones-2026-11-13.md) and [rematch KO entry](rematch-ko-entry-2026-11-12.md). The change only adds reads: no guest state or hash input changes.
2. **Gate (`scripts/check_arcade_expected.py`).**
   - **`previous_equals` check:** the field must have that value on `frame - 1`. This turns an anchor into an edge (`0 → 1`) rather than a level. It fails closed if the previous frame or the field is missing.
   - **`derive_credit_anchor(frames)`:** finds the first increase of `credits.source[0]` or `[1]` and returns a ready-to-paste `credit_accepted` anchor. A decrease (continue consumed) is ignored. It fails closed if any frame lacks the field.
   - **CLI:** `--print-credit-anchor --run DIR` prints that anchor. `--expected` is now required only without this flag.
3. **Runner (`scripts/run_recomp_arcade.py`).**
   - **`--require-credit-events`:** before launch, checks that the binary contains the format string `"credits":{"p1":`. A stale binary therefore fails before any manual play.
   - **After the run:** sets `session.json` → `credit_events` and marks the session `failed` if any frame row lacks `credits.source`.
   - `make recomp-arcade-record-p1` now passes this flag.

## Results

| Check | Result |
|---|---|
| `printf` specifiers vs arguments of the frame event (script count) | 41 = 41; the six new values sit after `result.gate` |
| `python3 -m unittest tests/test_arcade_session.py` | 27 OK |
| `python3 -m unittest scripts/test_recomp_arcade_capture.py` | 10 OK (6 new) |
| `python3 -m unittest scripts/test_check_arcade_expected.py` | 19 OK (11 new: edge pass, level-without-edge fail, missing previous frame, legacy capture without field, derivation P1/P2, consumption ignored, round trip, CLI pass and fail) |
| Comparator, state-hash, override-identity and evidence-schema tests | OK |
| Existing bounded gate (Mac expected vs Linux fixed-runner replay) | still PASS, 3 observed and 4 unobserved |
| `--print-credit-anchor` on the existing Mac capture | FAIL as designed: "predates credit events" |

## Limits

- **The C++ change was not compiled.** This host has no C++ compiler and no disk headroom. The first `make recomp-build` on the Mac (or a bounded Docker build) is the compile check. The format string was checked by script, not by a compiler.
- **The value semantics are not yet observed with this field.** The addresses come from the rematch measurements on a replay of `r01-manual-20261109-02` and from Versus. The first new capture must confirm that `source[0]` rises when the coin is accepted in Arcade.
- **`control_enabled` still has no observable.** No guest flag for "control enabled" has been identified. With the current fields, a full-fight capture can satisfy `credit_accepted`. `ko_events` (team and fighter health) and `result` (`result.side_bits/rank/gate`) look derivable from fields that already exist, but this is not yet verified on a capture. Either way, `--require-complete-anchors` will still fail on `control_enabled` until it is defined from existing fields or a new one is added. It can be defined from fields already in the capture (for example, the first frame where P1 input changes fighter action or position after the fight starts), so no re-recording is needed for it.
- The existing `expected.json` of `mac-p1-v2-20261114T221149` keeps its `not_observed` reason. It remains true for that capture.
