# Plan maestro: KOF XI port and code recovery

**Governing document of the project. Restructured 2026-11-13; documentation audit applied 2026-11-15 ([audit](../reports/auditoria-plan-maestro-2026-11-15.md)).** Section 4 quotes reports; nothing was re-run for the restructuring.

This file answers three questions: what are we building, what is next, and how do we know it is done. It is short on purpose.

| Looking for | Read |
|---|---|
| A human-readable map of all documentation | [docs/README.md](../README.md) |
| What to execute this week, and only that | [week of 2026-11-16](semana-2026-11-16.md) |
| Tasks, exit criteria and state of one work package | [packages/](packages/) |
| What happened when, with links to the dated reports | [CHANGELOG.md](CHANGELOG.md) |
| Per-function counts | [generated summary](../decomp/kofxi/function_manifest_summary.md); never copied here |
| Evidence, recipes, limits | `docs/research/`, `docs/reports/`, [evidence index](../reports/indice-evidencia-2026-11-05.md) |
| The previous master (R01–R05, F0–F9, dated preamble) | [archive, 2026-11-13](../archive/plan-maestro-decomp-port-historico-2026-11-13.md) |
| Why the plan was restructured | [review feedback](../reports/plan-maestro-feedback-2026-11-13.md) |
| Ideas and side requests | [backlog.md](backlog.md) |

Section references such as "§2", "§3", "§5" or "Retomar R01" in reports dated before 2026-11-13 point to the archived master. Old IDs map to new ones in section 9.

## 1. Goal and scope

Build a faithful, complete and modifiable KOF XI (Atomiswave edition, original resources) that runs natively on desktop systems, and recover its game logic as maintainable C.

| Milestone | Definition | Needs hand-recovered C? |
|---|---|---|
| **H1: accepted port** | The complete original game on Windows, Linux and macOS. Fidelity checked against an independent reference. Accepted performance per platform. No interpreter fallback in the acceptance corpus. Automatic translation may remain. | No |
| **H2: recovered code** | H1, plus: the logic people want to read and change is recovered C, integrated by default, and no longer regenerated from the binary. Every body in the inventory is classified as recovered, replaced service, still translated, or excluded with a reason. | Yes |

Do not declare "everything decompiled" because H1 is complete. A body that does not appear in a replay is not thereby excluded.

**In scope now:** Windows x86-64, Linux x86-64, macOS arm64.

**Out of scope until H1 is accepted:** Switch and PS4, PS2-exclusive content, netplay, widescreen, byte-matching recompilation. PS2 remains a second source for types and behaviour; confirm version differences before using it.

**Separate product line, not governed by this plan:** patches to the original AW ROM (quick rematch, bilinear off, SAME CHARS). They share research and have their own acceptance on real hardware.

## 2. Two tracks

- **Track P, the port (H1):** packages P1 to P6, in order.
- **Track C, the code (H2):** packages C0 to C3, then lots L1 to L6.

Track C never blocks H1. Track P provides the tests that make Track C cheap: hermetic sessions and an independent reference.

```text
Track P   P1 hermetic sessions ──► P2 independent reference ──► P3 no fallback ──► P4 whole game ──► P5 performance ──► P6 package
              │                          │
              ▼                          ▼ (raises the value of every C acceptance)
Track C   C0 inventory ─► C1 tiers ─► C2 close A029 ─► C3 R02/R03 ─► L1 … L6 lots by modding value
          (C0 and C1 need nothing from Track P; C2 needs P1)
```

**Limits on parallel work.** One active package per track. At most one side front at a time. A new side request goes to the backlog unless it replaces the current side front; the swap is written in the changelog.

**Build resource boundary.** Builds that write large outputs (Flycast for P2, no-interpreter presets for P3, Ghidra for C0) wait until disk headroom is established; the root filesystem and the shared ext4 device holding the project and `/var/lib/docker` are near full, and `df` on `/var/lib/docker` is not Docker-only usage. Use the cached build image without `--build`; never launch an unbounded BuildKit step. Figures and dates live in the reports: [Docker/storage follow-up](../research/runtime/p1-docker-usage-and-replay-candidate-2026-11-15-0452.md) (latest), [04:26 recheck](../research/runtime/p1-build-safety-recheck-2026-11-15-0426.md), [host health](../research/runtime/host-health-and-build-safety-2026-11-15.md), [off-host route check](../research/runtime/p2-no-offhost-build-route-2026-11-15.md).

