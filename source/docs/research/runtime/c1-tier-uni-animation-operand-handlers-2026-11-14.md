# C1 tier review: UNI animation operand handlers (`0x8c085000`, `0x8c08506c`, `0x8c0850d0`)

**Disposition:** all three T1; preserve existing `compared: true` and set `meets_tier: false`.

## Source properties

- `0x8c085000` (`uni_sec10_record_type1_w2`) reads one operand word and conditionally writes record bytes/words.
- `0x8c08506c` (`uni_sec10_record_type2_w2`) reads one operand word and calls `uni_sec10_record_type2_bytes`, a recovered-C RAM helper, before writing the record.
- `0x8c0850d0` (`uni_sec10_record_type3_w4`) reads two operand words, updates the record, and calls `uni_sec10_record_type3_limit`, a recovered-C RAM helper.

None has a guest-code call, IRQ poll, blocking call, or nonlocal return. T1 applies to each.

## Evidence and limits

`uni-full-dispatch-coverage-2026-10-23.json` records runtime observations of zero calls to `0x8c085000`, 75 calls to `0x8c08506c`, and zero calls to `0x8c0850d0`. These call counts are coverage, not differential results. No retained current-source per-body differential/cycle result was found for these three handlers. Preserve their existing `compared: true` fields without treating runtime coverage as C1 PASS evidence. Exact T1 cycle checks and negative controls remain absent; all three `meets_tier` fields are false.

## Evidence

- `decomp/kofxi/src/uni.c:3255-3275` (`0x8c085000`)
- `decomp/kofxi/src/uni.c:3369-3382` (`0x8c08506c`)
- `decomp/kofxi/src/uni.c:3424-3443` (`0x8c0850d0`)
- `docs/research/runtime/uni-full-dispatch-coverage-2026-10-23.json:426-470`
