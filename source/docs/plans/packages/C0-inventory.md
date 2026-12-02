# C0. Repair the inventory (size M)

**State:** blocked on the reference Ghidra project (15-nov). Ghidra/Java are now available; see the [rebuild report](../../research/runtime/c0-ghidra-rebuild-2026-11-15.md). The rebuilt project is 56 functions short of the reference, so task 4 is not done.
**Holder:** unassigned. Tasks 1, 2, 3, 5 and 6 are done
([class report](../../research/runtime/inventario-clases-unit-vs-manifest-2026-11-13.md),
[split report](../../research/runtime/inventario-overlay-2026-11-13.md),
[runtime-map report](../../research/runtime/quick-wins-c0-p3-c1-2026-11-13.md)).
Task 4 still requires those missing prerequisites; the 14-nov recheck found no
Java/Ghidra commands or project/export assets
([latest recheck](../../research/runtime/c0-ghidra-rebuild-recheck-2026-11-14.md),
[original blocker report](../../research/runtime/c0-ghidra-rebuild-blocker-2026-11-13.md)).

**Addresses to add (found 2026-11-15).** Seven `uni.c` functions with C
(`0x8c07794c`, `0x8c07799c`, `0x8c0779ec`, `0x8c077a44`, `0x8c077af4`, `0x8c07e94c`,
`0x8c096074`) are absent from `function_inventory.generated.json`, so the overlay cannot
tier them yet. Include them in the regeneration of task 4 or 5. See the [C1 re-study](../../research/runtime/c1-tier-uni-leaves-2026-11-15.md).

**Open gap in task 1 (found 2026-11-15).** The generated summary does not
render the overlay's `tier` or `meets_tier`, so C1's counts are only readable
from `function_status.json`. Its "Aceptadas por escenario" row (manifest
scenario acceptance) is not the overlay's `accepted` field. Extend
`render_function_manifest_summary.py` to render the tier table and label the
two notions separately. See the [audit](../../reports/auditoria-plan-maestro-2026-11-15.md).

Part of the [plan maestro](../plan-maestro-decomp-port.md). Edit this file in place; dated results go to reports and get one line in the [changelog](../CHANGELOG.md).


**Goal.** The inventory can be regenerated at any time without losing hand-kept state, and every body the runtime dispatches is classified.

**Tasks.**

1. **Split the manifest.**
   - `function_inventory.generated.json`: address, size and its provenance, module, call sites, reachability. Written only by tools.
   - `function_status.json` (overlay, hand-kept and small): per address `c_written`, `compared`, `integrated`, `accepted`, `tier`, boolean `meets_tier`, evidence link, declared bridges and exclusion reason.
   - A one-time migration script extracts the overlay fields from today's `function_manifest.json`. `render_function_manifest_summary.py` reads both.
2. **Normalise keys.** Lower-case every address (the audit found 11 upper-case `0x8C0D67xx` keys that a plain lookup would miss).
3. **Unblock the generator.** Give each multi-address runtime evidence report (13 of them) an explicit `addresses: {address: {entries, returns}}` mapping, and let `generate_function_manifest.py` accept that shape. Do not loosen the check.
4. **Rebuild the reconciled Ghidra project** (15-nov: the import and EC94 creation ran; equivalence not reached, see the [rebuild report](../../research/runtime/c0-ghidra-rebuild-2026-11-15.md)) with `import_annotations.py --create --analyze`, create the 10 EC94 functions and the neighbours `0C5DA4`, `0C6056`, `0C613C`, export, then run `ExportCallSiteInventory.java` and `AnalyzeReachability.java`.
5. **Classify the gap** between the dispatch unit (5,700 bodies) and the manifest (3,801). Extend `audit_unit_vs_manifest.py` to label each of the 1,899 unit-only ranges (function, interior fragment, data or pool, over-merge) by origin (`pointer` 747, `seed` 630, `sweep` 294, `branch` 159, `call` 79) and by whether it ends in `rts` plus delay slot. Same for the 1,204 size mismatches, starting with the large over-merges.
6. **Consistency check** as a test: the summary may not be rendered if the tables were computed on a different address count than the inventory.

**Done when.** The generator runs end to end and the overlay is byte-identical before and after; all tables are computed on the same address set; every unit-only range and every size mismatch has a class; the check from task 6 is in the test suite.
