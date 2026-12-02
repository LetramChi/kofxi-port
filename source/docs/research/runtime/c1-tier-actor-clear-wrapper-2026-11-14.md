# C1 source classification: actor clear wrapper `0x8c08408c` (2026-11-14)

`uni_8c08408c` clears `0x8c` bytes by calling recovered guest body `0x8c022be0` (`decomp/kofxi/src/uni.c:1837-1841`). That callee has an IRQ poll at its loop backedge, so the wrapper's execution path includes a T3 poll point.

The actor-initializer leaf matrix covers 7,168 bounded controls, and the configurator covers 3,072 cases with seven other initializers synthetic. This is directed initialization evidence, not the T3 contract: the reports leave ABI/cycles/interrupt delivery and active runtime integration open. The fill verifier also suppresses event delivery. Keep `meets_tier: false`; do not infer normal-boot activation.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [actor initializer report](f4-actor-configuration-body-2026-10-10.md), [polled byte-fill report](c1-tier-uni-task-byte-fill-2026-11-14.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
