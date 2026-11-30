# C1 source classification: UNI context caller `0x8c0d0514` (2026-11-14)

`uni_8c0d0514` is T2: it calls guest body `0x8c0d04b0`, then reads the returned row's `+0x10` field when the row is nonzero. It assigns the corresponding path cost (60, 59, or 58 cycles) and returns the context or zero (`decomp/kofxi/src/uni.c:771-783`).

The A02F verifier exercises this helper transitively across 36 nonzero-row cases plus the early-return case, and the report documents the A02F natural fixture (72 override executions, 6/6 matching captures). This supports functional and cycle evidence in the caller path, but does not establish the T2-specific natural-fixture comparison and equal-session replay with a nonzero entry counter for `0x8c0d0514` itself. Therefore `meets_tier` remains false; no runtime integration or comparison fields are inferred from the parent handler's evidence.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [A02F verifier and runtime report](f4-a02f-a022-a078-closes-census-2026-10-22.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
