# P1 portable replay fixture: Windows damage1x8 KO/result

Minimal replay inputs extracted from the manual Windows capture
`win-p1-full-20261116T220300-78adfc`. The fixture contains the exact frame
inputs, v2 session metadata, initial Arcade settings, and strict expected gate.
The full `events.ndjson`, per-frame state hashes, screenshots/audio, keyframes,
and final flash dump remain in the local ignored `artifacts/` capture; they are
not needed as replay inputs.

The captured build used the opt-in host cheats `damage1x8,cpustop`. The source
session reaches a P2 KO, its result scene, and the next bout. This is regression
evidence for the host-assisted training path, not retail-gameplay equivalence.
The expected gate repeats the exact cheat list and records the numeric damage
multiplier (**8×**), target, timing and that the retail damage formula is
unchanged. `session.json` also preserves the original `KOFXI_CHEATS` value.

## Replay

From the repository root, after building the runtime for the target platform
and providing the local decrypted ROM:

```sh
python scripts/run_recomp_arcade.py \
  --binary build/recomp/games/kofxi/kofxi_boot \
  --replay tests/data/arcade-p1-damage1x8-20261116 \
  --headless --allow-binary-mismatch
python scripts/check_arcade_expected.py \
  --expected tests/data/arcade-p1-damage1x8-20261116/expected.json \
  --run <replay-output-directory> --require-complete-anchors
```

Use the platform's actual `kofxi_boot` path. `--allow-binary-mismatch` is
required outside Windows because the replay binary hash is expected to differ
from the recorded Windows executable. The runner regenerates output events and
hashes under ignored `artifacts/`; the gate compares the replay against the
versioned expected anchors and hash checkpoints.

The source capture used the repository's default unlocked console flash and
an erased 128 KiB Atomiswave BIOS flash. The replay runner verifies/falls back
to the tracked console-flash default and reconstructs the erased BIOS image,
so neither binary flash dump is duplicated in this fixture.
