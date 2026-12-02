# C1: direct graphics helper properties (13-nov-2026)

These nineteen additional C-written bodies have unambiguous source properties:
nine are **T1** leaves (including local C-only helper calls), and ten are **T2**
because they call another separately-addressed guest body. Every row has
`meets_tier:false`: source and comparison flags do not establish the full
return/state/access/cycle and negative-control checks for T1, or the natural
fixture plus equal replay and positive counter for T2. No verifier was rerun.

| Address | Tier | Direct source property (`decomp/kofxi/src/gfx.c`) |
|---|---|---|
| `0x8c0269a0` | T1 | One descriptor callback-field write, lines 750–757 |
| `0x8c043ea0` | T1 | Ordered descriptor-field writes, lines 759–766 |
| `0x8c053c20` | T1 | Context-pool membership scan, lines 859–881 |
| `0x8c043a00` | T1 | Fog-parameter packer; only calls local static `gfx_fog_pack_push`, lines 1495–1584 |
| `0x8c040700` | T1 | One PVR MMIO write and return, lines 1884–1893 |
| `0x8c044100` | T1 | Ordered descriptor-field initialization, lines 2454–2484 |
| `0x8c039dea` | T1 | Address-range translation, lines 768–781 |
| `0x8c028040` | T1 | Vblank mask bit query; only calls local static `gfx_shld`, lines 782–785, 845–857 |
| `0x8c027f02` | T1 | Frame-node list-head scan, lines 1906–1926 |
| `0x8c0445e0` | T2 | Calls the shared setter, which calls guest body `gfx_ctx_valid` at `0x8c053c20`, lines 907–924 |
| `0x8c04461e` | T2 | Same shared setter/callee, lines 907–930 |
| `0x8c044040` | T2 | Calls guest body `gfx_ctx_valid`, lines 932–943 |
| `0x8c043ec0` | T2 | Calls guest body `gfx_ctx_valid`, lines 945–965 |
| `0x8c045860` | T2 | Calls guest body `gfx_ctx_valid`, lines 1042–1067 |
| `0x8c044160` | T2 | Calls guest body `gfx_ctx_valid`, lines 1079–1099 |
| `0x8c045906` | T2 | Calls guest body `gfx_ctx_valid`, lines 883–903 |
| `0x8c0266a0` | T2 | Calls guest body `gfx_pvr_read_reg` at `0x8c04070a`, lines 1708–1715 |
| `0x8c043d14` | T2 | Calls guest body `gfx_pvr_write_reg` at `0x8c040700`, lines 1895–1904 |
| `0x8c058a60` | T2 | Calls guest `gfx_pvr_read_reg` twice, lines 559–576 |

The T1/T2 labels express only the direct body property. No runtime equality,
cycle acceptance, or platform performance is inferred from these classifications.
