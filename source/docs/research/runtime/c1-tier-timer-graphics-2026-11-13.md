# C1: timer, fill, registry and graphics leaf properties (13-nov-2026)

Seven more C-written bodies can be tiered from their direct source property.
Their existing records do **not** establish the corresponding C1 test
checklist, so all seven are `meets_tier: false`.

| Address | Tier | Direct property and source | Missing C1 evidence |
|---|---|---|---|
| `0x8c021dfe` | T1 | `timer_get_ticks`, one TMU MMIO read and complement (`timer.c:10-26`) | No per-body synthetic matrix with return/state/access/cycle checks and negative controls |
| `0x8c021e08` | T1 | `timer_elapsed_ticks`, unsigned subtraction only (`timer.c:28-39`) | No per-body verifier for the complete T1 checklist |
| `0x8c021e0e` | T2 | `timer_scale_ticks` calls guest functions `libc_umod`/`libc_udiv` (`timer.c:41-85`) | No natural fixture, equal session replay and positive entry count for this body |
| `0x8c022bc8` | T1 | Word-fill loop with HAL writes, no guest call (`uni.c:65-73`) | Existing task-reset test is caller/composition scoped, not this body's complete T1 checklist |
| `0x8c025f00` | T2 | `gfx_ta_desc_alloc` calls guest function `gfx_mem_zero` (`gfx.c:653-720`; `gfx_mem_zero` is `0x8c040694`) | No per-body natural fixture/equal replay with positive entry count |
| `0x8c0390fc` | T1 | Registry insertion and SR masking; its helper calls are local C helpers, no guest invocation (`registry.c:40-172`) | No per-body ordered-access/cycle verifier with synthetic negative controls |
| `0x8c04070a` | T1 | `gfx_pvr_read_reg`, one PVR MMIO read (`gfx.c:211-220`) | No per-body synthetic matrix with the complete T1 checks and negative controls |

Address-specific records were inspected but not promoted to proof: the timer
entry in `f4-arcade-defeat-branch-2026-10-15.json` is observational; the task
reset report checks the caller; the graphics/registry inventory reports do not
show the complete per-body C1 criteria. This is a source-based tier assignment,
not evidence of acceptance. No verifier was rerun.
