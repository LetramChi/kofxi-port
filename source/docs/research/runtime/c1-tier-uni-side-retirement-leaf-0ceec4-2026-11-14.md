# C1 tier review: UNI side-retirement lookup (`0x8c0ceec4`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

The body truncates the side index to a byte, reads the table value at `0x8c27cbb8 + side*504`, and passes it to the recovered-C threshold helper `uni_8c0eb054`. If the result is at most 9, it sets one status bit, stores the index, and clears one byte. It contains no guest-code call, IRQ poll, or blocking path. T1 applies.

## Retained evidence and freshness

`f4-side-retirement-2026-10-10.json` includes this function in a four-function, 4,096-case matrix (256 byte indices × four layouts per function), using the real native callees. It compares ordered external accesses and full 16 MiB RAM except the fixture's private stack. The stored `uni.c` hash (`f9c5866f…625dd5b10`) differs from current (`6a057b87…c6e517fd`); ABI, cycles, IRQ, and runtime integration are excluded. Preserve the existing `compared: true`, but `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:190-198, 256-266`
- `docs/research/runtime/f4-side-retirement-2026-10-10.json`
- `docs/research/runtime/f4-side-retirement-2026-10-10.md:21-41`
