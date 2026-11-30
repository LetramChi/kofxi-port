# C1 tier review: UNI scene-side helpers

**Disposition:** `0x8c095568`, `0x8c095600`, and `0x8c095668` are T1 by source properties. Preserve `compared: false` for all; `meets_tier: false`.

## Source property

`uni_8c095568` performs direct global-byte reads/writes and a bounded side loop. `uni_8c095600` and `uni_8c095668` call the recovered-C `scene_side_modes` helper with constant modes; it scans the signed side count and calls recovered-C setters `uni_8c095718`/`uni_8c095732`. These functions have no guest-code bridge or IRQ poll. T1.

## Verification boundary

No exact-address verifier cases or retained PASS for these three helpers appear in `recomp/tools/verify_uni_resolvers.cpp` or the retained A029 aggregate. Their existing overlay records explicitly say `compared: false`; preserve that fact. There are no retained cycle totals, negative controls, natural-fixture results, or independent-oracle evidence. `meets_tier` remains false.
