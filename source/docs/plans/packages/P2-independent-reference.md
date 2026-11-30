# P2. Independent reference (size L)

**State:** preparation. **Holder:** unassigned. Route B is selected as the
primary reference; Route A remains an optional level-2 cross-check. See the
[route-preparation report](../../research/runtime/p2-reference-route-preparation-2026-11-14.md).

Part of the [plan maestro](../plan-maestro-decomp-port.md). Edit this file in place; dated results go to reports and get one line in the [changelog](../CHANGELOG.md).


**Goal.** Know where the recomp differs from the original ROM running in an emulator, on the same inputs.

**Why now.** Every PASS so far inherits any error in the shared runtime, including its cycle model. One aligned comparison raises the value of all of them.

**Tasks.**

1. **Choose reference route.** **Decision: Route B primary; Route A cross-check.**
   - *Route A, Dojo Lua on Windows* is a level-2 cross-check: vblank callback,
     memory reads and button injection are proven, but there is no CPU/IRQ
     access and Dojo on macOS excludes Lua.
   - *Route B, patched Flycast* is the portable main route. Prior evidence
     covers Linux and Windows, not macOS. The pinned source is checked out at
     `build/flycast-p2-source` (`d5e74ad756b6029c5f39d9380bda2b2bbe659b9e`),
     and the checked-in patch applies cleanly. No binary has been built; the
     patch still needs deterministic input replay at vblank and per-vblank FNV
     guest-RAM hashes.
   - The Flycast build is deferred under the plan maestro's build resource
     boundary (section 2): disk headroom is not established and the shell
     lacks native C++ tools. `/var/lib/docker` sits on the shared ext4 device
     that also holds the project, so `df` figures for it are not Docker-only
     usage (earlier per-mount readings in the dated reports predate that
     correction). Host-reset and OOM history are in the reports, not here. See
     the [Docker/storage follow-up](../../research/runtime/p1-docker-usage-and-replay-candidate-2026-11-15-0452.md),
     [host health report](../../research/runtime/host-health-and-build-safety-2026-11-15.md),
     [resource recheck](../../research/runtime/p2-build-safety-recheck-2026-11-15-0033.md)
     and [prior toolchain report](../../research/runtime/p2-build-safety-recheck-2026-11-14.md).
   - No preconfigured off-host compile route was found: there are no
     configured SSH hosts or common checked-in CI workflow files. External
     hosted-runner settings were not inspected. See the
     [off-host route check](../../research/runtime/p2-no-offhost-build-route-2026-11-15.md).
   - This route selection is preparation only; P2 start-state alignment remains
     after P1 supplies a session with settings provenance.
2. **Align the start.** Same ROM (verified by `make verify-rom`), same BIOS, same initial flash images as the session's `initial_state`, same RTC. Document how Flycast derives RTC and whether the recomp's `--rtc-seed` maps to it. Fix SOCD handling as the Dojo probes did.
3. **Align the clock.** Frame counters do not match across runtimes (the Dojo counter stalls during boot). Align on the first anchor (credit accepted), then compare by offset from each anchor. Report the offset drift between anchors as its own measurement: it is the first fidelity number.
4. **Level 2 comparison first** (logical state): extend `scripts/compare_recomp_flycast_ref.py` from the manual `session1` run to the injected run. Observables already published by both sides: scene, clock, `teams[]`, selection and order phases, result, live actors.
   - The comparator now checks ordered `sel_phase` and `order_phase` transitions;
     CLI comparisons fail closed if either has no observations. Its self-test
     bypasses that evidence requirement. Clock comparison remains pending anchor
     alignment and offset measurement.
   - It also compares KO-slot and relay-point sequences, including one-sided
     empty sequences; KO frame keys remain unaligned until clock offsets are
     measured from shared anchors.
5. **Level 3 comparison** (guest RAM): on a combat window of a few hundred
   frames after "control enabled", compare the 16 MiB hash per frame using
   `scripts/compare_state_hash.py --components ram` for the RAM-only Flycast
   log against the recomp's full state-hash log. Do not synthesize the other
   components. On the first difference, dump both RAMs and diff by region.
   Classify each differing region as a timing-dependent counter, device state,
   RNG, or real logic difference.
   - **Sampling phase prerequisite:** the recomp's `KOFXI_STATE_HASH` currently
     polls every 200,000 guest cycles and labels the observed `sys.spg.frames()`;
     it does not hash synchronously in `on_vblank_out`. Flycast's planned hash
     is at its VBlank callback. Before classifying a RAM mismatch, align the
     sample boundary (preferably move recomp hashing to its existing VBlank
     callback), then verify with a bounded build/run. Until then, a RAM hash
     mismatch may reflect sample phase, not divergent guest state. See the
     [phase review](../../research/runtime/p1-p2-hash-phase-alignment-2026-11-15.md).
6. **Exclusion mask.** Regions proven to be host or timing state go in a versioned mask with a reason each. The mask may only grow with a report.
7. **Poll calendar of extra 6** (the open EQ-01 item): measure in the reference at which point of the frame the pad is sampled relative to vblank IRQ.

**Done when.** The Versus corpus session and the Arcade session are compared at level 2 with full agreement, or each disagreement is fixed or explained. One combat window is compared at level 3 with a reviewed mask. The first real divergence found, if any, is fixed and re-run. Anchor drift is reported.

**Risks and fallback.** An emulator is itself not the board. Differences are reported as "recomp versus Flycast", never as "recomp is wrong" without a second argument (code reading, hardware documentation, or David's real Atomiswave for visible behaviour). If route B's patch is too invasive, route A gives level 2 on Windows only, and level 3 waits.
