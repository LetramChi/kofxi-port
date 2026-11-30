# C1 tier review: UNI animation zero-operand callbacks (`0x8c084f4a`, `0x8c084fa4`)

**Disposition:** both T1; preserve each existing `compared: true` and set `meets_tier: false`.

## Source properties

- `0x8c084f4a` (`uni_sec10_record_type2_w0`) conditionally writes fixed record bytes and words when the low mode byte is 1, then returns zero.
- `0x8c084fa4` (`uni_sec10_record_type3_w0`) does the same with type-3 constants, then returns zero.

Both bodies contain only direct RAM accesses and control flow: no guest-code call, IRQ poll, or nonlocal return. T1 applies to each.

## Evidence and limits

`uni-full-dispatch-coverage-2026-10-23.json` records 52 runtime calls to `0x8c084f4a` and zero observed calls to `0x8c084fa4`. Those counts describe runtime coverage only, not differential comparison. No retained current-source per-body differential or cycle result was found for either callback. Preserve the existing `compared: true` overlay fields without treating the coverage observations as C1 PASS evidence. T1 cycle totals and negative controls remain unproven, so both `meets_tier` values are false.

## Evidence

- `decomp/kofxi/src/uni.c:3205-3225` (`0x8c084fa4`)
- `decomp/kofxi/src/uni.c:3339-3357` (`0x8c084f4a`)
- `docs/research/runtime/uni-full-dispatch-coverage-2026-10-23.json:391-424`
