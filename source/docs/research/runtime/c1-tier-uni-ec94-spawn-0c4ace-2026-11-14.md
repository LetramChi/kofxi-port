# C1 tier review: EC94 spawn handler `0x8c0c4ace`

**Disposition:** T3; preserve `c_written: true`, `compared: true`, and `integrated_runtime: true`; set `meets_tier: false`.

## Source property

The lifted handler invokes the entry poll and then follows an EC94 spawn path with guest callbacks to `0x8c0b16d4`, `0x8c0825e4`, `0x8c08d170`, and `0x8c0c62d6`. It has an FPSCR.SZ-sensitive `fr0` store and two returns. The transcription is entry-only and explicitly omits internal resume dispatch. T3 applies.

## Existing verifier and limits

The pair verifier covers 29 synthetic cases for this handler and compares full CPU/FPU context, 16 MiB RAM, ordered accesses, cycles, and the four original live-call sequences. It is explicitly `entry_only`; the pair report states there is no natural execution yet. This does not establish IRQ delivery at the entry poll, FPSCR variant coverage at runtime, or resume handling. `meets_tier: false`.

## Evidence

- `decomp/kofxi/src/uni_a029_0c4ace_regs.c:4-10,31-43,168-190`
- `docs/research/runtime/r01-ec94-pair-2026-11-10.md:3-6,9-20,22-38,47-50`
- `recomp/tools/verify_uni_a029_ec94_pair.cpp:1-5,356-373`