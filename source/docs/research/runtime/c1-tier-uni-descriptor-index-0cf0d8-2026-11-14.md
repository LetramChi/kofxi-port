# C1: UNI descriptor index `0x8c0cf0d8` — 2026-11-14

## Classification

`0x8c0cf0d8` is **T1**. Its complete body is a pure bit-field calculation:
`(((descriptor & 0xC) >> 2) * 3 + ((descriptor & 0x30) >> 4)) * 6 + 2`. It has no memory access, guest-code call, or IRQ poll point (`decomp/kofxi/src/uni.c:1819-1823`).

## Existing evidence and gap

Preserve `compared: true`. The retained actor-context evidence records a PASS for 327,680 helper cases across `0x8c0cf0d8` and `0x8c0cf110`; for this index helper, `verify_uni_actor_context.cpp` tests every u16 descriptor value with high bits set and compares `r0`, ordered watched accesses, and all observed fixture RAM (`:26-43`). The same retained artifact explicitly excludes ABI and cycles, and it does not record T1 negative-control results (`f4-actor-context-2026-10-10.json:7-30`).

Thus this is strong existing differential evidence, but not the full C1 T1 contract: exact cycle totals and synthetic negative controls are missing. Keep `meets_tier: false`. The prior PASS is cited as retained evidence; this work did not rerun the verifier.

## Sources

- `decomp/kofxi/src/uni.c:1819-1823`
- `recomp/tools/verify_uni_actor_context.cpp:26-43`
- `docs/research/runtime/f4-actor-context-2026-10-10.json:1-30`
- `docs/plans/packages/C1-acceptance-tiers.md:66-78`
