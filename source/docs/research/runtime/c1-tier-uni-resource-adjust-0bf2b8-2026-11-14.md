# C1: UNI resource adjust helper `0x8c0bf2b8`

**Classification:** T1; `meets_tier: false`. Preserve existing `compared: true` and `integrated_runtime: true` metadata.

## Body properties

`uni_a029_0bf2b8` (`decomp/kofxi/src/uni.c:6247-6259`) is a leaf: it handles a null actor, reads the actor flag and two source words, adjusts two caller-provided words with signed-independent 16-bit wraparound, and returns 0/1. It has no guest call or IRQ poll point, so it is T1.

## Retained evidence and limits

`verify_uni_resolvers.cpp` compares this address against the interpreted emitted body in 1,064,961 cases: every u16 operand over four flag combinations and four source boundaries, then P1/P2 and eight alias layouts, plus null actor. The comparator checks return value, preserved ABI state, ordered read/write events, and final RAM; MMIO skips fail this target's suite. The retained `a029-resource-adjust-verification-2026-10-24.json` records PASS and full-suite results.

This does not meet T1: the comparator's cycle equality check is limited to A031/A03A, and the retained result does not show a BF2B8-specific negative-control run. Its source identities are stale: the recorded `uni.c` digest is `621f906b…`, current is `6a057b87…`; recorded verifier digest is `079dd6fa…`, current is `61c612b2…`. No verifier was rerun for this classification. Existing integration metadata remains unchanged and is not promoted to C1 acceptance.

Sources: [`a029-resource-003a-adjust-2026-10-24.md`](a029-resource-003a-adjust-2026-10-24.md), [`a029-resource-adjust-verification-2026-10-24.json`](a029-resource-adjust-verification-2026-10-24.json), and `recomp/tools/verify_uni_resolvers.cpp`.