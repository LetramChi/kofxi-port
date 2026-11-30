# C1 source classification: UNI action-table helper `0x8c0a4a38` (2026-11-14)

`uni_8c0a4a38` extracts a two-bit bank and two-bit slot from the descriptor, then sign-extends the byte at `0x8C27CCA0 + bank*504 + slot*32 + 1` (`decomp/kofxi/src/uni.c:1361-1366`). The body has no guest-code call or poll point: T1.

The closure audit records synthetic inputs from a real RAM snapshot: 8/8 and 6/6 cases, plus a full 16-pair bank/slot grid and six selector values. Nine retained versus scenarios did not reach the function; the relevant action-commit guard stayed false. The audit does not record all C1 T1 checks, notably negative controls and cycle totals, so `meets_tier` remains false. Preserve the existing `compared: true`; it does not by itself establish C1 acceptance.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [closure audit](f4-closure-audit-2026-10-10.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
