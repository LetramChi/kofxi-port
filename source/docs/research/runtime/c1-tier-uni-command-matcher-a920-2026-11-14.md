# C1 tier review: UNI command-history matcher (`0x8c07a920`)

**Disposition:** T3; preserve existing `compared: true`; set `meets_tier: false`.

## Source property

`uni_8c07a920` dispatches guest code through `calls->invoke_regs` at `0x8c07a1d0`, exposes an IRQ poll callback at `0x8c07aa10`, and has ten return exits that set `regs->pc = regs->pr`; a callee-modified PR can therefore produce non-local return behavior. T3 applies.

## Retained evidence and acceptance

`f4-timing-tag-route-2026-10-11.md` reports 3/3 captured-entry body differentials, including returns, ordered accesses, RAM and cycle checks, supporting the existing `compared: true`. The same report also records a session-level failure when this C body is enabled: the guest clock diverges in 24 frames, first at frame 1 by 102 cycles. Its poll-emission experiment was not accepted as a faithful IRQ schedule.

No retained result proves an equal session replay with positive C-entry evidence, IRQ delivery/RTE at the poll point, `FPSCR` variants, or correct resume across the ten return exits. Thus `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:13466-14153`
- `docs/research/runtime/f4-timing-tag-route-2026-10-11.md:88-104`
- `docs/research/runtime/f4-timing-tag-route-2026-10-11.md:129-200`
- `docs/research/runtime/f4-input-command-classes-2026-10-11.md:42`
