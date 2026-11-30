# C1 tier review: EC94 spawn handler `0x8c0c56f4`

**Disposition:** T3; preserve `c_written: true`, `compared: true`, and `integrated_runtime: true`; set `meets_tier: false`.

## Source property

The simple spawn handler polls at entry, makes three live helper calls, then tail-calls `0x8c0c62d6`. It has an FPSCR.SZ-sensitive `fr0` store and allocation-failure/normal returns. Its transcription does not reproduce internal resume behavior. T3 applies.

## Existing verifier and limits

The group verifier reports 45 entry-only cases for this handler, checking full context, 16 MiB RAM, ordered accesses, cycles, FPSCR, and live calls, with 1,525 guards across the verifier set. The report explicitly excludes natural execution and internal resume; the natural-probe run recorded zero entries. This does not prove IRQ delivery or runtime acceptance. `meets_tier: false`.

## Evidence

- `decomp/kofxi/src/uni_a029_0c56f4_regs.c:27-40`
- `docs/research/runtime/r01-ec94-remaining-2026-11-10.md:16-18,92-106,130-135`
- `docs/research/runtime/r01-ec94-natural-probe-2026-11-12.md:22-46`
