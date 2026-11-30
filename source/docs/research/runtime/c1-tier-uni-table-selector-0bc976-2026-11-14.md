# C1: UNI table selector `0x8c0bc976`

**Classification:** T1; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

The address's private-frame implementation, `uni_8c0bc976` (`decomp/kofxi/src/uni.c:2470-2502`), saves descriptor/selector/variant into the caller-owned 16-byte guest local frame, tests three independent flag masks in order, selects the last matching table, applies the `0xffff` fallback, and returns the table entry address. It has no guest call or IRQ poll. Its optional `kofxi_sec4_lookup_trace` is a host observation hook, not guest execution. This is T1.

`uni_select_table_entry` at `uni.c:3605` is a separate semantic abstraction with the same address comment, but initializes its no-match slot to zero and does not model the scratch-frame contract. Do not treat its behavior as proof of the private-frame no-match path; the retained lookup evidence describes the private frame explicitly.

## Retained evidence and limits

`f4-action-table-effect-update-2026-10-10.json` records 32,768 lookup cases (8 bank combinations × 4 selectors × 256 variants × 4 offset words), checking r0, ordered private-frame/table accesses, and all 16 frame bytes. It explicitly excludes CPU ABI, cycles, IRQ, and runtime integration. It does not record a C1 negative-control result. Its `uni.c` digest (`2bd27d2a…`) is stale relative to the current source (`6a057b87…`). No verifier was rerun. Thus the existing `compared: true` remains metadata, not T1 acceptance.

Source: [`f4-action-table-effect-update-2026-10-10.json`](f4-action-table-effect-update-2026-10-10.json), plus `decomp/kofxi/src/uni.c`.