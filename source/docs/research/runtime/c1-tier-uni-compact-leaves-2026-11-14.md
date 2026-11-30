# C1 source classification: compact UNI leaves (2026-11-14)

Both recovered bodies are T1: they contain no address-mapped guest call or IRQ poll point.

| Address | Source behavior | Existing evidence and limits |
|---|---|---|
| `0x8c079108` | Three ordered 16-bit zero stores at actor offsets `+0x4F8`, `+0x4FA`, and `+0x4F6` (`uni.c:2052-2057`). | The actor-configuration verifier reports 4,096 individual leaf controls and 3,072 composed configurator controls. It compares ordered memory effects and fixtures, but the report does not establish C1 cycle totals or negative controls; the game route still uses the original configurator. |
| `0x8c0bca62` | Uses the low 16 selector bits to read a signed byte, then returns `0x8C35B1D8 + (byte & 0xFF) * 152` (`uni.c:1368-1373`). | Existing synthetic-RAM matrices cover captured/sampled selectors and the full bank/slot grid, but the closure report says no current scene captures a live entry. The record does not establish the complete T1 negative-control and cycle contract. Preserve its existing `compared` and `integrated_runtime` fields; those do not alone satisfy C1. |

Set `meets_tier: false` for both. These are body-level source tiers; unrelated CPU-adapter entry polls are not counted as polls inside the recovered C bodies.

Evidence: [UNI source](../../../decomp/kofxi/src/uni.c), [actor configuration verifier report](f4-actor-configuration-body-2026-10-10.md), [actor configuration leaves](f4-actor-configuration-leaves-2026-10-10.json), [action-helper closure audit](f4-closure-audit-2026-10-10.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
