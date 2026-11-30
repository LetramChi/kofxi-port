# C1 tier review: UNI request transfer (`0x8c055784`)

**Disposition:** T3; preserve existing `compared: true`; set `meets_tier: false`.

## Source property

`uni_8c055784` handles output-buffer bounds, copies 14 bytes in C, updates queue state, and reports errors through guest `0x8c0336a8`. The CPU adapter `kofxi::call_request_transfer` also calls guest `0x8c0fc7e0` on the successful transfer path and polls for IRQ at entry. Guest calls make it at least T2; the entry poll makes it T3.

## Retained evidence

`f4-request-transfer-c-2026-10-10.md` records 2,688 directed C-vs-original cases for signed count limits, wrap, overlap and two alignments, including ordered accesses and full RAM except private stack. `tramo-harness-modes-2026-10-11.md` records 288 adapter ABI cases, 144 with the entry-poll condition enabled; return, ordered accesses, full RAM and full `Ctx` (including FPSCR) are compared. The verifier and report explicitly state that delivered IRQ/RTE are not covered by the bare harness.

The retained request-tramo replay records 2,588 transfer entries across 7,400 frames with equal behavior-bearing fields against the translated baseline. This supports natural/session coverage but does not establish delivered IRQ at the transfer poll.

## Acceptance

Keep `meets_tier: false`: no retained evidence exercises delivered IRQ at the entry poll, FPSCR variants, and resume through RTE. The ABI cases compare one context configuration and suppress actual IRQ delivery; the C differential excludes CPU/IRQ.
