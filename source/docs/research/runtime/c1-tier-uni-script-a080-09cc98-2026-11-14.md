# C1 tier review: UNI script A080 (`0x8c09cc98`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

`uni_script_a080` reads two operand words, resolves the object slot through recovered-C helpers, checks mode and selector, and conditionally stores the first value through a recovered-C setter. This is a direct C call chain, not a guest-code invocation; the bodies perform RAM accesses and contain no IRQ poll or blocking path. T1 applies.

## Retained evidence and freshness

`a029-dispatch-verification-2026-10-24.json` records `SEC4_A080_PASS cases=131078`, including two resolver modes, all 16-bit words, and selector-mismatch cases, within a 23,386,143-comparison directed semantic suite. Its declared scope excludes natural runtime, CPU/cycle and IRQ acceptance. The artifact's `uni.c` hash (`7c4d9969…143a7f259`) differs from current (`6a057b87…c6e517fd`). Preserve the existing `compared: true`; the stale, directed result does not satisfy present-source T1 cycle and negative-control requirements, so `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:1111-1123`
- `decomp/kofxi/src/uni.c:603-615, 3572-3588`
- `docs/research/runtime/a029-dispatch-verification-2026-10-24.json`
