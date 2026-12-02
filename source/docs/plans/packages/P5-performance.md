# P5. Performance per platform (size M, possibly S)

**State:** blocked on a Windows measurement. **Holder:** unassigned.

Part of the [plan maestro](../plan-maestro-decomp-port.md). Edit this file in place; dated results go to reports and get one line in the [changelog](../CHANGELOG.md).


**Tasks.**

1. **Measure first.** On a Windows machine with the renderer build, run the Quick Shift scenario and S5 with vsync and audio. David's Windows 11 machine already builds the recomp with MSVC and has Flycast-GDB set up (reports of 2026-10-18 and 2026-11-09). Assumption: the old 0.70 to 0.75x figure predates the texture decode fix of 2026-11-05 and may already be resolved.
2. Define the budget per system on declared hardware: p50 and p99 frame time, frames over 16.7 ms and over 20 ms per 10,000, dropped audio samples, peak RSS.
3. Only if a system misses the budget: profile, and open an optimisation lot. Known candidates from the current plan: `write32`, guest routines `0x8C03C6E4` and `0x8C022EE8`, ARM7/DSP, `decode_texture`.
4. Every optimisation is accepted only with the P1 hash streams unchanged.

**Done when.** Each of the three systems meets its budget on S5 and S6 with window and audio on, and the numbers are in one table with hardware and build identity.