**Current side front:** Dreamcast port input-lag study ([plan](plan-input-lag-dreamcast.md), [static report](../research/runtime/dreamcast-input-lag-static-2026-11-15.md), [backlog §10](backlog.md)). It replaced the rematch menu, which is paused because M-GUI validation is blocked locally by the missing display and C++ toolchain ([rematch plan](plan-menu-revancha-3-opciones.md), [frozen state](../research/runtime/rematch-cheat-estado-actual-2026-11-13.md), [blocker](../research/runtime/rematch-menu-mgui-prereq-2026-11-14.md)); the swap is in the changelog. Side-front results never close a P or C package.

## 3. Work packages and state

State values: *not started*, *preparation*, *in progress*, *blocked* (say on what), *done*. A package changes state only through its "Done when" list.

| ID | Package | State | Next action | Runs on |
|---|---|---|---|---|
| [P1](packages/P1-hermetic-sessions.md) | Hermetic sessions | in progress | Portable fixture `tests/data/arcade-p1-damage1x8-20261116/` is tracked (minimal inputs, session metadata, settings, gate). Replay it on macOS arm64 and Linux x86-64 with current host-cheat code, compare hash streams, then reassess Done-when | Windows x86-64 capture/replay; macOS/Linux cross-platform replay ([report](../research/runtime/p1-windows-script-smoke-2026-11-16.md)) |
| [P2](packages/P2-independent-reference.md) | Independent reference (was R04, EQ-01) | preparation | Implement vblank-indexed replay after `ggpo::getInput()` in Maple DMA and FNV hashes of 16 MiB `mem_b`; first align recomp hash sampling to that same VBlank boundary, then align start after P1 supplies a settings-complete session | Linux/Windows evidence; macOS unverified |
| [P3](packages/P3-no-fallback.md) | No interpreter fallback | preparation | Configure and build the three no-interpreter presets; then harden unresolved-target handling | headless |
| [P4](packages/P4-whole-game.md) | Whole game, session corpus S1 to S8 | not started | Convert and re-record the corpus after P1 | window, audio, controllers |
| [P5](packages/P5-performance.md) | Performance per platform (was R05) | blocked on a Windows measurement | Measure once on Windows before any optimisation | each target machine |
| [P6](packages/P6-package.md) | Package | not started | After P4 | clean machine |
| [C0](packages/C0-inventory.md) | Repair the inventory (was F0) | blocked on the reference Ghidra project | 15-nov: Ghidra/JDK 21 and PyGhidra are usable from `/media/sda1/tools`; the annotations import and the EC94 creation ran, but the rebuild is 56 functions short of the reference (3746 vs 3791), so the TSVs were not replaced. Needs the reference project or the reconciliation replay. Tasks 1, 2, 3, 5, 6 done | headless |
| [C1](packages/C1-acceptance-tiers.md) | Acceptance tiers | in progress (reopened 15-nov) | 380 C-written bodies tiered (178 T1, 141 T2, 61 T3; seven meet). Seven `uni.c` bodies wait for the C0 inventory. The 17 flagged T2/T3 labels were reviewed and kept with reasons; two open points remain | headless |
| [C2](packages/C2-a029.md) | Close the A029 lot (was R01) | in progress, waits for P1 | Replay the Arcade session with the composed caller on Linux and macOS | Linux and macOS |
| [C3](packages/C3-r02-r03.md) | R02 adapter, R03 exclusion (was R02/R03) | in progress | R03 slots 8–F excluded from shipped data ([report](../research/runtime/c3-r03-shipped-data-exclusions-2026-11-14.md)); implement A031/A03A adapter and natural T3 acceptance | headless |
| [L1–L6](packages/lots.md) | Recovery lots by modding value (was F4, F5) | not started | Write the L1 boundary after C3 | headless |

**Order.** Step 1: P1, with C0 and C1 alongside. P2's independent route-selection preparation may run in parallel while P1 waits for the external Mac recording; P2 start-state alignment and C2 remain in Step 2 after P1. Step 3: P3 and C3. Step 4: P4, with L1 and L2. Step 5: P5, with L3 onward. Step 6: P6.

Changing this order needs one edit of this table and a changelog line with the reason.

