# C1 source classifications: UNI small semantic leaves (2026-11-14)

Eight small C-written bodies had no tier label. Seven contain only direct memory/global operations and return paths; none contains a guest-function call or poll point in the recovered body, so their source property is T1. One forwarder calls a guest bridge and is T2.

| Address | Body | Source property |
|---|---|---|
| `0x8c098510` | `uni_script_a00d` | Clears the 16-bit field at `object+0x400`; returns zero (`uni.c:966-972`). |
| `0x8c09879c` | `uni_script_a010` | Conditionally sets a flag bit at `object+0x438`; returns zero (`uni.c:556-565`). |
| `0x8c098912` | `uni_script_a015` | Clears bit 9 in the word at `object+0x498`; returns zero (`uni.c:568-575`). |
| `0x8c099e34` | `uni_script_a03f` | Conditionally updates two object fields and a local cycle counter; returns zero (`uni.c:842-860`). |
| `0x8c09a126` | `uni_script_a042` | Sets bit 2 at `object+0x438`; returns zero (`uni.c:907-915`). |
| `0x8c09b860` | `uni_script_a060` | Sets bit 19 at `object+0x270`; returns zero (`uni.c:877-885`). |
| `0x8c09b892` | `uni_script_a061` | Clears bit 19 at `object+0x270`; returns zero (`uni.c:887-895`). |
| `0x8c0b1788` | `uni_interp_forward_object` | Calls `uni_extern_8c079a54` after reading `object+16`; this is a guest bridge, so T2 (`uni.c:3617-3633`). |

These are classifications, not tier passes. All seven T1 leaves remain `meets_tier: false` because the T1 synthetic return/state/access/cycle checks and negative controls are not established here. The forwarder keeps its existing `compared` and `integrated_runtime` flags, but remains `meets_tier: false`: its existing note says the captured actor fixture lacks allocator BSS/free-list state, and the T2 natural-fixture plus nonzero-counter replay checks are not demonstrated for this exact address.
