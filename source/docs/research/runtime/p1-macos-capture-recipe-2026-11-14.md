# P1 macOS recording recipe (14-nov-2026)

## Command

From the repository root on the Mac that has the already-built windowed recomp and decrypted ROM, choose a new output directory and record at normal window pacing:

```bash
RUN=artifacts/arcade-runs/mac-p1-v2-$(date +%Y%m%dT%H%M%S)
KOFXI_STATE_HASH="$RUN/state-hash.txt" \
KOFXI_STATE_HASH_EVERY=1 \
KOFXI_STATE_HASH_FROM=0 \
python3 scripts/run_recomp_arcade.py --record --out "$RUN" --max-frames 24000
```

The timestamp makes the output path unique; `--out` fails if that directory already exists. `--record` uses the runner's default binary (`build/recomp/games/kofxi/kofxi_boot`), creates session-local save/settings state, and captures `session.json`, `inputs.csv`, and `events.ndjson`. The hash file is in the same directory. The 24,000 guest-frame cap matches the existing session's length; close the window after the useful Arcade segment if it completes sooner. Do not add `--headless`, `--unthrottled`, profiling flags, or the old user's `settings.txt`/save directory.

After recording, check that `session.json` has `version: 2`, `status: complete`, `initial_state.settings_file` and `game_mode: arcade`; `events.ndjson` is nonempty; and the first data row in `state-hash.txt` is frame `0`. Keep the complete directory together for Linux replay; do not upgrade the old converted session in place as a substitute.

## Evidence and limits

- `scripts/run_recomp_arcade.py` defaults to `build/recomp/games/kofxi/kofxi_boot`, requires `--record`, and supports `--out` and `--max-frames`.
- The runner sets `KOFXI_SAVE_DIR` and `KOFXI_ARCADE_CAPTURE_DIR` inside the new output directory and passes a session-local settings snapshot. It writes `events.ndjson` after the run.
- The runner preserves `KOFXI_STATE_HASH`, `_EVERY`, `_FROM`, and `_TO`; it starts the child with the repository root as its working directory.
- The state-hash hook currently polls `sys.spg.frames()` from a scheduler callback every 200,000 guest cycles (`register_devices.cpp:1550-1592`); it is not called synchronously by `on_vblank_out`. A `frame 0` row is useful diagnostic data, but does not prove an exact VBlank-boundary RAM sample. Capture inputs/events as usual; do not use this hash stream as a phase-exact P2 comparison until the sampling boundary is aligned. See the [P1/P2 hash-phase review](p1-p2-hash-phase-alignment-2026-11-15.md).
- `PYTHONDONTWRITEBYTECODE=1 python3 scripts/run_recomp_arcade.py --help` showed the `--record`, `--out`, `--binary`, and `--max-frames` options. This recipe was not run: the current workstation is Linux, lacks the C++ toolchain, and has no fresh Mac capture. It is a prepared command, not P1 evidence or acceptance.
