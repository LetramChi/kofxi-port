# C1 source classification: UNI register caller `0x8c0939b0` (2026-11-14)

`uni_a029_0939b0_regs` calls guest body `0x8c092c28` through `invoke_regs` after spilling its three arguments, so its source property is T2 (`decomp/kofxi/src/uni_a029_0939b0_regs.c:14-42`). The existing status flags `compared: true` and `integrated_runtime: true` are retained.

The exact R01 report records 32 synthetic cases passing Ctx/RAM, ordered accesses, cycles, and 675 guards, plus 6/6 opt-in executions in the Oswald resource scenario (`r01-c3b34-callees-2026-11-10.md:12-22,30-33`). It also explicitly reports no natural fixture, no IRQ/full replay, and no acceptance (`c1-parallel-candidate-audit-2026-11-13.md:12-15`; R01 report lines 37-47). These results do not satisfy T2's natural-fixture T1 check and equal session replay with a nonzero per-address entry counter. Therefore the label records the call property only: `meets_tier: false`.
