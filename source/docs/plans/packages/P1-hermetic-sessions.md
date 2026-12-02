# P1. Hermetic sessions (size M)

**State:** in progress. **Holder:** Windows (Mac backup). Tasks 2, 4 and 5 are implemented
([v2 report](../../research/runtime/arcade-session-v2-2026-11-13.md),
[settings report](../../research/runtime/arcade-session-isolation-2026-11-13.md));
The Mac/Linux portion of task 1 is matched; tasks 3 and 6 are implemented for
this bounded capture, while Windows and full-session coverage remain. The first two
Linux attempts omitted the AW ROM because the runner did not export
`KOFXI_DECRYPTED_DIR`, so their `scene=0` results are invalid as fidelity
evidence. The fixed runner completed the session with all frame events equal
and overlapping hash samples equal. See the
[corrected replay report](../../research/runtime/p1-rom-path-fix-cross-platform-replay-2026-11-15.md).

Windows progress (16-nov): current Vulkan/SDL3 build and VBlank hash sampling
are verified; the user's 24,000-frame capture replays identically in Windows,
but ends at Shion without a KO anchor. The partial gate passes 6/7 anchors.
The opt-in host cheat `damage1x8` also replays the captured inputs headlessly
through a P1 win and into bout 2 (bounded to 16,000 frames); this training
intervention does not replace a manual KO/result capture or establish P1
acceptance. The initial low-health-cap + boost trial is discarded because the
cap write was counted as damage; this interaction is now excluded. See the
[Windows report](../../research/runtime/p1-windows-script-smoke-2026-11-16.md)
and [Windows host queue](../status/windows.md).

Update: the user subsequently supplied manual capture
`win-p1-full-20261116T220300-78adfc` (3,276 frames, `damage1x8,cpustop`).
It records a P2 KO at frame 1840, the result scene at 2809 and the next bout
at 3064. Its capture-local `expected.json` now passes the strict gate with all
7/7 anchors and 7 state-hash checkpoints. No further interactive play is
needed. Windows headless replay
`20261117T011736.077379Z` completed with all 3,276 frame events and all 3,276
hash lines identical to the recording; the strict gate passes on the replay.
The local Windows portion is verified. P1 remains open until this same
settings-complete session is replayed and compared on macOS arm64 and Linux
x86-64, per task 7 and the package's Done-when criteria. Because the full
capture is ignored by Git and cannot be copied out-of-band, a minimal portable
fixture is now tracked at
[`tests/data/arcade-p1-damage1x8-20261116/`](../../../tests/data/arcade-p1-damage1x8-20261116/README.md).
It retains the exact input stream and expected gate, while omitting generated
logs, per-frame hashes and other replay outputs.
The fixture was itself replayed locally from its tracked path:
3,276/3,276 frame events and hash lines match the source capture, and the
strict expected gate passes 7/7 anchors. Cross-platform macOS/Linux runs are
the remaining P1 work.

Local session checks passed (15-nov): 27 tests in `tests/test_arcade_session.py`,
10 in `scripts/test_recomp_arcade_capture.py` and 19 in
`scripts/test_check_arcade_expected.py`, covering schema/settings isolation,
ROM-path export, cheat-environment replay/fail-closed validation, input-log
validation, credit-event checks and the replay gate.
These do not replace Windows replay or complete P1 acceptance. See the
[corrected replay report](../../research/runtime/p1-rom-path-fix-cross-platform-replay-2026-11-15.md).

Task 1 has a fresh settings-complete macOS capture through the opening of the
first fight: [`mac-p1-v2-20261114T221149`](../../research/runtime/p1-macos-capture-2026-11-14.md).
The corrected Docker-preset Linux replay reaches the same 19,010 frames,
27-scene-transition chain and opening-fight state as macOS. All event rows and
all four common-frame hash components match. The earlier `scene=0` and 58
unmapped `0xa05f70xx` findings were caused by the missing runtime ROM path.
The capture-local [`expected.json`](../../../artifacts/arcade-runs/mac-p1-v2-20261114T221149/expected.json)
and fail-closed replay gate are now implemented. The gate accepts this bounded
capture with 3 observed anchors and reports 4 explicitly unobserved anchors.
An inventory found no full fight recording; the only 24,000-frame source is
legacy v1-converted data without settings provenance, events or hashes, and
must not be promoted as evidence. A new manual macOS capture through KO/result
and a Windows x86-64 replay are required. The original runner also stripped
`KOFXI_CHEATS`/`KOFXI_CHEATS_FILE`, so it did not represent the user's
accelerated setup; explicit `KOFXI_CHEATS` tokens are now preserved/recorded,
and the mutable-file form is rejected. A one-command
`make recomp-arcade-record-p1` target is available for the new manual capture.
See the
[expected/gate report](../../research/runtime/p1-expected-replay-gate-2026-11-15.md)
and [capture availability report](../../research/runtime/p1-full-fight-capture-availability-2026-11-15.md).

