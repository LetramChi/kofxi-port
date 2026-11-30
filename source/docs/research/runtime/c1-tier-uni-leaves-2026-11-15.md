# C1: re-study of the UNI leaves and their tier labels (15-nov-2026)

**Artifacts:** the status overlay [`function_status.json`](../../decomp/kofxi/function_status.json) and the generated summary (re-rendered by `scripts/kofxi/render_function_manifest_summary.py`); the read-only scan is [`scripts/audit_uni_c1_tiers.py`](../../../scripts/audit_uni_c1_tiers.py). No verifier was run and no runtime was built, so every tier stays `meets_tier:false`.

**Replaces** the untracked draft `c1-tier-uni-leaves-2026-11-14.md`, whose premise ("currently untiered") was stale: commit 541e1e6 (14-nov) had already classified its 11 bodies.

**Supersedes** the first version of this same report (committed in 8791839). That version mapped address markers to functions wrongly, so some of its labels were wrong; section 0 lists every correction.

## 0. Corrections to the first version (same day)

| # | What the first version did | What is true | Action |
|---|---|---|---|
| 1 | Mapped each marker to the first function signature below it. Stacked markers got a neighbour's body (37 groups). | A marker sometimes sits above a group of helpers. The function it describes is the one whose name carries the address suffix; if the region has none, the first function. Two markers (`0x8c075a2c`, `0x8c0a42c8`) have no function in their region and resolve by a unique name match. | `find_bodies` rewritten; 195 bodies resolve, none ambiguous. |
| 2 | Signature regex skipped `float` functions. `0x8c0a522c` and `0x8c0a52ca` were lost. | Both exist. | Regex fixed. |
| 3 | Reported 16 T1 bodies as "calling other bodies" and relabelled them T2 (table B). Two of those relabels were wrong: `0x8c079e08` and `0x8c0fc9f4` call only raw memory accessors (`uni_heap_word_read`, `uni_task_byte_read`), which are not recovered bodies. | Under decision D8 only calls to a recovered body with an address are guest calls. The 079e08 report (14-nov) and the libc report (13-nov) already said T1. | Both reverted to **T1**. |
| 4 | Missed that `0x8c0a500c` reaches the guest body `0x8c0bcf20` through the helper `uni_read_external_combat_parameter`. | The helper calls `uni_resolve_external_parameter`, the recovered body at `0x8c0bcf20` (marker line 3824). | `0x8c0a500c` relabelled **T2**. |
| 5 | Listed the 17 flagged T2/T3 labels as "unreviewed". | Each is now read against source and its own report (section D). None changes. | Kept; reasons in D. |
| 6 | Said 36 bodies lacked `c_written`, with 7 pending. | Two of those 36 were mis-named (`0x8c0a522c`, `0x8c0a52ca`) and only exist after fix 2. | Both added (section C). |

## A. What was checked

| Check | Method | Result |
|---|---|---|
| Every C body resolves to one function | Marker → function rule of fix 1 | 195 bodies, 0 ambiguous |
| T1 bodies make no guest call, directly or through unmarked helpers | Direct scan, plus a closure through every unmarked `uni.c` function the body calls | 0 direct calls; 2 transitive hits (`0x8c0a500c`, `0x8c0a522c`), both now T2. After the fix, no T1 reaches a recovered body or a `calls->` pointer |
| The 16 T2 relabels of the first version | Each callee checked for a recovered body with an address | 14 call recovered bodies and stay T2; 2 call raw accessors and are reverted to T1 |
| Bodies with C lacking an overlay row | Marker addresses vs `c_written` | 9 with C; 2 added now; **7 pending** on C0 (section C) |
| The 17 flagged T2/T3 labels | Source and the report named in the overlay evidence | All 17 kept (section D). Two open points recorded in section E |

## B. The 15 relabels T1 → T2 (final)

Relabelled under D8: the body calls a recovered body with an address.

| Address | Name | Recovered body called |
|---|---|---|
| `0x8c07961e` | `uni_8c07961e` | `uni_8c08408c`, `uni_8c0b18f4`, `uni_8c0cf0d8`, `uni_8c0cf110` |
| `0x8c079918` | `uni_8c079918` | `uni_8c0fc9f4` |
| `0x8c0965a4` | `uni_8c0965a4` | `uni_8c09660a`, `uni_8c0966b2`, `uni_8c096722` |
| `0x8c096792` | `uni_interp_resolve_slot` | `uni_8c0a3806`, `uni_8c0d0c60` |
| `0x8c098a54` | `uni_script_a01b` | `uni_8c097d08` |
| `0x8c098e20` | `uni_script_a024` | `uni_8c097d08` |
| `0x8c099450` | `uni_script_a02c` | `uni_8c097d08` |
| `0x8c0995ee` | `uni_script_a02f` | `uni_8c0d0514` |
| `0x8c099684` | `uni_script_a031` | `uni_interp_resolve_slot` |
| `0x8c099a48` | `uni_script_a03a` | `uni_interp_resolve_slot` |
| `0x8c09be06` | `uni_script_a06a` | `uni_8c097d08` |
| `0x8c09c6b8` | `uni_script_a075` | `uni_8c097d08` |
| `0x8c09cc98` | `uni_script_a080` | `uni_8c097d08`, `uni_interp_resolve_slot` |
| `0x8c0a3b50` | `uni_8c0a3b50` | `uni_8c0a39c8`, `uni_8c0a3af0` |
| `0x8c0a500c` | `uni_combat_scaled_parameter` | `uni_8c0bcf20` (through `uni_read_external_combat_parameter`) |

