# C1 tier review: UNI script A033 (`0x8c0997cc`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

`uni_script_a033` reads two operands and an actor float, multiplies in single precision, applies the recovered-C `uni_ftrc` conversion, reads one of two base words, writes the low-halfword coordinate and clears `actor+0x4c`. It calls only local recovered-C arithmetic/memory helpers; no guest invocation or IRQ poll. T1 applies.

## Retained evidence and freshness

The A033 report records 983,280 directed cases, including all values of the second operand, ordinary and edge factors, and compares return, ordered accesses, written RAM and object state. It also records the FPUL/FR2/FR3 side effects as allowed ABI changes. The handler ran 3,859 times in a 33,446-frame capture with 30 full-RAM keyframes matching the guest baseline. The override charges 44/45 cycles per path, derived against generated blocks.

However, the verifier bundle `a029-dispatch-verification-2026-10-24.json` records `uni.c` hash `7c4d9969…143a7f259`, not the current `6a057b87…c6e517fd`; its scope excludes cycle and IRQ acceptance. The A033 report documents cycle pricing and RAM replay, but not per-case cycle-total comparison or explicit negative controls. Preserve `compared: true`; current-source T1 acceptance remains unproven, so `meets_tier` is false.

## Evidence

- `decomp/kofxi/src/uni.c:998-1025`
- `docs/research/runtime/a029-dispatch-verification-2026-10-24.json`
- `docs/research/runtime/f4-a033-lift-2026-10-22.md:63-81, 117-131`
