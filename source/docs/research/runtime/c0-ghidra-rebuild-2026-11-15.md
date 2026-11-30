# C0 task 4: Ghidra rebuild of the KOF XI project (15-nov-2026)

**Result:** the prerequisites are unblocked. The rebuilt project does **not** yet reproduce the reference project, so C0 task 4 stays open. The repo's inventory files were not overwritten.

## 1. Prerequisites (unblocked)

- Ghidra 12.1.4 and JDK 21 are installed at `/media/sda1/tools` (see the tools README). They were not on `PATH` in this session, so they were used by absolute path through `/media/sda1/tools/kofxi-ghidra/env.sh`. The repo itself was not changed to point at them.
- PyGhidra comes bundled with Ghidra (`Ghidra/Features/PyGhidra/pypkg`). It is installed in a venv outside the repo, `/media/sda1/tools/kofxi-pyghidra-venv`. JPype was installed as a prebuilt wheel, because the source build failed on this Python.
- The root filesystem is full (`/` at 100 %), so the Ghidra user home and the project live under `/media/sda1/tools`. `/media/sda1` had about 5.6 GB free at the time.
- The binary is `decrypted/ax3201p01.fmem1.dec` (8 MiB), as in `scripts/ghidra/ghidra_common.py`.

## 2. Steps run

| Step | Command (run from the repo root, with `env.sh` sourced) | Result |
|---|---|---|
| Import with annotations and auto-analysis | `import_annotations.py kofxi --project /media/sda1/tools/kofxi-ghidra/kofxi_atomis --create --analyze` | Applied 3735 functions, 33 labels, 4 types, 32 data, 119 comments |
| Create the missing EC94 and neighbour functions | `scripts/ghidra/create_missing_functions.py kofxi --project ...` (new script, same logic as the import) | Created 11: the 8 EC94 bodies `0x8C0C4ACE 0x8C0C5238 0x8C0C53E0 0x8C0C5588 0x8C0C56F4 0x8C0C59E0 0x8C0C4C32 0x8C0C5C38` and the neighbours `0x8C0C5DA4 0x8C0C6056 0x8C0C613C`. Already present: `0x8C0C5854 0x8C0C5B42` |
| Call-site export, read-only | `analyzeHeadless ... -postScript ExportCallSiteInventory.java <out> -noanalysis -readOnly` | 3746 functions, 10185 call sites |
| Reachability, read-only, root `0x8C010000` | `analyzeHeadless ... -postScript AnalyzeReachability.java 8C010000 <out> -noanalysis -readOnly` | 3746 functions; direct 1 function (132 bytes); live 3184 (500431 bytes); not reached 562 (in the 595759 measured body bytes) |

The outputs are in `/media/sda1/tools/kofxi-ghidra/out/` and are not committed (about 1.1 MB together):

- `call_site_inventory.tsv`, sha256 `df7834616af87f48…`
- `function_reachability.tsv`, sha256 `957b20845c4b1b64…`

For comparison, the repo's `docs/decomp/kofxi/call_site_inventory.tsv` has sha256 `d90679e53c63a750…`.

## 3. Why the rebuild is not equivalent

Compared with the repo's call-site inventory (produced from the reference project):

- **The reference has 3791 functions; the rebuild has 3746.** 56 reference functions are missing from the rebuild, and 11 are new (the EC94 and neighbour set). The 56 missing addresses are:

  `0x8c0556f0 0x8c075a2c 0x8c08394c 0x8c083966 0x8c0839e8 0x8c083a70 0x8c083afc 0x8c083b9c 0x8c083c20 0x8c083cf2 0x8c083d80 0x8c083e0e 0x8c083ea4 0x8c083f64 0x8c084c14 0x8c084c2e 0x8c084d02 0x8c086fe0 0x8c0c0acc 0x8c0c1578 0x8c0c17c8 0x8c0c1980 0x8c0c1a60 0x8c0c1c04 0x8c0c1db0 0x8c0c2354 0x8c0c24cc 0x8c0c25b4 0x8c0c2954 0x8c0c299c 0x8c0c2b24 0x8c0c2e58 0x8c0c3710 0x8c0c3960 0x8c0c3b34 0x8c0c3f04 0x8c0c40d0 0x8c0c428a 0x8c0c42cc 0x8c0c43c0 0x8c0c4576 0x8c0c46c0 0x8c0c4884 0x8c0c496e 0x8c0cd9c4 0x8c0d6756 0x8c0d6780 0x8c0d69a2 0x8c0d69fc 0x8c0d6a42 0x8c0d6c8e 0x8c0d6ca4 0x8c0d712e 0x8c0d7158 0x8c0d7182 0x8c0d71c8`

  Most of them have overlay rows in `function_status.json`, appear in the runtime-entry TSVs, and are listed in `c_only_function_reconciliation.tsv` and `runtime_entry_*`. The import applies only `ghidra_symbols.json`, which does not include them. Some callers lose their call sites (for example `0x8c0c1db0`, 32 call rows in the reference, 0 in the rebuild).
- **EC94 delta does not match the expectation.** The manifest blocker expects +53 call sites from the 10 EC94 bodies (48 computed `jsr` and 5 `bsr` to `0C62D6`). The rebuild gives +35 (5 → 40): 34 computed and 6 direct. The 13-row gap has not been explained.
- The neighbours give 0 (`0x8c0c5da4`), 5 (`0x8c0c6056`) and 4 (`0x8c0c613c`) call rows.

## 4. What was not done, and why

- **The repo's TSVs were not replaced.** Replacing them would drop 141 call rows and 56 functions that the overlay and the manifest still reference. That would break C0 task 6 ("all tables on the same address set").
- **The manifest was not regenerated** from these outputs, for the same reason. The overlay (`function_status.json`) was not touched, so it is still byte-identical.
- **The 56 functions were not created.** They are reconciliation results, not annotations. The repo's reconciliation chain (`write_missing_ghidra_boundaries.py`, `ReconcileAnnotatedFunctionStarts.java`, `DecodeAnnotatedAsmStarts.java`, the `merge_*` scripts, `SplitOvermergedFunctions.java`) classifies starts against the reference census, and its Java steps are documented to run only in a disposable copy. Creating them by hand would add starts without the classification.
- `scripts/kofxi/write_missing_ghidra_boundaries.py` and the merge scripts read `/tmp` probes that do not exist on this host (`/tmp/kofxi-asm-boundary-probe.tsv`, `/tmp/kofxi-unresolved-starts-probe.tsv`).

## 5. What is needed to finish task 4

1. Locate the reference Ghidra project that produced the 3791-function census (the `~/kofxi_atomis` project named in `ghidra_common.py`, or any copy of it). Then run `ExportCallSiteInventory.java` and `AnalyzeReachability.java` on that project and compare with the repo TSVs. This checks the scripts, not the rebuild.
2. Or replay the reconciliation chain on the rebuilt project, in a disposable copy, and check that it recovers the 56 starts with their classifications.
3. Explain the +35 vs +53 EC94 difference before any TSV is replaced.

Until one of these is done, C0 stays *blocked*, but the blocker is now the reference project, not the tools.

## 6. Files changed

- `scripts/ghidra/create_missing_functions.py` (new, reusable step for the 11 starts).
- This report.
- The C0 package, the plan maestro row and the changelog.
