# C1: UNI FPU operand-float handler `0x8c084c86`

**Classification:** T3; `meets_tier: false`. Preserve the existing `compared: true` fact.

## Body properties

`uni_extra_aux_operand_float_regs` (`decomp/kofxi/src/uni.c:6641-6722`) invokes the configured poll hook at entry, then calls guest helper `0x8c095110` through `calls->invoke`. It reads a signed 16-bit stream operand, converts it through the helper, branches on the byte mode and `FPSCR.SZ`, writes the selected float and zero fields, restores the stack and returns. The poll plus guest call place it in T3.

## Retained evidence and limits

The address-specific E-slot record identifies this handler and its mode-dependent stores (`r03-extras-consumers-2026-11-10.json`). `verify_uni_extra_e.cpp` compares the C body against the emitted reference, helper oracle, complete Ctx, ordered accesses, RAM/MMIO and helper-call observations; it exhausts the 16-bit conversion operand and enumerates FPSCR/mode/device/placement variants. `verify_uni_extra_entry_irq.cpp` includes `--operandfloat`, compares reference and adapted Ctx, RAM, poll sequence, guest calls and interrupt outcome over 16 FPSCR bit combinations and IRQ/mode configurations. The forced-entry inventory records both verifiers as present.

These are forced-entry differential tests, not a natural-fixture runtime replay with the extra registered in `uni_manual.cpp`; the inventory explicitly records the missing registration/logged wrapper. Therefore the T2 prerequisite for T3 is not established, and IRQ coverage alone does not make this function meet T3. No verifier was rerun for this classification. Runtime acceptance and independent CPU equivalence remain unproven.

Sources: [`r03-extras-consumers-2026-11-10.md`](r03-extras-consumers-2026-11-10.md), [`r03-forced-9bf-2026-11-10.md`](r03-forced-9bf-2026-11-10.md), and `recomp/tools/verify_uni_extra_e.cpp`, `recomp/tools/verify_uni_extra_entry_irq.cpp`.