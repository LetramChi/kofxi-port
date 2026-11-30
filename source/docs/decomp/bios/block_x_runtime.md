# Block X: runtime evidence probe

`scripts/probe_bios_block_x.py` tests whether a KOF XI cold boot executes any
of the 24 known code entry points in Block X (`0x00009E34–0x0000A640`).
`0x00009E1C`, used by the first version of this probe, is a literal pool rather
than code and is no longer treated as an entry.

Run it from the repository root:

```sh
python3 scripts/probe_bios_block_x.py \
  --duration 60 --entry-timeout 120 \
  --log /tmp/kofxi-block-x-all-entries.jsonl
```

The script owns one `/home/tortita/flycast-debugger/flycast-gdb` child and one
persistent GDB connection. It launches
`/home/tortita/Documents/Flycast CDI/kofxi.zip` with:

```text
Debug.GDBEnabled=yes
Debug.GDBWaitForConnection=yes
Dreamcast.AutoLoadState=no
```

It refuses to attach if TCP port 3263 is already occupied. No savestate or
input is used, and cleanup terminates only the child that the probe created.

## Logical execution breakpoints

The stock/local `Z0` software-breakpoint path cannot be used for this test.
Flycast implements it with a 16-bit guest-memory write, while Atomiswave BIOS
flash rejects that width; the GDB server can still reply `OK` even though no
trap was written. Multiple P0/P1/P2 `Z0` aliases also share physical memory and
would stack stale saved opcodes.

The local Flycast checkout therefore implements `Z1/z1` as logical execution
breakpoints in:

- `~/Coding/flycast/core/debug/debug_agent.h`
- `~/Coding/flycast/core/debug/gdb_server.{h,cpp}`
- `~/Coding/flycast/core/hw/sh4/interpr/sh4_interpreter.cpp`

The interpreter checks them before normal opcode fetch. Matching uses
`pc & 0x1fffffff`, so one logical address covers its SH-4 P0, P1 and P2 aliases
without modifying BIOS or RAM. Connecting GDB disables the dynarec, ensuring
the instrumented interpreter executes the check. `scripts/gdb_client.py`
exposes this path as `insert_exec_breakpoint`/`remove_exec_breakpoint`.

Before the first continue, the probe installs 25 logical breakpoints:

| Address | Purpose |
|---|---|
| 24 entries in `0x00009E34–0x0000A640` | every known Block X code entry, including the syscall dispatcher `0xA4D8`; all aliases |
| `0x0000005C` | positive control: mandatory `boot_bootrom_readsweep` path |

A valid negative run must first stop at the `0x5C` control with `S05`. The
probe records `control_breakpoint_hit`, removes only that control and resumes.
This proves in the same process that logical breakpoints can stop execution in
the read-only Atomiswave BIOS. If game execution is later observed without the
control hit, the probe exits `12` instead of reporting a negative result.

Every 30 seconds before game start, the script interrupts the child and records
the stopped PC plus all registers. A PC in the loaded game-code interval
`0x0C010000..0x0C13FFFF` after GD-DMA establishes that KOF XI is executing.
All 24 Block X targets remain armed throughout the boot and the selected
post-start window. A target stop before or after game start is positive evidence
and exits `10`.

## Result interpretation

The ordered events required for a valid exit `0` are:

1. `breakpoints_armed_before_continue`
2. `control_breakpoint_hit` at physical PC `0x5C`
3. `game_started`, supported by a stopped game-code PC
4. `post_entry_observation_started`
5. periodic `post_entry_elapsed` records
6. `post_entry_window_complete` with `block_x_hit=false`
7. removal of all targets, child termination and `probe_result` status `0`

| Exit | Meaning |
|---:|---|
| `0` | Control and game execution were observed; no known Block X entry hit during `--duration`. |
| `10` | `block_x_hit` identifies the entry and records PC/registers. |
| `11` | Game execution was not observed before `--entry-timeout`; inconclusive. |
| `12` | Startup, ownership, GDB, control-breakpoint or other probe failure. |

## KOF XI cold-boot result (2026-09-19)

The corrected final run above exited `0`. Its log is
`/tmp/kofxi-block-x-all-entries.jsonl` (71 JSONL records, SHA-256
`4c9983a3e7c6d2aae333a2c86a89a5c0a03dd29e83c4e53d3c5edae80a3f6e16`).

- Initial stopped PC: `0xA0000000`.
- All 24 target breakpoints and the control were armed before the first continue.
- Positive control: `S05`, `PC=0x0000005C`, at 6.982 seconds.
- KOF XI execution observed at `PC=0x8C022F2C` at 36.901 seconds.
- Post-start observation: 60 seconds, six no-hit heartbeats.
- No Block X entry fired; all 24 were removed successfully.
- The GDB client closed and the owned child terminated normally.

This establishes that none of the known Block X entries participates in
the normal KOF XI cold-boot path or the observed first 60 seconds after game
execution begins. It is sufficient to exclude Block X from the functional
normal-boot port. It does not establish that a service/diagnostic path or a
different cartridge can never call the block.
