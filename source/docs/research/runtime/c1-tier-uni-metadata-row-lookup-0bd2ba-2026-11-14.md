# C1 tier review: UNI metadata row lookup (`0x8c0bd2ba`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

`uni_8c0bd2ba` calls `uni_8c0bc748` (a recovered-C table read), returns zero for a null bank, otherwise reads an unsigned 16-bit row offset and adds it to the bank base. Both bodies perform RAM reads only; neither calls guest code or polls IRQ. T1 applies.

## Retained evidence and freshness

`f4-metadata-base-2026-10-10.json` reports 524,288 differential cases across `0x8c0bc748` and `0x8c0bd2ba`, without synthetic callees. It compares return values, ordered external reads, and absence of writes. The recorded `uni.c` hash is `24d0f931…fb61a260f`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. The differential is not bound to current source. Preserve the existing `compared: true` as historical comparison state, but do not treat it as current-source C1 acceptance.

The artifact excludes CPU ABI, cycles, and IRQ; it does not establish full T1 acceptance. `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:2591-2596,2612-2618`
- `docs/research/runtime/f4-metadata-base-2026-10-10.json`
- `docs/research/runtime/f4-closure-audit-2026-10-10.md:1125-1133`
- `docs/research/runtime/uni-sec17-ghidra-2026-09-23.md:15-23`
