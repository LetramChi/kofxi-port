# Feedback on the "plan maestro" (docs/plans/plan-maestro-decomp-port.md)

Reviewed: the plan as of its last change (2026-11-10), plus `corte-desarrollo-plan-2026-11-10.md`, `auditoria-distancia-plan-2026-11-10.md` and the generated manifest summary. I read the documents only; I did not re-run any verifier or build.

## Short verdict

The engineering method is sound and unusually honest. The weak points are (1) the priority order does not follow from the plan's own milestone definitions, (2) the acceptance cost per function does not scale to the H2 goal, and (3) the document has turned into a changelog, which breaks its own rule in §6.

## What is well designed

- **H1 vs H2.** Separating "working static port" from "recovered, maintainable code" is the right top-level split, and the plan refuses to count one as the other.
- **Evidence discipline.** Directed PASS, same-runtime replay and "C compiles" are never treated as acceptance. "Counter zero, timeout or skipped fixture is never a PASS" and the negative controls are the rules most projects of this kind are missing.
- **Independence rule (§5.4).** Stating whether the oracle shares the runtime with the candidate is the key insight of the whole plan.
- **Measurable closure criteria for R01**, and a clear document hierarchy (plan = priorities, reports = evidence).

## Logic problems

1. **The priority order contradicts the milestones.** H1 "may keep automatic translation". R01–R03 are C recovery of A029, the forwarder and UNI extras, i.e. H2 work. Yet they sit ahead of R04 (independent reference) and R05 (Windows speed), which are the real H1 gates. The cut report says "the bottleneck is R01", which is only true for H2. Meanwhile the F4 exit gate requires "integrated C logic", so the main path (R01–R05 → F4/F5 → F6 → F7) makes H1 depend on H2 work after all. The plan should say explicitly which phases gate H1 and which gate H2. If H1 comes first, its critical path is R04 → full session (F5/F7) → R05 → F6 (H1 half), and R01–R03 become a parallel H2 track.

2. **Independent reference comes too late.** Every R01 lot is verified down to cycles, IRQ polls and ordered accesses, but against the recompiled original running in the same runtime. If that runtime's CPU or cycle model is wrong somewhere, all of those PASSes inherit the error. A minimal R04 (one aligned Flycast comparison on the existing Duck/Gato corpus) would raise the value of everything already verified, so it deserves to come before more R01 depth, not after R03.

3. **The R01 lot has no boundary.** It went from 8 dependencies to 5 bridges, then 12 EC94 handlers, then 38 direct destinations plus type5, plus `092C28`/`086F54`. Criterion 2 asks for the callees "needed by the path", which is transitive closure, and that is F6's job. Suggest a rule: a lot ends at a declared ABI boundary, remaining original callees are counted as bridges by design, and closing them belongs to F6.

4. **The acceptance replay is not hermetic.** The manual Arcade recording only reproduces on one macOS build; on Linux it stays in `scene=0`, attributed to unversioned `save/` and `settings.txt`. So R01 criteria 3 and 4 are "Mac only" for an incidental reason. Making recordings start from a versioned initial state (flash, settings, RTC inside the session) would turn an external blocker into a headless one, and it is a prerequisite for R04 anyway.

5. **Cost does not scale.** Summary today: 3801 addresses, 349 with C, 298 compared, 47 integrated, 22 accepted, after about five weeks. At the full contract (cycles, IRQ, 16 MiB RAM, ordered accesses) per function, H2 is years away. §6 declines to give a date, which is fair, but the plan needs tiers: full contract for timing-sensitive coordinators, a lighter one (state and return only) for leaves and pure getters. Related open question: cycle-exact C is needed while original and C code are mixed, but is there an exit plan for removing cycle accounting once a whole subsystem is C? Otherwise H2 code stays tied to SH-4 timing forever.

6. **F0 is weaker than its "base established" label.** The dispatch unit has 5,700 bodies vs 3,801 in the manifest (1,899 unit-only, 1,204 size mismatches), the generator is blocked, call-site and reachability tables are stale at 3,791, and the manifest is edited by hand because regenerating would drop acceptance states. Root cause is design: generated facts and hand-maintained status live in one file. Split them (generated inventory + small hand-kept overlay for `c_written/compared/integrated/accepted`, merged when rendering) and the generator can be re-run safely.

7. **Evidence is no longer available.** `artifacts/` was emptied (12 GB) and the original `26b3ca…` binary is gone, while §5.1 requires hashes of executable, inputs and sample points. Results are now reproducible by recipe only. Keeping the small fixtures (inputs, guards JSON, hashes) versioned and marking each report as "artifact kept / recipe only" would make that explicit.

8. **R05 looks stale rather than blocked.** The Windows figure (0.70–0.75×) predates the texture-decode fix and cannot be re-measured on the current machine, while macOS runs 2.5× unthrottled. Re-measure once on any Windows box before treating fullspeed as a phase of its own.

## Document design

- 1,227 lines; §1 starts at line 300. The first 300 lines and about 300 lines inside §3 (UX batch B, Fightcade, SFA3, MUGEN, audio) are dated logs. §6 itself says not to stack "later update" notes and to move history into reports. A reader, human or agent, cannot find the current state quickly.
- The current state is repeated in at least six places (preamble, §2 quick read, §2 table, §3 intro, §3 R table, R01 section, §7) and they have drifted:
  - compared count: 298 (§2), 296 (§7), "342/291" (§3 conditions);
  - EC94 rows in the manifest: "10 rows" (§2) vs "12 rows" (blockers table);
  - "Next: EC94 group" in the R01 row and "cheapest integration is EC94" although EC94 is done 12/12;
  - a duplicated clause in §1 ("fixture natural de los callees ... el fixture natural de esos callees") and a dangling sentence at line 285.
- Two numbering schemes (R01–R05 and F0–F9) without a mapping table. One line per R saying which F gate it serves would help.
- Side fronts (launcher, extra menus, Fightcade, web atlas, SFA3 ideas) each say "does not change R01–R05", but together they are a large share of the recent work. The plan has no explicit limit on parallel fronts, so the stated main lot and the actual effort can diverge without the plan noticing.

## Suggested restructuring

Keep the master at about 150–200 lines: scope and H1/H2 (with the phase-to-milestone mapping), one state table, the R table with one row each, the live blockers, the acceptance contract and the procedure. Move every dated paragraph to `docs/reports/` or a `CHANGELOG`, and keep the R01 detail in its own file. State each number once and link to the generated summary instead of copying it.
