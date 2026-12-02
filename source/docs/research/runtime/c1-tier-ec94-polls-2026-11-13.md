# C1: EC94 poll-bearing handlers (13-nov-2026)

The existing `r01-ec94-bcde` verifier report and the exact recovered C bodies
support these two per-address classifications:

| Address | Property proving T3 | Existing verifier | `meets_tier` |
|---|---|---|---|
| `0x8c0c4d9c` | Entry poll plus loop/release-loop polls, including both backedges | 30 synthetic cases; poll/IRQ trace comparisons; no natural execution | `false` |
| `0x8c0c4f9c` | Entry poll and guest-call paths | 28 synthetic allocation cases; calls, poll and FPSCR state compared; no natural execution | `false` |

Both bodies are C-written, compared and integrated in the overlay. The verifier
report explicitly says `entry-only`, does not reproduce internal resume, has no
natural execution, and compares poll/IRQ traces without real interrupt-handler
semantics. Thus the properties justify T3, but the evidence does not meet T3.
The C1 contract additionally requires session replay with a nonzero entry
counter, IRQ delivery at every poll, FPSCR variants and resume. The overlay links
the exact verifier report and each body source; no stale call-site table or
aggregate status count was used.
