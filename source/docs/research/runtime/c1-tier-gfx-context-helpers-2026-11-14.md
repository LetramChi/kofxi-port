# C1 source classifications: GFX context guest callers (2026-11-14)

Three C-written GFX bodies make guest-function calls and therefore require T2 checks. `gfx_ctx_valid` is an existing recovered guest body at `0x8c053c20`; its leaf implementation checks the context table in RAM.

| Address | Body | Direct guest-call property |
|---|---|---|
| `0x8c0537e0` | `gfx_ctx_set_bg_depth` | Calls `gfx_ctx_valid` (`0x8c053c20`) before writing background depth into the context shadow (`gfx.c:1591-1598`). |
| `0x8c053a20` | `gfx_ctx_set_y_coeff` | Calls `gfx_ctx_valid` (`0x8c053c20`) before updating the Y coefficient shadow (`gfx.c:1656-1667`). |
| `0x8c043da0` | `gfx_ctx_upload_fog_params` | Calls guest bodies at `0x8c053278`, `0x8c053060`, and `0x8c053220` to obtain, upload, and attach the fog data (`gfx.c:1669-1685`). |

No exact per-address runtime verifier record exists for these three callers. T2 requires T1 checks on a natural fixture and a replay with a nonzero entry counter. These labels record only the source property; all remain `meets_tier: false`.
