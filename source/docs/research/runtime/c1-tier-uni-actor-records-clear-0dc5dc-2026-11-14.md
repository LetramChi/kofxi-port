# C1: UNI actor record clear `0x8c0dc5dc`

**Classification:** T1; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c0dc5dc` (`decomp/kofxi/src/uni.c:2066-2077`) clears the actor's `+0xf8/+0xfc` fields, then clears 32 eight-byte records in ordered halfword stores `+4, +0, +2, +6`. It has no guest call or IRQ poll point, so it is T1.

## Retained evidence and limits

`f4-actor-configuration-leaves-2026-10-10.json` records 4,096 cases across four real initializers, 256 consecutive-byte patterns and four alignments. It checks ordered external accesses and the whole fixture. The artifact explicitly excludes ABI/cycle/IRQ proof; it does not record a C1 negative-control result, so the T1 contract is not met. The connected actor-configuration path still retains its original bridge.

The recorded `uni.c` digest (`bdf2ecf1…`) is stale versus the current source (`6a057b87…`). No verifier was rerun. Preserve `compared: true`; set `meets_tier: false`.

Sources: [`f4-actor-configuration-body-2026-10-10.md`](f4-actor-configuration-body-2026-10-10.md), [`f4-actor-configuration-leaves-2026-10-10.json`](f4-actor-configuration-leaves-2026-10-10.json), and `decomp/kofxi/src/uni.c`.