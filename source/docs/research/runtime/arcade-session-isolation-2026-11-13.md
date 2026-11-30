# Arcade replay settings isolation (13-nov-2026)

## Change

`scripts/run_recomp_arcade.py` now creates an immutable `settings-initial.txt`
snapshot and a separate runtime `settings.txt` in each session directory. The
initial file contains `mode=arcade`; other system-menu choices use the
runtime's compiled defaults, rather than importing a player's per-user file.
The runner passes `--settings <session>/settings.txt` for record and replay and
stores the snapshot filename, SHA-256 and `game_mode: arcade` in `initial_state`.
The runtime file may be changed by the menu without changing the recorded initial
snapshot. `KOFXI_SAVE_DIR` remains session-local.

An earlier smoke run showed that `--mode arcade` is rejected when the capture
runtime is in a diagnostic scenario (`--mode/--launch-menu cannot override a
diagnostic scenario`). The runner therefore selects Arcade in the session-local
settings file instead of using `--mode`.

Replay verifies the settings snapshot SHA-256 and copies only that file into the
new session. V1/v2 sessions without recorded settings provenance fail closed;
the existing converted R01 session must be re-recorded before it can be replayed
with this runner. `--upgrade --force` preserves the new settings metadata when
rewriting v2 sessions and does not invent settings for v1 recordings.

## Verification

- `python3 -m unittest discover -s tests -p 'test_arcade_session.py' -v`: 22 passed.
- `python3 -m unittest discover -s tests -q`: 138 passed, 3 skipped.
- Actual record + replay smoke with the available Linux binary: both sessions
  reported `complete` at 2 frames; replay's initial-settings SHA matched and
  `game_mode` was Arcade. The runtime logged that the decrypted cartridge ROM
  was missing and reported unmapped accesses at frame 2. This verifies harness
  launch and settings-file handling only, not gameplay, scene progression or
  replay equivalence for the real Arcade corpus.
- Actual replay attempt of the existing 24,000-frame R01 session failed closed
  before creating output: `La sesión no registra settings iniciales; hay que
  regrabarla con el runner actual`.

## Remaining P1 work

The original R01 session did not capture its effective settings, so those cannot
be reconstructed without inventing evidence. A fresh full recording needs the
decrypted ROM set and a runtime build on the target platform. `expected.json`,
scene/hash comparison, cross-platform replay and the scene=0 investigation remain
open. The two-frame smoke run is not P1 acceptance.
