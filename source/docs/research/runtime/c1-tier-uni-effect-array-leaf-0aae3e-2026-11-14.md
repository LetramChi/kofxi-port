# C1 tier review: UNI effect-array leaf (`0x8c0aae3e`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c0aae3e` clears two actor bytes and then writes six zero dwords to each of two arrays, interleaving the arrays by element. It has no guest-code call or IRQ-poll site, so T1 applies.

## Retained evidence and freshness

`f4-actor-effect-arrays-2026-10-10.json` lists this address among three recovered bodies. The recorded 13,312 individual-body cases aggregate all three bodies and check ordered external accesses, whole fixture bytes, and calls/arguments. The recorded `uni.c` hash is `4363a3a5…553708d6`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. This historical evidence is not bound to the current source, so `compared` remains absent.

The aggregate evidence explicitly excludes ABI, cycles, and IRQ timing; it does not provide a per-body case count. Current-source differential and cycle checks are missing, and normal runtime actor initialization retains the original configurator. The body is labeled T1 but `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:1925-1933`
- `docs/research/runtime/f4-actor-effect-arrays-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md:96-112`
