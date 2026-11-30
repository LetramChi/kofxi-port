# C1 tier review: UNI movement-state update (`0x8c06e3a8`)

**Disposition:** T2; `meets_tier: true` from retained natural-input and session evidence. This is a per-function C1 result, not a global fidelity or subsystem-closure claim.

## Source property

`uni_8c06e3a8` is a transcribed register-level body with guest-call dispatches (`invoke_regs`) and no direct `calls->poll` site in its body. It therefore requires T2: guest callees, no body-local IRQ poll or blocking operation.

## T2 evidence

`f4-movement-perframe-2026-10-11.md` records 10/10 natural captured entries for this exact body across both players. Its `--state-driver` differential compares return, ordered accesses and full RAM except private stack; the report states cycle totals are checked against the native run.

The accepted 240-frame Kyo-versus-Oswald row in `f4-mechanic-matrix.json` activates `uni_8c06e3a8` alongside the movement batch and records it in `manual_c_functions_entered`. The same-binary translated-baseline comparison passes: both players' complete 1,536-byte actor records match on all 240 samples, frame-cycle difference count is zero, and no sampled state or event diverges. This provides positive session entry evidence; it does not claim full RAM/device-state equality for that replay.

These satisfy C1 T2's natural-fixture differential and equal session replay with positive entry evidence. They do not establish independent-reference fidelity or global acceptance.
