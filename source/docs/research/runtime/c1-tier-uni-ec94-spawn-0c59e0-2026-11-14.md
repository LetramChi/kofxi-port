# C1 tier review: EC94 slot-registration handler `0x8c0c59e0`

**Disposition:** T3; preserve `c_written: true`, `compared: true`, and `integrated_runtime: true`; set `meets_tier: false`.

## Source property

The handler polls at entry, calls the live allocation, initialization, and offset helpers, and writes the resulting node (including null on allocation failure) into the EC94 slot table. Its floating-point store is FPSCR.SZ-sensitive; its lifted transcription is entry-only. T3 applies.

## Existing verifier and limits

The BCDE verifier reports 64 cases for this body, including allocation success/failure and actor-byte branches, and checks complete context, 16 MiB RAM, ordered accesses, cycles, FPSCR, calls, and poll sequence. The verifier is `entry_only`. The natural probe did not cover the character-28 dispatch slot; no natural entry, IRQ-at-poll, or resume acceptance is established. `meets_tier: false`.

## Evidence

- `decomp/kofxi/src/uni_a029_0c59e0_regs.c:27-41`
- `docs/research/runtime/r01-ec94-bcde-2026-11-10.md:17-20,86-94,123-134,180-188`
- `docs/research/runtime/r01-ec94-natural-probe-2026-11-12.md:22-46,62-69`
