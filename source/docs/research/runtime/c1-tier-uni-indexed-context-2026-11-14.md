# C1 source classification: UNI indexed context getter `0x8c0d0c60` (2026-11-14)

`uni_8c0d0c60` masks the selector to its low byte, computes the side-specific context-table address, and performs one `hal_mem_read32`; the body has no guest-function call or poll point (`decomp/kofxi/src/uni.c:3865-3870`). Source property: T1.

Existing evidence is substantial but incomplete for acceptance. The standalone ABI matrix exercises 65,792 cases and records return/register context, cycles, ordered accesses, and stack bytes; the composition matrix covers 2,048 creation cases including full guest RAM. The C1-related 16-case resolver suite covers four sides and selector edges including a null row. However, IRQ delivery is excluded from these matrices, FPSCR is fixed at zero, R/XF banks are not compared in the documented composition result, and no T1 negative-control result is recorded. The helper is wired into verification composition, not normal boot integration. Keep `meets_tier: false` and do not infer runtime integration from caller-level coverage.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [closure audit](f4-closure-audit-2026-10-10.md), [composition record](f4-parent-context-cpu-composition-2026-10-10.json), [resolver verifier](../../../recomp/tools/verify_uni_resolvers.cpp), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
