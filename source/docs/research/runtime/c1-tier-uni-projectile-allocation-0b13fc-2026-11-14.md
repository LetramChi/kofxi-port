# C1 tier review: UNI projectile allocator (`0x8c0b13fc`)

**Disposition:** T2; `compared: true`, `meets_tier: false`. Leave `integrated_runtime` unknown.

## Source property

The allocator branches on source and guest-calls allocation, slot-query/registration, actor initialization, placement, and task destruction helpers. No local poll is present. T2 applies because the body calls other guest code.

## Retained evidence and limits

`f4-projectile-allocation-no-stubs-2026-10-10.json` records 1,536 controlled cases across source, side, allocation failures, coordinate words, flags, parent descriptors, and slot occupancy. It checks return, ordered external reads/writes, and RAM from offset `0x180000` onward; no callees are synthetic. CPU-composition evidence adds R/FR, cycles, system registers, ordered private-stack/external accesses, and whole-RAM checks for 1,536 cases, but IRQ is excluded and the allocator adapters retain instruction contracts rather than semantic C binding. The artifact's `uni.c` hash (`301c524c56bbef2e72be5bf80a234cbac7e26d3aa2bfc4ca28b362726285db1c`) differs from current source (`6a057b87e7588c7a41e6ffb9504b53064bc36ee2a421037cb5e4c7c6c6e517fd`). The source comments and verifier report state the A003 handoff is not connected; controlled cases do not establish an accepted natural session replay with positive per-address entry count. Preserve comparison evidence, but T2 acceptance remains unmet.

## Evidence

- `decomp/kofxi/src/uni.c:2385-2440`
- `docs/research/runtime/f4-projectile-allocation-no-stubs-2026-10-10.json`
- `docs/research/runtime/f4-creation-allocators-cpu-composition-2026-10-10.json`
- `docs/research/runtime/f4-projectile-allocation-body-2026-10-10.md:65-87`