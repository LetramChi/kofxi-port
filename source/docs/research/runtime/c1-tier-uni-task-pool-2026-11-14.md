# C1 source classification: UNI task-pool helpers (2026-11-14)

Both recovered C bodies are T1: neither has an address-mapped guest call or an IRQ poll point. The CPU ABI adapters have an entry poll, but that wrapper behavior is not a poll point in either recovered body; this matches the source-based tier boundary used for other UNI C helpers.

| Address | Semantic operation | Existing evidence and limits |
|---|---|---|
| `0x8c079c7c` | If the 16-bit pool index is below 256, increments it and returns the indexed task pointer; otherwise returns zero (`uni.c:1687-1693`). | Standalone matrix covers the pool boundary and data behavior; CPU ABI includes the entry poll. |
| `0x8c079cb4` | Decrements the index modulo 16 bits, stores it, then writes the task pointer into that slot (`uni.c:1694-1699`). No underflow guard. | Standalone matrix plus creation/destruction and allocation compositions cover bounded valid pool states. |

The task-pool record reports 393,216 isolated cases and composed creation/destruction/allocation runs with CPU registers, cycles, ordered accesses, and RAM checked. The isolated cases disable event delivery and do not record T1 negative controls; therefore `meets_tier` remains false for both. The adapters' entry polls are not exercised for IRQ delivery/resume, and boot activation is also unverified. Preserve existing integration/comparison flags.

Evidence: [source](../../../decomp/kofxi/src/uni.c), [CPU adapters](../../../recomp/devices/uni_task_pool_abi.h), [composition record](f4-task-pool-cpu-composition-2026-10-10.json), [prior source-tier precedent](c1-tier-uni-indexed-context-2026-11-14.md), [tier criteria](../../plans/packages/C1-acceptance-tiers.md).

