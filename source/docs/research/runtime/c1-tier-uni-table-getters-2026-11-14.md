# C1 source classifications: UNI table getters (2026-11-14)

Both bodies are direct table lookups with no guest-function call or poll point, so their source property is T1.

| Address | Source behavior | Existing evidence and limits |
|---|---|---|
| `0x8c0bc748` | Reads one byte from `0x8c35b058 + (selector & 0xffff)`, then returns the 32-bit row at `0x8c35b230 + row*0x98` (`uni.c:2591-2596`). | The movement-path report records four runtime entries (`f4-closure-audit-2026-10-10.md:1125-1133`), but not the full T1 cycle/negative-control checklist or accepted integration. |
| `0x8c0d04b0` | Computes side and an index that may exceed `0xff`, then returns the table word at `0x8c27cc3c + side*0x1f8 + index*4` (`uni.c:759-769`). | The related A02F report documents the high-index boundary and corrected C lookup (`f4-a02f-a022-a078-closes-census-2026-10-22.md:24-37`); it does not establish this body's full T1 tier checklist or independent acceptance. |

Both addresses retain `meets_tier: false`: the available reports do not establish complete per-address return/state/ordered-access/cycle checks with negative controls. Preserve any existing `compared` flags.
