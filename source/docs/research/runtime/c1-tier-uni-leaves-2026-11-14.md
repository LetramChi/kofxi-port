# C1: UNI leaf properties (14-nov-2026)

> **Superseded draft (noted 2026-11-15).** This file was never committed or linked. The same 11 addresses are classified T1 with `meets_tier: false` in [`c1-tier-uni-callers-2026-11-14.md`](c1-tier-uni-callers-2026-11-14.md), which is the evidence the status overlay cites. Kept for reference only; it adds no classification.

These 11 currently untiered C-written UNI bodies are direct leaves: their
source bodies use guest-memory accessors and/or source-local arithmetic, but do
not call another guest body or contain a poll/blocking path. All remain
`meets_tier:false`; source properties are not verifier acceptance.

| Address | Direct source property |
|---|---|
| `0x8c082408` `uni_queue_extended_position` | Enqueues context/value/x/y with ordered guest-memory accesses, `uni.c:7219–7230` |
| `0x8c082528` `uni_queue_extended_value` | Enqueues context/value and increments the queue index, `uni.c:7231–7239` |
| `0x8c0825e4` `uni_request_animation` | Writes animation ID and sets the pending bit, `uni.c:521–530` |
| `0x8c084e7c` `uni_sec10_record_nop` | No-op that returns zero, `uni.c:3175–3182` |
| `0x8c084e96` `uni_sec10_record_type0_w0` | Conditional fixed-field writes, no guest calls, `uni.c:3184–3203` |
| `0x8c095fd6` `uni_object_commit_script_slot` | Copies the pending script pointer, updates two flag bits, clears a halfword, `uni.c:3465–3479` |
| `0x8c0a3614` `uni_opponent_side` | Returns a side comparison, `uni.c:3835–3841` |
| `0x8c0a377a` `uni_descriptor_fighter_context` | One descriptor-indexed guest-memory read, `uni.c:3849–3854` |
| `0x8c0bcee8` `uni_select_external_parameters` | One remap read and one table read, `uni.c:3815–3822` |
| `0x8c0bc8e8` `uni_select_script_section` | Remap/flag selection and direct table reads, `uni.c:486–506` |
| `0x8c0c5fe0` `uni_reset_collision_work` | Direct object-state reset with a four-iteration store loop, `uni.c:7241–7251` |

None of these addresses has an exact record in
`docs/decomp/kofxi/function_runtime_evidence.json`. The previous `compared:true`
flags do not establish T1's return/state/access/cycle checks or synthetic
negative controls. No verifier was rerun; no acceptance is claimed.
