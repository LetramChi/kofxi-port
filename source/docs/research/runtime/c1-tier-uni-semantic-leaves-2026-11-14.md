# C1 source classifications: UNI semantic leaves (2026-11-14)

These five per-address C bodies are semantic callbacks with no guest-code invocation or poll callback in their bodies. They therefore need T1 checks, not T2/T3 checks. Existing replay records are opt-in same-runtime observations and do not supply the full T1 synthetic return/state/ordered-access/cycle checklist.

| Address | Body | Direct source | Existing runtime evidence and limit |
|---|---|---|---|
| `0x8c083b9c` | `uni_extra_scaled_channel16` | `uni.c:4664-4682`; one signed-word read, mode-dependent stores, no guest call/poll. | [Nibble-5 replay](uni-nibble5-integrated-replay-2026-10-23.json): 13 recorded entries; not all branches or independent CPU/PVR proof. |
| `0x8c0839e8` | `uni_extra_raw_channel16` | `uni.c:4684-4705`; one signed-word read, mode-dependent stores, no guest call/poll. | [Nibble-2 replay](uni-nibble2-integrated-replay-2026-10-23.json): 24 entries/returns; not all UNI paths or independent CPU/PVR proof. |
| `0x8c083cf2` | `uni_extra_flag4_channel16` | `uni.c:4707-4728`; signed-word read and mode-dependent ordered stores, no guest call/poll. | [Nibble-7 replay](uni-nibble7-integrated-replay-2026-10-23.json): 28 entries/returns; opt-in, not all paths or independent CPU/PVR proof. |
| `0x8c083a70` | `uni_extra_scaled_channel256` | `uni.c:4730-4751`; signed-word read, shift and mode-dependent stores, no guest call/poll. | [Nibble-3 replay](uni-nibble3-integrated-replay-2026-10-23.json): 71 entries/returns; opt-in, not all paths or independent CPU/PVR proof. |
| `0x8c083afc` | `uni_extra_scaled_pair16` | `uni.c:4753-4775`; two ordered signed-word reads, then mode-dependent stores, no guest call/poll. | [Nibble-4 replay](uni-nibble4-integrated-replay-2026-10-23.json): 89 entries/returns; opt-in, not all paths or independent CPU/PVR proof. |

The current C1 contract requires synthetic T1 return, state, ordered-access, and cycle checks with negative controls. These reports do not establish that checklist. All five remain `meets_tier: false`; preserved runtime/scenario flags describe their separate opt-in observations only.
