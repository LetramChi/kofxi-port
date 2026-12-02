# C1 tier review: UNI request queue helpers (`0x8c031eb0`, `0x8c01cfa8`)

**Disposition:** both are T2 by source call paths. Preserve their existing absence of `compared`; keep `meets_tier: false`.

## Source property

`uni_8c031eb0` enqueues a request, calls guest tick `0x8c021dfe`, and can report errors through guest `0x8c0336a8`. `uni_8c01cfa8` applies resource/system guards, then delegates to `uni_8c031eb0` and uses the same guest error reporter. Neither body contains a direct IRQ poll or blocking wait; each calls other guest code, so T2.

## Verification boundary

`recomp/tools/verify_uni_scene_transition.cpp` contains isolated directed loops for both entry points: 2 × 5 × 6 × 5 × 4 = 1,200 cases each, covering enabled state, counts, cursors, capacities and aliases. The harness sets guest `next_event` to `UINT64_MAX`, so the cases exclude IRQ delivery. No current run result is retained for this directed mode.

Historical reports preserve narrower compositions: `f4-request-queue-composition-2026-10-10.md` reports 42 valid captured states for the cleanup path containing `0x8c031eb0`, with two unsupported fixtures; `f4-resource-release-composition-2026-10-10.md` reports 42 valid captured states for release through `0x8c01cfa8`, also with two unsupported fixtures. Both reports exclude CPU ABI/cycles/IRQ and explicitly leave F4 open. Their JSON source hashes are historical and differ from current source.

Those results do not satisfy T2's natural-fixture/session replay requirements with a positive entry counter. Preserve the overlay's missing `compared` fields and leave `meets_tier` false.
