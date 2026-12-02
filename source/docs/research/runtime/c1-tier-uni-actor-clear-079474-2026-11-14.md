# C1 tier review: UNI actor-record clear (`0x8c079474`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c079474` clears actor words from `+0x4A6` through `+0x4E4`, then six bytes and two words at `+0x4E6..+0x4EF`. It has no guest-call fallback or IRQ-poll site, so T1 applies.

## Retained evidence and freshness

`f4-actor-configuration-no-stubs-2026-10-10.json` names this address among three recovered bodies. Its aggregate verifier run reports 16,384 individual-body cases and checks ordered external reads/writes and whole actor/object fixtures with no synthetic callees. The recorded `uni.c` hash is `8aa4481a…f41cc66e`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. This historical pass is not bound to the current source, so `compared` stays absent.

The JSON also explicitly excludes cycle and interrupt timing, and states that the normal runtime route was not switched. Thus the available evidence does not meet T1's current-source verifier/cycle requirements. The body is labeled T1 but `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:1950-1989`
- `docs/research/runtime/f4-actor-configuration-no-stubs-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md:114-136`