Several callees are themselves T2 or T3, so these labels depend on tiers that are not met.

**Reverted to T1** (the first version relabelled them wrongly): `0x8c079e08` (`uni_8c079e08`, calls the raw accessor `uni_heap_word_read`; its [report](c1-tier-uni-heap-release-079e08-2026-11-14.md) says T1) and `0x8c0fc9f4` (`uni_8c0fc9f4` / `libc_strncpy`, calls raw accessors `uni_task_byte_read` and `uni_task_byte_write`; its [libc report](c1-tier-libc-leaves-2026-11-13.md) says T1).

## C. Bodies with C that were missing from the overlay

- Two bodies added in this pass, both `c_written:true`, `meets_tier:false`:
  - `0x8c0a522c` `uni_combat_receiver_scale` → **T2** (calls `uni_read_external_combat_parameter`, which reaches the recovered body `0x8c0bcf20`).
  - `0x8c0a52ca` `uni_combat_damage_bucket_scale` → **T1** (pure float computation; no calls).
- The 29 bodies added in the first version stay, with one change: `0x8c0a500c` is now T2 (section B).
- **Pending for 7** (absent from `function_inventory.generated.json`, so the overlay cannot describe them; C0 task 5 must regenerate the inventory first): `0x8c07794c` (proposed T1), `0x8c07799c` (proposed T1), `0x8c0779ec` (proposed T2), `0x8c077a44` (proposed T2), `0x8c077af4` (proposed T2), `0x8c07e94c` (proposed T2), `0x8c096074` (proposed T2). The proposals are textual; they need the reports for these addresses before they are applied.

## D. The 17 flagged T2/T3 labels: decisions

Each label was compared with the source body and with the report named in its overlay evidence. No label changes. The scan's proposed tier is shown for reference.

| Address | Name | Label | Scan proposed | Decision and reason |
|---|---|---|---|---|
| `0x8c022be0` | `uni_8c022be0` | T3 | T1 | Keep T3. The C fill loop has no poll, but the [byte-fill report](c1-tier-uni-task-byte-fill-2026-11-14.md) documents an IRQ poll on the original loop backedge that the C does not show. Open point E1. |
| `0x8c079e08` | `uni_8c079e08` | T2 → **T1** | T1 | Reverted (section B). |
| `0x8c080d10` | `uni_8c080d10` | T3 | T2 | Keep T3. Its two `invoke_regs` callees carry polls ([report](c1-tier-uni-input-action-080d10-2026-11-14.md)). A call into a body with a poll is a poll point on the path. |
| `0x8c0824b8` | `uni_a029_0824b8` | T3 | T2 | Keep T3. Calls `uni_a029_0c6338`, which has two polls and a register-entry poll ([register polls](c1-tier-a029-register-polls-2026-11-14.md)). |
| `0x8c08408c` | `uni_8c08408c` | T3 | T2 | Keep T3. Calls `uni_8c022be0`, which polls ([wrapper report](c1-tier-actor-clear-wrapper-2026-11-14.md)). |
| `0x8c0840fa` | `uni_extra_multiply_parts` | T3 | T1 | Keep T3. Pure arithmetic in C, but the original has a poll at `0x8C0840FA` itself ([A029 composition](a029-motion-register-composition-2026-10-25.md)). The scan cannot see a poll absent from the C. |
| `0x8c09811a` | `uni_script_a009` | T2 | T1 | Keep T2. The annotation names the original helper `0x8C0DB530`, which the C inlines as a plain store. The [resolver leaves report](c1-tier-uni-resolver-leaves-b-2026-11-14.md) classifies it T2. |
| `0x8c0991be` | `uni_script_a029` | T3 | T2 | Keep T3, **unverified** (open point E2). It calls five `uni_sec4_original_call` bridges, so T2 at least. The [composition contract](a029-082616-composition-contract-2026-10-25.md) does not state a poll. |
| `0x8c0b1788` | `uni_interp_forward_object` | T2 | T1 | Keep T2. Calls `uni_extern_8c079a54`, a guest body (overlay T2) declared outside `uni.c`. The scan missed it because it is not a body in this file. |
| `0x8c0b1804` | `uni_a029_0b1804` | T3 | T2 | Keep T3. Register-entry body with its own entry poll ([register polls](c1-tier-a029-register-polls-2026-11-14.md)). |
| `0x8c0b6388` | `uni_action_classification` | T3 | T1 | Keep T3. The [classifier report](c1-tier-uni-action-classification-0b6388-2026-11-14.md) records six poll boundaries in the native schedule. |
| `0x8c0bcfee` | `uni_8c0bcfee` | T2 | T1 | Keep T2. The original calls guest `0x8c0bcf20` (overlay T2, [report](c1-tier-uni-callers-2026-11-14.md)). Note: the C file has two functions for that address (`uni_resolve_external_parameter`, marked, and an unmarked `uni_8c0bcf20`); see E3. |
| `0x8c0bd116` | `uni_8c0bd116` | T2 | T1 | Keep T2. Calls guest `0x8c0bd2ba`, a recovered helper with its own overlay row (T1) that the scan cannot see because the helper has no marker. [Report](c1-tier-uni-action-metadata-0bd116-2026-11-14.md) says T2. |
| `0x8c0c3b34` | `uni_a029_0c3b34` | T3 | T2 | Keep T3. Its callees `0x8C0C6338` and `0x8C0A2060` have entry and backedge polls ([report](r01-0c3b34-irq-callees-2026-11-10.md)). |
| `0x8c0c6200` | `uni_a029_0c6200` | T3 | T1 | Keep T3. Its adapter performs the entry poll ([report](r01-0c6200-integration-2026-11-10.md)). |
| `0x8c0c6338` | `uni_a029_0c6338` | T3 | T2 | Keep T3. Two polls, documented in its [report](r01-0c6338-irq-2026-11-10.md). |
| `0x8c0fc9f4` | `uni_8c0fc9f4` | T2 → **T1** | T1 | Reverted (section B). |
| `0x8c06eddc` | `uni_8c06eddc` | T2 | T1 | Keep T2. Calls `uni_sec4_original_call` when no scratch frame is given, and the [report](c1-tier-uni-action-update-helpers-2026-11-14.md) says T2. |
| `0x8c075952` | `uni_8c075952` | T2 | T1 | Keep T2. Delegates to guest `0x8c0dc6b4` through the SEC4 bridge ([closure report](c1-tier-uni-closure-wrapper-2026-11-14.md)). |

