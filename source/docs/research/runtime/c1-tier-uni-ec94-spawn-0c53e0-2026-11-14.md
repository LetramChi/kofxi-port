# C1 tier review: EC94 spawn handler `0x8c0c53e0`

**Disposition:** T3; preserve `c_written: true`, `compared: true`, and `integrated_runtime: true`; set `meets_tier: false`.

## Source property

This handler polls at entry and makes six live guest calls, including alternate `0x8c0bca62` and `0x8c0939b0` paths. It contains an FPSCR.SZ-sensitive floating store. Its lifted body is entry-only; internal resume behavior is not reproduced. T3 applies.

## Existing verifier and limits

The BCDE verifier reports 64 cases for this handler: complete context, 16 MiB RAM, ordered accesses, cycles, FPSCR, live-call sequence, poll sequence, and 2,250 guards across the verifier set. The `polls=1` result is not proof of runtime IRQ delivery. The verifier is `entry_only`, and the natural probe recorded zero entries; `meets_tier: false`.

## Evidence

- `decomp/kofxi/src/uni_a029_0c53e0_regs.c:27-40`
- `docs/research/runtime/r01-ec94-bcde-2026-11-10.md:17-18,86-89,123-127,180-188`
- `docs/research/runtime/r01-ec94-natural-probe-2026-11-12.md:22-46,62-69`
