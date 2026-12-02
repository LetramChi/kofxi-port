# Rematch M-GUI: local validation prerequisite (14-nov-2026)

## Result

M-GUI remains unvalidated; no UI change was made. The current environment cannot produce visual evidence: `DISPLAY` and `WAYLAND_DISPLAY` are empty, and `Xvfb`, `xdotool` and `xwininfo` are not on `PATH`. The C++ build tools (`g++`, `clang++`, `cmake`, `ninja`, `make`) and Docker are also unavailable, so the existing source cannot be rebuilt here.

The documented headless executable `build/recomp-docker/games/kofxi/kofxi_boot` exists (25,536,232 bytes; mtime 2026-11-13 04:27 UTC). It cannot establish that a new M-GUI build renders correctly. No scenario or emulator was run for this check.

## Scope and next action

The frozen prototype still describes M1 logic; it is not the final user specification. Do not change the pending A/B/C conflict, credit, free-play, draw or random-select decisions while preparing M-GUI. Once a graphical session and C++ build toolchain are available, build with bounded parallelism, launch the actual window, and capture the three-line menu, countdown, both votes and no-credit state. The accepted design remains the one in `docs/plans/plan-menu-revancha-3-opciones.md` §3.4.

This is an environment blocker, not a gameplay failure and not an M-GUI acceptance result.
