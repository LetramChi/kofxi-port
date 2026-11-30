# C1 tier review: UNI geometry-mask helpers

**Disposition:** all four helpers are T1 by source properties. Preserve each existing `compared: true`; set `meets_tier: false`.

## Source properties

The recovered bodies at `decomp/kofxi/src/uni.c:3079-3165` read pair operands and global bounds, apply signed comparisons, build masks, and (for the combined helper) conditionally set object flags. Their utility calls (`uni_sign_extend_word`, `uni_signed_less`, and the other mask helpers) are recovered-C helpers, not guest bridges. None has an IRQ poll. No direct guest call is present.

## Retained verifier evidence

`recomp/tools/verify_uni_resolvers.cpp:2135-2181` exercises two bound-only helpers across three bound sets and five-by-five signed-edge operands: 75 cases per helper (150 total). The adjusted-bound loop exercises `0x8c09660a` and `0x8c0965a4` across three bound sets, three margin pairs and five-by-five operand pairs: 225 cases each (450 total). The retained JSON reports both aggregate passes and an overall 23,386,143 comparison pass against the original SH-4 for return, interleaved external accesses, written RAM and object state.

This is historical directed evidence; its source/header/verifier digests differ from current files. The retained run has no per-helper cycle assertions, dedicated negative controls, natural runtime/IRQ acceptance, or independent oracle result. Therefore preserve `compared: true` while `meets_tier` remains false for all four.
