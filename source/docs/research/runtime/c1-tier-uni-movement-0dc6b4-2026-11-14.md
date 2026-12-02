# C1 tier review: movement-state helper `0x8c0dc6b4`

**Disposition:** T3; preserve `compared: true`, set `integrated_runtime: true` from the measured boot-activated run, and set `meets_tier: false`.

## Source property

The 894-byte register body calls guest functions through `invoke_regs` and has two explicit poll delivery sites (`0x8c0dc734`, `0x8c0dc784`). T3 applies.

## Runtime and comparison evidence

The F4 Kyo-vs-Oswald movement scenario boot-activates `uni_8c0dc6b4`; the measured `manual_c_functions_entered` list includes it. Across 240 frames, per-frame player RAM, lifecycle/input events, and cycles match the baseline (zero frame-cycle differences). This supports runtime integration and the T2 natural-session portion. The comparison is bounded: it samples player state and events, not full RAM/device state.

T3 acceptance is still unmet: the scenario explicitly has `irq_directed: false`. No directed IRQ delivery at each poll point, resume behavior, or FPSCR-variant evidence is recorded. `meets_tier: false`.

## Evidence

- `decomp/kofxi/src/uni.c:8777-8782,8970,9843`
- `docs/research/runtime/f4-mechanic-matrix.json:626-652,653-778`
- `docs/research/runtime/f4-movement-perframe-2026-10-11.md:25-42`