# C1 tier review: UNI task creation (`0x8c079918`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c079918` builds a task record and priority-list links using recovered C helpers; it ignores its `calls` parameter and has no guest-call fallback or IRQ-poll site. Its direct helpers are also recovered C, so T1 applies.

## Retained evidence and freshness

`f4-task-creation-no-stubs-2026-10-10.json` records 60 priority/pool/heap/list/data-size cases, no stubs, return and ordered-access comparisons, controlled object/heap bytes, and scheduler/pool state. Its `uni.c` hash is `96f096a3…43153ae1`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`, so the historical result is not bound to current source. Keep `compared` absent.

The verifier explicitly excludes full CPU ABI/cycles/IRQ, arbitrary heap and copy domains, and lifecycle integration. The separate lifecycle composition includes CPU state/cycles and full RAM but says the task body is not yet bound to shared semantic C; its task adapters retain interpreted pool/heap/fill/name-copy callees. Neither artifact establishes every T1 check for this current C body, so `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:1701-1743`
- `docs/research/runtime/f4-task-creation-no-stubs-2026-10-10.json`
- `docs/research/runtime/f4-task-lifecycle-cpu-composition-2026-10-10.json`
