# C1 tier review: UNI resource cleanup (`0x8c0a082e`)

**Disposition:** T2; preserve `compared: true`; `meets_tier: false`. Leave `integrated_runtime` unknown.

## Source property

Both `kind` branches dispatch guest calls through `UniSec4Calls`: `0x8c0a0648` or `0x8c01cfa8`. The rest performs ordered resource/task-record reads and cleanup writes. No local poll is documented; T2 applies because the body calls other guest code.

## Retained evidence and limits

`f4-object-cleanup-branches-2026-10-10.json` records 42 passing captured states, two unsupported states, and zero failures. The real deeper callees execute; external ordered accesses and 16 MiB RAM match outside the fixture's private stack. This supports `compared: true` and a captured-fixture differential. It does not show accepted same-session replay with a positive entry count for this address, and only two `kind1` versus 45 `kind0` calls were observed; index/kind/alias coverage is not exhaustive. ABI, cycles, and IRQ are excluded. Its whole-file `uni.c` hash (`5e6ba2bf286befc844a15ebe5811b0dd99a000d54fc5dd3995d9c53ebdb65505`) differs from current source; no per-function source digest is retained. The T2 acceptance requirement is not met.

## Evidence

- `decomp/kofxi/src/uni.c:1557-1587`
- `docs/research/runtime/f4-object-cleanup-branches-2026-10-10.md`
- `docs/research/runtime/f4-object-cleanup-branches-2026-10-10.json`