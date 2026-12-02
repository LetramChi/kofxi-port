# C1: UNI action traversal `0x8c080a6c`

**Classification:** T3; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c080a6c` (`decomp/kofxi/src/uni.c:11799-12463`) invokes guest helpers including `0x8c07a3e2`, `0x8c07a210`, `0x8c0aaf3c`, `0x8c06e3a8`, `0x8c07a920`, and `0x8c07dd9c`. It also has two poll back-edges: `0x8c080b98` and `0x8c080b72` (`calls->poll`), so it is T3.

## Existing evidence and gap

`f4-input-batch-2026-10-11.md` lists one natural entry in `f3-ash-b-hit-oswald`; the state-driver dispatches this address to `run_transcribed(uni_8c080a6c, ...)`. That single captured comparison does not establish the T3 obligations: IRQ delivery at both poll points, FPSCR variants, and resume. The retained F4 session matrices do not list this address among entered C functions, so the T2 positive-entry replay prerequisite is also unproven. `meets_tier` remains false.