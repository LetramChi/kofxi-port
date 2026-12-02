# C1: actor-initializer and lookup leaves (13-nov-2026)

Three additional bodies are **T1** by their direct source: bounded field writes
or memory-table lookups only; no guest callees, IRQ polls, blocking operations,
or non-local returns.

| Address | Existing exact evidence | `meets_tier` |
|---|---|---|
| `0x8c0e23bc` | Actor configuration report includes it among 16 individual bodies and the no-stubs fixture suite (16,384 body cases, 3,072 configuration cases); the body is direct field initialization in `uni.c:1990-2020` | `false` |
| `0x8c0eb008` | Scene-continuation lookup suite checks all 65,536 low-word inputs plus boundaries and non-match/unordered tables; direct body `uni.c:250-254` | `false` |
| `0x8c0eb054` | Same lookup suite; direct body `uni.c:256-265` sign-extends table/argument values as documented | `false` |

The available verifier evidence checks returns, ordered external accesses and
fixtures/side effects, but explicitly excludes cycle timing (and does not supply
the complete T1 negative-control checklist per address). Therefore none meets
T1 yet. This is a tier assignment, not acceptance, and no verifier was rerun.

Evidence: `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md`
and `docs/research/runtime/f4-actor-configuration-no-stubs-2026-10-10.json`;
`docs/research/runtime/f4-scene-continuation-selector-2026-10-10.md` and
`docs/research/runtime/f4-scene-continuation-selector-2026-10-10.json`.
