# C1 tier review: UNI input second-test routine (`0x8c07a210`)

**Disposition:** T3; preserve existing `compared: true`; set `meets_tier: false`.

## Source property

`uni_8c07a210` dispatches several original guest routines through `calls->invoke_regs` and has five explicit IRQ poll sites: `0x8c07a29a`, `0x8c07a308`, `0x8c07a354`, `0x8c07a384`, and `0x8c07a3b8`. T3 applies.

## Retained evidence and acceptance

`f4-timing-tag-route-2026-10-11.md` reports 1–3 captured input-route entries per body and differential checks of return, ordered accesses, RAM and transcribed cycles; it lists `0x8c07a210` among 16 passing bodies. This supports keeping its existing `compared: true`.

The retained evidence does not establish positive C activation in a session or delivered IRQ/RTE at each of the five poll sites, `FPSCR` variants, or interrupted resume. Therefore T3 is not met. No runtime acceptance is implied.

## Evidence

- `decomp/kofxi/src/uni.c:12867-13419`
- `docs/research/runtime/f4-timing-tag-route-2026-10-11.md:84-104`
- `docs/research/runtime/f4-input-command-classes-2026-10-11.md:42-43`
