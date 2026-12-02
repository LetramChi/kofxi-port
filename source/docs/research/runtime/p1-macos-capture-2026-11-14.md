# P1 fresh macOS Arcade capture (14-nov-2026)

## Recipe

From the repository root, with the existing windowed build:

```sh
RUN=artifacts/arcade-runs/mac-p1-v2-20261114T221149
KOFXI_STATE_HASH="$RUN/state-hash.txt" \
KOFXI_STATE_HASH_EVERY=1 \
KOFXI_STATE_HASH_FROM=0 \
python3 scripts/run_recomp_arcade.py --record --out "$RUN" --max-frames 24000
```

The run was recorded on macOS arm64 using the existing `build/recomp/games/kofxi/kofxi_boot`; no build was performed. The player manually completed character selection, reached the opening of the first fight, then closed the window. The runner reports `complete`, 19,010 captured guest frames and 32 keyframes.

## Results

- Artifact directory: `artifacts/arcade-runs/mac-p1-v2-20261114T221149` (tracked replay inputs and compact evidence).
- `session.json`: version 2, status `complete`, mode Arcade, window launcher, RTC seed 1, settings snapshot `settings-initial.txt` with SHA-256 `922377dc9a2b2e902d6f9a3f702b415cab5a19035157c84f0a9e09980dde5179`; button map and initial flash descriptors are present.
- `events.ndjson`: 19,043 lines including the header; final sample is guest frame 19,009, scene `0x03020303`, the opening fight scene.
- `inputs.csv`: present, 559,422 bytes.
- `state-hash.txt`: present; first data sample is frame 0 (`5fa5159af9c7ca1f 637a2df54e222325 ad3a10883e53f139 7ab6a128b6a22325`).
- The user set the recomp's own MASTER VOLUME to 10%. The session records audio enabled. This is not a system-volume measurement.

## Limits and next action

This recording supplies a settings-complete Mac session through the start of combat. It does not establish a complete match, populate `expected.json`, or demonstrate cross-platform reproducibility. Linux replay, first-difference analysis, and the check for `0xa05f70xx` accesses in the new capture remain outstanding. Run the exact capture on Linux next; do not infer Linux acceptance from this Mac recording. The state-hash hook's sampling phase remains subject to the separate P1/P2 phase-alignment caveat.
