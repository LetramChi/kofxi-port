# C1 tier review: UNI paired scene-side updater (`0x8c0ced80`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

The body clears the second scene-status bit, scans four side-mask bits, and for each active side calls the recovered-C signed-word threshold lookup `uni_8c0eb054`. Accepted indices update the scene flag, per-side index, and shared counter. No guest invocation, IRQ poll, or blocking path; T1 applies.

## Retained evidence and freshness

`f4-scene-continuation-selector-2026-10-10.json` includes this leaf in the four-function, 4,096-case suite; the update matrix itself covers both updater functions over 256 masks × eight seed/flag configurations per leaf. Checks include return, ordered accesses, observed flags/indices/counters and neighboring RAM, with real original SH-4 callees in the reference and real semantic C callees in the candidate. Its `uni.c` hash (`67ffbbf9…6c1a0127`) differs from current (`6a057b87…c6e517fd`). ABI, cycles, private stack, and IRQ are explicitly excluded. Preserve `compared: true`, but current-source T1 cycle/negative-control coverage is missing; `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:279-290`
- `docs/research/runtime/f4-scene-continuation-selector-2026-10-10.json`
- `docs/research/runtime/f4-scene-continuation-selector-2026-10-10.md:17-35`
