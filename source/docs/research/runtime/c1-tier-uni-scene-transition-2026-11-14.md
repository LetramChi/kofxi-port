# C1 source classification: scene-word transition `0x8c0950cc` (2026-11-14)

The recovered body reads the current 16-bit scene word, writes it to the adjacent word, writes the argument's low 16 bits as the new word, then clears one gate byte (`decomp/kofxi/src/uni.c:339-346`). It contains no address-mapped guest call or IRQ poll point: T1.

The retained verifier passes 524,288 semantic cases, checking ordered access widths/values, old/new words, gate-byte clearing, and preservation of adjacent bytes. Its own record explicitly excludes CPU registers, private frame, cycles, and IRQ, and reports no boot activation. Thus it does not meet the C1 T1 contract; leave `meets_tier: false`. Do not infer the transition policy, winner/progression behavior, or complete scene equivalence from this setter.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [verifier report](f4-scene-transition-word-2026-10-10.md), [machine-readable verifier record](f4-scene-transition-word-2026-10-10.json), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
