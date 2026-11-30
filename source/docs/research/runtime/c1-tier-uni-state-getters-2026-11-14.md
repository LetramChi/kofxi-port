# C1 source classifications: UNI state-global getters (2026-11-14)

The three C-written bodies `0x8c0bc6d4`, `0x8c0bc714`, and `0x8c0bc734` each perform one direct 32-bit state-global read and return it. They contain no guest-function call or IRQ poll, so their source property is T1. Exact C definitions are `decomp/kofxi/src/uni.c:2598-2610`; the original instruction-level bodies and costs are recorded in `r01-state-globals-0bc6d4-2026-11-09.md:18-27`.

| Address | Global read | Existing directed verifier |
|---|---|---|
| `0x8c0bc6d4` | `u32[0x8c35bd38]` | 5 values; result, ordered read, 4-cycle cost, and no external write (`r01-state-globals-0bc6d4-2026-11-09.md:34-46`). |
| `0x8c0bc714` | `u32[0x8c35bd48]` | Same 5-value checks and 4-cycle cost. |
| `0x8c0bc734` | `u32[0x8c35bd50]` | Same 5-value checks and 4-cycle cost. |

The existing verifier report does not document T1 negative controls, runtime integration, or accepted-scenario evidence. Preserve each existing `compared: true` flag; label the source tier T1 but leave `meets_tier: false` for all three.
