# C1 source classifications: UNI helper register poll sites (2026-11-14)

Seven `uni_extra` bodies have an explicit entry poll in their register/stack transcription. This establishes the T3 property, not completion of the tier's verifier checklist.

| Address | Register body | Entry poll | Existing runtime evidence |
|---|---|---|---|
| `0x8c083c20` | `uni_extra_scaled_pair_relative_regs` | `uni.c:5029` | [Nibble-6 replay](uni-nibble6-integrated-replay-2026-10-23.json): opt-in, 45 entries/returns in the recorded corpus; not all UNI paths or independent CPU/PVR proof. |
| `0x8c083d80` | `uni_extra_flag8_channel16_regs` | `uni.c:5279` | No exact per-address verifier record. |
| `0x8c083e0e` | `uni_extra_shift_right8_channel16_regs` | `uni.c:5449` | No exact per-address verifier record. |
| `0x8c083ea4` | `uni_extra_flag16_pair16_regs` | `uni.c:5627` | No exact per-address verifier record. |
| `0x8c083f64` | `uni_extra_flag16_triplet16_regs` | `uni.c:5847` | No exact per-address verifier record. |
| `0x8c084c14` | `uni_extra_aux_noop_regs` | `uni.c:6087` | [Auxiliary replay](uni-aux-c-integrated-replay-2026-10-23.json): opt-in replay; not independent CPU/PVR proof or all UNI paths. |
| `0x8c084d02` | `uni_extra_aux_pair_scaled4_regs` | `uni.c:6120` | No exact per-address verifier record. |

Under the [C1 contract](../../plans/packages/C1-acceptance-tiers.md), T3 requires T2 coverage plus IRQ delivery at each poll, `FPSCR` variants, and resume. The two cited replays are limited opt-in integration observations; the other five addresses lack exact verifier records. All seven remain `meets_tier: false`; existing `integrated_runtime` and `accepted_scenario` fields remain separate facts.
