# C1 tier review: EC94 spawn handler `0x8c0c4c32`

**Disposition:** T3; preserve `c_written: true`, `compared: true`, and `integrated_runtime: true`; set `meets_tier: false`.

## Source property

The lifted handler polls at entry, calls guest helpers `0x8c0b16d4`, `0x8c0825e4`, `0x8c08d170`, and tail-calls `0x8c0c62d6`. It preserves an FPSCR.SZ-sensitive `fr0` store and has allocation-failure and normal returns. The transcription explicitly omits internal resume dispatch. T3 applies.

## Existing verifier and limits

The EC94 pair verifier runs 29 synthetic cases for this handler, comparing full CPU/FPU context, 16 MiB RAM, ordered accesses, cycles, and four live guest-call sequences; five guards per case. It is `entry_only`; the pair report says neither handler has natural execution. This does not establish IRQ delivery at the entry poll, resume handling, or runtime acceptance. `meets_tier: false`.

## Evidence

- `decomp/kofxi/src/uni_a029_0c4c32_regs.c:4-10,31-43`
- `docs/research/runtime/r01-ec94-pair-2026-11-10.md:3-20,22-43,47-50`
- `recomp/tools/verify_uni_a029_ec94_pair.cpp:356-373`
