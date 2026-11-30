# C0 task 4: Ghidra rebuild prerequisites (13-nov-2026)

C0 tasks 1, 2, 3, 5 and 6 are complete, but task 4 cannot run in this
workstation environment. Direct availability checks returned no `analyzeHeadless`,
`ghidraRun` or `java`. The repository search to depth 4 found no Ghidra project
files (`.gpr`, `.rep`, `.gzf`), and `decomp/_ghidra_export/kofxi` contains zero
`.asm` exports. Task 4 requires reopening the reconciled project, creating EC94
and neighboring functions, and regenerating the exports/call-site/reachability
artifacts; none can be reconstructed from the current Python-only evidence.

**Blocker:** Ghidra/Java installation and the reconciled Ghidra project are absent.
Do not treat existing TSV/JSON inventories as a substitute for that project
rebuild. Resume task 4 when both prerequisites are restored, then run the
existing inventory/overlay regression suite.
