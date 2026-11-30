# C1 tier review: UNI actor configuration leaf (`0x8c095b80`)

**Disposition:** T1; `compared: true`, `meets_tier: false`. Leave `integrated_runtime` unknown.

## Source property

`uni_8c095b80` writes a fixed actor-record layout using ordered HAL memory stores and bounded local loops. It makes no guest call and contains no IRQ poll or blocking operation. T1 applies.

## Retained evidence and limits

`f4-actor-configuration-no-stubs-2026-10-10.json` includes `0x8c095b80` among three newly recovered bodies and reports 16,384 individual-body cases, plus 3,072 full-configuration, 300 actor-initialization, and 256 effect-allocation cases with no synthetic callees. Checks include ordered external accesses, full fixtures, counters, and creation return. This preserves `compared: true`, but its whole-file `uni.c` hash (`8aa4481a507a36fc061ee47ebdd37678f6df4cb154959db8959ba140f41cc66e`) differs from current `uni.c` (`6a057b87e7588c7a41e6ffb9504b53064bc36ee2a421037cb5e4c7c6c6e517fd`). The report excludes private CPU stack/ABI and cycle/IRQ timing, and says normal runtime was not switched to this route. No per-function source digest is available; tier acceptance is not established.

## Evidence

- `decomp/kofxi/src/uni.c:2021-2049`
- `docs/research/runtime/f4-actor-configuration-no-stubs-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md:114-136`