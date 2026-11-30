# C1 source classification: actor-record clear `0x8c0849a0` (2026-11-14)

The recovered body clears 16-bit words at `record+0`, `+2`, and `+4`, then 32-bit words at `+8` and `+12` (`decomp/kofxi/src/uni.c:2058-2065`). It has no address-mapped guest call or IRQ poll point: T1. Bytes `+6/+7` remain untouched.

The leaf verifier exercises this address in 1,024 cases (256 byte patterns × four alignments), compares ordered observed accesses and the full configured RAM window, and excludes `r0`, ABI, and cycles. The broader report records additional configurator checks, but says the game route still uses the original configurator. C1 requires cycle totals and T1 negative controls as well; neither is established here. Keep `meets_tier: false`.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [leaf verifier](../../../recomp/tools/verify_uni_actor_configuration_leaves.cpp), [machine-readable case record](f4-actor-configuration-leaves-2026-10-10.json), [actor-configuration report](f4-actor-configuration-body-2026-10-10.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
