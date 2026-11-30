# C1: UNI input command handler `0x8c08026c`

**Classification:** T2; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c08026c` (`decomp/kofxi/src/uni.c:17048-17381`) dispatches to guest helpers `0x8c07a3e2`, `0x8c07f67e`, `0x8c07fe74`, `0x8c080e40`, and `0x8c07f724` through `calls->invoke_regs`. It has guest-call paths and no local poll hook, so it is T2.

## Existing evidence and gap

`f4-input-batch-2026-10-11.md` records a 1/1 body differential on the natural `f4-input-sweep-ash-oswald` scenario; `verify_uni_scene_transition --state-driver` dispatches this address to `run_transcribed(uni_8c08026c, ...)`.

The accepted 300-frame input-sweep row in `f4-mechanic-matrix.json` does not list `0x8c08026c` in `manual_c_functions_entered`, so equal session replay with positive per-address entry remains unproven. `meets_tier` is false. The matrix also limits its equality claim to sampled player state/events, not full RAM or device state.