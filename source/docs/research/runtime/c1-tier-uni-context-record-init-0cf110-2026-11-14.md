# C1 tier review: UNI context-record initializer (`0x8c0cf110`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

`uni_8c0cf110` writes the selector byte, clears words at `+6` and `+8`, three words at `+0/+2/+4`, two bytes at `+13/+14`, and the word at `+10`, then returns 1. It has no guest-code call or IRQ-poll site, so T1 applies.

## Retained evidence and freshness

`f4-actor-context-2026-10-10.json` includes this helper in an aggregate 327,680-case pass across it and `0x8c0cf0d8`. Its matrix covers every 16-bit selector with high bits `0xABCD0000` at four alignments for this initializer; checks include return value, ordered external accesses, and observed fixture RAM. The recorded `uni.c` hash is `31fc6c9b…882fa969`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. Preserve the existing `compared: true` as historical differential state, but do not treat the old run as current-source verification.

The retained evidence explicitly excludes ABI and cycles, and does not record T1 negative controls. Therefore the current T1 evidence gap remains and `meets_tier` is false. No verifier was rerun for this classification.

## Evidence

- `decomp/kofxi/src/uni.c:1824-1834`
- `docs/research/runtime/f4-actor-context-2026-10-10.json`
- `docs/research/runtime/c1-tier-uni-descriptor-index-0cf0d8-2026-11-14.md:8-18`
