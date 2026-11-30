# C1 tier review: UNI heap allocation (`0x8c079cd8`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c079cd8` performs first-fit heap allocation, splitting free blocks through direct recovered-C word-read/write helpers. It has no guest-call fallback or IRQ-poll site, so T1 applies. The original list traversal is intentionally unguarded for unknown/cyclic lists.

## Retained evidence and freshness

`f4-task-heap-cpu-composition-2026-10-10.json` names this address and reports 24,582 isolated allocation cases plus task/effect/projectile composition cases. It checks return/semantic state, ordered accesses, heap/private-stack bytes, CPU registers and cycle totals. Its `uni.c` digest is `64f7fa98…6a4619be`; the current file digest is `6a057b87…c6e517fd`, so the historical evidence is not bound to this source. Keep `compared` absent.

The retained matrix covers six layouts and requested sizes 0–4096, not the full `uint32_t` domain; unknown/cyclic lists and some CPU state domains are excluded, and the artifacts do not record T1 negative controls. Therefore it does not establish all T1 checks for current source, and `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:1636-1679`
- `docs/research/runtime/f4-task-heap-cpu-composition-2026-10-10.json`
