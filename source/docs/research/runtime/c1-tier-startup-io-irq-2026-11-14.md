# C1: startup, cartridge I/O, and IRQ properties (14-nov-2026)

These 22 C-written bodies have source-address correspondence in their lifted
C implementations. The tier records only direct source behavior. Every new
classification remains `meets_tier:false`; `compared:true` is not acceptance.

| Address | Tier | Direct source property |
|---|---|---|
| `0x8c010000` `kofxi_start` | T3 | Calls the startup chain into the documented non-returning vector/CRT path, `startup.c:174–213` |
| `0x8c0100e4` `startup_disable_cache` | T1 | One cache-control MMIO write, `startup.c:143–146` |
| `0x8c0100f0` `startup_configure_cache` | T1 | Reads/modifies/writes cache-control state, no guest call, `startup.c:156–162` |
| `0x8c010200` `startup_vector_entry` | T3 | Calls non-returning `crt_entry`, `startup.c:224–238` |
| `0x8c010268` `crt_entry` | T3 | Calls guest startup/coordinator bodies and reaches `hal_sh4_halt()` if the coordinator returns, `startup.c:344–378` |
| `0x8c0102a0` `crt_init_sections` | T1 | Four memory zero/copy loops using HAL accessors, no guest calls, `startup.c:301–337` |
| `0x8c0102fa` `startup_install_vectors` | T1 | Copies vector data and conditionally writes debug hooks using HAL accessors, no guest calls, `startup.c:252–289` |
| `0x8c010344` `crt_run_init_array_0` | T2 | Calls the shared callback-table walker, which can dispatch guest callbacks, `startup.c:124–135, 385–388` |
| `0x8c010374` `crt_run_init_arrays` | T2 | Calls the init-0 walker and shared guest-callback walker, `startup.c:397–401` |
| `0x8c0103a8` `crt_run_fini_array_0` | T2 | Calls the shared guest-callback walker, `startup.c:407–410` |
| `0x8c0103d8` `crt_run_fini_arrays` | T2 | Calls fini-0 and the shared guest-callback walker, `startup.c:417–421` |
| `0x8c03edfc` `cart_io_handle_seek` | T1 | Guest-memory seek logic; calls only source-local `cart_io_seek_entry`, `cart_io.c:24–76` |
| `0x8c03efe2` `cart_io_get_reader_context` | T1 | One guest-memory read, `cart_io.c:78–82` |
| `0x8c03f04c` `cart_io_release_init_lock` | T1 | One guest-memory store, `cart_io.c:124–133` |
| `0x8c03f0fa` `cart_io_set_irq_mask` | T1 | Reads/writes SH-4 SR directly; no poll or guest call, `cart_io.c:135–157` |
| `0x8c03f12a` `cart_io_start_mpr_record_dma` | T2 | Calls guest body `cart_io_select_mpr_bank` at `0x8c03fbd4`, `cart_io.c:88–111` |
| `0x8c03f364` `cart_io_dma_abort` | T1 | Two direct stores, `cart_io.c:159–168` |
| `0x8c03f374` `cart_io_dma_abort_if_idle` | T1 | Reads DMA state, conditionally performs the same two stores; no guest call, `cart_io.c:170–187` |
| `0x8c03fbd4` `cart_io_select_mpr_bank` | T1 | Four direct hardware/guest-memory stores, `cart_io.c:113–122` |
| `0x8c03931c` `registry_dispatch_category` | T2 | Dispatches registered guest handlers through `kofxi_call_u32`, `registry.c:201–221` |
| `0x8c039342` `irq_dispatch_trampoline` | T2 | Calls `registry_dispatch_category`; handles pending IRQ bits but contains no wait/poll loop or non-local exit, `registry.c:230–310` |
| `0x8c05d0d0` `dbgmenu_init_labels` | T1 | Calls only source-local `dbgmenu_install_range` to write table labels, `dbgmenu.c:24–52` |

The current `function_runtime_evidence.json` has no exact per-address verifier
records for these rows. The overlay's previous `compared:true` flags do not prove
the C1 checklists: T1 still needs return/state/access/cycle and negative-control
checks; T2 still needs a natural fixture, equal session replay, and a positive
per-address entry counter. No verifier was rerun, and no acceptance is claimed.
