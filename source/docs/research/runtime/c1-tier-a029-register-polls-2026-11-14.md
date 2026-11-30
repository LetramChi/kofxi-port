# C1 source classifications: A029 register poll points (2026-11-14)

This records eight remaining `uni` register-entry bodies whose T3 property is explicit in their recovered C source. It labels the required check tier only; it does not promote any `meets_tier` or runtime acceptance flag.

| Address | Register-entry body | Direct poll evidence | Existing runtime evidence and limit |
|---|---|---|---|
| `0x8c076808` | `uni_a029_076808_regs` | Entry poll at `uni_a029_coordinator_regs.c:21` | [Coordinator replay](a029-coordinator-replay-2026-10-25.json): nested opt-in replay; not independent CPU/PVR, all indirect routes, or R01 closure. |
| `0x8c078f80` | `uni_a029_078f80_regs` | Entry poll at `uni_a029_coordinator_regs.c:60` | [Coordinator replay](a029-coordinator-replay-2026-10-25.json): nested opt-in replay; selector routes and R01 closure remain incomplete. |
| `0x8c0824b8` | `uni_a029_0824b8_regs` | Entry poll at `uni_a029_queue_regs.c:23`; loop-back poll at `:47` | [Context/queues replay](a029-context-queues-replay-2026-10-25.json): composed queue replay, not full dispatcher/alias or independent-CPU acceptance. |
| `0x8c0b1804` | `uni_a029_0b1804_regs` | Entry poll at `uni_a029_queue_regs.c:62` | [Context/queues replay](a029-context-queues-replay-2026-10-25.json): composed pair-queue replay; append success, all alias/IRQ paths and independent-CPU acceptance are not established. |
| `0x8c08258c` | `uni_a029_08258c_regs` | Entry poll at `uni_a029_queue_regs.c:99`; loop-back poll at `:117` | [Event-dispatch replay](a029-event-dispatch-replay-2026-10-25.json): opt-in composition and recorded replay; nested dispatcher routes, bridges, and temporal acceptance remain incomplete. |
| `0x8c082616` | `uni_a029_082616_regs` | Entry poll at `uni_a029_082616_regs.c:22` | [Context/queues replay](a029-context-queues-replay-2026-10-25.json): nested composition; internal resume and semantic bridge retirement remain incomplete. |
| `0x8c082664` | `uni_a029_082664_regs` | Entry poll at `uni_a029_082616_regs.c:60` | [Context/queues replay](a029-context-queues-replay-2026-10-25.json): natural nested entries observed; not all success/rejection routes or independent-CPU acceptance. |
| `0x8c0829ac` | `uni_a029_0829ac_regs` | Entry poll at `uni_a029_0829ac_regs.c:24` | [Context/queues replay](a029-context-queues-replay-2026-10-25.json): nested replay; parser `0x8c082d78`, internal resume, and all-route acceptance remain open. |

All eight therefore require T3 checks under the [C1 contract](../../plans/packages/C1-acceptance-tiers.md): T2 coverage, IRQ delivery at every poll point, `FPSCR` variants, and resume. The cited replay summaries do not establish that full checklist. Keep `meets_tier: false`; preserve any separately recorded `integrated_runtime` and `accepted_scenario` facts without treating them as tier acceptance.
