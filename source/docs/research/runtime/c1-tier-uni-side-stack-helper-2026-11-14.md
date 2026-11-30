# C1 source classification: UNI side stack helper `0x8c0cec3c` (2026-11-14)

The recovered body is an intentional no-op, documented as only a private native stack write with no external semantic effect (`decomp/kofxi/src/uni.c:140-141`). The C body contains no guest call or poll, so its source-level tier is T1.

No address-specific comparison or runtime evidence is recorded for this helper. In particular, the source comment does not establish instruction-level return/cycle/ordered-access equivalence or negative controls, and it does not prove that the elided private stack write is harmless across every ABI context. Keep `meets_tier: false`; do not infer runtime integration from its call site in `uni_8c0cd9c4`.

Evidence: [source and caller](../../../decomp/kofxi/src/uni.c), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
