# C1 tier review: UNI animation record callback (`0x8c084ef0`)

**Disposition:** T1; preserve existing `compared: true` and set `meets_tier: false`.

## Source property

`uni_sec10_record_type1_w0` is the C body for `0x8c084ef0`. It conditionally writes fixed bytes and words when `(mode & 0xFF) == 1`, returns zero, and makes no guest-code calls or IRQ polls. T1 applies.

## Retained evidence and freshness

The current C1 evidence set contains the recovered source and symbol/table records, but no retained current-source per-body differential or cycle result for this callback. `uni-full-dispatch-coverage-2026-10-23.json` records zero observed runtime calls to this address (`first_last_frame: null`); that is coverage evidence, not a differential PASS. Keep the pre-existing `compared: true` overlay value without treating it as proof of C1 acceptance.

No evidence found here establishes exact cycles or T1 negative controls. The body is labeled T1, but `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:3235-3253`
- `docs/research/runtime/uni-full-dispatch-coverage-2026-10-23.json:375-390`
- `docs/research/runtime/r01-resolvers-reconcile-2026-11-09.md:58-61`
