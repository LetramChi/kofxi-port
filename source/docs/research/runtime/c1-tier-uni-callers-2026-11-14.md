# C1: UNI leaf and caller properties (14-nov-2026)

Twenty-four untiered C-written UNI bodies have an exact source-address match
and a direct property supporting T1 or T2. These labels do not claim verifier
acceptance; each new overlay entry remains `meets_tier:false`.

| Address | Tier | Direct source property (`decomp/kofxi/src/uni.c`) |
|---|---|---|
| `0x8c082408` `uni_queue_extended_position` | T1 | Queue record writes and index update; no guest call or poll, lines 7219–7230 |
| `0x8c082528` `uni_queue_extended_value` | T1 | Queue record writes and index update; no guest call or poll, lines 7231–7239 |
| `0x8c0825e4` `uni_request_animation` | T1 | Writes the pending animation and state flag; no guest call or poll, lines 521–530 |
| `0x8c084e7c` `uni_sec10_record_nop` | T1 | No guest-memory access, guest call, or poll; returns zero, lines 3175–3182 |
| `0x8c084e96` `uni_sec10_record_type0_w0` | T1 | Conditional ordered record writes; no guest call or poll, lines 3184–3203 |
| `0x8c095fd6` `uni_object_commit_script_slot` | T1 | Moves script pointer and updates object fields; no guest call or poll, lines 3465–3479 |
| `0x8c0a3614` `uni_opponent_side` | T1 | Pure side predicate with zero fallback, lines 3835–3841 |
| `0x8c0a377a` `uni_descriptor_fighter_context` | T1 | One context-table read, lines 3849–3854 |
| `0x8c0bcee8` `uni_select_external_parameters` | T1 | Row lookup plus table read, lines 3815–3822 |
| `0x8c0bc8e8` `uni_select_script_section` | T1 | Selects and reads a table row without guest calls, lines 486–505 |
| `0x8c0c5fe0` `uni_reset_collision_work` | T1 | Ordered object-field clearing loop, no guest calls, lines 7241–7251 |
| `0x8c07ff10` `uni_normal_attack_is_far` | T2 | Calls external-parameter resolver and fighter-distance body, lines 3898–3913 |
| `0x8c075a2c` `uni_8c075a2c` | T2 | Dispatches several other guest bodies through the Sec4 call interface, lines 1417–1452 |
| `0x8c096016` `uni_resolve_script_entry` | T2 | Calls guest `uni_select_script_section` at `0x8c0bc8e8`, lines 508–519 |
| `0x8c097e5a` `uni_script_a001` | T2 | Conditionally calls guest `uni_request_animation` at `0x8c0825e4`, lines 542–553 |
| `0x8c099166` `uni_script_a028` | T2 | Calls guest `uni_object_commit_script_slot` at `0x8c095fd6`, lines 3481–3502 |
| `0x8c0a3644` `uni_descriptor_opponent_side` | T2 | Calls guest `uni_opponent_side` at `0x8c0a3614`, lines 3843–3847 |
| `0x8c0a37b8` `uni_descriptor_opponent_context` | T2 | Calls guest `uni_descriptor_opponent_side` at `0x8c0a3644`, lines 3872–3877 |
| `0x8c0a422e` `uni_fighter_horizontal_distance` | T2 | Calls guest fighter- and opponent-context selectors, lines 3879–3896 |
| `0x8c0bcf20` `uni_resolve_external_parameter` | T2 | Calls guest `uni_select_external_parameters` at `0x8c0bcee8`, lines 3824–3833 |
| `0x8c0bcfee` `uni_8c0bcfee` | T2 | Calls guest `uni_8c0bcf20`, lines 2656–2678 |
| `0x8c0bd30e` `uni_resolve_body_record` | T2 | Calls guest `uni_resolve_external_parameter`, lines 7257–7265 |
| `0x8c0c5fcc` `uni_prepare_collision_work` | T2 | Calls guest `uni_reset_collision_work` at `0x8c0c5fe0`, lines 7252–7256 |
| `0x8c0cd9c4` `uni_8c0cd9c4` | T2 | Calls several guest task/state bodies along selector branches, lines 142–175 |

No exact C1 verifier record for these addresses is present in
`function_runtime_evidence.json`. Existing `compared` or
`integrated_runtime` flags are not a substitute for tier evidence. T1 still
needs return/state/access/cycle checks plus negative controls; T2 needs a
natural fixture, equal replay, and positive per-address entry count. No
verifier was rerun and no acceptance is inferred.
