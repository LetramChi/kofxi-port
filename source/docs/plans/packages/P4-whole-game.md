# P4. Whole game (size L)

**State:** not started. **Holder:** unassigned.

Part of the [plan maestro](../plan-maestro-decomp-port.md). Edit this file in place; dated results go to reports and get one line in the [changelog](../CHANGELOG.md).


**Goal.** Every part of the game a player can reach works without host intervention.

**Tasks.**

1. **Session corpus** (all hermetic, all with `expected.json`):

   | ID | Session | Exists? |
   |---|---|---|
   | S1 | Boot and attract loop, no input, 3,600 frames | to record |
   | S2 | Manual Arcade, 24,000 frames | yes (`r01-manual-20261109-02`) |
   | S3 | Versus Duck/Gato corpus, 3,651 frames | inputs not in git; recover them or re-record |
   | S4 | KO, tag and defeat, P1 inert, 11,000 frames | recipe exists (`eq01-ko-relevo`, `--inert 1:1100`); inputs not in git, re-record |
   | S5 | Complete natural Arcade run, first coin to ending and back to title, no health writes | to record |
   | S6 | Two-player Versus set, both sides human, three rounds, rematch | to record |
   | S7 | Continue, game over, time over, draw | to record |
   | S8 | Test menu: change a setting, save, power cycle, setting persists; game's own save | to record |

2. **Checklist per session**: flow reaches every expected scene; no untranslated target; no unmapped access that the reference does not also make; audio dropped-sample count; texture failures zero.
3. **Human checks** that a hash cannot do: audio judged by ear on each system (music loops, voice sync, no crackle), a physical controller for both players, hotplug and focus loss, visual comparison of S5 key screens against Flycast screenshots.
4. **Open visual items** from the current plan carried here: translucent ordering (depth peeling is implemented and off by default; decide against the reference), the null text read in attract (documented as a latent guest bug; keep as is).
5. Re-run P2 level 2 on S5 and S6.

**Done when.** S1 to S8 replay on three systems; S5 and S6 agree with the reference at level 2; the human checklist is signed with date, machine and tester.

**Risks.** S5 needs someone to play a full run without dying, or a scripted run. Fallback: record on easiest difficulty through the test menu, which is itself a natural setting.
