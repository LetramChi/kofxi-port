# Character-select color-index formula and the Start+E "4th group" question (10-nov-2026)

**Scope:** live-GDB investigation (Flycast-GDB, char-select screen, savestate
reload between tests) into how KOF XI AW's 12-color select (`A/B/C/D`,
`E+A/B/C/D`, `Start+A/B/C/D`) is encoded in RAM, prompted by the user asking
whether a 4th group (`Start+E+A/B/C/D`, 4 more colors, 16 total) is feasible
for `kofxi for AW multi`. Answer: **not a pure data change** — see below.

## Color-index field located and confirmed

**2 bytes at `team+0x150 (PlayerExtra/member-struct anchor, stride 0x20 per
team slot) + 0x01`**, i.e. absolute `0x8C27CCA5` for P1 slot 0 (`team_p1 =
0x8C27CB54`, see [runtime-globals.md](../../architecture/runtime/runtime-globals.md)
and this doc's own [unlock-bosses-2026-11-10.md](unlock-bosses-2026-11-10.md)
for the already-documented `team+0x150+slot*0x20+0 = charID` / `+4 = health`
fields — this color field sits right after charID, same stride). Value is
**duplicated identically in both bytes** (purpose of the duplication not
determined — maybe low/high mirror for two different consumers, not dug
into further). P2's equivalent presumably at `team_p1 + 0x1F8 + 0x151`
(not independently tested).

Confirmed by picking Ash at the char-select screen with 6 different inputs
from the same F2 savestate (reload via F4 between each), TAB-pausing, and
reading this address each time:

| Input | Value (both bytes) | Index |
|---|---|---|
| A | `00 00` | 0 |
| B | `01 01` | 1 |
| C | `02 02` | 2 |
| Start+A | `08 08` | 8 |
| E+A | `04 04` | 4 |
| **Start+E+A** | `04 04` | **4 (same as plain E+A)** |

**Formula: `index = button(A=0,B=1,C=2,D=3) + 4 * modifier_group`**,
`modifier_group ∈ {none=0, E=1, Start=2}`. This is a **priority chain**
(`if E held → group 1, else if Start held → group 2, else group 0`), **not
an additive bitmask** — proven by the `Start+E+A` test: a naive additive
model (`E bit=4, Start bit=8`) would give `12` when both are held; it
doesn't, it falls back to the `E`-only result. `E` wins over `Start` in
whatever reads the input state for this.

The color choice is **not visually reflected on the char-select screen
itself** — confirmed by the user; it only shows once a match starts. Don't
expect a swatch at select time, verify via RAM read instead.

## Implication for the Start+E 4th-group idea

**Two independent patches needed, not just data:**

1. **Input/index logic.** The function that computes this index currently
   only supports 3 mutually-exclusive groups via a priority check. Needs a
   genuine 4th branch for `Start+E` held together. **Not located in code
   yet** — only the resulting RAM value and the single write instruction
   that clears it (see below) were found, not the function that computes
   the real button/modifier logic itself.
2. **PAL data.** The PAL file format is exactly **192 sub-palettes = 12
   colors × 16 variants-per-color** (`src/pal_uni_parser.py`'s
   `PALFile.parse`: `num_palettes = len(data) // 32`, 16 colors × 2 bytes
   each). 16 colors would need 256 sub-palettes per character PAL file —
   also need to check whether the loader/renderer hardcodes 192 or derives
   it from file size / a count field (not checked).

## Write-watchpoint attempt (inconclusive on the real commit)

Set a GDB write-watchpoint (`Z2`, `gdb_client.py`'s `insert_write_watch`) on
`0x8C27CCA5`, both as a 2-byte window and widened to 4 bytes
(`0x8C27CCA4`). Every attempt only ever caught **one** write:

```
8C0685A0: mov.b r1,@r3        ; r1 = 0xFF, r3 = 0x8C27CCA5 (= r0+5, r0 = 0x8C27CCA0)
```

— a "clear/invalidate to `0xFF`" step, **not** the real button-encoded
value. The actual commit of the real value (0/1/2/4/8…) never triggered the
watchpoint within 90-180s, despite the address demonstrably holding the
correct value once read back afterward (static polling, not via the watch).

**Working theory, not confirmed:** the real commit goes through **SH4
Store Queues** (on-chip write-combining buffer that flushes to RAM as a
block transfer, bypassing the normal per-instruction store path the
watchpoint hooks) rather than a plain `mov.b/w/l`. This codebase already
has `recomp/patches/0066-sq-flush-observer.patch`, so SQ handling is a
known mechanic here — whoever picks this up next should check that patch
for how to observe SQ-mediated writes instead of (or in addition to) a
normal memory watchpoint.

**Gotcha (cost two "the game is frozen" false alarms this session):**
after a write-watchpoint fires, calling `cont()` directly **re-triggers
instantly on the same trapping instruction** — the PC never advances past
the trapping store, so the CPU just spins re-trapping the same instruction
at full GDB round-trip latency, which looks exactly like a hang/freeze from
the emulator window's perspective. Fix: call `step()` once to execute past
the trapping instruction *before* the next `cont()`/`cont_and_wait()`. This
is documented in `scripts/gdb_client.py`'s own `step()` docstring, framed
there for read-watchpoints, but it applies equally to write watchpoints.

## Not pursued further

Stopped here at the user's request (2026-11-10) — the practical feasibility
question (code patch + data patch both needed, no free additive 4th group)
was already answered; finding the exact commit instruction is a deeper
rabbit hole (Store Queues) left open for later.
