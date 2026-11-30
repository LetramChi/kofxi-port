# C1: UNI action helper `0x8c0a3cac`

**Classification:** T2; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c0a3cac` (`decomp/kofxi/src/uni.c:18779`) invokes guest helper `0x8c0a3bbe` through `calls->invoke_regs`; no local `calls->poll` site is present. This makes it T2.

## Existing evidence and gap

`f4-input-batch-2026-10-11.md` lists one real entry in `f3-ash-b-hit-oswald`; the verifier dispatches captured contexts to `run_transcribed(uni_8c0a3cac, ...)` for a natural-entry body differential.

The retained accepted F4 session matrices do not list this address among entered C functions. Positive per-address entry during an accepted equal session replay is therefore unproven, so `meets_tier` remains false.