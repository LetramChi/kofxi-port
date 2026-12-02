# C1 source classifications: resolver-backed UNI leaves (2026-11-14)

Four untiered UNI handlers have exact source bodies that use only guest-memory operations, with no guest-function calls or poll points. Their source property is T1.

| Address | Body | Direct behavior | Existing directed cases |
|---|---|---|---:|
| `0x8c0980ce` | `uni_script_a007` | Sets bit 3 at `object+0x410`, stores the 16-bit operand at `object+0x41a`; returns 1 (`uni.c:946-954`). | 262,144 |
| `0x8c098160` | `uni_script_a00a` | Sets bit 4 at `object+0x410`, stores the operand at `object+0x41c`; returns 1 (`uni.c:956-964`). | 262,144 |
| `0x8c0987cc` | `uni_script_a011` | Stores the operand at `object+0x42e`, then sets its high nibble to `0xF`; returns 1 (`uni.c:686-696`). | 65,536 |
| `0x8c09c8f8` | `uni_script_a078` | Sets bit 8 at `object+0x410`, stores the operand at `object+0x424`; returns 1 (`uni.c:747-757`). | 12 |

The existing resolver suite checks returns where defined, interleaved external accesses, actor/RAM windows, and original-call effects, but explicitly excludes cycle comparison (and IRQ, nonzero `FPSCR`, resume, and natural acceptance; `r01-resolvers-reconcile-2026-11-09.md:38-53`). Preserve each existing `compared: true` flag. Assign T1 with `meets_tier: false` because exact cycle-total checks and negative controls are not established for these four addresses.
