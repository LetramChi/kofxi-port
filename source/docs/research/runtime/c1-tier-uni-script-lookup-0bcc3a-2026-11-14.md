# C1 tier review: UNI script lookup (`0x8c0bcc3a`)

**Disposition:** T1; preserve `compared: true`, set `meets_tier: false`.

## Source property

`uni_8c0bcc3a` writes/reads the caller's private scratch frame, selects a stream base from descriptor-bank flags, and returns the lookup address. It has no guest-code dispatch or IRQ-poll site; the optional lookup trace callback is host instrumentation. T1 applies.

## Retained evidence and limits

`f4-script-preparation-2026-10-10.json` reports 32,768 lookup cases and 40,960 preparation cases, with no synthetic callees, comparing return, ordered local-frame/external accesses, all 16 frame bytes, and actor bytes. The closure audit also records four direct-entry checks on a movement scenario. This supports preserving `compared: true`; however the recorded whole-file `uni.c` digest is stale (`879da205…23acb352` versus current `6a057b87…c6e517fd`), and the verifier explicitly excludes ABI, cycles, and IRQ. The fixture constrains incoming frame/lifecycle state and the report says normal runtime remains pending. No negative-control result for the current source is recorded, so T1 is not met.

## Evidence

- `decomp/kofxi/src/uni.c:2514-2554`
- `docs/research/runtime/f4-script-preparation-2026-10-10.json`
- `docs/research/runtime/f4-closure-audit-2026-10-10.md:1110-1133`