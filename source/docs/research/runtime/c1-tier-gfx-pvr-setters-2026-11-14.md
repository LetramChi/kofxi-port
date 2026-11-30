# C1 source classifications: PVR setter callers (2026-11-14)

These six `gfx` bodies call the recovered guest helper `gfx_pvr_write_reg` at `0x8c040700`; they are therefore T2, not T1. The helper performs one `hal_mmio_write32` and returns `1` (`gfx.c:1884-1893`). Each caller's direct assignment and return are shown below.

| Address | Body | Caller effect |
|---|---|---|
| `0x8c053840` | `gfx_pvr_set_shad_scale` | `FPU_SHAD_SCALE` (`0x74`) = `(high << 8) | (low & 0xff)`; return `0`. |
| `0x8c053880` | `gfx_pvr_set_cull_val` | `FPU_CULL_VAL` (`0x78`) = `float_bits & 0x7fffffff`; return `0`. |
| `0x8c0539a0` | `gfx_pvr_set_pt_alpha_ref` | `PT_ALPHA_REF` (`0x11c`) = `value & 0xff`; return `0`. |
| `0x8c0539e0` | `gfx_pvr_set_text_control` | `TEXT_CONTROL` (`0xe4`) = `(value & 0x3e0) >> 5`; return `0`. |
| `0x8c053bc0` | `gfx_pvr_set_fog_clamp_max` | `FOG_CLAMP_MAX` (`0xbc`) = `value`; return `0`. |
| `0x8c053bd8` | `gfx_pvr_set_fog_clamp_min` | `FOG_CLAMP_MIN` (`0xc0`) = `value`; return `0`. |

All six therefore need T2 coverage: T1 checks on a natural fixture, followed by replay with a nonzero entry counter. No exact per-address runtime verifier records exist for these callers. The source property only selects the required tier; keep `meets_tier: false`.
