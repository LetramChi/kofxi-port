# C1 tier review: UNI actor-state initializer (`0x8c0aaeac`)

**Disposition:** T3; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c0aaeac` clears actor fields, invokes `uni_8c022be0` to fill 16 bytes, clears more fields, and then invokes `uni_8c0aae3e`. The byte-fill callee is itself a recovered guest body whose original loop backedge has an IRQ poll (`c1-tier-uni-task-byte-fill-2026-11-14.md`); therefore this caller's execution path includes a T3 poll point. T3 applies even though the C byte-fill helper is a direct loop and contains no explicit poll callback.

## Retained evidence and freshness

`f4-actor-effect-arrays-2026-10-10.json` lists this body among three recovered bodies. Its aggregate differential reports 13,312 individual-body cases across those bodies, checking ordered external accesses, whole fixture bytes, and calls/arguments. The recorded `uni.c` hash is `4363a3a5…553708d6`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. The historical differential is not bound to current source, so `compared` remains absent.

The aggregate evidence explicitly excludes ABI, cycles, and IRQ timing. Separately, the byte-fill evidence suppresses event delivery and does not establish poll-time IRQ delivery/RTE, `FPSCR` variants, or resume for this caller. The body is labeled T3 but `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:1934-1948`
- `decomp/kofxi/src/uni.c:1608-1618`
- `docs/research/runtime/f4-actor-effect-arrays-2026-10-10.json`
- `docs/research/runtime/c1-tier-uni-task-byte-fill-2026-11-14.md`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md:96-112`
