# C1 tier review: UNI action reset (`0x8c095d36`)

**Disposition:** T1 by source properties; preserve the existing absence of `compared`; `meets_tier: false`.

## Source property

`decomp/kofxi/src/uni.c:2442-2461` writes reset values to `actor+0xf2` and the action record at `actor+0x3f0`, including fixed-size loops over halfword fields. It has no helper/guest call and no IRQ poll. This is a direct-memory T1 body.

## Verification boundary

No exact address-specific verifier case or retained PASS for `0x8c095d36` appears in `recomp/tools/verify_uni_resolvers.cpp` or the retained A029 aggregate. The overlay contained only `c_written: true`; no `compared` result is present. Return/ordered-write/RAM comparisons, cycle totals, negative controls, natural fixture and independent oracle evidence are absent for this body. Keep `meets_tier` false.
