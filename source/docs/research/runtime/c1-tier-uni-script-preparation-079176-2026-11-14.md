# C1 tier review: UNI script preparation (`0x8c079176`)

**Disposition:** T2; leave `compared` absent and `meets_tier: false`.

## Source property

`uni_8c079176` can dispatch to guest `0x8c0bcc3a` when the action scratch area is unavailable; otherwise it uses the recovered C lookup helper. The body has no direct IRQ-poll site. The guest-call fallback makes it T2.

## Retained evidence and freshness

`f4-script-preparation-2026-10-10.json` reports differential passes for 32,768 lookup cases and 40,960 preparation cases, with no synthetic callees, checking ordered accesses and all 1,536 actor bytes. It explicitly excludes CPU ABI, cycles, IRQ and normal runtime.

The report's source hash for `decomp/kofxi/src/uni.c` is `879da205…23acb352`; the current file hash is `6a057b87…c6e517fd`. The historical pass therefore is not bound to the current source, so do not promote `compared` based on it. The movement activation report lists `0x8c079176` among callees still translated, not as a positive C override entry; no T2 natural C fixture/session replay with a positive entry counter is retained.

## Acceptance

Assign T2, but keep `meets_tier: false`: the synthetic lookup/preparation differential does not supply current-source identity or the required natural C activation and session counter.
