# C1: UNI input route dispatcher `0x8c080034`

**Classification:** T2; `meets_tier: true`. Preserve existing `compared: true`.

## Body properties

`uni_8c080034` (`decomp/kofxi/src/uni.c:10906-11187`) tests actor input flags and dispatches to guest handlers including `0x8c080120`, `0x8c08026c`, `0x8c0803d8`, `0x8c080488`, `0x8c080534`, `0x8c0805e0`, `0x8c080688`, and `0x8c080764` through `calls->invoke_regs`. It has guest-call paths and no local poll hook, so it is T2.

## T2 evidence

`f4-input-batch-2026-10-11.md` records one real entry during `f3-ash-b-hit-oswald`; `scripts/uni_verify_probe.py` runs the captured registers/RAM through the `--state-driver` differential for this address. That verifier compares the transcribed body against the interpreted original, including return, ordered accesses, RAM outside private stack, and cycle total.

The accepted `f4-teams-tag-order-abc` replay in `f4-mechanic-matrix.json` compares C disabled versus all C functions over 200 frames. Sampled player state/events match, frame-cycle difference count is zero, and `manual_c_functions_entered` includes `0x8c080034`. The matrix limits equality to sampled player objects/events and does not claim full RAM/device equality. Its declared notes also flag a broader tag-route timing concern; this result is only the specific accepted replay.

The natural-entry differential plus positive entry in the accepted equal replay satisfy the C1 T2 tier for this scenario; this is not a global acceptance or independent CPU-equivalence claim.