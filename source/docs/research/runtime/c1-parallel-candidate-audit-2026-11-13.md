# C1: parallel candidate audit (13-nov-2026)

Two independent read-only scans first checked unclassified bodies in
`0x8c080000–0x8c08ffff` and `0x8c090000–0x8c0dffff`. The scans themselves made
no overlay edits and conservatively declined to assign tiers where they had
not joined exact source properties to verifier evidence.

- **Input helpers (`0x8c08…`)** remain unclassified: source shows guest-call
  paths (T2 candidates), but the verifier batches use synthetic inputs or
  group replay counts; they do not establish T1 checks on a natural fixture
  plus equal per-address replay with a nonzero entry count.
- `0x8c0939b0` has injected-IRQ results but no natural fixture;
  `0x8c096792` is a partial forwarder with `DOMAIN_LIMIT`; and `0x8c0b16d4`
  has synthetic wrapper tests without the integration/lifetime evidence its
  body needs. These remain unclassified.

A later direct-source review added `0x8c0a0906`, `0x8c0a3806`, and
`0x8c0a3836` as **T2, `meets_tier:false`**: each calls another guest body, but
its T2 natural-fixture and equal-session-replay checks are absent. See
[`c1-tier-a0-callers-2026-11-13.md`](c1-tier-a0-callers-2026-11-13.md).
The initial scan's abstention was an evidence-verdict limitation, not proof
that these source properties were unknown.

The overlay's `compared`/`integrated_runtime` flags and group counters are not
substitutes for per-body checks. The scan did not rerun tests. Both address
ranges remain only partially classified in the current C1 backlog.

Sources: `docs/research/runtime/f4-input-batch-2026-10-11.md`;
`docs/research/runtime/f4-input-command-classes-2026-10-11.md`;
`docs/research/runtime/r01-0c3b34-irq-callees-2026-11-10.md`;
`docs/research/runtime/f4-effect-allocation-wrapper-2026-10-10.md`;
`docs/research/runtime/f4-sec4-a002-a003-contracts-2026-10-10.md`;
`docs/research/runtime/f4-a03a-resolved-table-2026-10-22.md`;
`docs/research/runtime/f4-sec4-opcode-lift-2026-10-22.md`.
