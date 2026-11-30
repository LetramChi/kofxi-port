# C1 tier review: EC94 spawn handler `0x8c0c5c38`

**Disposition:** T3; preserve `c_written: true`, `compared: true`, and `integrated_runtime: true`; set `meets_tier: false`.

## Source property

The lifted body polls at entry, clears `u8[parent+247]`, then calls guest helpers `0x8c0b16d4`, `0x8c0825e4`, `0x8c08d170`, and tail helper `0x8c0c62d6`. Its entry-only register transcription explicitly omits internal resume dispatch. The C adapter is available as an opt-in override. T3 applies because of the entry poll and guest-call paths.

## Existing evidence and limits

The EC94 group verifier reports 45 cases for this body. It compares full CPU/FPU context, all 16 MiB RAM, ordered accesses, cycles, and exact live-callee sequences; the cases cover allocation success/failure, index and cursor-boundary behavior, and FPSCR.SZ. The verifier and report are explicitly entry-only; the group report says there is no natural execution yet. Thus the result supports controlled differential correctness, not complete T3 interrupt/resume handling or natural runtime acceptance. `meets_tier: false`.

## Evidence

- `decomp/kofxi/src/uni_a029_0c5c38_regs.c:4-8,28-40,105-128`
- `docs/research/runtime/r01-ec94-remaining-2026-11-10.json:2-4,10,20-28,36-42,60-62,71-78`
- `docs/research/runtime/r01-ec94-remaining-2026-11-10.md:42-55,57-72,92-112`
- `docs/research/runtime/r01-dispatch-tables-2026-11-10.md:57-60`