Local integration evidence (2026-11-20). The [Atomiswave SRAM and MAME startup check](../research/runtime/kofxi-windows-nvram-mame-2026-11-20.md) covers time-release characters and nine boot calls. P1 and P2 retain their existing acceptance criteria.

The [Windows controller and fullscreen overlay check](../research/runtime/kofxi-windows-controles-overlay-2026-11-20.md) records the desktop input profile, the PNG presentation and the limits of the local tests.

The [Windows portable launcher and F2 check](../research/runtime/kofxi-windows-f2-portable-2026-11-20.md) records the unified TOML, console visibility, saved input settings and the playable Windows build.
The [Windows root executable and prepared-data check](../research/runtime/kofxi-windows-root-launch-2026-11-20.md) records the Phase 8.1 package layout, Flycast profile import and launch with the original ROM and NVRAM absent.
The [unified menu and compact player config](../research/runtime/kofxi-windows-unified-menu-2026-11-20.md) describes the Phase 8.2 menu, arcade flow, single preparation command and runtime checks.

The [Windows display controls and Vulkan texture-page regression](../research/runtime/kofxi-windows-display-vram-2026-11-20.md) records the Phase 8.3 desktop changes and local measurements. Physical Windows iGPU frame pacing is still open under P5.

The Windows distribution baseline is **1.0**. The [release and clean-profile check](../research/runtime/kofxi-windows-release-1.0-2026-11-20.md) records its relationship to the 8.3 prototype and the player and source packages.

Atomiswave SDK names (2026-12-17, 0.9.24). The [SDK names report](../research/runtime/kofxi-aw-sdk-names-2026-12-17.md) records how aw-sdk symbols are imported as a display-only table (outside `KOFXI_SIM_ID`) for crash reports and logs. It is phase 1 of the SDK plan; it does not change any package state.

