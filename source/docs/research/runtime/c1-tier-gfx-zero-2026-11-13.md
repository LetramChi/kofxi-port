# C1: `gfx_mem_zero` no-return halt path (13-nov-2026)

`0x8c040694` is **T3**. Its zero-length path calls `hal_sh4_halt`, whose HAL
contract is `NORETURN` and models the SH-4 `bra .` self-loop; this is a
blocking/non-returning operation under the C1 tier rule. The other paths perform
alignment-selected guest-memory writes. Direct source: `decomp/kofxi/src/gfx.c`
lines 600–641; HAL contract: `decomp/hal/hal_sh4.h` lines 99–104.

`meets_tier` is **false**. The existing source/compared flags do not prove the
T3 checks (T2 evidence, any poll-point IRQ cases, FPSCR variants, and resume).
The halt path has no poll point to exercise and no existing per-address verifier
report establishes the other checks. This classification does not add a zero-
length runtime test or claim acceptance; no verifier was rerun.
