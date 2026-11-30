# C1 tier review: UNI action classifier (`0x8c0b6388`)

**Disposition:** T3; preserve `compared: true`, set `meets_tier: false`.

## Source and poll property

The recovered C helper performs selector/variant table lookup and action-byte classification. The retained native-body poll schedule for this address includes six boundaries: function entry, the table-copy backedge sites, and resolver `0x8c0bca26`. Therefore classify by the original body as T3, not by the short C helper alone.

## Retained evidence and limits

The isolated ABI/copy verifiers each cover 2,048 cases and compare integer registers, PR/SR/T, MAC, cycles, and all 16 MiB RAM. The poll verifier exercised 12,288 immediate-return hooks at the six expected offsets, checking PC/PR/SP/cycles; it did not deliver a real IRQ handler, task switch, or nonlocal return. FPSCR/floating-point/banked registers are also excluded. The 2,500-frame classifier runtime comparison has equal events, player/object samples, contacts, and zero differences, with one manual-C entry for this address. That supports a bounded natural-session T2 prerequisite, not T3 acceptance. T3 still lacks IRQ delivery/resume at the poll sites and the required FPSCR variants; `meets_tier` remains false.

## Evidence

- `decomp/kofxi/src/uni.c:404-431`
- `docs/research/runtime/f4-action-classification-abi-2026-10-10.json`
- `docs/research/runtime/f4-action-classification-copy-abi-2026-10-10.json`
- `docs/research/runtime/f4-action-classification-polls-2026-10-10.json`
- `docs/research/runtime/f4-action-classification-runtime-2026-10-10.json`