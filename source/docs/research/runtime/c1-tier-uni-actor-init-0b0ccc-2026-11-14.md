# C1 tier review: UNI actor initializer (`0x8c0b0ccc`)

**Disposition:** T2; `compared: true`, `meets_tier: false`. Leave `integrated_runtime` unknown.

## Source property

The body initializes actor state and branches on `source`; it dispatches guest helpers through `UniSec4Calls`, including the configuration/context and transform paths. No poll site is present in the body. T2 applies because it calls other guest code.

## Retained evidence and limits

`f4-actor-initialization-cpu-composition-2026-10-10.json` records 300 isolated actor-init cases and effect/projectile/creation compositions. It checks CPU registers and cycles, ordered observed/private accesses, and all 16 MiB RAM; the isolated cases report no callees stubbed. It still limits descriptor/flags/word fixtures to PR=SZ=0 and excludes IRQ/resume/nonlocal return/banked/XF. Its whole-file `uni.c` digest differs from current source and is not a per-function identity. This preserves `compared: true`, but evidence does not establish an accepted same-session replay with positive per-address entry count, so T2 acceptance remains false. F4 reports also state normal boot was not switched to this creation route and A002/A003 handoff integration remains pending.

## Evidence

- `decomp/kofxi/src/uni.c:2136-2236`
- `docs/research/runtime/f4-actor-initialization-cpu-composition-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-no-stubs-2026-10-10.json`