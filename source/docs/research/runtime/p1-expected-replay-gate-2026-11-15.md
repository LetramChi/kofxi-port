# P1 expected results and replay gate (15-nov-2026)

## Scope represented

`artifacts/arcade-runs/mac-p1-v2-20261114T221149/expected.json` is versioned
beside the source capture. It records the complete 27-transition scene chain,
31 full-state hash checkpoints at 600-frame intervals (frames 0–18,000), and
three anchors that the event stream can actually substantiate:

- roster visible at frame 6,341 (selected character IDs in both teams);
- order complete at frame 6,865 (both three-member order arrays populated);
- runtime actors present at frame 19,009 (six actors and the first fighter
  object/character visible).

Four requested anchors are declared `not_observed`, with reasons: credit
accepted (no credit counter/event in the schema), control enabled (no explicit
control-response marker), KO events, and result. The capture stops at frame
19,009 during the opening of the first fight. These are documented gaps, not
accepted outcomes. The expected file explicitly disclaims Windows coverage,
independent P2 equivalence and P1 completion.

## Gate

```sh
python3 scripts/check_arcade_expected.py \
  --expected artifacts/arcade-runs/mac-p1-v2-20261114T221149/expected.json \
  --run artifacts/arcade-runs/linux-p1-replay-docker-fixed-runner-20261115T155154
```

The gate requires the complete seven-name anchor inventory (an anchor must be
either observed or explicitly `not_observed`), and rejects malformed or
non-contiguous frame streams, a different scene chain, absent or failing
observed anchors, duplicate anchor names, malformed hash files, missing
checkpoints and any checkpoint value mismatch. By default,
the explicitly scoped `not_observed` entries are reported as a limit; pass
`--require-complete-anchors` to make any uncovered anchor fail the run. This
lets the current bounded corpus gate run without misrepresenting missing KO
and result evidence as acceptance.

## Verification

`scripts/test_check_arcade_expected.py`: 8 tests pass, including positive
scope-limited verification and negative cases for missing anchors, full-scope
gaps, scene-chain drift, changed/missing hashes, and missing gap rationale.

Both source Mac capture and fixed-runner Linux replay pass the gate:

```text
PASS: {"frames": 19010, "hash_checkpoints": 31, "observed_anchors": 3,
       "scene_transitions": 27, "unobserved_anchors": 4}
LIMIT: 4 declared anchors are outside this capture; use --require-complete-anchors for full-scope acceptance.
```

The Linux run is the one with corrected ROM-path export. This targeted gate
does not supply the absent Windows replay or a longer capture. P1 remains in
progress until Windows evidence and a complete fight/KO/result capture are
available; then extend expected anchors/checkpoints and rerun all platforms.
