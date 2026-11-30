# C1 tier review: UNI type-2 animation operand handlers (`0x8c085234`, `0x8c0853d6`)

**Disposition:** both T1; preserve each existing `compared: true` and set `meets_tier: false`.

## Source properties

- `0x8c085234` (`uni_sec10_record_type2_w4`) reads two operand words, calls `uni_sec10_record_type2_bytes` (a recovered-C RAM helper), writes record words, and returns four.
- `0x8c0853d6` (`uni_sec10_record_type2_w6`) reads three operand words, calls the same RAM helper, writes record words, and returns six.

Neither body calls guest code or polls IRQ; the shared helper contains only RAM reads/writes. Both are T1.

## Evidence and limits

`uni-full-dispatch-coverage-2026-10-23.json` records 357 runtime calls to `0x8c085234` and zero observed calls to `0x8c0853d6`. These are coverage observations, not differential results. The replay in that artifact is not evidence of C-body activation for these addresses. No retained current-source per-body differential/cycle result was found. Preserve the existing `compared: true` overlay fields, but do not treat runtime coverage as C1 PASS evidence. T1 cycle totals and negative controls remain unproven; both `meets_tier` values are false.

## Evidence

- `decomp/kofxi/src/uni.c:3384-3398` (`0x8c085234`)
- `decomp/kofxi/src/uni.c:3400-3414` (`0x8c0853d6`)
- `decomp/kofxi/src/uni.c:3361-3367` (shared RAM helper)
- `docs/research/runtime/uni-full-dispatch-coverage-2026-10-23.json:484-528`
