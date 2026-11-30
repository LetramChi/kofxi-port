# C1 tier review: UNI heap free/coalesce (`0x8c079e08`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c079e08` traverses the known heap list, marks a block free and coalesces adjacent free blocks through recovered C word-read/write helpers. It has no guest-call fallback or IRQ-poll site, so T1 applies. The traversal deliberately has no added guard for unknown pointers or cyclic lists; that behavior remains outside the verified domain.

## Retained evidence and freshness

`f4-heap-release-integration-2026-10-10.json` records 102 controlled heap-release cases across 17 layouts and six sizes, checking ordered accesses and the whole controlled heap fixture. Its `uni.c` hash is `a308df8f…449ae128`; current `decomp/kofxi/src/uni.c` hashes to `6a057b87…c6e517fd`. The historical result is not bound to current source, so `compared` remains absent.

The evidence excludes ABI/cycles/IRQ and leaves unknown pointers and cyclic lists unverified. It does not meet all T1 checks; `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:2282-2325`
- `docs/research/runtime/f4-heap-release-integration-2026-10-10.json`
