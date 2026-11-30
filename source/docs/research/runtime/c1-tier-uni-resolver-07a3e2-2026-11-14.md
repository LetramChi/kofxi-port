# C1: UNI resolver `0x8c07a3e2` — 2026-11-14

## Classification

`0x8c07a3e2` is **T1**: its complete recovered body at `decomp/kofxi/src/uni.c:13420-13465` uses the caller's register file and the caller stack through `hal_mem_*`, computes `(r4 & 3) + ((r4 & 0x200) ? 4 : 0)`, returns the result in `r0`, and restores `r15`. The body has no guest-code call and no IRQ poll point. The call-invoke bridge in its callers does not change the callee's direct source properties.

## Existing evidence and gap

The overlay already recorded `compared: true`; that fact is preserved. Existing F4 timing evidence (`f4-timing-tag-route-2026-10-11.md:121-134`) reports that enabling this body alone did not produce the measured frame-cycle divergence, unlike `0x8c07a920`. That is useful scenario-level evidence, not a recorded T1 matrix proving return, state, ordered accesses, exact cycle totals, and negative controls for this function. The static function-dispatch evidence and runtime slot observations likewise do not establish those C1 checks.

Therefore `meets_tier: false`. No verifier binary was present for a fresh execution in this work; no PASS is claimed. T1 still requires synthetic cases with negative controls and cycle totals under the C1 contract.

## Sources

- `decomp/kofxi/src/uni.c:13420-13465`
- `docs/research/runtime/f4-timing-tag-route-2026-10-11.md:121-134`
- `docs/research/runtime/ash-sec3-pending-consumers-slot2-2026-09-23.md:171-177`
- `docs/plans/packages/C1-acceptance-tiers.md:62-74`
