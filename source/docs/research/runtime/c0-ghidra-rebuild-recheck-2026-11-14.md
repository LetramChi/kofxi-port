# C0 task 4: Ghidra prerequisite recheck (14-nov-2026)

## Result

The local environment still cannot perform the reconciled-project rebuild:

- `java`, `ghidraRun`, and `analyzeHeadless` are not on `PATH`; `JAVA_HOME` and `GHIDRA_HOME` are unset.
- A repository search to depth 4 found no `.gpr`, `.rep`, or `.gzf` project files.
- `decomp/_ghidra_export/kofxi` is absent, so there is no current `.asm` export there to rebuild from.

Task 4 requires importing the reconciled Ghidra project, creating the EC94 and neighboring functions, and regenerating exports/call-site/reachability inventories. Existing JSON/TSV data cannot replace those analysis inputs; do not synthesize the missing results.

## Next action

Restore Java, Ghidra, and the reconciled project/export on a machine that can run the task. Then execute C0 task 4 from `packages/C0-inventory.md` and run its inventory/overlay regression test. No analysis build was launched in this recheck.

## Evidence

- Current availability check: `command -v java`, `ghidraRun`, `analyzeHeadless`; `JAVA_HOME`/`GHIDRA_HOME` were empty; `java -version` returned `java: command not found`.
- Current filesystem check: `find . -maxdepth 4` for `*.gpr`, `*.rep`, `*.gzf` returned none; `decomp/_ghidra_export/kofxi` is absent.
- Prior blocker report: [`c0-ghidra-rebuild-blocker-2026-11-13.md`](c0-ghidra-rebuild-blocker-2026-11-13.md).
