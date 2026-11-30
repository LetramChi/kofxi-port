# C1 source classification: UNI closing wrapper `0x8c075952` (2026-11-14)

`uni_8c075952` delegates to guest function `0x8c0dc6b4` through the SEC4 bridge and returns that result (`decomp/kofxi/src/uni.c:1350-1351,1375-1378`). The source therefore has a T2 guest-call property; no direct poll is present in the wrapper body.

The F4 closure report records two captured inputs and says the wrapper passed its directed comparison. This supports a bounded result check, but does not document the T2 natural-fixture checklist, equal-session replay with a nonzero entry counter, or cycle equivalence for this exact wrapper. The wrapper's `compared: true` flag is retained; `meets_tier` remains false, and no integration state is inferred.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [closure audit](f4-closure-audit-2026-10-10.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
