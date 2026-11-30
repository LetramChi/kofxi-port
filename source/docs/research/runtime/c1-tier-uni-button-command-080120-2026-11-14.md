# C1: UNI input command selector `0x8c080120`

**Classification:** T2; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c080120` (`decomp/kofxi/src/uni.c:16666-17047`) reads the actor's input flags and dispatches to guest helpers including `0x8c07fe74`, `0x8c07a3e2`, `0x8c07f67e`, `0x8c07feda`, `0x8c07f724`, and `0x8c0a5a80` through `calls->invoke_regs`. It has guest-call paths and no local poll hook, so it is T2.

## Existing evidence and gap

`f4-input-batch-2026-10-11.md` records a 1/1 body differential on `f4-input-sweep-ash-oswald`; the state-driver dispatches this exact address to `run_transcribed(uni_8c080120, ...)`. This is useful natural-fixture body evidence.

However, the accepted 300-frame input-sweep row in `f4-mechanic-matrix.json` does not list `0x8c080120` in `manual_c_functions_entered`. The replay therefore does not establish the required positive per-address entry evidence. `meets_tier` remains false until an equal session replay records this handler's entry. The matrix's sampled-state scope also excludes full RAM and device-state equivalence.