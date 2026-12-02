# P2 independent reference: route preparation (14-nov-2026)

## Decision

Use **Route B, patched Flycast, as the primary reference**; retain Route A, Dojo Lua on Windows, as an optional level-2 cross-check. Route B's portable source is the better basis for P2's fixed-input and per-vblank RAM comparison, and can be extended to expose CPU/IRQ state. Route A has demonstrated vblank callbacks, memory reads and button injection, but does not expose CPU/IRQ state and Dojo Lua is not available on macOS.
Prior evidence covers Linux and Windows builds, not macOS; “portable” describes
the source route, not verified support on every platform.

## Local readiness and limits

The pinned upstream source is now checked out at `build/flycast-p2-source` at
`d5e74ad756b6029c5f39d9380bda2b2bbe659b9e`; `git apply --check` accepted the
checked-in `tools/flycast/kofxi-debug.patch`. The checkout has not been built,
has no initialized submodules and contains no generated Flycast binary. The
patch still lacks P2 input-file replay and per-vblank guest-RAM hashes.
No emulator build or runtime was attempted.

Route selection and exact-base patch applicability are checked; this is not
P2 acceptance. P1 remains ahead in the plan: its old converted session lacks
settings provenance and needs a fresh Mac recording. P2 start-state alignment
and comparison must use that session; do not synthesize initial settings or
claim equivalence from the existing manual `session1` capture.

## Source integration seam (static review)

The recomp input log is a frame-indexed CSV with P1/P2 active-high button
masks, two triggers and four 8-bit axes. At the pinned Flycast base,
`spg.cpp` calls `maple_vblank()` at VBlank-out; that function may run
`maple_DoDma()`, where `ggpo::getInput(mapleInputState)` precedes Maple packet
construction. The deterministic override belongs after that refresh. Flycast's
Atomiswave button map follows the same bit positions as `recomp/devices/aw_input.h`;
its `MapleInputState.kcode` is active-low, unlike the CSV masks.

`RAM_SIZE` resolves to `settings.platform.ram_size`; Atomiswave configures
16 MiB and `mem_b` is allocated to `RAM_SIZE`. Hashing `mem_b` at the Maple
VBlank boundary gives the planned RAM-only reference sample, before the
VBlank-out interrupt is raised. `scripts/compare_state_hash.py --components
ram` now compares that one component against a recomp log without pretending
the reference supplies VRAM/CPU/ARAM hashes. Its 18 focused tests pass,
including CLI/API regressions for malformed schemas, zero minimum samples,
case-insensitive hash equality, and negative frame indices. Frame indices are
nonnegative counters; the parser now rejects negative values that previously
could compare equal across two malformed logs.

The level-2 comparator initially ignored `sel_phase` and `order_phase`; a
synthetic mismatch returned success. It now compares ordered phase transitions,
ignores repeated samples, and fails closed if a real CLI comparison has no
observations for either field. Only the self-test bypasses that requirement.

The team comparator printed KO lists but never checked them, and ignored
one-sided empty relay-point traces; both reproduced as success. It now compares
KO slot order and the full relay-point sequence, without comparing unaligned KO
frame keys. Nine focused tests pass, including CLI phase/KO regressions and
different frame keys with the same KO order. A synthetic one-record CLI
self-test exits 0. No aligned Flycast/recomp capture was available; clock
comparison still needs P1 anchor offsets.

The initial check found no native C++ toolchain or Docker. A later probe found
Docker 27.5.1 with GCC 12.2/CMake 3.25 available in a memory-limited container,
but did not build Flycast. A fresh host-shell check still finds no `c++`,
`g++`, `clang++`, `cmake`, `make`, or `ninja`. Docker stores data under
`/var/lib/docker`, on a 457 GiB mount with 11 GiB free (98% used); `docker
system df` timed out after 15 seconds, so image/cache usage is unknown. No
container or build was started. Keep builds and submodule downloads deferred
until storage usage and safe headroom are established. See the
[resource recheck](p2-build-safety-recheck-2026-11-14.md). P2 implementation
and acceptance remain incomplete.

## Next P2 work

Implement file-driven input replay at the vblank boundary and per-vblank FNV
RAM hashes on the pinned source. Then, after the P1 session exists, align RTC,
flash, BIOS and SOCD before comparisons. Use Dojo only for a separate level-2
cross-check if a Windows installation is available.

## Evidence

- `docs/plans/packages/P2-independent-reference.md:14-27`
- `tools/flycast/README.md:1-22,34-49`
- `tools/flycast/kofxi-debug.patch` (search for input replay and state-hash hooks)
- `docs/research/runtime/flycast-dojo-reference-2026-10-22.md:10-24,33-43,67-101`
- `docs/research/runtime/p1-linux-scene0-prereq-2026-11-14.md`
- `recomp/devices/versus.cpp:555-557,638-640`; `recomp/devices/aw_input.h`
- `build/flycast-p2-source/core/hw/pvr/spg.cpp:126-130`
- `build/flycast-p2-source/core/hw/maple/maple_if.cpp:48-78,137-167`
- `build/flycast-p2-source/core/hw/maple/maple_cfg.cpp:25-42,75-104`
- `build/flycast-p2-source/core/emulator.cpp:476-480`;
  `build/flycast-p2-source/core/types.h:225`;
  `build/flycast-p2-source/core/hw/mem/addrspace.cpp:419-422`
- `scripts/compare_state_hash.py`; `tests/test_compare_state_hash.py`
