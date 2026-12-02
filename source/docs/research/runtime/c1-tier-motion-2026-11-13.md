# C1: motion-handler T3 classifications (13-nov-2026)

These three C-written bodies have direct poll/call properties and exact existing
verifier/replay evidence, so each requires **T3**:

| Address | Property | Existing coverage | `meets_tier` |
|---|---|---|---|
| `0x8c0840fa` | Entry IRQ poll in the relative-multiply helper | Nibble-6 live contract covers this exact address, nested IRQ/RTE and non-local cases; composed replay records 206 entries/returns | `false` |
| `0x8c084142` | Entry poll and register-call paths | Motion verifier compares this body, call contexts, full state/RAM, four FPSCR settings and IRQ/RTE; composed replay records 12,199 entries/returns | `false` |
| `0x8c0844fc` | Entry poll and guest calls into `0x8c084142` | Motion verifier checks the composed chain, full state/RAM, IRQ/RTE; replay records 12,825 entries/returns | `false` |

The verifier and replay evidence are address-specific, but the composition report
explicitly leaves complete FPSCR/resume coverage open for the lot. Partial
variants, sampled non-local exits and natural execution do not close those T3
checks. The overlay links the motion verifier/replay records (and the Nibble-6
contract for `0x8c0840fa`). No stale call-site inventory or aggregate acceptance
count was used.
