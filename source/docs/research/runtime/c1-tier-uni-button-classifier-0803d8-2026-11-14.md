# C1: UNI button-class classifier `0x8c0803d8`

**Classification:** T2; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c0803d8` (`decomp/kofxi/src/uni.c:17469-17663`) derives input state, then invokes guest helpers `0x8c07a3e2`, `0x8c07f67e`, `0x8c07feda`, and `0x8c07f724` through `calls->invoke_regs`. This is a guest-call body (T2); the body has no explicit IRQ poll.

## Retained evidence and limits

`f4-input-batch-2026-10-11.md` records one passing per-body check for this address in the button sweep, and the 300-frame input-sweep scenario is accepted with base/candidate player-frame state equal. However, the accepted matrix's `manual_c_functions_entered` list does not include `0x8c0803d8`; its scope explicitly has no UNI-probe instruction/counter events. Thus the recorded scenario does not establish a positive entry counter for this address during the equal replay. The per-body `1/1 PASS` is useful comparison evidence, not the required T2 natural-session replay proof.

T2's T1 prerequisite and positive address-specific replay count are not established here. No verifier was rerun; `meets_tier: false`.

Sources: [`f4-input-batch-2026-10-11.md`](f4-input-batch-2026-10-11.md), [`f4-mechanic-matrix.json`](f4-mechanic-matrix.json) (`f4-input-sweep-ash-oswald`), and `decomp/kofxi/src/uni.c`.