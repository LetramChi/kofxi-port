# C1 tier review: UNI task-system reset (`0x8c079850`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c079850` resets task records and heap metadata, calling the recovered C word-fill helper `uni_8c022bc8`; it has no guest-call fallback or IRQ-poll site. T1 applies.

## Retained evidence and freshness

`f4-task-system-reset-2026-10-10.json` records eight passing initial-RAM patterns, each with 132,614 ordered writes and full RAM checked except the fixture's private stack. It binds the result to `uni.c` hash `75894c52…bf39ad90`; the current source hashes to `6a057b87…c6e517fd`. The historical pass is not bound to the current source, so `compared` remains absent.

The retained JSON explicitly excludes ABI, cycles, IRQ, full callback continuation and boot integration; it also says zero-count wrap is unverified. It does not record negative controls. Therefore it does not establish all T1 checks, and `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:74-89`
- `docs/research/runtime/f4-task-system-reset-2026-10-10.json`
- `docs/research/runtime/f4-task-system-reset-2026-10-10.md`
