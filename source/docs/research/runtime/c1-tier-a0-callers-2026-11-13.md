# C1: A0 helper callers (13-nov-2026)

Three unclassified bodies make calls to separate guest function bodies, so they
are **T2**. The source proves the call property but the available records do not
show T1 checks on a natural fixture plus equal per-body session replay with a
positive entry counter. Each remains `meets_tier: false`.

- `0x8c0a0906` (`decomp/kofxi/src/uni.c:1589-1605`) calls
  `uni_8c0a082e` from both cleanup loops. `uni_8c0a082e` is itself a guest
  body at `0x8c0a082e` and dispatches original guest code through
  `UniSec4Calls` (`uni.c:1557-1587`).
- `0x8c0a3806` (`uni.c:3856-3863`) calls the separate guest body
  `uni_descriptor_fighter_context`, address `0x8c0a377a` (`uni.c:3849-3854`).
- `0x8c0a3836` (`uni.c:2462-2466`) calls the separate guest body
  `uni_descriptor_opponent_context`, address `0x8c0a37b8` (`uni.c:3872-3877`).

The latter two helper bodies are independently marked `verified` in source, but
that does not prove the caller's T2 natural-fixture/replay conditions. No caller
verifier was rerun, and no group counter was treated as per-address acceptance.
