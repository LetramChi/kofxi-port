# C1: UNI action helper `0x8c080cd0` — 2026-11-14

## Classification

`0x8c080cd0` is **T2**. Its complete recovered body at `decomp/kofxi/src/uni.c:12464-12524` saves caller state on the guest stack and directly invokes guest function `0x8c07f724` through `calls->invoke_regs`. The body contains no IRQ poll point. A direct guest-code call makes it T2 under the C1 rules.

## Existing evidence and gap

The overlay already records `compared: true`; preserve it. In the action-selector verifier, the entry for caller `0x8c077bfc` maps to helper `0x8c080cd0`; the verifier can replace the helper with a six-byte return stub to exercise the caller's branch behavior. That is explicitly wrapper testing, not a comparison of the helper body (`verify_uni_action_selector.cpp:473-485`). The retained report records 88 SH-4/C comparisons for the caller and 120-frame integration with 556 caller entries, while explicitly saying `0x8c080cd0` remains guest (`ash-input-action-selector-manual-c-2026-10-09.md:114-119`). Thus the observed caller entries are not a live C entry counter for this helper.

C1 T2 requires T1 checks on a natural fixture and an equal session replay with this function's C entry counter above zero. The cited evidence does not establish either for a C override of this helper. `meets_tier` remains false; no new verifier execution or PASS is claimed.

## Sources

- `decomp/kofxi/src/uni.c:12464-12524`
- `recomp/tools/verify_uni_action_selector.cpp:473-485`
- `docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md:114-119`
- `docs/plans/packages/C1-acceptance-tiers.md:62-74`
