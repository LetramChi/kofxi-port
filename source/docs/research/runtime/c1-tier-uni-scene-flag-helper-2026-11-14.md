# C1 source classification: scene flag helper `0x8c095814` (2026-11-14)

The recovered body sets then clears bit 1 at `0x8C27CA88`; when the high scene byte is `0x03`, it also sets bits 0–1 at `0x8C27CA89` (`decomp/kofxi/src/uni.c:99-105`). It has no address-mapped guest call or IRQ poll point: T1.

`verify_uni_scene_transition.cpp` contains a direct comparison for this helper in its retirement matrix: 256 side-byte values × four RAM layouts. The body-level loop disables events, and the comparison omits CPU ABI and cycles. The current `build/recomp/kofxi_verify_uni_scene_transition` binary is unavailable, so that source is not claimed as a fresh PASS; `compared: false` remains preserved. The retained dispatcher artifact is static and explicitly does not prove runtime invocation. C1 T1 still requires cycle totals and negative controls, so `meets_tier` remains false.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [verifier source](../../../recomp/tools/verify_uni_scene_transition.cpp), [static dispatcher record and limits](f4-scene-dispatcher-2026-10-10.json), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
