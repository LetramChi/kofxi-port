# C1 source classification: UNI side-mode setters (2026-11-14)

Both functions perform one direct byte write and contain no guest-function call or IRQ poll, so their source property is T1:

| Address | Behavior | Existing evidence and limits |
|---|---|---|
| `0x8c095718` | Writes value `2` to `0x8c27cb6c + (side & 0xff)`. | Included among the dispatcher dependencies; the existing `compared: false` remains. |
| `0x8c095732` | Writes value `3` to `0x8c27cb6c + (side & 0xff)`. | The dispatcher dependency matrix covers external ordered accesses and RAM, but not CPU/cycle equivalence or IRQ behavior; preserve `compared: true` as recorded, without treating it as tier acceptance. |

The shared 11,264-case dependency matrix is broad but does not state per-function cycle or negative-control results. Its 8,192-case dispatcher composition also leaves CPU/IRQ equivalence and temporal replay open; no normal-boot activation is claimed. Thus both retain `meets_tier: false`.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [dispatcher verifier report](f4-scene-dispatcher-c-2026-10-10.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).
