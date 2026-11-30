# C1 tier review: A029 register callee `0x8c0bf808`

**Disposition:** T3; preserve `compared: true` and `integrated_runtime: true`; set `meets_tier: false`.

## Source property

The register transcription saves an 8-byte private frame, branches on its selector, invokes guest `0x8c010978` on three paths, then invokes `0x8c086f54`. The adapter's entry poll is explicitly listed as fixed in the A029 callee composition; internal resume dispatch is not reproduced. T3 applies.

## Retained evidence and limits

`r01-callees-compose-2026-11-10.json` reports 77 composition cases, 209 guards, 393 outer calls, 54,152 poll deliveries, and full 16 MiB RAM, but explicitly `entry_only: true` and `runtime_acceptance: false`. The separate IRQ-callee report exercises two controlled calls involving `0x8c0bf808`, both marked `natural_fixture: false`; it does not establish a live per-address replay or the callee's complete interrupt/resume semantics. Its generated register body also explicitly omits internal resume dispatch. Preserve the existing comparison/integration bits, but T3 acceptance is not met.

## Evidence

- `decomp/kofxi/src/uni_a029_0bf808_regs.c:4-9,17-73`
- `docs/research/runtime/r01-callees-compose-2026-11-10.json`
- `docs/research/runtime/r01-0c3b34-irq-callees-2026-11-10.json:99-117`
- `docs/research/runtime/r01-transitive-closure-2026-11-10.md:119-122`