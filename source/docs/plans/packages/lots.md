# L1 to L6. Recovery lots by modding value

**State:** not started. **Holder:** unassigned.

Part of the [plan maestro](../plan-maestro-decomp-port.md). Edit this file in place; dated results go to reports and get one line in the [changelog](../CHANGELOG.md).


After C3, lots are chosen by what people will want to change and by how often the code runs. Each lot starts with a one-page boundary file (bodies inside, declared bridges, sessions that exercise it) and ends like C2.

| Lot | Content | Why it matters | Starting point in the repository |
|---|---|---|---|
| **L1** | Sec4 script interpreter: the dispatch loop and all 36 opcodes used by the 40 characters, C by default | It is the engine every move runs through | 21 leaves have C; pilot interpreter exists |
| **L2** | Sec10 box and contact resolution, extras 0 to 7 | Hit, guard and throw detection | handlers 1 to 7, C and D executed in replay |
| **L3** | Damage, stun, guard damage, gauge, combo scaling, counter hit | The numbers modders and the wiki care about most | damage formula documented; attack record index linked to Sec3 |
| **L4** | Input: buffer, command recognition, priorities, windows | Feel of the game | selector `0x8C075A2C → 0x8C0A4410`, per-character command tables (UNI section 1) and `cmndlist.cib` decoded on 2026-11-12; the input buffer itself is still not located |
| **L5** | Team rules: leader, order, tag, saving shift, judgement score | XI-specific systems | judgement score address and rule measured |
| **L6** | Scene flow and resource ownership: selection, order, loading, arenas, scene exit | Unlocks direct entry, instant rematch and training features that are currently blocked | scene entry `0x8C081CE0`, loader, cleanup `0D6666` and arena behaviour measured on 2026-11-06 |

The mechanic matrix of the current F4 (character by mechanic by condition) becomes the session list of L2 to L5: each lot adds the scenarios that exercise it.

## Boundary file template

One file per lot, `L<n>-<name>.md`, written before any code:

1. **Inside:** the bodies the lot recovers, by address and name.
2. **Declared bridges:** original callees the lot keeps calling, with the count.
3. **Sessions:** which corpus sessions (S1 to S8, see [P4](P4-whole-game.md)) and which scenarios exercise each body; bodies with no natural execution are listed as such.
4. **Tier** of each body ([C1](C1-acceptance-tiers.md)).
5. **Done when:** as in [C2](C2-a029.md): replay equal with entries above zero on two systems, set promoted to the default boot, delegations removed, overlay updated.

## Starting points already in the repository

- L1, L4: [input selector](../../research/runtime/r01-input-selector-2026-11-12.md), [command tables](../../research/runtime/r01-command-tables-207-210-2026-11-12.md), [command list and effect banks](../../research/runtime/uni-command-list-and-effect-banks-2026-11-12.md), [Sec4 census](../../research/runtime/f4-sec4-opcode-lift-2026-10-22.md).
- L2, L3: [close normals, activation and pushback](../../research/runtime/close-normals-activation-pushback-2026-11-12.md), [universal actions](../../research/runtime/universal-actions-headless-2026-11-12.md), [UNI open sections](../plan-uni-secciones-abiertas.md).
- L5: [judgement score](../../research/runtime/judgement-score-2026-11-09.md).
- L6: [scene cleanup](../../research/runtime/b-scene-cleanup-2026-11-06.md), [RAM arena](../../research/runtime/b-ram-arena-2026-11-06.md), [direct entry](../../research/runtime/direct-entry-b-2026-11-06.md).
