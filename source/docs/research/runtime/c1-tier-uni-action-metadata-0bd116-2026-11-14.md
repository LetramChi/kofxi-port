# C1 tier review: UNI signed action metadata (`0x8c0bd116`)

**Disposition:** T2; preserve `compared: true`, set `meets_tier: false`.

## Source property

`uni_8c0bd116` selects the first matching descriptor bank, then calls the separate guest helper `0x8c0bd2ba` for its metadata base. The rest performs bounded mode/variant selection and ordered table reads; no local poll is documented. T2 applies because it calls another guest function.

## Retained evidence and limits

`f4-action-metadata-2026-10-10.json` records 262,144 controlled cases with no synthetic callees, checking signed r0, ordered reads through real `0x8c0bd2ba`/`0x8c0bc748`, and no external writes. The closure audit records four additional direct-entry checks on the movement scenario. However, ABI/private-stack/cycles/IRQ are excluded, and the verifier's whole-file `uni.c` digest is historical (`3f52d4252464e5bcb5bee05006872a745f8170b7a57fcea2484c19b04f6b7843` versus current `6a057b87e7588c7a41e6ffb9504b53064bc36ee2a421037cb5e4c7c6c6e517fd`). The movement activation report explicitly says this body remains translated without a runtime adapter; no positive C-entry session replay is retained. Preserve the comparison state, but T2 acceptance is not met.

## Evidence

- `decomp/kofxi/src/uni.c:2620-2640`
- `docs/research/runtime/f4-action-metadata-2026-10-10.json`
- `docs/research/runtime/f4-closure-audit-2026-10-10.md:1117-1130`
- `docs/research/runtime/f4-movement-activation-2026-10-11.md:47-52`