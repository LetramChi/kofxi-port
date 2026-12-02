#!/usr/bin/env python3
"""
tas_driver.py — Driver de inputs determinista para KOF XI en Flycast.

Traduce la notación numpad del guion (`docs/guides/runtime-capture-inputs.md`) a
secuencias de estados de gamepad con timing por frame, y las envía a Flycast a
través de un backend intercambiable:
  - VGamepadBackend  : gamepad Xbox360 virtual (pip install vgamepad + ViGEmBus). Recomendado.
  - SerialBackend    : Arduino Leonardo HID por puerto serie (firmware aparte).
  - NullBackend      : no envía nada, solo registra (para probar la lógica).

Notación: dígitos 1-9 = direcciones numpad (5=neutral); letras A,B,C,D,E = botones.
  "236C"   → quarter-circle forward + C
  "5C"     → C parado
  "2B"     → B agachado
  "AB"     → roll
  "66"     → run
  "236236A"→ super

Uso (prueba de la lógica, sin hardware):
    python scripts/tas_driver.py --demo
Uso real (con Flycast abierto y backend configurado):
    python scripts/tas_driver.py --play 5A 5B 5C 236C 236236C
"""
from __future__ import annotations

import argparse
import time
from dataclasses import dataclass, field

# numpad → vector (dx, dy): x derecha+, y arriba+
NUMPAD = {
    1: (-1, -1), 2: (0, -1), 3: (1, -1),
    4: (-1, 0),  5: (0, 0),  6: (1, 0),
    7: (-1, 1),  8: (0, 1),  9: (1, 1),
}
BUTTONS = ("A", "B", "C", "D", "E")


@dataclass
class InputState:
    direction: int = 5
    buttons: frozenset = field(default_factory=frozenset)

    def __repr__(self):
        b = "".join(sorted(self.buttons)) or "·"
        return f"{self.direction}{b}"


def parse_command(cmd: str, motion_frames: int = 4, hold_frames: int = 3):
    """Notación → [(InputState, frames)]. Termina siempre en neutral."""
    dirs = [int(c) for c in cmd if c.isdigit()]
    btns = frozenset(c.upper() for c in cmd if c.isalpha() and c.upper() in BUTTONS)
    steps = []
    if len(dirs) <= 1:
        d = dirs[0] if dirs else 5
        steps.append((InputState(d, btns), hold_frames))
    else:
        # motion: direcciones intermedias sin botón, botón en el último paso
        for d in dirs[:-1]:
            steps.append((InputState(d, frozenset()), motion_frames))
        steps.append((InputState(dirs[-1], btns), hold_frames))
    return steps


# --- backends --------------------------------------------------------------

class InputBackend:
    def apply(self, state: InputState) -> None: ...
    def neutral(self) -> None: self.apply(InputState())
    def close(self) -> None: ...


class NullBackend(InputBackend):
    """No envía nada; imprime los estados (para validar la lógica)."""
    def apply(self, state: InputState) -> None:
        print(f"    → {state}")


class VGamepadBackend(InputBackend):
    """Gamepad Xbox360 virtual (vgamepad + ViGEmBus)."""
    def __init__(self):
        import vgamepad as vg
        self.vg = vg
        self.pad = vg.VX360Gamepad()
        self.BTN = {
            "A": vg.XUSB_BUTTON.XUSB_GAMEPAD_X,
            "B": vg.XUSB_BUTTON.XUSB_GAMEPAD_A,
            "C": vg.XUSB_BUTTON.XUSB_GAMEPAD_Y,
            "D": vg.XUSB_BUTTON.XUSB_GAMEPAD_B,
            "E": vg.XUSB_BUTTON.XUSB_GAMEPAD_RIGHT_SHOULDER,
        }

    def apply(self, state: InputState) -> None:
        self.pad.reset()
        dx, dy = NUMPAD[state.direction]
        # dpad
        D = self.vg.XUSB_BUTTON
        if dy > 0: self.pad.press_button(D.XUSB_GAMEPAD_DPAD_UP)
        if dy < 0: self.pad.press_button(D.XUSB_GAMEPAD_DPAD_DOWN)
        if dx < 0: self.pad.press_button(D.XUSB_GAMEPAD_DPAD_LEFT)
        if dx > 0: self.pad.press_button(D.XUSB_GAMEPAD_DPAD_RIGHT)
        for b in state.buttons:
            self.pad.press_button(self.BTN[b])
        self.pad.update()

    def neutral(self) -> None:
        self.pad.reset(); self.pad.update()


def make_backend(name: str) -> InputBackend:
    if name == "vgamepad":
        return VGamepadBackend()
    if name == "null":
        return NullBackend()
    raise SystemExit(f"backend desconocido: {name} (usa vgamepad|null)")


# --- ejecución -------------------------------------------------------------

FRAME = 1.0 / 60.0


def execute(backend: InputBackend, cmd: str, recover_frames: int = 40,
            verbose: bool = True) -> None:
    if verbose:
        print(f"  move «{cmd}»")
    for state, frames in parse_command(cmd):
        backend.apply(state)
        time.sleep(frames * FRAME)
    backend.neutral()
    time.sleep(recover_frames * FRAME)   # dejar terminar el move (recovery)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--backend", default="null", help="vgamepad | null")
    ap.add_argument("--play", nargs="*", default=[], help="comandos a ejecutar")
    ap.add_argument("--demo", action="store_true", help="parsea ejemplos (NullBackend)")
    args = ap.parse_args()

    if args.demo:
        for cmd in ["5C", "2B", "236C", "623A", "AB", "66", "236236A", "6C"]:
            print(f"{cmd:10s} → {parse_command(cmd)}")
        return

    backend = make_backend(args.backend)
    try:
        for cmd in args.play:
            execute(backend, cmd)
    finally:
        backend.neutral()
        backend.close()


if __name__ == "__main__":
    main()
