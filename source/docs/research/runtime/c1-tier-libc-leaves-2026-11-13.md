# C1: libc leaf bodies (13-nov-2026)

The following fourteen C-written addresses have no guest-call callback, IRQ poll,
blocking operation, or non-local return in their lifted bodies; they are **T1**
by direct source property:

`0x8c03f05c`, `0x8c0fc218`, `0x8c0fc2cc`, `0x8c0fc374`, `0x8c0fc43c`,
`0x8c0fc4f4`, `0x8c0fc658`, `0x8c0fc7e0`, `0x8c0fc8a0`, `0x8c0fc8b8`,
`0x8c0fc970`, `0x8c0fc9a4`, `0x8c0fc9b4`, `0x8c0fc9f4`.

Source is `decomp/kofxi/src/libc.c`: `libc_set_last_error` at lines 18–21;
`memset`, `rand`, `srand`, `movmem_words` at 23–122; `strlen`, `strncmp`,
`strncpy` at 124–210; signed/unsigned division and remainder at 212–333;
`movmem_bytes` at 335–357; `memmove` at 359–443; `strncasecmp` at 445–509.
Memory helpers and `libc_set_last_error` are local HAL/C helpers, not calls back
into guest code. None of these bodies polls or blocks.

All fourteen are `compared: true`, but the versioned records found in the repo
do not demonstrate the complete C1 T1 checklist (return/state, ordered accesses,
cycle total, synthetic cases and negative controls) per address. Therefore each
has **`meets_tier: false`**; no verifier was rerun and no acceptance is inferred
from the `compared` flag. Existing F4 observations of selected callers are not a
substitute for the T1 contract.

Audit basis: exact body/address mapping in
`docs/decomp/kofxi/function_manifest.json`, sparse status in
`docs/decomp/kofxi/function_status.json`, and the source line ranges above. A
future evidence package must record all T1 checks before changing any boolean.
