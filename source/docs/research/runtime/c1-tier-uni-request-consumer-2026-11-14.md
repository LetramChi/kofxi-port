# C1 tier review: UNI request consumer (`0x8c04b3d4`)

**Disposition:** T3; preserve existing `compared: true`; set `meets_tier: false`.

## Source property

`uni_8c04b3d4` scans queue entries, calls guest state/transfer/send handlers, and reports guest errors. Its CPU adapter, `kofxi::call_request_consumer` in `recomp/devices/uni_request_abi.h`, models the SR critical section and two interrupt poll points: function entry and the queue-loop back edge (`0x8c04b444`). This is T3, not T2.

## Retained evidence

`f4-request-consumer-abi-2026-10-11.json` records PASS for 44 captured snapshots plus 96 directed fixtures, comparing return, ordered RAM accesses, full RAM except private stack, and the complete SH-4 context. The fixture and ABI harness set `next_event` to `UINT64_MAX`; the ABI test explicitly excludes delivered IRQ/RTE. FPSCR is compared in that context, but no FPSCR variants are declared.

`f4-request-tramo-replay-2026-10-11.json` records a 7,400-frame replay with 11,435 consumer entries, equal behavior-bearing fields and ten keyframes against the translated baseline. `f4-request-default-activation-2026-10-11.json` records the default-boot replay with the same identity result and positive override counters. These support the T2 natural/session evidence, but do not establish IRQ delivery at each consumer poll or resume through RTE.

## Acceptance

Keep `meets_tier: false`: no retained test demonstrates IRQ delivery at both consumer poll points, the required FPSCR variants, and resume. The existing ABI PASS and session replay do not close those T3 obligations.
