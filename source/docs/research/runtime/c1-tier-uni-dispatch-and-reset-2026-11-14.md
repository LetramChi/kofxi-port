# C1 source classifications: UNI dispatch and reset bodies (2026-11-14)

Four remaining C-written UNI bodies have direct, distinct tier properties. These labels identify the check tier only; each remains below C1 acceptance.

| Address | Body | Direct source property | Existing verifier evidence and limit |
|---|---|---|---|
| `0x8c082d78` | `uni_decode_animation` | `uni.c:4438-4625`; dynamic `calls->invoke` guest dispatches, no poll callback in this body: T2. | No exact per-address runtime record; the current A029 queue report notes that this parser remains original. |
| `0x8c08394c` | `uni_extra_noop` | `uni.c:4627-4632`; returns zero, no guest call/poll: T1. | No exact per-address runtime record. |
| `0x8c083966` | `uni_extra_reset_channel` | `uni.c:4638-4659`; mode-gated ordered RAM stores, no guest call/poll: T1. | [Nibble-1 replay](uni-nibble1-integrated-replay-2026-10-23.json): 5228 opt-in entries/returns; same-runtime regression, not T1 synthetic negative controls or independent CPU/PVR proof. |
| `0x8c0556f0` | `uni_8c0556f0` | `uni.c:1228-1274`; exact source comment states the original loop polls interrupts on every back-edge inside an SR-masked critical section, which the adapter owns: T3. | No exact per-address runtime record. |

T1 still requires synthetic return/state/ordered-access/cycle checks with negative controls. T2 requires T1 coverage on a natural fixture and replay with a nonzero entry counter. T3 requires T2 plus IRQ delivery at every poll, `FPSCR` variants, and resume. Current source and replay records do not establish those checklists; all four retain `meets_tier: false`.
