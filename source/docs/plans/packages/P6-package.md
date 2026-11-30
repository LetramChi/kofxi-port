# P6. Package (size M)

**State:** not started. **Holder:** unassigned.

Part of the [plan maestro](../plan-maestro-decomp-port.md). Edit this file in place; dated results go to reports and get one line in the [changelog](../CHANGELOG.md).


**Tasks.**

1. Standalone build that does not read repository paths.
2. First-run flow: the user points to their ROM set; the hash check from `make verify-rom` runs; a clear message on mismatch.
3. Per-platform config and save locations; safe writes; behaviour on a corrupt flash file (already fails closed on load).
4. Licence inventory: the runtime's GPLv2, third-party MIT/BSD/LZMA, and a statement that no game data is distributed.
5. Clean-machine install test on each system, by someone who did not build it.
6. A short user document: controls, menus, known limits.

**Done when.** A person with only the package and a ROM set plays S5's route on a clean machine on each system.

## 7. Track C
