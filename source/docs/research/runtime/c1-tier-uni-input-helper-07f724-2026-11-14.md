# C1: UNI input helper `0x8c07f724`

**Classification:** T3; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c07f724` (`decomp/kofxi/src/uni.c:14469-16665`) calls guest helpers including `0x8c07a3e2`, `0x8c07a920`, `0x8c07e3ec`, `0x8c0a4158`, `0x8c0a3d98`, and `0x8c0a3e64`. It also polls at two back-edges: `0x8c07f850` and `0x8c07f7c4` (`calls->poll`), so it is T3.

## Existing evidence and gap

`f4-input-batch-2026-10-11.md` records one real entry during `f3-ash-b-hit-oswald`; the retained state-driver path supports per-body comparison of captured entries. This alone does not cover IRQ delivery at both poll points, FPSCR variants, or resume. The retained F4 session matrices do not list this address among entered C functions, leaving the T2 equal-replay prerequisite unproven as well.

`meets_tier` remains false pending the T3 checks; this is not a claim that the helper is globally rejected.