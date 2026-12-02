# C1 tier review: UNI effect-array initializer (`0x8c07f328`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c07f328` clears two actor bytes, then initializes two records at `actor + 0x3B0 + i * 0x1C`, preserving byte/word/dword write order and sentinel values. The body has no guest-code call or IRQ-poll site, so T1 applies.

## Retained evidence and freshness

`f4-actor-effect-arrays-2026-10-10.json` lists this address among three recovered bodies. Its aggregate differential reports 13,312 individual-body cases across those three bodies, checking ordered external accesses, whole fixture bytes, and calls/arguments. The recorded `uni.c` hash is `4363a3a5…553708d6`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. The historical result is not bound to current source, so `compared` remains absent.

The same evidence explicitly excludes ABI, cycles, and IRQ timing; it also notes that runtime actor initialization retains its original configurator. Current-source differential and cycle checks are therefore missing. The body is labeled T1 but `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:1904-1924`
- `docs/research/runtime/f4-actor-effect-arrays-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md:96-112`
