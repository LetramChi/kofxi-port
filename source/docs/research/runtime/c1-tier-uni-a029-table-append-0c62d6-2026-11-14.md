# C1 tier review: A029 table append helper `0x8c0c62d6`

**Disposition:** T1; preserve `c_written: true`, `compared: true`, and `integrated_runtime: true`; set `meets_tier: true`.

## Source property

The body has no guest callees, no FPU operations, and no poll hook. It spills its arguments, exits for a null actor, exits when the table counter is at least 32, or appends a word and increments the counter. Its private 12-byte frame and each memory access/cycle charge are transcribed. T1 applies.

## T1 evidence

The existing verifier compares full CPU context, all 16 MiB RAM, ordered accesses, and cycles against emitted SH-4 code across 96 synthetic cases: 16 null-actor inputs and 80 actor inputs spanning counters 0, 1, 31, 32, and 255 plus all combinations of `0x0000`, `0x7fff`, `0x8000`, and `0xffff` argument words. Each case exercises five negative controls (cycle, register, T bit, RAM byte, and access-order corruption); the verifier requires at least 15 such guards, and the reported run completed with 675. These satisfy the T1 checks.

The separate `natural=1` sample is explicitly only a natural-like snapshot, not a real call to this handler. The R01 fixtures and 600-frame scenario did not execute it, and it remains entry-only without IRQ/replay coverage. Those are not T1 requirements; this result does not claim runtime acceptance or R01 closure.

## Evidence

- `decomp/kofxi/src/uni_a029_0c62d6_regs.c:4-9,17-69`
- `recomp/tools/verify_uni_a029_0c3b34_callees.cpp:196-226,294-334,396-401`
- `docs/research/runtime/r01-c3b34-callees-2026-11-10.md:3-6,10-11,16-22,24-39,41-56,65-75`