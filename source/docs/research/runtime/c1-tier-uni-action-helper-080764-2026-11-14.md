# C1: UNI action helper `0x8c080764`

**Classification:** T2; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c080764` (`decomp/kofxi/src/uni.c:18492-18698`) invokes guest helpers `0x8c07a3e2`, `0x8c07f67e`, `0x8c07feda`, and `0x8c07f724` through `calls->invoke_regs`, with no local poll hook. This makes it T2.

## Existing evidence and gap

`f4-input-batch-2026-10-11.md` lists one natural entry in `f3-ash-b-hit-oswald`; `scripts/uni_verify_probe.py` dispatches the captured context to this body's state-driver differential. That supplies a natural-entry body comparison.

The retained F4 session matrices do not list `0x8c080764` among entered C functions. Thus positive entry during an accepted equal session replay is not established, and `meets_tier` remains false.