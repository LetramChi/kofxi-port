# C1 tier review: UNI script A075 (`0x8c09c6b8`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

`uni_script_a075` reads three operands and the signed round clock, selects one of seven comparisons, conditionally calls the recovered-C setter `uni_8c097d08`, updates its cycle-cost accumulator, and returns 3. The helper is direct C, not a guest invocation. There is no IRQ poll or blocking path; T1 applies.

## Retained evidence and freshness

The directed `SEC4_A075_PASS` result covers 784 combinations (modes, clock/reference edges, normal and sentinel values) and compares return, ordered accesses, RAM, and object state within a 20,950,379-comparison suite. Its verifier artifact `a029-dispatch-verification-2026-10-24.json` records `uni.c` hash `7c4d9969…143a7f259`, which differs from current `6a057b87…c6e517fd`, and declares no CPU/cycle/IRQ acceptance. The A075 report also derives path costs from generated blocks and records 515 runtime body executions plus 30 equal full-RAM keyframes; it does not report per-frame cycle equality or explicit negative controls. Preserve `compared: true`, but current-source T1 cycle and negative-control evidence is insufficient; `meets_tier` stays false.

## Evidence

- `decomp/kofxi/src/uni.c:649-684`
- `docs/research/runtime/a029-dispatch-verification-2026-10-24.json`
- `docs/research/runtime/f4-a075-clock-branch-2026-10-22.md:127-174`
