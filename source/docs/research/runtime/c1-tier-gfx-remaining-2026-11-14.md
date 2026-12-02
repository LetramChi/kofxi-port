# C1: remaining graphics body properties (14-nov-2026)

Thirty-one currently untiered C-written `gfx` bodies have source-address
correspondence. The labels below reflect direct body behavior; they do not
claim C1 verifier acceptance. Every entry remains `meets_tier:false`.

| Address | Tier | Direct source property (`decomp/kofxi/src/gfx.c`) |
|---|---|---|
| `0x8c026260` `gfx_ta_xfer_start` | T2 | Calls guest context-list and PVR-register bodies, lines 286–326 |
| `0x8c026500` `gfx_ta_xfer_schedule` | T2 | Calls guest `gfx_ta_xfer_start` at `0x8c026260`, lines 374–417 |
| `0x8c026640` `gfx_ta_desc_submit` | T2 | Calls guest `gfx_ta_xfer_schedule`, lines 735–748 |
| `0x8c026b18` `gfx_palette_flush` | T2 | Calls guest PVR-register and memory-copy bodies, lines 1454–1492 |
| `0x8c026fe0` `gfx_hblank_in_handler` | T2 | Calls guest phase dispatcher, lines 148–155 |
| `0x8c026fee` `gfx_hazard_strip_handler` | T2 | Calls guest phase dispatcher, lines 168–175 |
| `0x8c02809e` `gfx_slot_arm_mask` | T1 | Calls only source-local bit helper; ordered memory accesses, lines 1687–1705 |
| `0x8c0281ae` `gfx_slot_alloc` | T1 | Calls only source-local mask/bit helpers; no guest call or poll, lines 806–843 |
| `0x8c028260` `gfx_render_watchdog` | T2 | Calls guest end-of-render handler, PVR reset, and callback bodies, lines 1835–1882 |
| `0x8c0282c6` `gfx_vblank_in_handler` | T2 | Calls guest watchdog, scheduler, and phase-dispatch bodies; no wait loop, lines 1717–1761 |
| `0x8c028396` `gfx_end_of_render_handler` | T2 | Calls guest context setter, scheduler, and phase dispatcher, lines 1780–1832 |
| `0x8c028f80` `gfx_frame_node_retire_if_done` | T1 | Calls source-local mask-release helpers only; unlinks and returns, lines 1944–1988 |
| `0x8c0290a0` `gfx_frame_node_submit_lists` | T3 | Calls guest descriptor/slot bodies and calls `hal_sh4_halt()` on excess list count, lines 2112–2184 |
| `0x8c029360` `gfx_frame_node_start_render` | T2 | Calls guest palette, fog, context, state, and render bodies, lines 2317–2452 |
| `0x8c0296a0` `gfx_frame_node_arm_vblank` | T2 | Calls guest framebuffer and display bodies, lines 1990–2024 |
| `0x8c029740` `gfx_frame_scheduler_finish` | T2 | Calls guest mask and render-node bodies, lines 2204–2260 |
| `0x8c0298a0` `gfx_frame_scheduler_run` | T2 | Dispatches guest node and scheduler bodies while masking/restoring SR; no poll loop, lines 2026–2086 |
| `0x8c040640` `gfx_mem_copy` | T3 | Calls `hal_sh4_halt()` for zero length; otherwise performs width/alignment-based copy loops, lines 1404–1441 |
| `0x8c040d20` `gfx_display_update` | T2 | Calls guest `gfx_pvr_write_reg`, lines 975–988 |
| `0x8c040e20` `gfx_ta_ctx_list_cont` | T2 | Calls guest context validation and PVR read/write bodies, lines 1130–1152 |
| `0x8c0418f6` `gfx_fb_set_sof` | T2 | Calls guest PVR-register writer, lines 1154–1205 |
| `0x8c042aa0` `gfx_irq_handler` | T3 | Dispatches a guest callback and calls `hal_sh4_halt()` for invalid source IDs, lines 37–69 |
| `0x8c043ca0` `gfx_frame_phase_dispatch` | T2 | Dispatches a guest callback through `kofxi_call_u32`, lines 110–124 |
| `0x8c044320` `gfx_ta_ctx_list_init` | T2 | Calls guest context validation and PVR read/write bodies, lines 1109–1128 |
| `0x8c0443e0` `gfx_render_start_at` | T2 | Calls guest context/render-program and PVR-register bodies, lines 1262–1284 |
| `0x8c0444e0` `gfx_render_start` | T2 | Calls guest context/render-program and PVR-register bodies, lines 1245–1260 |
| `0x8c04526e` `gfx_fog_table_upload` | T2 | Writes the fog table through guest PVR-register calls, lines 996–1011 |
| `0x8c0452e0` `gfx_fog_flush` | T2 | Calls guest table-upload and PVR-register bodies; other flush helper is source-local, lines 1026–1040 |
| `0x8c047760` `gfx_render_state_apply` | T2 | Calls guest context and PVR setter bodies, lines 1286–1356 |
| `0x8c052ce0` `gfx_list_transfer_complete` | T2 | Calls guest pointer-capture, transfer-scheduler, divider, and optional callback bodies, lines 440–557 |
| `0x8c052f88` `gfx_ta_overflow_handler` | T2 | Optionally dispatches a guest callback, lines 188–209 |

The current `function_runtime_evidence.json` has no exact per-address verifier
records for these bodies. `compared:true` is not tier acceptance: T1 still
requires return/state/access/cycle checks and negative controls; T2 still
requires a natural fixture, equal session replay, and a positive per-address
entry counter; T3 additionally needs its IRQ/FPSCR/resume checks. No verifier was
rerun, and no runtime, cross-platform, or performance claim follows from these
source classifications.
