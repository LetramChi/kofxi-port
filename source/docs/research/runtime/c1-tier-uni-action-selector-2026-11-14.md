# C1 source classification: UNI action selector `0x8c0a42c8` (2026-11-14)

`uni_8c0a42c8` masks descriptor bits 2–3, then sign-extends one 16-bit table word at `0x8C27CBB6 + index*504` (`decomp/kofxi/src/uni.c:1409-1415`). The recovered body has no guest-code call or IRQ poll point: T1.

The existing closure audit reports four captured movement-scenario inputs. It compares the return, ordered accesses (one table word), and full RAM except private stack. The report does not record cycle totals or T1 negative controls, so keep `meets_tier: false` and preserve the existing `compared: true` flag. Its use by the state driver is caller-path evidence, not proof of the missing T1 checks.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [closure audit](f4-closure-audit-2026-10-10.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
