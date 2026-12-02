# C1 tier review: UNI side-retirement coordinator (`0x8c0cec4a`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

The body truncates the side value to a byte, clears that side's record byte, updates two masks, then calls three recovered-C helpers (`0x8c0cee14`, `0x8c0ceec4`, `0x8c095732`) in order before writing two words and the final side bit. These are direct C calls, not guest invocations; there is no IRQ poll or blocking path. T1 applies.

## Retained evidence and freshness

`f4-side-retirement-2026-10-10.json` includes this body in a four-function, 4,096-case matrix (256 byte values × four layouts × four functions). It compares ordered external accesses and full 16 MiB RAM except the fixture's private stack, with real native callees. Its recorded `uni.c` hash (`f9c5866f…625dd5b10`) differs from current (`6a057b87…c6e517fd`). ABI, cycles, IRQ and runtime integration are excluded. Preserve `compared: true`; current-source T1 cycle and negative-control checks are missing, so `meets_tier` stays false.

## Evidence

- `decomp/kofxi/src/uni.c:203-216`
- `docs/research/runtime/f4-side-retirement-2026-10-10.json`
- `docs/research/runtime/f4-side-retirement-2026-10-10.md:8-41`
