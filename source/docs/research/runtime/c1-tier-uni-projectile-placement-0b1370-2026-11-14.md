# C1 tier review: UNI projectile placement (`0x8c0b1370`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

`uni_8c0b1370` returns immediately for a null actor or source. Otherwise it reads two source orientation flags and two actor offsets, sign-extends/optionally negates the low words with `uni_placement_orient_word`, writes two actor coordinates, and clears two actor words. The local helper performs arithmetic only. Neither body calls guest code or polls IRQ; T1 applies.

## Retained evidence and freshness

`f4-effect-placement-2026-10-10.json` reports 525,568 placement cases over orientation bytes, pointer arrangements, and coordinate/offset words, comparing ordered reads/writes and observed object RAM. Its recorded `uni.c` hash is `b31ee9fd…bd697080`; the CPU-composition artifact records `7c633363…957882dc`. Current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`, so neither retained run is bound to the current source.

The artifacts exclude cycles and IRQ; the CPU-composition version retains the original instruction-level placement path and shares only the arithmetic helper with semantic C. Preserve the existing `compared: true` as historical evidence, but the current-source T1 cycle and negative-control requirements remain unmet. `meets_tier` stays false.

## Evidence

- `decomp/kofxi/src/uni.c:2238-2259`
- `docs/research/runtime/f4-effect-placement-2026-10-10.json`
- `docs/research/runtime/f4-creation-placement-cpu-composition-2026-10-10.json`
- `docs/research/runtime/f4-closure-audit-2026-10-10.md:48-51`
