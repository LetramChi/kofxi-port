# C1 tier review: UNI input-action body (`0x8c080d10`)

**Disposition:** T3; preserve existing `compared: true` and set `meets_tier: false`.

## Source property

`uni_8c080d10` makes two `invoke_regs` guest calls: first to `0x8c07f724`, conditionally to `0x8c07914e`. The first callee is a dispatch body with paths that call `0x8c07a920` and `0x8c07a210`; those callees have explicit IRQ poll sites and are already classified T3. Thus the transitive execution path from `0x8c080d10` includes T3 poll points, although this body's own source has no explicit poll callback. T3 applies.

## Retained evidence and acceptance

`f4-timing-tag-route-2026-10-11.md` includes `0x8c080d10` among 16 bodies with 1–3 captured-entry differential passes, comparing return, ordered accesses, RAM, and transcribed cycles. This supports preserving `compared: true`. The same report says captures were made with the input C group disabled; the enabled group route diverges by about 49 cycles per frame. It does not establish an equal session replay with positive C entry evidence for this address, IRQ delivery/RTE at the transitive poll sites, `FPSCR` variants, or interrupted resume. `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:12525-12638`
- `decomp/kofxi/src/uni.c:14528-14530,14595-14597,14678-14680,14710-14712,14742-14744,14778-14780,15897-15899,16039-16041`
- `docs/research/runtime/c1-tier-uni-command-matcher-a920-2026-11-14.md`
- `docs/research/runtime/c1-tier-uni-input-test-a210-2026-11-14.md`
- `docs/research/runtime/f4-timing-tag-route-2026-10-11.md:84-104`
