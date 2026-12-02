# C1: UNI input decoder `0x8c080842`

**Classification:** T2; `meets_tier: true`. Preserve existing `compared: true`.

## Body properties

`uni_8c080842` (`decomp/kofxi/src/uni.c:11188-11798`) dispatches through guest helpers including `0x8c07f724`, `0x8c080828`, `0x8c0a3cac`, and `0x8c07914e` using `calls->invoke_regs`. It has guest-call paths and no local poll hook, so it is T2.

## T2 evidence

`f4-input-batch-2026-10-11.md` records one real entry during `f3-ash-b-hit-oswald`; `scripts/uni_verify_probe.py` runs the captured context through the `--state-driver` differential for this address. The verifier compares the transcribed body against the interpreted original, including return, ordered accesses, RAM outside private stack, and cycle total.

The accepted `f4-teams-tag-order-abc` replay in `f4-mechanic-matrix.json` compares C disabled versus all C functions over 200 frames. Sampled player state/events match, frame-cycle difference count is zero, and `manual_c_functions_entered` includes `0x8c080842`. Equality is limited to sampled player objects/events; full RAM/device state is not claimed. The probe report also notes that deeper blocks calling `0x8c080828` and `0x8c07914e` were not reached by the tested inputs, so this does not establish full path coverage.

The natural-entry differential plus positive entry in the accepted equal replay satisfy the C1 T2 tier for this scenario; this is not global acceptance or exhaustive branch coverage.