# P1 Linux replay of the fresh Mac Arcade session (15-nov-2026)

> **Follow-up correction (15-nov):** this run started without the AW ROM because
> the runner did not export `KOFXI_DECRYPTED_DIR` to the child. Its `scene=0`
> and 58 unmapped `0xa05f70xx` accesses are cartless-run artifacts, not a
> cross-platform divergence. See the [corrected replay report](p1-rom-path-fix-cross-platform-replay-2026-11-15.md).

## Recipe and identity

From the repository root, with the existing Linux executable:

```sh
RUN=artifacts/arcade-runs/linux-p1-replay-20261115T035321
KOFXI_STATE_HASH="$RUN/state-hash.txt" \
KOFXI_STATE_HASH_EVERY=1 KOFXI_STATE_HASH_FROM=0 \
PYTHONDONTWRITEBYTECODE=1 \
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/mac-p1-v2-20261114T221149 \
  --out "$RUN" --headless --allow-binary-mismatch
```

The replay completed 19,010 captured input frames. `--allow-binary-mismatch`
was necessary: the recorded Mac binary SHA-256 is
`6cdd989992dc8047d787429b9ffd4ee10efbd447cf76afd865337362d22eb531`; the
existing Linux executable SHA-256 is
`e09c7bd8ee16840bfdc72155d2de29d9e6cc351a8db2a1b687bf3b7a4ebc6c96`. The
Linux executable is the pre-existing build (mtime 2026-11-09 18:44:40 UTC);
it was not rebuilt. The Mac recording identifies repository commit `4ac4fd2`;
the replay used `6e9d098`. The Linux executable predates runtime-affecting
commit `015b711` (2026-11-09 18:44:57 UTC) and later changes including
`47413c5` (IRQ behavior), `c7e7080` (Arcade behavior), `6a513cf` (session v2)
and `a57fc8d` (settings isolation). Its exact source revision remains
unverified, but it is demonstrably not a build of the current runtime source.

Preflight checks passed: the session is v2/complete, its settings snapshot
matches SHA-256 `922377dc9a2b2e902d6f9a3f702b415cab5a19035157c84f0a9e09980dde5179`,
all eight decrypted ROM hashes match the Mac session, and `inputs.csv` has
19,010 sequential frames. Output metadata preserves the same settings, RTC
seed 1, initial flash hashes and button map.

## Result

- The first event rows agree at frames 0 and 1. The first recorded-state
  difference is frame 2: CPU registers/status and cycle count differ (Mac
  6,952,938 cycles; Linux 6,952,943). The recorded input values agree there.
- At frame 43 the Mac event stream enters scene `0x7`; Linux remains in scene
  `0` for the full replay. Mac proceeds to scene `0x00070201` by frame 48 and
  reaches `0x03020303` at frame 19,009; Linux never leaves scene 0. This
  reproduces the scene-0 failure but does not identify its cause.
- Linux reports 58 unmapped memory accesses in `0xa05f7000..0xa05f7080`:
  `0xa05f7000` write-2 ×19, `0xa05f7004` write-2 ×19,
  `0xa05f700c` write-2 ×1, `0xa05f7080` read-2 ×12 and write-2 ×7.
  The first such access is reported at frame 2. The Mac capture does not
  include a tracked runtime report, so whether those accesses also occur in
  the original Mac run is unknown.
- RAM hash streams are not used to classify a mismatch: their sampling phase
  is not proven to be the same VBlank boundary, and the runtime builds differ.
  See the [P1/P2 phase review](p1-p2-hash-phase-alignment-2026-11-15.md).

## Limits and next action

This is a completed replay attempt, not cross-platform acceptance. The
frame-2 divergence precedes the scene-7 transition. The Linux executable
predates several runtime-affecting commits, so this run cannot isolate a
platform difference and is not a valid current-source comparison. Next, after
the documented resource blocker is cleared, build the current Linux runtime
and repeat the same replay; only then investigate any remaining first-frame
divergence and the `0xa05f70xx` handler path. Do not claim a button-map cause:
the v2 map, ROMs, settings and inputs validated, and no input discrepancy was
observed.

Replay output and logs are retained locally at
`artifacts/arcade-runs/linux-p1-replay-20261115T035321/` (182 MiB, ignored by
Git); the replay recipe and compact findings are versioned here. No build,
RAM dump, or cleanup was performed.
