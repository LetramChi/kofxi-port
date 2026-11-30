# P3. No fallback (size S)

**State:** preparation. **Holder:** unassigned. Task 1 (no-interpreter presets)
is implemented; CMake configuration and tasks 2–4 remain unverified.

Part of the [plan maestro](../plan-maestro-decomp-port.md). Edit this file in place; dated results go to reports and get one line in the [changelog](../CHANGELOG.md).


**Goal.** The acceptance corpus runs with the development interpreter compiled out.

**Tasks.**

1. Add no-interpreter variants of the three desktop presets in `recomp/CMakePresets.json` (`DREAM_DEV_INTERPRETER=OFF`).
2. Make an unresolved target a hard, logged error with the address, never silent execution.
3. Run the P1 session corpus on those builds on the three systems.
4. Report interpreted destinations, instructions and time for the normal build on the same corpus (the plan already asks for instructions and time, not just entries).

**Done when.** Corpus passes on no-interpreter builds on three systems with zero unresolved targets; the report lists every target that had to be added.

**Risk.** Code reached only in rare modes is not in the corpus. That is P4's job; P3 is re-run after P4 adds sessions.
