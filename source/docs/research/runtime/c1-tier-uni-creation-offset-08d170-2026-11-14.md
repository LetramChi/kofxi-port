# C1: UNI creation offset helper `0x8c08d170`

**Classification:** T1; `meets_tier: false`. Preserve `compared: true` and `integrated_runtime: true`.

## Body properties

`uni_8c08d170` computes a table row, consumes and increments a byte counter, scales a float32 offset, and adds/subtracts it from a base value. It has no guest-dispatch callback or poll point; its internal C helpers perform memory accesses/arithmetic only. This makes it T1.

## Existing evidence and gap

`f4-creation-offset-2026-10-10.json` records 4,194,304 comparisons at FPSCR PR=SZ=0, checking FR0 bits, counter wrap, and ordered external reads/writes. It explicitly excludes other FPSCR modes, ABI scratch registers/stack, cycles, IRQ, and full creation helpers. It does not document negative controls for the T1 matrix.

The retained verifier records a whole-file `uni.c` SHA-256 of `f8428cae90a624f89cc89c2a34cd3ddefbf146ac6e17321eb597ff2efe59bfcf`; the current file hashes to `6a057b87e7588c7a41e6ffb9504b53064bc36ee2a421037cb5e4c7c6c6e517fd`. No per-function digest is recorded, so freshness of this body's tested source cannot be established from that evidence. C1 therefore marks `meets_tier: false`; the retained semantic comparison remains useful but incomplete for the tier.