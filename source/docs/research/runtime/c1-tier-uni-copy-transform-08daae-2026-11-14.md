# C1 tier review: UNI transform-record copy (`0x8c08daae`)

**Disposition:** T1; `compared: true`, `meets_tier: false`. Leave `integrated_runtime` unknown.

## Source property

`uni_8c08daae(destination, source)` copies selected byte, halfword, and word fields in observed order, including overlapping source/destination ranges. It uses HAL memory accessors only; there is no guest dispatch, poll, or blocking path. T1 applies.

## Retained evidence and limits

`f4-actor-transform-2026-10-10.json` directly exercises both `0x8c08da18` and `0x8c08daae` in 12,288 cases: 256 sequential byte patterns, four alignments, and six source displacements. It compares r0, ordered external accesses, and all observed fixture RAM bytes. `f4-actor-transform-integration-2026-10-10.json` also records 300 actor-init cases with this leaf executed directly, but leaves three other callees as stubs. The verifier artifacts record `uni.c` hashes different from the current file, and no per-function body digest, cycles, ABI, IRQ, or standalone runtime-integration proof is provided. Therefore preserve the historical comparison but do not mark the T1 tier met or runtime integration established.

## Evidence

- `decomp/kofxi/src/uni.c:1803-1816`
- `docs/research/runtime/f4-actor-transform-2026-10-10.json`
- `docs/research/runtime/f4-actor-transform-integration-2026-10-10.json`