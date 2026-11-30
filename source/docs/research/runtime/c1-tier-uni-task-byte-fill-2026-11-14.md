# C1 source classification: task byte fill `0x8c022be0` (2026-11-14)

The original body is a do/while byte-fill loop. Its guest backedge carries an IRQ poll, so this body is T3 even though the recovered C semantic helper itself is a direct memory-write loop (`decomp/kofxi/src/uni.c:1608-1618`; `recomp/devices/uni_task_memory_abi.h:11-23`).

Existing verification covers 262,144 bounded fill cases (counts 1–256, all byte values, four alignments), ordered writes, observed RAM, CPU context, and cycles. It deliberately sets `next_event` to the maximum value, so no IRQ is delivered at the entry/backedge polls. The composition evidence also excludes IRQ/resume and does not run the wrapped count-zero path to return. Thus the function has strong bounded equivalence evidence but lacks T3's poll-delivery/resume requirements; keep `meets_tier: false`.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [ABI wrapper](../../../recomp/devices/uni_task_memory_abi.h), [closure audit](f4-closure-audit-2026-10-10.md), [composition record](f4-task-byte-memory-cpu-composition-2026-10-10.json), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
