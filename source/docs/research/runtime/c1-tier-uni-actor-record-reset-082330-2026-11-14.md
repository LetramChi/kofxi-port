# C1 tier review: UNI actor-record reset (`0x8c082330`)

**Disposition:** T1; leave `compared` absent and set `meets_tier: false`.

## Source property

`uni_8c082330` writes zero to bytes `record+0x12..record+0x1f`, then clears words at `+0x0e` and `+0x10`. It has no guest-code call or IRQ poll; `hal_mem_write8/16` are memory accessors. T1 applies.

## Retained evidence and freshness

`f4-actor-configuration-extra-leaves-2026-10-10.json` records 10,240 aggregate cases across ten leaves/bodies, including this function, and checks ordered external accesses and whole fixtures. It explicitly excludes ABI, cycles, and IRQ; five initializer bodies in the companion configuration checks were synthetic. Its recorded `decomp/kofxi/src/uni.c` hash (`d4921069…094c2c81`) differs from the current source hash (`6a057b87…c6e517fd`). The prior overlay had no `compared` value; aggregate historical coverage does not justify setting one for this body. Current-source T1 cycle checks and negative controls remain absent, so `meets_tier` stays false.

## Evidence

- `decomp/kofxi/src/uni.c:1860-1865`
- `docs/research/runtime/f4-actor-configuration-extra-leaves-2026-10-10.json`
- `docs/research/runtime/f4-actor-configuration-body-2026-10-10.md:77-94`
