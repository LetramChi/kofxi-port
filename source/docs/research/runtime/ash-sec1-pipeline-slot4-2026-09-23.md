# Sec1 pipeline: dispatcher/builder control on slot 4 (2026-09-23)

## Configuration

- State: slot 4 (`kofxi_4.state`, Gato scene)
- Probe: `scripts/probe_sec3_context_entries.py`
- Options: `--watch-interpreter --watch-sec1-pipeline --transition-input`
- GDB port: `3293`
- One Flycast instance; action windows: 1.5 seconds

Breakpoints added for this control:

| Address | Static role |
|---|---|
| `0x8C0B9234` | `uni_runtime_update_dispatch` |
| `0x8C0BB05C` | `uni_sec1_event_builder` |
| `0x8C0BA950` | `uni_script_interpret_entry` |

## Result

The run completed cleanly with 110 events from the existing descriptor probes:

| Family | Hits |
|---|---:|
| `0x8C0B6388` — context classifier | 8 |
| `0x8C0B6440` — context resolver | 47 |
| `0x8C0BCA26` — Sec3 descriptor getter | 55 |
| `0x8C0B9234` — Sec1 update dispatcher | 0 |
| `0x8C0BB05C` — Sec1 event builder | 0 |
| `0x8C0BA950` — script interpreter | 0 |

The classifier and resolver were exercised for the active Gato selector
(`0x0D`) and both player objects, while the three Sec1 pipeline addresses were
not reached in this sequence.

## Interpretation

This is a bounded runtime control, not a reversal of the Ghidra result. It
shows that the descriptor/context calls observed by the integrated probe are
not sufficient evidence that the statically recovered per-frame Sec1 pipeline
is active in this scene. In particular, the classifier has other callers or
is being used by a route that does not pass through the recovered builder.

The static chain remains:

```text
uni_runtime_update_dispatch → uni_sec1_event_builder
    → context classifier → mode selection → script interpreter
```

but its runtime reachability is still open. The next high-value capture should
attach to a state with a demonstrably advancing action queue and record the
caller PC/return address around the classifier, or use a framecap/Ghidra trace
to locate the actual live indirect caller. The negative result must not be
used to rename or remove the static functions.

Raw JSON was written to `/tmp/sec1_pipeline_slot4.json` and is intentionally
not versioned as a large transient artifact.
