# C1: UNI input-action selector `0x8c0a4410`

**Classification:** T2; `meets_tier: false`. Preserve existing `compared: true`.

## Body properties

`uni_8c0a4410` (`decomp/kofxi/src/uni.c:1380-1407`) chooses one of three candidate tables (6, 8, or 21 entries), writes the current candidate index, loads each target, and invokes it through `uni_sec4_original_call`. It returns the first non-`-1` signed-word result, or `0xffffffff` when exhausted. It has a guest-call path and no explicit IRQ poll, so it is T2.

## Retained evidence and limits

The manual-C air-contact and block validation captures record 680 and 682 entries to this address respectively, but both overall reports have `status: fail`; they do not establish an equal natural-session replay for this body. The F4 selector-size inventory observes natural input-sweep activity and table distributions, while explicitly excluding full-frame/global-RAM, cycle and IRQ equivalence. These observations justify preserving `compared: true`, not C1 acceptance.

The manual-C captures record `uni_sha256` `79bb085b…`, not the current `uni.c` digest `6a057b87…`. No verifier was rerun. T2's prerequisite (T1 checks) and equal-session replay are not evidenced, so `meets_tier: false`.

Sources: [`ash-b-air-contact-manual-c-validation-2026-10-09.json`](ash-b-air-contact-manual-c-validation-2026-10-09.json), [`ash-b-block-manual-c-validation-2026-10-09.json`](ash-b-block-manual-c-validation-2026-10-09.json), [`f4-selector-table-sizes-2026-10-15.json`](f4-selector-table-sizes-2026-10-15.json), and `decomp/kofxi/src/uni.c`.