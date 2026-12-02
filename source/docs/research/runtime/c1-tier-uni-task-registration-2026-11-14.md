# C1 source classification: UNI task registration helpers (2026-11-14)

Both bodies are direct memory helpers without guest-function calls or IRQ poll points, so both are T1:

| Address | Exact source behavior | Evidence and limitation |
|---|---|---|
| `0x8c079b32` | If `task != 0`, writes `callback` to `task + 8`; otherwise no access (`uni.c:91-94`). | The dispatcher dependency matrix covers null and valid task cases and ordered external memory effects. It does not record CPU/cycle equivalence or negative controls. |
| `0x8c079b50` | Reads `task + 12`, then writes that word to `task + 8`; no null guard (`uni.c:95-98`). | The dependency matrix uses a valid task pointer and covers ordered accesses/RAM. It does not establish null behavior, CPU/cycle equivalence, or negative controls. |

The 11,264-case dependency matrix and 8,192-case dispatcher composition do not prove normal-boot integration; the report explicitly says activation and callback execution remain pending, and CPU/IRQ equivalence remains open. Preserve each existing `compared: false` flag and keep `meets_tier: false`.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [dispatcher verifier report](f4-scene-dispatcher-c-2026-10-10.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