Native board services (2026-12-18, 0.9.25). The [native services plan](plan-servicios-nativos-sdk.md) records S0 (`kofxi_sdk`), S1 (board settings in GAME > ARCADE BOARD, checked against the ROM's backup routines: 8 cases), the S2 measurement probe (`KOFXI_LOAD_LOG`, still waiting for a real session) and the first part of S3 (credits from `sx_Credit`, checked against the ROM: 188 cases). All of it is outside `KOFXI_SIM_ID`; the parts that change the simulation (S2 load timing, the per-frame coin, S4) wait for the measurements. It does not change any package state.

Netplay usability (2026-12-19, 0.9.26). NEW SET now stays in the same netplay session (a snapshot of character select taken at session frame 0 is loaded on a frame the host sets; the old relaunch is only the fallback), BACK TO SELECT for the host (a bit of the host's input, so both sides act on the same frame under rollback; the set score stays), F1 opens on Netplay during a match, a record per opponent, a session summary, stream files for OBS, the update notice window and in-game updates of the AppImage. `make endset-test` compares both sides after NEW SET and after BACK TO SELECT. All of it is outside `KOFXI_SIM_ID` (still 33e1d20a); it does not change any package state.

Netplay fixes (2026-12-19, 0.9.26.1). BACK TO SELECT for both players, only before the fight starts (a bit 15 in each side's input; the scene check runs on the frame's RAM, the same on both sides). Netplay always uses the port's board backups (`recomp/defaults/standard/`, embedded by `scripts/gen_standard_saves.py`: AREA OTHER, ENGLISH, DIFFICULTY 6, BLOOD ON, the SXA_CREDIT counters at 0), and a new installation gets them too. A NEW SET that cannot start in the session ends it (offline) instead of relaunching. BOARD TEST turns Run-Ahead off until the TEST menu is left: the in-process restart with Run-Ahead ran at 0.19x; the cause is still open (it needs the real data to measure). `make lobby-test` checks the backups the guest receives. Outside `KOFXI_SIM_ID` (still 33e1d20a).

Menus (2026-12-19, 0.9.27). NETPLAY by role (CREATE MATCH / JOIN MATCH / WATCH A MATCH pages, ADVANCED for MAX ROLLBACK and ROUTER PORT, CHAT SETTINGS), a waiting room with the code in large letters and COPY CODE AGAIN, the network status and the row's help on separate lines. CONTROLS as in the PS2 port (PLAYER, DEVICE, CHANGE KEYS, QUICK REMAP, TEST CONTROLLER, DEAD ZONE, MENU BUTTON, OPPOSITE DIRECTIONS, SWAP CONTROLLERS); CHANGE KEYS is only the list of buttons; TRIGGER RAMP left the menu (no effect in KOF XI). The PS2 port got OPPOSITE DIRECTIONS the same day (transversal). Menu code only: outside `KOFXI_SIM_ID` (still 33e1d20a).

Display fixes (2026-12-20, 0.9.27.1). Out of a fight the CPU's team goes back to --- in the side panel; WINDOW SHAPE 4:3 shows no side panels in full screen either (FPS and LATENCY on the picture); the LAG readout is now LATENCY, coloured by value (green up to 10 ms, yellow up to 17, orange above), and System > Input Lag is Latency Mode. Display code only: outside `KOFXI_SIM_ID` (still 33e1d20a).

Performance on slow PCs and Report a Problem (2026-12-21, 0.9.28, issue #7: Celeron N4020 with UHD 600). Direct main-RAM paths for 8/16-bit writes and tagged reads (test_sq_mmu compares both paths); side-panel blending with SSE2 (4x, same pixels); Windows build with clang PGO from a real play profile; the overlay is not drawn behind the opaque game frame and the text layer is scissored to its non-empty box (screenshots identical apart from the FPS digits); dsp_pack uses countl_zero (6x, identical for all 2^25 inputs); VRAM change checks and decoding of changed textures split across two cores (test_texture_parallel: same digest with 1 and 2 threads). Moving the effects DSP to another core was dropped: the ARM7 reads the DSP ring in sound RAM. `KOFXI_SIM_ID` 33006511, declared equivalent to 33e1d20a and 8cb46f3b for replays. System > Report a Problem saves logs/report.txt, copies it and opens the issue page and the logs folder; the report and startup.log list CPU and RAM.

## 4. State of the project (2026-11-13, quoted; Sessions row corrected 2026-11-15)

This is a snapshot for orientation, not live state; package files hold the current state.

| Area | Where it stands | Source |
|---|---|---|
| Runtime | Boots and plays the original ROM. macOS arm64: 59.94 fps in combat, 2.5x unthrottled, 4.1x headless. Linux x86-64 headless: 18,030-frame soak at 1.03x. Windows: last figure 0.70 to 0.75x windowed, from an older block. | [macOS](../research/runtime/f7-macos-performance-2026-11-05.md), [Linux soak](../research/runtime/f7-linux-headless-soak-2026-11-08.md), [Windows](../research/runtime/r05-windows-not-measurable-2026-11-06.md) |
| Fallback | A build without the development interpreter ran one Versus scenario on 2026-10-11. Not repeated on the current corpus. | [F7–F9 scope](../research/f7-f9-scope-2026-10-11.md) |
| Fidelity | Every comparison so far uses the same runtime as oracle. The recomp side of EQ-01 and a domain comparator exist; Flycast Dojo was probed with injected inputs. No aligned run yet. | [EQ-01](../research/runtime/eq01-recomp-side-2026-10-19.md), [Dojo](../research/runtime/flycast-dojo-reference-2026-10-22.md) |
| Sessions | A settings-complete v2 Arcade capture from macOS (19,010 frames, ends at the opening of the first fight) replays on Linux with equal events and hashes and passes its bounded gate. The earlier Linux `scene=0` result was a runner bug (ROM path not exported), not a guest divergence. No full-fight v2 capture exists; the legacy 24,000-frame session lacks provenance. Windows not replayed. | [corrected replay](../research/runtime/p1-rom-path-fix-cross-platform-replay-2026-11-15.md), [capture availability](../research/runtime/p1-full-fight-capture-availability-2026-11-15.md) |
| Whole game | Arcade reaches fight, WINNER, NEXT STAGE and the next fight, with health written by the host. | [Arcade match](../research/runtime/arcade-full-match-2026-11-06.md) |
| Code | See the generated summary (3,801 addresses; 349 with C; 22 accepted by scenario). A029 and most of its chain have C; five semantic bridges still delegate. EC94 handlers have C but were never reached naturally; `0C62D6` runs naturally. | [bridges audit](../research/runtime/r01-bridges-audit-2026-11-10.md), [EC94 attribution](../research/runtime/r01-ec94-attribution-2026-11-12.md) |
| Game knowledge | Input selector, per-character command tables (UNI section 1) and the global `cmndlist.cib` are decoded; the action to animation to sprite chain is documented. | [command tables](../research/runtime/r01-command-tables-207-210-2026-11-12.md), [chain](../research/runtime/uni-animation-reference-chain-2026-11-12.md) |
| Inventory | Manifest split into generated facts and a hand overlay; generator blocked; call-site and reachability tables stale, now declared in `derived_tables_staleness.json`. 1,899 dispatch-unit bodies without a manifest row and 1,204 size mismatches are classified: 1,380 unit-only bodies end in `rts`, 386 are interior fragments, 112 unit-only starts sit inside a manifest body, and 62 unit ranges over-merge past a proven manifest return. | [blocker](../reports/manifest-regeneration-blocker-2026-11-10.md), [unit vs manifest](../reports/inventario-unit-vs-manifest-2026-11-10.md), [classes](../research/runtime/inventario-clases-unit-vs-manifest-2026-11-13.md), [split](../research/runtime/inventario-overlay-2026-11-13.md) |

No phase of the previous plan (R01 to R05) was closed. See the [cut report](../reports/corte-desarrollo-plan-2026-11-10.md).

## 5. Acceptance contract

To accept a lot, declare its domain and keep:

1. **Identity:** commit or local diff, submodule, compiler and options, hashes of executable, ROM and resources, RTC and seed, initial flashes, inputs and sampling points.
2. **Comparison:** returns, registers and FPU, memory and the order and width of accesses, external effects, cycles, polls and IRQ, as the function's contract requires. Say which comparators see all of RAM and which only a window.
3. **Integration:** prove the candidate C ran. A zero counter, an incomplete fixture, an omission or a timeout is never a PASS. Test modules alone and composed.
4. **Independence:** say whether the oracle shares interpreter or runtime with the candidate. Shared references are regressions.
5. **Product:** approve the functional route with positive and negative controls. Do not extrapolate from a few actions, characters or frames to the whole game.
6. **Performance:** host time against the same guest interval, warm-up, variation, percentiles and deadline misses; window, audio and hardware declared.

Added on 2026-11-13:

7. **Three kinds of result, always named.** *Directed* (synthetic cases), *regression* (same-runtime session replay), *independent* (against the reference of P2). Only an independent result supports a fidelity claim. A function is accepted when it meets its tier; a milestone is accepted only with independent results.
8. **Tiers** ([C1](packages/C1-acceptance-tiers.md)). Cycle totals are always checked while original and recovered code run mixed.

   | Tier | Applies to | Checks |
   |---|---|---|
   | T1 | No IRQ poll point, no guest call | Return, state, ordered accesses, cycle total, on synthetic cases with negative controls |
   | T2 | Calls other guest code | T1 on at least one natural fixture; session replay equal with entry counter above zero |
   | T3 | Poll points, blocking calls or non-local return | T2; IRQ delivery at each poll point; `FPSCR` variants; resume |

9. **A lot has a boundary before it has code.** The boundary lists the bodies inside and the **declared bridges**: original callees the accepted code still uses. Transitive closure is the end state of Track C, not a condition of a lot.
10. **Evidence availability.** Each report says "artifacts kept" or "recipe only". Sessions, expected results, guard files and masks are versioned; RAM dumps are not. A recipe that no longer reproduces is marked stale with the date.

If a divergence appears, keep the first case and resolve it or leave the lot open. Do not trim fields, remove audio, skip instructions or devices, or change gameplay to produce equality or a better speed figure.

## 6. Operating rules

- **Start of a work session:** read this file, then the current weekly list (linked at the top), then the file of the active package. Work only on items of the weekly list.
- **End of a work session:** edit the package file in place; add one line to the changelog with a link to the dated report; change this file only if a package changed state or the order changed.
- **No dated paragraphs here.** Dated results go to `docs/research/` or `docs/reports/`. Each number is stated once, in its report or in the generated summary.
- **Specialised plans** (CPU and fullspeed, UNI, validation, platforms, PS2, menus) keep their contracts and recipes. They do not hold a rival order.
- **Inventory:** update it when a function changes state. Do not infer integration from written C.
- **Shared resources:** changes to `uni.c` are coordinated; Ghidra writes and Flycast-GDB are exclusive. The package file names who holds the package.
- **Hosts in parallel (16-nov):** each host writes only its own status file in [`status/`](status/README.md) (`windows.md`, `mac.md`, `linux.md`). The weekly list and the changelog change only through the coordinator. Pull before starting, push when each item closes; a host does not push untested C++ that the other host depends on. Large artifacts (sessions, builds, ROM data) never go through git.
- **Local gate:** until a `make accept` target exists (part of P1), the gate is the Python tests, `ctest -R kofxi` and the session replays named in the package.
- This plan does not authorise agents, scope changes or automatic commits.
- There is no basis to promise a completion date. Measure effort per lot and revise when chains close. Do not estimate by number of leaves.

## 7. Risks

| Risk | Effect | Mitigation |
|---|---|---|
| Hash streams differ across systems for host reasons | P1 exit weaker than planned | Logical-state hash across systems, full hash within a system |
| Reference alignment takes long (RTC, boot timing, pad sampling) | P2 stalls | Compare logical state at anchors first; full RAM only on a short window |
| The reference disagrees and the emulator is the one that is wrong | False alarms | Never conclude from one source; use code reading and real hardware for visible behaviour |
| Lots grow by following callees | Track C stalls as R01 did | Boundary file before code; declared bridges |
| Cycle-exact C is hard to maintain | H2 code stays tied to SH-4 timing | Decision D4 before the first whole subsystem lands |
| Evidence disappears with disk cleanups | Results cannot be checked | Small artifacts versioned; reports marked stale |
| One person, many fronts | Main packages starve | Limits in section 2 |
| Windows cannot be measured by the main developer | P5 blocked | Recipe and budget written first; measured by whoever has the machine |

## 8. Open decisions

The plan above applies the suggested answer to each until tortiita decides otherwise.

| # | Question | Applied default |
|---|---|---|
| D1 | Is H1 the first deliverable? | Yes |
| D2 | Does a lot include transitive closure? | No; it ends at a written boundary |
| D3 | Are UNI extras slots 8 to F excluded? | Yes, as unreachable from shipped data, reversible |
| D4 | What happens to cycle accounting when a whole subsystem is C? | Open; decide before L1 becomes default |
| D5 | Reference route: Dojo Lua (Windows only) or patched Flycast? | Patched Flycast, Dojo as cross-check |
| D6 | Is byte-matching still a later goal? | Out of scope for H2 |
| D7 | Who records sessions S5 to S8 and signs the human checklist? | Unassigned |
| D8 | Does "guest call" in T1 include calls to recovered C bodies? | Plan as written: yes, so T1 bodies that call other bodies are T2 (applied 15-nov on the user's delegation; [C1 re-study](../research/runtime/c1-tier-uni-leaves-2026-11-15.md)) |
| D9 | Which host builds and records P1? | Decided 16-nov (user): Windows PC leads P1 build and recording (weekly list items 1, 3, 4, 6); the Mac is a backup for P1 and works in parallel on other items. Scripts in `scripts/windows/`. Items 3, 4 and 6 of the list are reassigned accordingly |

## 9. Old IDs

| Old | New |
|---|---|
| R01 | C2 |
| R02, R03 | C3 |
| R04, EQ-01 | P2 |
| R05 | P5 |
| F0 | C0 |
| F1 | P1 and section 5 |
| F2, F3 | closed pilots, kept as regressions inside L1 and L2 |
| F4 | L1 to L5 |
| F5 | P4 and L6 |
| F6 | P3 (H1 half); end state of Track C (H2 half) |
| F7 | P4 and P5 |
| F8 | out of scope until H1 |
| F9 | P6 |
| UX batch A to D, extra menus, rematch | side front; direct entry and identical rematch wait for L6 |

## 10. Related plans

[CPU and fullspeed Windows](plan-cpu-fidelidad-fullspeed-windows.md) · [UNI open sections](plan-uni-secciones-abiertas.md) · [UNI semantic chain](plan-uni-decomp-semantic.md) · [validation against the original](plan-validacion-original-y-recuperacion.md) and its [decisions](decisiones-validacion-original.md) · [platform decisions](plan_port_multiplataforma.md) · [dream-recomp integration](plan_dream_recomp.md) and [current recipes](../../recomp/README.md) · [modes, preload and pacing](plan-modos-precarga-rendimiento.md) · [extra host menus](plan-menus-extra-host.md) · [pre-decompression for GDI and PC](plan-predecompresion-recursos-gdi-pc.md) · [PS2 as second source](plan-port-ps2-uni.md) · [conventions](../../decomp/CONVENTIONS.md)
