# C3 R03 — shipped-data exclusions for extra slots 8–F (14-nov-2026)

## Finding

The machine-readable census in [`r03-slot8-runtime-2026-11-10.json`](r03-slot8-runtime-2026-11-10.json) covers 43 mapped UNI sidecars and 174,015 Sec10 records. Neither nibble histogram contains values above 7. Its conclusion is that shipped UNI data does not select extra slots 8–F. This is a data-reachability exclusion, not a claim that the handlers cannot be forced or that their effects are accepted.

## Overlay change

Added the census report as evidence and the same exclusion/reopening condition to the eight corresponding per-address rows in [`function_status.json`](../../decomp/kofxi/function_status.json):

| Slot | Handler address | Current C body |
|---|---:|---|
| 8 | `0x8c083d80` | `uni_extra_flag8_channel16` |
| 9 | `0x8c083e0e` | `uni_extra_shift_right8_channel16` |
| A | `0x8c083ea4` | `uni_extra_flag16_pair16` |
| B | `0x8c083f64` | `uni_extra_flag16_triplet16` |
| C | `0x8c084c14` | `uni_extra_aux_noop` |
| D | `0x8c084c2e` | `uni_extra_aux_reset_float1` |
| E | `0x8c084c86` | `uni_extra_aux_operand_float_regs` |
| F | `0x8c084d02` | `uni_extra_aux_pair_scaled4` |

Each row retains its existing C-written, comparison, runtime-integration, scenario, tier, and `meets_tier` fields. The exclusion reason is “unreachable from shipped data”; reopen the row if a shipped UNI is found selecting that slot. The original consumer analysis distinguishes forced dispatch from proven semantics, especially E/F; this change does not promote any tier or remove any implementation.

## Reproduction and verification

- Census: `jq -c '.census' docs/research/runtime/r03-slot8-runtime-2026-11-10.json`.
- Inventory validation and render: `python3 scripts/kofxi/render_function_manifest_summary.py` succeeded, printed `Resumen generado para 3801 direcciones.` It checked the merged overlay against the generated inventory and refreshed the derived manifest, summary, and tracker. Separate `jq -e` checks for all eight exclusion rows and the census returned `true`.
- No C++ build, emulator run, or new forced-dispatch experiment was performed.

## Limits and reopening condition

The exclusion applies to the 43 shipped sidecars and 174,015 records in this census. It does not establish impossibility for future or modified UNI data, nor does it establish end-to-end semantic correctness for forced handlers. Reopen the affected slot if a shipped UNI record uses a nibble 8–F. C3 remains in progress: the A031/A03A adapter and natural-action acceptance work is still open.
