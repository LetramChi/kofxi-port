# C1 tier review: UNI scene-side updater (`0x8c0cecec`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

The body clears one scene-status bit, scans four side-mask bits, and for each active side calls the recovered-C unsigned-threshold lookup `uni_8c0eb008`. Accepted indices update a scene flag, side index, and shared counter. It has no guest-code invocation, IRQ poll, or blocking path; T1 applies.

## Retained evidence and freshness

`f4-scene-continuation-selector-2026-10-10.json` includes this leaf in 4,096 update cases across two updater functions (256 masks × eight seed/flag configurations per leaf), plus a 65,594-case threshold lookup matrix. It compares return values, ordered accesses, observed flags/indices/counters and neighboring RAM, with real original SH-4 callees in the reference and real semantic C callees in the candidate. Its recorded source hash (`67ffbbf9…6c1a0127`) differs from current (`6a057b87…c6e517fd`); ABI, cycles, private stack and IRQ are explicitly excluded. Preserve `compared: true`; current-source T1 cycle and negative-control checks remain absent, so `meets_tier` stays false.

## Evidence

- `decomp/kofxi/src/uni.c:267-278`
- `docs/research/runtime/f4-scene-continuation-selector-2026-10-10.json`
- `docs/research/runtime/f4-scene-continuation-selector-2026-10-10.md:17-35`
