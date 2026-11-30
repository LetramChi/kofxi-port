# C1 source classifications: UNI resolver leaves, batch B (2026-11-14)

Two handlers have no guest-call or poll point and are T1 by source property; one has an original guest-helper call and is T2.

| Address | Body | Source property | Existing directed cases |
|---|---|---|---:|
| `0x8c098094` | `uni_script_a006` | Sets the bit-2 flag at `object+0x410`, stores the operand at `object+0x418`, returns 1; no guest call (`uni.c:974-983`). | 1,048,576 |
| `0x8c09811a` | `uni_script_a009` | Stores the low operand byte into the selected global table slot; the source annotation identifies original helper `0x8c0db530`, making this T2 (`uni.c:698-708`). The call-site inventory records the original site as computed/indirect with no static target (`call_site_inventory.tsv:8263-8264`). | 262,144 |
| `0x8c09a92c` | `uni_script_a04d` | Clears operand-selected bits from byte `object+0x39f`, returns 1; no guest call (`uni.c:897-905`). | 131,072 |

The existing resolver suite compares defined returns, interleaved accesses, actor/RAM windows and original-call effects, but excludes cycles and natural acceptance (`r01-resolvers-reconcile-2026-11-09.md:38-53`). For `0x8c09811a`, it also does not show the T2 natural-fixture plus equal-session replay with a nonzero entry count. Preserve all existing `compared: true` flags, assign T1/T2 from the source property, and keep `meets_tier: false` for all three.
