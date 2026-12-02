# C1 tier review: UNI action-update helpers (`0x8c06eae4`, `0x8c06eddc`)

**Disposition:** T2 by source call path; preserve each existing absence of `compared`; `meets_tier: false`.

## Source property

The helpers in `decomp/kofxi/src/uni.c:2722-2801` update action-record metadata and actor state. Both branch on `calls->action_scratch`: with a scratch frame they use recovered-C helpers; without one they dispatch through `uni_sec4_original_call` to guest address `0x8c0bc976`. These are guest-call paths, so T2. The inspected bodies contain no direct IRQ poll or blocking wait; this review does not infer the transitive behavior of every callee.

## Verification boundary

No exact-address verifier case or retained PASS for either helper appears in `recomp/tools/verify_uni_resolvers.cpp` or `docs/research/runtime/a029-dispatch-verification-2026-10-24.json`. Their overlay rows contained only `c_written: true`; preserve the absence of `compared`. No natural fixture, session replay with a positive entry counter, cycle comparison, or independent oracle evidence is present. Keep `meets_tier` false.
