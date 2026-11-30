# C1 tier review: UNI actor-record leaf (`0x8c0854e0`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c0854e0` writes two zero bytes, four `0xFF` bytes, then five zero words to the caller-provided record. It has no guest-code call or IRQ-poll site, so T1 applies.

## Retained evidence and freshness

`f4-actor-transform-array-2026-10-10.json` lists this helper among three recovered bodies in an aggregate of 7,168 leaf cases (seven functions × 256 byte patterns × four alignments). It checks ordered external accesses and fixture bytes. The recorded `uni.c` hash is `5cd12e75…36036d7`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. The aggregate result is historical, not bound to the current source; it also excludes ABI, cycles, and IRQ. Thus `compared` remains absent and the available evidence does not meet T1.

## Evidence

- `decomp/kofxi/src/uni.c:1842-1848`
- `docs/research/runtime/f4-actor-transform-array-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md:62-65`
- `docs/research/runtime/c1-tier-uni-08d9c8-2026-11-14.md:5-17`
