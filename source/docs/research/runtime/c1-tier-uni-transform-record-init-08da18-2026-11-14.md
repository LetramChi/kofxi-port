# C1 tier review: UNI transform-record initializer (`0x8c08da18`)

**Disposition:** T1; set `compared: true` and `meets_tier: false`.

## Source property

The body writes selected bytes, halfwords, and a word in fixed order, with two bounded byte-clear loops. It calls only HAL memory accessors and has no guest-code call, IRQ poll, or blocking path. T1 applies.

## Retained evidence and freshness

`f4-actor-transform-2026-10-10.json` directly includes `0x8C08DA18` (paired with `0x8C08DAAE`) in 12,288 leaf cases: 256 sequential byte patterns, four address alignments, and six source displacements. It compares `r0`, ordered external accesses, and all observed fixture RAM bytes. This supports `compared: true`, but the artifact's `uni.c` hash (`6e005453…702af005`) differs from the current hash (`6a057b87…c6e517fd`); it also excludes ABI/cycles/IRQ and independent field-value coverage. `meets_tier` remains false. The historical integration note says the leaves were not yet wired into actor initialization; no runtime integration claim is made.

## Evidence

- `decomp/kofxi/src/uni.c:1784-1801`
- `docs/research/runtime/f4-actor-transform-2026-10-10.json`
- `docs/research/runtime/f4-actor-transform-integration-2026-10-10.json`
