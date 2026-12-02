# C1 tier review: EC94 release handler `0x8c0c5b42`

**Disposition:** T3; preserve `c_written: true`, `compared: true`, and `integrated_runtime: true`; set `meets_tier: false`.

## Source property

The lifted body polls at entry, selects an effect slot from the parent's descriptor, sets its release flag, calls guest `0x8c086f54`, clears the slot's bytes and FPSCR.SZ-dependent float store, then clears the table pointer. The adapter provides an opt-in `0x8c0c5b42` override. T3 applies because of the entry poll and guest call.

## Existing evidence and limits

The EC94 group differential covers 16 cases for this body, including empty/live slots and both FPSCR.SZ modes; it compares complete CPU/FPU context, 16 MiB RAM, ordered accesses, cycles, and the live callee sequence. It is explicitly `entry_only`, and the report says natural execution is not present. A later Kula action-attribution run predicted handler `0x5b42` for action 202 but did not observe its dispatch; the observed `0xbf808`/`0c62d6` calls were not attributable to it. Thus the differential validates controlled body semantics but not T3 runtime IRQ/resume behavior or natural entry; `meets_tier: false`.

## Evidence

- `decomp/kofxi/src/uni_a029_0c5b42_regs.c:4-8,23-30,50-78,115-138`
- `docs/research/runtime/r01-ec94-remaining-2026-11-10.json:2-4,9,20-28,36-42,58-59,71-78`
- `docs/research/runtime/r01-ec94-remaining-2026-11-10.md:57-72,92-112`
- `docs/research/runtime/r01-ec94-attribution-2026-11-12.md:70-80,91-127`