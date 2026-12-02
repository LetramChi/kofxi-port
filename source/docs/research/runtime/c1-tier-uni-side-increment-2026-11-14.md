# C1 source classification: UNI side increment `0x8c0a5e94` (2026-11-14)

`uni_8c0a5e94(side, increment)` checks `byte[0x8c27cb5d] & 3`; if it is not `3`, it adds `increment` modulo 32 bits to `u32[0x8c27cbe8 + side*0x1f8]` (`decomp/kofxi/src/uni.c:2584-2589`). The body makes no guest-function call and has no poll point, so its source property is T1.

Existing evidence includes a 15,360-case differential over control bytes, sides, increments and initial values; it checks ordered external accesses and a 4096-byte global fixture (`f4-side-increment-2026-10-10.json`). Four captured movement entries also passed, but all have `increment == 0`; the nonzero-increment route was not covered (`f4-closure-audit-2026-10-10.md:869-881`). The differential explicitly excludes return/ABI, cycles and IRQ. Since T1 requires return/state/access/cycle checks with negative controls, label T1 but leave `meets_tier: false`. No existing runtime flags are present to alter.
