# C1 tier review: UNI side-retirement primary updater (`0x8c0cee14`)

**Disposition:** T1; preserve `compared: true` and set `meets_tier: false`.

## Source property

The body truncates the side argument to a byte, calls the recovered-C unsigned-threshold lookup `uni_8c0eb008` on the side's 32-bit table value, and on an accepted index updates one flag, one index, one byte, and three halfwords in order. No guest invocation, IRQ poll, or blocking path; T1 applies.

## Retained evidence and freshness

`f4-side-retirement-2026-10-10.json` names this function in a four-function matrix of 4,096 cases (256 byte indices × four layouts × four functions). It checks ordered external accesses and full 16 MiB RAM except the fixture's private stack; the original path uses real SH-4 callees. The stored `uni.c` hash (`f9c5866f…625dd5b10`) differs from current (`6a057b87…c6e517fd`). ABI, cycles, IRQ, and runtime integration are excluded. Preserve `compared: true`; current-source T1 cycle and negative-control checks remain missing, so `meets_tier` stays false.

## Evidence

- `decomp/kofxi/src/uni.c:177-189`
- `docs/research/runtime/f4-side-retirement-2026-10-10.json`
- `docs/research/runtime/f4-side-retirement-2026-10-10.md:15-41`
