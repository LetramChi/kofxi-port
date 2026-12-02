# C1 tier review: UNI creation helpers (`0x8c0967f0`, `0x8c096ab0`)

**Disposition:** T2 by source call path; preserve the current absence of `compared`; `meets_tier: false`.

## Source property

Both exported helpers call `uni_creation_body` (`decomp/kofxi/src/uni.c:2834-2886`). Creation can allocate and initialize an actor; the final action update dispatches through `uni_sec4_original_call` to guest addresses `0x8c06eddc`/`0x8c06eae4` when no action-scratch frame is available. The operand-script adapters also use `calls->invoke_many` in the no-scratch path. These are guest calls, so classify T2. No direct IRQ poll or blocking wait is present in the inspected body; this source review does not establish the transitive behavior of every guest callee.

## Verification boundary

No address-specific cases or retained PASS for these two creation helpers appear in `recomp/tools/verify_uni_resolvers.cpp` or `docs/research/runtime/a029-dispatch-verification-2026-10-24.json`. Existing status had only `c_written: true`; `compared` remains absent. There is no evidence of a natural fixture, session replay with a positive entry counter, cycle comparison, or independent oracle. `meets_tier` remains false.
