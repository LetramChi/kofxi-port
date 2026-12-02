# C1 tier review: scene continuation selector `0x8c0cd84c`

**Disposition:** T2; preserve `c_written: true` and `compared: true`; leave `integrated_runtime` unknown; set `meets_tier: false`.

## Source property

`uni_8c0cd84c` calls guest routines `0x8c0a39c8`, `0x8c0a3b50`, `0x8c0a3af0`, `0x8c0cecec`, and `0x8c0ced80` along conditional paths. T2 applies.

## Existing evidence and limits

The F4 continuation-selector report compares the selector over 4,096 cases and composes it with real C dependencies; it also reports 65,594 lookup cases and 4,096 update cases. The tested dimensions include scenes, selection/activity masks, modes, and layouts. The report explicitly excludes ABI, cycles, private stack, and IRQ; it says boot activation is absent and leaves temporal/runtime integration open. It does not establish the required natural fixture plus equal-session replay with a nonzero entry counter. Keep `meets_tier: false`; do not infer runtime integration from isolated semantic differential evidence.

## Evidence

- `decomp/kofxi/src/uni.c:298-336`
- `docs/research/runtime/f4-scene-continuation-selector-2026-10-10.md:5-13,24-42`
- `docs/research/runtime/f4-closure-audit-2026-10-10.md:486-488`