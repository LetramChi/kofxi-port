# C1 source classification: UNI auxiliary float reset (2026-11-14)

`0x8c084c2e` (`uni_extra_aux_reset_float1`, `uni.c:4855-4867`) writes a constant `1.0f` bit pattern and clears adjacent words for supported modes. This semantic body has no guest-code call or poll callback, so its property tier is T1.

The same source explicitly warns that the semantic API does not model the original `FR3` clobber or `FPSCR`-dependent FMOV, and that no register/runtime API exists for this body. Its [auxiliary replay](uni-aux-d-integrated-replay-2026-10-23.json) is opt-in and same-runtime; it does not verify those missing register semantics or the T1 synthetic return/state/ordered-access/cycle checklist.

Record T1 with `meets_tier: false`. Preserve the existing `integrated_runtime` and `accepted_scenario` fields as limited integration facts, not C1 acceptance.
