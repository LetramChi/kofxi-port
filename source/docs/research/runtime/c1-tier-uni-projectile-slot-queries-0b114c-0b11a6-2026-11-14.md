# C1 tier review: UNI projectile slot queries (`0x8c0b114c`, `0x8c0b11a6`)

**Disposition:** both T1; leave `compared` absent and set `meets_tier: false`.

## Source properties

`uni_8c0b114c` counts empty entries among eight slots for the descriptor-selected side. `uni_8c0b11a6` returns the first empty slot or `0xFFFFFFFF`. Both use only `uni_projectile_slot_read` to read the registry; neither calls guest code, writes memory, polls IRQ, or returns nonlocally. T1 applies.

## Evidence and freshness

`f4-projectile-slots-2026-10-10.json` reports 32,768 differential cases across both functions (256 occupancy masks × 64 descriptors × two queries), comparing return values, ordered registry reads, and absence of writes. The recorded `uni.c` hash is `86c49877…9d426736`; the CPU-composition record also has a mismatching source hash (`6af57aa1…c26d355`). Current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`; neither retained run is bound to current source.

The separate CPU-composition artifact checks full CPU state/cycles but retains the original CPU query loops and shares only the C slot-read helper; it is not proof of timing for the current C query bodies. The overlay had no `compared` value for either query, and this classification leaves it absent because the retained runs are source-stale. Current-source T1 cycle and negative-control evidence is absent; both `meets_tier` values are false.

## Evidence

- `decomp/kofxi/src/uni.c:2365-2383`
- `docs/research/runtime/f4-projectile-slots-2026-10-10.json`
- `docs/research/runtime/f4-projectile-slots-cpu-composition-2026-10-10.json`
- `docs/research/runtime/f4-projectile-allocation-body-2026-10-10.md:6-10`
