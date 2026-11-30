# C1 tier review: UNI animation operand handlers (`0x8c085160`, `0x8c0852a2`, `0x8c08544c`)

**Disposition:** all three T1; preserve existing `compared: true` and set `meets_tier: false`.

## Source properties

- `0x8c085160` (`uni_sec10_record_type1_w4`) reads two operand words and updates the record using `uni_sec10_store_field`, a recovered-C RAM helper.
- `0x8c0852a2` (`uni_sec10_record_type1_w6`) reads three operand words and uses the same RAM helper for sign-extended fields.
- `0x8c08544c` (`uni_sec10_record_type3_w6`) reads three operand words and invokes `uni_sec10_record_type3_limit`, a recovered-C RAM helper.

These bodies and their local helpers contain no guest-code call or IRQ poll; T1 applies to each.

## Evidence and limits

`uni-full-dispatch-coverage-2026-10-23.json` records zero observed runtime calls to each address. These are coverage observations, not differential PASS results. No retained current-source per-body differential or cycle result was found for the three handlers. Preserve existing `compared: true` state, but do not treat zero observed calls as verification. T1 cycle totals and negative controls remain unproven; all three `meets_tier` values are false.

## Evidence

- `decomp/kofxi/src/uni.c:3289-3308` (`0x8c085160`)
- `decomp/kofxi/src/uni.c:3310-3331` (`0x8c0852a2`)
- `decomp/kofxi/src/uni.c:3445-3463` (`0x8c08544c`)
- `decomp/kofxi/src/uni.c:3277-3287` and `3416-3422` (local RAM helpers)
- `docs/research/runtime/uni-full-dispatch-coverage-2026-10-23.json:472-482,505-542`
