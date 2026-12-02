# C1 tier review: UNI effect allocator (`0x8c0b16d4`)

**Disposition:** T2; `compared: true`, `meets_tier: false`. Preserve the overlay's existing `integrated_runtime: true`; this evidence does not establish the full A002/A003 boot handoff.

## Source property

The allocator composes task creation, actor initialization, and conditional placement helpers, passing guest-call adapters through the call chain. It contains no local poll. T2 applies because it calls other guest code.

## Retained evidence and limits

The retained effect-allocation results cover 256 controlled cases across success/failure paths; the actor-configuration no-stub verifier reports no synthetic callees, and the CPU-composition result checks registers, cycles, ordered accesses/private stack, and full RAM for 256 effect-allocation cases. These support `compared: true`. The CPU composition retains instruction contracts for allocator adapters rather than proving semantic-C binding in normal runtime. Fixtures are finite; IRQ is excluded, and the full A002/A003 runtime handoff remains pending. The semantic-C evidence is from historical `uni.c` content and has no per-function source digest tied to the current body. The overlay already records `integrated_runtime: true`; preserve that user-kept state, but do not treat it as the T2 session-replay requirement. No accepted natural session replay with positive per-address entry is established, so T2 acceptance remains false.

## Evidence

- `decomp/kofxi/src/uni.c:2261-2279`
- `docs/research/runtime/f4-actor-configuration-no-stubs-2026-10-10.json`
- `docs/research/runtime/f4-actor-initialization-cpu-composition-2026-10-10.json`
- `docs/research/runtime/f4-creation-allocators-cpu-composition-2026-10-10.json`