# P1 full-fight capture availability check (15-nov-2026)

## Inventory result

The current expected capture does **not** represent the user's accelerated
cheat setup. At the recording commit (`4ac4fd2`), `scripts/run_recomp_arcade.py`
copied the shell environment and removed every `KOFXI_*` variable not in
`PRESERVED_ENV`; neither `KOFXI_CHEATS` nor `KOFXI_CHEATS_FILE` was allowlisted.
The runtime initializes cheats from those variables, and the session's
`instrumentation_environment`/`environment` contain neither. Thus
`time10`/`cpustop`, if supplied through those env vars, were stripped before
launch. `settings-initial.txt` only says `mode=arcade`; it is not a snapshot of
the cheat environment. The Mac/Linux matching evidence is consequently for
the runner's no-environment-cheats Arcade session, not the user's intended
accelerated setup.

Read-only inventory of `artifacts/arcade-runs/*/session.json` found one
settings-complete v2 Arcade recording:
`mac-p1-v2-20261114T221149`. It has 19,010 frames, `events.ndjson`,
`state-hash.txt` and `settings-initial.txt`; its frame stream ends in
`scene=0x03020303` during the opening of fight 1. Its `expected.json` correctly
marks credit/control, KO and result coverage as absent.

The only 24,000-frame Arcade recording is
`r01-manual-20261109-02`, converted from `arcade-session-v1`. It has
`inputs.csv`, but has **no** `events.ndjson`, `state-hash.txt`,
`settings-initial.txt` or `initial_state.settings_file` descriptor. The current
replay runner deliberately fails closed on this missing settings provenance;
the P1 plan says not to upgrade it as a substitute for a new recording. It
cannot supply trustworthy event anchors or expected hashes. Other Arcade
directories are replays derived from the 19,010-frame source, not longer
recordings.

No full fight-to-KO/result source capture is therefore available in this
workspace. Inputs cannot be invented or extended synthetically and then
represented as an observed manual Arcade session. Do not change the current
expected anchors to `observed` based on scene names or on the legacy input file.

## Required capture and follow-up

A person with the working macOS windowed build and controller must make a new
v2 recording, passing the cheat tokens explicitly and continuing through the
first KO and result screen. The runner now preserves and records
`KOFXI_CHEATS`; use the user's complete actual token list (the example below
uses the two mentioned accelerators):

```bash
make recomp-arcade-record-p1 ARCADE_P1_CHEATS=time10,cpustop
```

This Make target creates a timestamped output directory, enables full
per-frame state hashes, and uses the existing windowed binary without starting
a build. Change `ARCADE_P1_CHEATS` to the exact complete token list if needed.
The equivalent direct runner invocation is available in the repository
history/report if troubleshooting is necessary.

Do not use `KOFXI_CHEATS_FILE` for this capture: live mutable files are not yet
snapshotted and the runner now rejects them instead of silently dropping them.
After recording, verify the exact `KOFXI_CHEATS` string appears in both
`session.json`'s `instrumentation_environment` and `environment`.

Use a new output directory; do not reuse the prior recording. Play through the
KO and result before closing the window. Verify `session.json` is v2 and
complete, `initial_state.settings_file` exists, and `events.ndjson`,
`inputs.csv`, and `state-hash.txt` are present. Then make the directory
available in the repository workspace. Once that user-operated capture exists,
extend expected anchors only from its event rows, run the gate on its source
capture and corrected Linux replay, and arrange Windows replay on a Windows
x86-64 host.

This is a manual-input dependency, not a build/storage blocker. No game session
was launched, no synthetic continuation was created, and no Windows host is
available in this workspace. P1 remains open.
