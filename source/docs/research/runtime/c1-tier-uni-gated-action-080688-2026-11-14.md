# C1: UNI gated action helper `0x8c080688`

**Classification:** T2; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c080688` (`decomp/kofxi/src/uni.c:18261-18491`) invokes guest helpers `0x8c07a3e2`, `0x8c07f67e`, `0x8c07feda`, and `0x8c07f724` through `calls->invoke_regs`; it has no local poll hook. This makes it T2.

## Existing evidence and gap

`f4-input-batch-2026-10-11.md` reports 2/2 synthetic-RAM body comparisons using a movement-scene RAM snapshot and caller-provided arguments. The verifier compares return, ordered accesses, and RAM outside the private stack. The report explicitly says this does not substitute for a live capture: the helper sits behind an input-table bit that none of the tested scenarios activates.

Thus no natural-fixture T1 result or accepted equal session replay with positive entry for this address is retained. `meets_tier` remains false; the synthetic body differential alone is insufficient for T2.