## E. Open points (not resolved here)

- **E1. `0x8c022be0`.** The C has no poll; the report relies on the original's backedge poll. Confirm the poll against the original code, or accept the report. Until then the label stays T3, the stricter one.
- **E2. `0x8c0991be`.** T3 is unverified: the composition contract lists five bridges and no poll. Either find the poll (in the original or in `0x8c082616`) or lower the label to T2.
- **E3. Duplicate C function for `0x8c0bcf20`.** `uni_resolve_external_parameter` (line 3827, marked) and `uni_8c0bcf20` (line 2647, unmarked) both recover guest `0x8c0bcf20`, with different bodies. Only the marked one is counted. The source should keep one; this is a code-cleanup item, not a tier change.
- **E4. Helpers without a marker.** Recovered bodies such as `uni_8c0bd2ba` have overlay rows but no marker in `uni.c`, so the scan cannot see calls to them. Any future T1 claim must check the overlay row of each callee, not only the markers. The transitive closure used in section A does not know overlay rows either.

## F. What changed

- `docs/decomp/kofxi/function_status.json` (the only hand-kept file): 15 existing T1 rows set to T2 (14 from the first version, plus `0x8c0a500c`); 2 rows set back to T1 (`0x8c079e08`, `0x8c0fc9f4`); 29 bodies added in the first version; 2 bodies added now (`0x8c0a522c` T2, `0x8c0a52ca` T1). Every added row has `meets_tier:false`.
- `c_written`: 380 (was 378). Tiers: **T1 178, T2 141, T3 61**. `meets_tier:true` still 7.
- The summary reads "C escrito | 380".
- `scripts/audit_uni_c1_tiers.py`: marker resolution, float signatures and the stacked-marker rule fixed; the read-only checks are unchanged.

**Tests:** `tests/` 172 pass (3 skipped). `scripts/` 185 run; 6 errors come from `test_probe_sec*` modules that fail to load. They fail the same way with the overlay unchanged (checked with `git stash` in the first pass), so they predate this change. The doc-link test passes.

## G. Limits

- The scan is textual. It does not compile the code, does not see loops on memory that stand for a poll, and matches calls by name, so it cannot see a callee without a marker (E4).
- The transitive check is a second textual pass. It found the two chains it was looking for, but it is not a proof that no other chain exists.
- Nothing here says a body is correct. It says what its label claims and what the source and reports contain.
- `meets_tier:false` for every row is unchanged: no verifier has run.

## H. Consequences for the plan

- C1 stays *in progress*. "Every recovered body has a tier" holds for every `c_written` row (380); **7 bodies (section C) wait for C0**.
- The 17 flagged labels are reviewed; 15 stay as they are with reasons in section D, and 2 open points (E1, E2) remain.
- C0 gains the 7 addresses for the regeneration it already needs, plus E3 for the source.
- Each C1 report that justified a T1 by "recovered C helpers" should be read against decision D8 before it is cited. The 079e08 and 0fc9f4 reports are consistent with D8 and stay as they are.
