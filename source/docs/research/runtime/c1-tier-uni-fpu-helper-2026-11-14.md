# C1 source classification: UNI u8.8-to-float helper `0x8c095110` (2026-11-14)

The recovered helper invokes `calls->poll(..., 0x8c095110, fpu)` at entry (`decomp/kofxi/src/uni.c:6589-6596`), so it has a poll point and belongs to T3. Keep `meets_tier: false`.

Existing directed evidence is unusually broad: the retained report records all 65,536 u16 operands against the emitted body, interpreter and mathematical u8.8 oracle; full-context and stack checks; an 18,432-case E/helper matrix with 3,072 FPU mutations; and 6,912 IRQ cases, including 384 real IRQ/RTE events per route and non-local returns from the helper. The matrix varies PR/SZ/FR, all RM modes, memory fast-path aliases and stack overlap.

Those checks do not establish the T2 prerequisite for C1 acceptance: the report says the E/helper route is not a selectable runtime override and the current game corpus lacks an effective E fixture. Thus there is no equal natural-session replay with the recovered helper's entry counter above zero. Preserve the existing `compared: true`; do not infer product integration from the directed contract suite.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [verifier](../../../recomp/tools/verify_uni_extra_e.cpp), [recovery report and retained results](uni-extra-e-recovery-2026-10-24.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
