# C1 source classification: UNI transcribed setter `0x8c0cf610` (2026-11-14)

`uni_8c0cf610` is a complete standalone transcribed body, not merely an interior block (`decomp/kofxi/src/uni.c:10516-10547`). It saves three arguments, writes the 16-bit value from `r6` to `[r4 + 2*r5]`, restores the stack, charges 12 cycles, and returns. It contains no guest-function call or poll point; the source property is T1.

The inventory reports that it is transcribed in `uni.c` but has no standalone runtime adapter; no exact verifier record is attached. Preserve `compared: true`, label T1, and leave `meets_tier: false` because the T1 return/state/ordered-access/cycle checks and negative controls are not established for this exact address.
