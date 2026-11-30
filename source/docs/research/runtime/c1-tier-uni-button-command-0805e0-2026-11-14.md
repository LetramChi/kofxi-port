# C1: UNI button command handler `0x8c0805e0`

**Classification:** T2; `meets_tier: true`. Preserve existing `compared: true`.

## Body properties

`uni_8c0805e0` (`decomp/kofxi/src/uni.c:18062-18260`) invokes guest helpers `0x8c07a3e2`, `0x8c07f67e`, `0x8c07feda`, and `0x8c07f724` through `calls->invoke_regs`. It has guest-call paths and no local poll hook, so it is T2.

## T2 evidence

`f4-input-batch-2026-10-11.md` records a 1/1 body differential from captured natural entries on `shen-recorded-motion-adelheid`. `verify_uni_scene_transition --state-driver` dispatches this exact address to `run_transcribed(uni_8c0805e0, ...)`; that mode compares return, ordered accesses, full RAM outside the private stack, and exact cycle total against the interpreted original.

The accepted `f4-input-sweep-ash-oswald` row in `f4-mechanic-matrix.json` compares the same binary/initial flash with C disabled versus `KOFXI_C_FUNCS=all`: 300 frames pass, sampled player state/events match, frame-cycle difference count is zero, and `manual_c_functions_entered` includes `0x8c0805e0`. This is positive entry evidence for the equal session replay. The matrix scopes equality to sampled player objects/events; it does not claim full RAM/device equality.

Together these satisfy the C1 T2 natural-entry differential and equal replay with positive entry evidence. They do not establish independent CPU equivalence, IRQ behavior, or global acceptance.