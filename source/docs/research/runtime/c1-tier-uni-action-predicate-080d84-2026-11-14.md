# C1: UNI action predicate `0x8c080d84` — 2026-11-14

## Classification

`0x8c080d84` is **T2**. Its body invokes guest helper `0x8c07f724` through `calls->invoke_regs` when the actor's `+0x494` bit 0 is set (`decomp/kofxi/src/uni.c:12639-12712`). It has no direct IRQ poll point.

## Existing evidence and gap

Preserve `compared: true`. Retained captured-input comparisons exercise the helper on one to three natural-route input records and compare return, ordered accesses, RAM, and transcribed-body cycle totals (`f4-timing-tag-route-2026-10-11.md:86-95`). However, the action-selector verifier's six-byte helper stub tests caller branches, not this body (`verify_uni_action_selector.cpp:473-485`). The 120-frame wrapper replay records 576 entries to caller `0x8c077a44`, while the nested `0x8c080d84` remains guest (`ash-input-action-selector-manual-c-2026-10-09.md:258-268`). It therefore does not establish an equal replay with a C entry counter for this helper above zero. `meets_tier` remains false.

No verifier was rerun for this classification; existing `compared: true` is preserved as historical evidence, not a new PASS.

## Sources

- `decomp/kofxi/src/uni.c:12639-12712`
- `recomp/tools/verify_uni_action_selector.cpp:473-485`
- `docs/research/runtime/f4-timing-tag-route-2026-10-11.md:86-95`
- `docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md:258-268`
- `docs/plans/packages/C1-acceptance-tiers.md:66-78`
