# C1 tier review: UNI action lookup (`0x8c076870`)

**Disposition:** T2; preserve existing `compared: true`; keep `meets_tier: false`.

## Source property

`uni_8c076870` has six guest-call dispatch sites (`invoke_regs`) and no direct `calls->poll` site in its body. This is T2.

## Runtime evidence and gap

`f4-movement-activation-2026-10-11.md` records the helper in an activated 13-body movement batch, with the candidate/base game-level comparison passing; the per-address runtime entries include `0x8c076870`. `f4-mechanic-matrix.json` also records the address in the 240-frame same-binary candidate, with positive entry evidence, equal sampled actor records and zero frame-cycle differences.

These establish runtime reachability and a passing composed scenario, not the T2 natural-fixture body differential required by C1. The cited matrix scope does not compare this function's return and ordered memory effects, and the per-function natural-entry report names `0x8c06e3a8` but not `0x8c076870`. Preserve `compared: true`, but do not promote `meets_tier` without address-specific return/access/cycle evidence on a natural fixture.