Part of the [plan maestro](../plan-maestro-decomp-port.md). Edit this file in place; dated results go to reports and get one line in the [changelog](../CHANGELOG.md).


**Goal.** A recorded session reproduces from a clean checkout on every supported system, with no file outside git except the user's ROM.

**Why now.** It is the single cause behind two "external" blockers: R01 criteria 3 and 4 are Mac-only because the recording does not replay elsewhere, and the independent reference needs identical inputs and initial state.

**Tasks.**

1. **Record a settings-complete Arcade session and diagnose the Linux replay.** Re-record the known-working Arcade run on macOS with the current v2 runner, settings snapshot, `events.ndjson`, frame-0 hashes and button map; replay that exact capture on Linux and compare the first differing frame, event/scene chain, and effective mode. Do not reuse the old converted `r01-manual-20261109-02`: it has no settings snapshot or original button-map provenance and no saved Mac events/hash. Check whether the reported `0xa05f70xx` accesses occur in the new capture. Use the [prepared recording recipe](../../research/runtime/p1-macos-capture-recipe-2026-11-14.md).
2. **Session format version 2** in `scripts/run_recomp_arcade.py`:
   - inputs keep one row per frame, but `session.json` gains `button_map` (name to bit, taken from `recomp/devices/aw_input.h`: `start`, `up`, `down`, `left`, `right`, `lp`, `hp`, `blowback`, `lk`, `hk`, `coin`, `service`, `test`) so a reader never depends on a build's bit order;
   - paths relative to the repository; no absolute user paths;
   - `initial_state`: flash descriptors and RTC seed, launcher mode, `game_mode=arcade`, plus a session-local `settings-initial.txt` (`mode=arcade`) and SHA-256; other system-menu fields use the binary's compiled defaults. Audio is on or off;
   - `environment`: every `KOFXI_*` variable that was set;
   - `identity`: repository commit, submodule commit, patch series hash, binary hash. The binary hash is informational: a replay on another build is normal, not an exception that needs `--allow-binary-mismatch`.
3. **Expected results beside the session.** `expected.json`: implemented for the bounded capture with the exact scene chain, 3 observed anchors, 4 explicit gaps, and 31 state-hash checkpoints. Extend when a full round is captured.
   - **Credit event: implemented, not compiled** ([report](../../research/runtime/p1-credit-event-schema-2026-11-15.md)). Frame events carry `credits` (source counters `0x8C38C542/544/546` plus copies). The gate supports `previous_equals` edge checks, and `--print-credit-anchor` derives the `credit_accepted` anchor from a run. `make recomp-arcade-record-p1` passes `--require-credit-events`, which refuses a binary without the field before play starts. **Before the next capture, rebuild the runtime on the Mac** (`make recomp-build`); that build is also the first compile check of the change.
   - **Still open:** `control_enabled` has no observable yet. Define it from fields already in the capture (for example, the first P1 input that changes fighter action or position after the fight starts) so the full gate can pass without re-recording. `ko_events` and `result` are missing in the current capture only because it ends early.
4. **Converter** from version 1 to version 2 for the existing session, and for any older session whose inputs can still be recovered. It never invents missing settings; such sessions require a new recording before replay.
5. **Replay isolation.** Use an empty save directory and a writable settings file copied from the hashed `initial_state.settings_file` snapshot. Never read the user's `save/` or `settings.txt`; fail closed on a legacy session without settings provenance.
6. **Test.** Replay gate implemented as `scripts/check_arcade_expected.py`; it compares scene chain, observed anchors and state hashes and fails closed on missing/different required evidence. `--require-complete-anchors` fails while any expected anchor is explicitly unobserved. Current capture passes only within its declared scope.
7. **Cross-platform run.** Replay on macOS arm64, Linux x86-64 and Windows x86-64 and compare the three hash streams.

**Done when.** From a clean checkout plus the ROM, the Arcade session reaches combat on all three systems, matches `expected.json`, and the hash streams are identical. If they are not identical, the first differing frame is explained in a report and the session is accepted on a declared domain instead (see risk). Current capture is bounded before the KO/result; do not claim completion.

**Risks and fallback.** Host floating point or compiler differences may make full-RAM hashes differ across systems even with correct logic. Fallback: keep full equality per system, and compare across systems on a logical-state hash (teams, actors, scene, clock, RNG state). That difference is then a finding for P2, not a failure of P1.
