# C1 tier review: UNI transform dispatcher (`0x8c084e28`)

**Disposition:** T2; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c084e28` writes and reads a caller-owned 16-byte guest scratch frame, selects a callback from table `0x8C12A850`, invokes type-1 callback `0x8C084E96` directly, and routes other targets through `uni_sec4_original_call` (`calls->invoke`). Its no-scratch path also invokes the guest dispatcher through `invoke_many`. The body has guest-call paths but no explicit IRQ poll or nonlocal-return path, so T2 is the established tier. The semantics of the other callback targets remain unverified; this classification does not claim their behavior is equivalent or prove that none has a poll.

## Retained evidence and freshness

`f4-transform-dispatch-integration-2026-10-10.json` reports 262,144 dispatcher cases checking return, private scratch bytes and ordered accesses, table reads, callback targets/arguments/order, and external object bytes. It executes the type-1 callback but stubs non-type-1 callbacks; ABI, cycles, IRQ, and runtime A002/lifecycle are explicitly unproved. The recorded `uni.c` hash is `00e3acaf…42d6c93f`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. This historical differential is not bound to current source, so `compared` remains absent.

The T2 requirements also lack cycle checking, natural-fixture session replay, and positive entry evidence for this dispatcher. The body is labeled T2 but `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:1745-1764`
- `decomp/kofxi/src/uni.c:1125-1129`
- `docs/research/runtime/f4-transform-dispatch-integration-2026-10-10.json`
- `docs/research/runtime/f4-actor-initialization-body-2026-10-10.md:138-157`
