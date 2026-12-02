# P1 Linux `scene=0`: current replay prerequisites (14-nov-2026)

## Finding

The tracked R01 session is still a converted v1 recording (`source_format: arcade-session-v1`). Its `initial_state` records flash images, RTC seed, launcher/audio/keyframe/present settings, but has no `settings_file` snapshot or `game_mode`; the recorded launch command has no `--settings` or explicit `--mode`. Those values cannot be recovered from the session without inventing state. The current runner's isolation contract rejects sessions without settings provenance, and the P1 isolation report confirms the existing session fails closed for that reason.

The session directory contains `inputs.csv`, `session.json`, and the two initial flash files; it has no saved `events.ndjson` or state-hash stream from the Mac run. The input file records raw `p1_buttons_active_high` values. The v2 `button_map` was added during conversion from the then-current `aw_input.h`; it is not evidence of the Mac build's original mapping. A 128-MiB-capped local parse found active-high bit 3 in 14 frames, but cannot establish which named control the original Mac build assigned to that bit.

## Consequence

Do not fabricate a settings snapshot or use the converted map to assert cross-platform equivalence. A Linux replay of this session under the current isolation rules cannot safely reproduce its original startup state. A first-differing-frame comparison also needs a corresponding Mac hash/event capture, which is not present in the tracked session directory. Existing Linux `scene=0` evidence remains valid but does not identify the root cause.

## Next action

Re-record the Arcade session on the Mac build that reaches combat, using the current v2 runner so the settings snapshot and button map are captured at recording time. Enable state hashing from frame 0, retain the Mac `events.ndjson` and hash output, then replay that exact session on Linux under the same recorded initial settings and compare the first differing frame. Until those Mac artifacts exist, the cross-platform root-cause test is blocked; no runtime was launched for this local inspection.

## Evidence

- `artifacts/arcade-runs/r01-manual-20261109-02/session.json:15-33,37-57,68-115`
- `artifacts/arcade-runs/r01-manual-20261109-02/inputs.csv:1-15`
- `recomp/devices/aw_input.h:1-43`
- `docs/research/runtime/r01-arcade-replay-linux-2026-11-09.md:33-59`
- `docs/research/runtime/arcade-session-isolation-2026-11-13.md:19-45`
- `docs/research/runtime/arcade-session-v2-2026-11-13.md:64-73`
