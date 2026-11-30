# P1 replay with the ROM path correctly exported (15-nov-2026)

## Cause of the earlier `scene=0` runs

The earlier Linux replays were not running the recorded Arcade session with its
ROM set. Both `stderr.txt` files say:

```text
kofxi cart: /work/recomp/../decrypted/ax3201p01.fmem1.dec:
no se puede abrir (KOFXI_DECRYPTED_DIR=/work/recomp/../decrypted); sin cartucho
```

Their `session.json` correctly lists `/media/sda1/Games/kofxi_aw_modding/decrypted`
and all eight ROM hashes, but `scripts/run_recomp_arcade.py` used that path only
for metadata/hash validation; it did not export `KOFXI_DECRYPTED_DIR` to the
child process. The Docker-preset binary therefore fell back to its compiled
`/work/recomp/../decrypted` path when run on the host. The recorded inputs and
ROM hashes were valid; the runtime had no cartridge. The 58 `0xa05f70xx`
“unmapped” accesses and the Linux `scene=0` result from those runs are
cartless-run artifacts, not evidence of a cross-platform game divergence.

## Corrected replay

`run_recomp_arcade.py` now resolves the selected directory, verifies all eight
required decrypted ROM files, and exports the normalized path to the child.
With `KOFXI_DECRYPTED_DIR` explicitly unset in the shell, the fixed runner
completed the exact Mac capture:

```sh
RUN=artifacts/arcade-runs/linux-p1-replay-docker-fixed-runner-20261115T155154
env -u KOFXI_DECRYPTED_DIR TMPDIR=/media/sda1 PYTHONDONTWRITEBYTECODE=1 \
  KOFXI_STATE_HASH="$RUN/state-hash.txt" \
  KOFXI_STATE_HASH_EVERY=1 KOFXI_STATE_HASH_FROM=0 \
  python3 scripts/run_recomp_arcade.py \
    --replay artifacts/arcade-runs/mac-p1-v2-20261114T221149 \
    --out "$RUN" --binary build/recomp-docker/games/kofxi/kofxi_boot \
    --headless --allow-binary-mismatch
```

Results:

- Replay status `complete`: 19,010 guest input frames and 32 keyframes. No
  `kofxi cart: ... sin cartucho` error.
- After omitting the intentionally different event header, all 19,042 event
  records are identical to the Mac capture; all 19,010 frame rows are
  identical. That includes the scene chain (27 transitions), ending at
  `scene=0x03020303`; frame-2 cycle totals now agree (6,952,938).
- The Mac hash stream has one extra final sample (frame 19,010). On the 19,010
  overlapping frame indices (0–19,009), RAM, VRAM, CPU and ARAM hashes are
  identical. The existing sampling-phase caveat still applies; this is not an
  independent P2 comparison.
- The corrected Linux report has no unmapped `0xa05f70xx` access. It records
  three unrelated one-byte reads at `0xffffffff`, first at frame 14,270.

Focused tests after the runner change: 25 tests in
`tests/test_arcade_session.py` and 4 in
`scripts/test_recomp_arcade_capture.py`, all passing. No C++ build, container,
or cleanup was run. Replay output is local/ignored (183 MiB).

## P1 status and remaining scope

The Mac/Linux replay discrepancy is resolved as a launcher environment bug for
this session; the earlier cartless runs must not be used as fidelity evidence.
P1 is still open: `expected.json` and its replay gate are not implemented,
Windows has not replayed the capture, and the session stops at the opening of
the first fight, before KO/result anchors. The timestamp-supported Linux
binary is still not a commit-attested build. See the [P1 package](../../plans/packages/P1-hermetic-sessions.md).
