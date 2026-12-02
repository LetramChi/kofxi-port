# C1 tier review: UNI effect-state initializer (`0x8c0b18f4`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

The body performs ordered byte/word stores, clears a 4-by-4 word matrix with six-byte row stride, then reads and updates the flag word at `actor+0x3a4`. It has no guest-code calls or IRQ polls; the HAL helpers are memory accesses. T1 applies. Preserve the repeated/overlapping stores and the flag-word re-read.

## Retained evidence and freshness

`f4-actor-configuration-extra-leaves-2026-10-10.json` includes this body in a 10,240-case aggregate over ten leaf/body cases, checking ordered accesses and whole fixtures. It excludes ABI, cycles and IRQ, and records source hash `d4921069…094c2c81`; the current UNI source hash is `6a057b87…c6e517fd`. The overlay had no `compared` field; keep it absent rather than treating aggregate historical coverage as a per-body comparison. Current-source T1 cycle checks and negative controls remain absent, so `meets_tier` is false.

## Evidence

- `decomp/kofxi/src/uni.c:1876-1902`
- `docs/research/runtime/f4-actor-configuration-extra-leaves-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md:77-94`
