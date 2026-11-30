# C1 source classifications: transcribed UNI bodies and callers (2026-11-14)

Five compact translated bodies have exact definitions in `decomp/kofxi/src/uni.c`. Three perform direct guest-memory/register operations, contain no guest-function calls or poll points, and are T1 by source property. Two call guest helpers and are T2.

| Address | Body | Direct behavior |
|---|---|---|
| `0x8c080828` | `uni_8c080828` | Saves `r4`, clears the low five bits of the word at `r4+1184`, restores the stack, and returns through `PR`; 12 cycles (source lines 18699-18730). |
| `0x8c0a3668` | `uni_8c0a3668` | Computes an index from `r4` bitfields, scales by 504, reads the corresponding table word at `0x8c27cbfc`, and returns; 20 cycles (source lines 18731-18778). |
| `0x8c07914e` | `uni_8c07914e` | Writes the two 16-bit register arguments to fields at `r4+1272` and `r4+1270`; returns without guest calls; 18 cycles (source lines 12819-12862). |
| `0x8c080dd0` | `uni_8c080dd0` | Builds arguments and calls guest helper `0x8c07f724` through `calls->invoke_regs`, then stores its return value (source lines 12713-12760). |
| `0x8c0a36ea` | `uni_8c0a36ea` | Calls guest body `0x8c0a3668` through `calls->invoke_regs`, then returns zero on one branch or the loaded object field on the other (source lines 12761-12818). |

All five preserve their existing `compared: true` state and remain `meets_tier: false`. The T1 synthetic return/state/access/cycle checks and negative controls are not established for the three leaves; the T2 natural-fixture and nonzero-counter replay checks are not established for the callers.
