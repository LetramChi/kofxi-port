"""Pruebas deterministas para las herramientas de despacho estático."""

import struct
import sys
import unittest
import re
from pathlib import Path


REPO = Path(__file__).resolve().parents[2]
if str(REPO) not in sys.path:
    sys.path.insert(0, str(REPO))

from scripts.kofxi import gen_dispatch, scan_call_targets  # noqa: E402


CODE_BEG = 0x8C010000
CODE_END = 0x8C0100C0
IMAGE_LENGTH = 0x300
KNOWN_TARGET = 0x8C010020
RTS_TARGET = 0x8C010040
UNCLEAR_TARGET = 0x8C010060
RTE_TARGET = 0x8C010080
ODD_TARGET = 0x8C010061
BELOW_RANGE = 0x8C00FFF0
AT_CODE_END = CODE_END


def _synthetic_image():
    """Construye una imagen mínima con cabecera, código y tabla de punteros."""
    image = bytearray(0x400)
    struct.pack_into(
        "<IIII",
        image,
        0x60,
        0x00000200,
        CODE_BEG,
        IMAGE_LENGTH,
        KNOWN_TARGET,
    )

    def write_terminator(target, opcode):
        # El delay slot ocupa los dos bytes entre la instrucción y el entry.
        struct.pack_into(
            "<HH",
            image,
            target - scan_call_targets.IMAGE_BASE - 4,
            opcode,
            0x0009,
        )

    write_terminator(RTS_TARGET, scan_call_targets.SH4_RTS)
    write_terminator(RTE_TARGET, scan_call_targets.SH4_RTE)

    slots = {
        0x8C010200: KNOWN_TARGET,
        0x8C010204: RTS_TARGET,
        0x8C010208: UNCLEAR_TARGET,
        0x8C01020C: ODD_TARGET,
        0x8C010210: BELOW_RANGE,
        0x8C010214: RTE_TARGET,
        0x8C010218: AT_CODE_END,
        0x8C01021C: UNCLEAR_TARGET,
    }
    for slot, value in slots.items():
        struct.pack_into(
            "<I", image, slot - scan_call_targets.IMAGE_BASE, value
        )
    return image, slots


class ScanCallTargetsTests(unittest.TestCase):
    def test_header_and_target_classification(self):
        image, _slots = _synthetic_image()

        self.assertEqual(
            scan_call_targets.load_header(image),
            {
                "src_offset": 0x00000200,
                "destination": CODE_BEG,
                "length": IMAGE_LENGTH,
                "entry": KNOWN_TARGET,
            },
        )

        result = scan_call_targets.scan(
            image, entries={KNOWN_TARGET}, code_end=CODE_END
        )

        self.assertEqual(
            result["header"],
            {
                "src_offset": "0x00000200",
                "destination": "0x8C010000",
                "length": "0x00000300",
                "entry": "0x8C010020",
            },
        )
        self.assertEqual(
            result["known"], {KNOWN_TARGET: [0x8C010200]}
        )
        self.assertEqual(
            result["probable"],
            {
                RTS_TARGET: [0x8C010204],
                RTE_TARGET: [0x8C010214],
            },
        )
        self.assertEqual(
            result["unclear"],
            {UNCLEAR_TARGET: [0x8C010208, 0x8C01021C]},
        )
        self.assertEqual(
            result["code_range"], ["0x8C010000", "0x8C0100C0"]
        )

        for bucket in ("known", "probable", "unclear"):
            self.assertNotIn(ODD_TARGET, result[bucket])
            self.assertNotIn(BELOW_RANGE, result[bucket])
            self.assertNotIn(AT_CODE_END, result[bucket])

    def test_pointer_runs_collect_contiguous_values_and_stop_at_exclusions(self):
        image, slots = _synthetic_image()

        result = scan_call_targets.scan(
            image, entries={KNOWN_TARGET}, code_end=CODE_END
        )

        self.assertEqual(
            result["runs"],
            [
                [0x8C010200, 0x8C010204, 0x8C010208],
                [0x8C010214],
                [0x8C01021C],
            ],
        )
        self.assertEqual(slots[0x8C01020C], ODD_TARGET)
        self.assertEqual(slots[0x8C010210], BELOW_RANGE)
        self.assertEqual(slots[0x8C010218], AT_CODE_END)


class GenDispatchTests(unittest.TestCase):
    def _render(self, void_fns, known, stubs, probable):
        return gen_dispatch.render(void_fns, known, stubs, probable)

    def test_render_sorts_dispatch_and_excludes_mapped_targets(self):
        void_fns = {
            "0x8C010200": ("lifted_high", "zeta.h"),
            "0x8C010100": ("lifted_low", "alpha.h"),
        }
        known = {
            "0x8C010300": "known_unlifted",
            "0x8C010200": "lifted_high",
            "0x8C000000": "stub_halt",
        }
        stubs = {
            "0x8C000018": ("stub_rts", "rts"),
            "0x8C000000": ("stub_halt", "halt"),
        }
        probable = {
            "0x8C010400": ["unmapped"],
            "0x8C010200": ["lifted"],
            "0x8C000018": ["provided"],
        }

        text = self._render(void_fns, known, stubs, probable)
        dispatch_addresses = [
            int(match, 16)
            for match in re.findall(
                r"^\s*\{\s*(0x[0-9A-Fa-f]+)u,", text, re.MULTILINE
            )
        ]
        self.assertEqual(
            dispatch_addresses,
            [0x8C000000, 0x8C000018, 0x8C010100, 0x8C010200],
        )

        known_section = text.split(
            "const uint32_t g_kofxi_known_unlifted[] = {", 1
        )[1].split("/*", 1)[0]
        self.assertIn("0x8C010300u", known_section)
        self.assertNotIn("0x8C010200u", known_section)
        self.assertNotIn("0x8C000000u", known_section)

        probable_section = text.split(
            "const uint32_t g_kofxi_probable_unmapped[] = {", 1
        )[1]
        self.assertIn("0x8C010400u", probable_section)
        self.assertNotIn("0x8C010200u", probable_section)
        self.assertNotIn("0x8C000018u", probable_section)

    def test_render_header_includes_are_sorted_and_insertion_independent(self):
        void_fns = {
            "0x8C010200": ("lifted_high", "zeta.h"),
            "0x8C010100": ("lifted_low", "alpha.h"),
        }
        reversed_void_fns = dict(reversed(list(void_fns.items())))
        stubs = {"0x8C000000": ("stub_halt", "halt")}
        known = {"0x8C010300": "known_unlifted"}
        probable = {"0x8C010400": ["unmapped"]}

        text = self._render(void_fns, known, stubs, probable)
        reversed_text = self._render(
            reversed_void_fns,
            dict(reversed(list(known.items()))),
            stubs,
            probable,
        )

        includes = [
            line for line in text.splitlines() if line.startswith("#include ")
        ]
        self.assertEqual(
            includes,
            [
                '#include "dispatch.h"',
                '#include "alpha.h"',
                '#include "zeta.h"',
            ],
        )
        self.assertEqual(text, reversed_text)


if __name__ == "__main__":
    unittest.main()
