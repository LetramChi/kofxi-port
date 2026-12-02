# C1: UNI action helper `0x8c07dd9c`

**Classification:** T2; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c07dd9c` (`decomp/kofxi/src/uni.c:14154`) invokes guest helpers `0x8c07a3e2` and `0x8c07a920` through `calls->invoke_regs`, with no local poll hook. This makes it T2.

## Existing evidence and gap

`f4-input-batch-2026-10-11.md` lists one natural entry in `f3-ash-b-hit-oswald`; `scripts/uni_verify_probe.py` uses the state-driver differential for captured entries at this address.

The retained F4 session matrices do not list `0x8c07dd9c` among entered C functions. Therefore an accepted equal session replay with positive per-address entry is not established. Preserve `meets_tier: false`.