# C1 tier review: UNI request sender (`0x8c05567c`)

**Disposition:** T3; preserve existing `compared: true`; set `meets_tier: false`.

## Source property

`uni_8c05567c` dispatches guest transfer/secondary handlers and reports errors through guest code. The CPU adapter `kofxi::call_request_send` has one explicit IRQ poll at entry, so this is T3.

## Retained evidence

`f4-request-send-abi-2026-10-11.json` records 20 ABI scenarios across two seeds, with real interpreted callees, full RAM/access and full `Ctx` comparisons. Its bare harness normalizes `next_event` and explicitly excludes delivered IRQ/RTE. The 7,400-frame adapter replay records 827 sender entries and identical behavior-bearing fields against the translated baseline.

The closure audit and `recomp/tests/test_request_irq.cpp` add real entry-poll coverage: VBlank-in is raised, delivery is asserted in both original and adapter runs, the handler acknowledges it and returns through RTE, and the test compares registers/banks, SR, cycles, RAM outside the private stack, and ordered accesses. It does not compare `FPSCR` or all `Ctx` fields under the interrupt, and it exercises only the default FP state.

## Acceptance

Keep `meets_tier: false`. The entry IRQ and resume path have evidence, but T3 also requires FPSCR variants; none are tested. The interrupted-run test also does not compare full `Ctx`, while the full-context ABI cases run with IRQ delivery disabled.
