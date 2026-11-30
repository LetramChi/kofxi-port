# C1 tier review: UNI actor configurator (`0x8c07961e`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c07961e` writes actor descriptor/selector state and calls recovered C initializer helpers in order. It ignores its `UniSec4Calls` parameter and has no guest-call fallback or IRQ-poll site in this body; the direct calls are to named C helpers, not guest dispatch. T1 applies. Their own tiers and indirect behavior remain separate rows.

## Retained evidence and freshness

`f4-actor-configuration-differential-2026-10-10.json` records 3,072 controlled cases, comparing ordered external accesses, initializer order/arguments and 4,096 fixture bytes. It uses 13 synthetic initializers and two real context helpers. The recorded `uni.c` digest is `e129d956…c9bd694`; current source hashes to `6a057b87…c6e517fd`. The historical result is not bound to current source, so `compared` remains absent.

The verifier excludes CPU ABI/cycle/IRQ proof and runtime actor-initialization integration, and most initializer behavior is synthetic. Therefore it does not establish all T1 checks, and `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:2092-2125`
- `docs/research/runtime/f4-actor-configuration-differential-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md`
