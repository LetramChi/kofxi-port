"""Pruebas deterministas para la propagación SH-4 ↔ MIPS por call graph."""

import struct
import sys
import unittest
from pathlib import Path


REPO = Path(__file__).resolve().parents[2]
if str(REPO) not in sys.path:
    sys.path.insert(0, str(REPO))

from scripts.kofxi import pair_ps2_strings as ps  # noqa: E402
from scripts.kofxi import propagate_ps2_pairs as pp  # noqa: E402


def graph(edges, fanin=None):
    """Graph desde {función: [callees]}; `fanin` agrega callers de relleno.

    Los sitios de llamada son función + 2*i, así que caen dentro de ella."""
    calls = []
    for fn, callees in edges.items():
        calls += [(fn + 2 * i, c) for i, c in enumerate(callees)]
    starts = set(edges) | {c for cs in edges.values() for c in cs}
    for target, n in (fanin or {}).items():
        for k in range(n):
            caller = 0x9000 + 0x100 * k + (target & 0xFF)
            starts.add(caller)
            calls.append((caller, target))
    return pp.Graph(sorted(starts), calls, new_starts=set())


class CalleeVotes(unittest.TestCase):
    def test_mutual_best_by_indegree(self):
        ga = graph({0x100: [0x200, 0x300]}, fanin={0x200: 40, 0x300: 3})
        gb = graph({0x100: [0x500, 0x400]}, fanin={0x400: 38, 0x500: 3})
        votes = pp.callee_votes(ga, gb, [0x200, 0x300], [0x500, 0x400])
        self.assertEqual(sorted(votes), [(0x200, 0x400), (0x300, 0x500)])

    def test_requires_mutual_best(self):
        # x1 y x2 prefieren y1, pero y1 prefiere x2: solo vale (x2, y1).
        ga = graph({0x100: [0x200, 0x300]}, fanin={0x200: 8, 0x300: 12})
        gb = graph({0x100: [0x400]}, fanin={0x400: 12})
        self.assertEqual(pp.callee_votes(ga, gb, [0x200, 0x300], [0x400]),
                         [(0x300, 0x400)])

    def test_rejects_incompatible_indegree(self):
        ga = graph({0x100: [0x200]}, fanin={0x200: 40})
        gb = graph({0x100: [0x400]}, fanin={0x400: 2})
        self.assertEqual(pp.callee_votes(ga, gb, [0x200], [0x400]), [])


class Propagation(unittest.TestCase):
    def test_needs_two_votes(self):
        # Un solo padre vota por (0x200, 0x400): no alcanza MIN_VOTES.
        ga = graph({0x100: [0x200]}, fanin={0x200: 5})
        gb = graph({0x100: [0x400]}, fanin={0x400: 5})
        self.assertEqual(pp.propagate(ga, gb, {0x100: 0x100}), {})

    def test_two_parents_agree(self):
        ga = graph({0x100: [0x300], 0x110: [0x300]}, fanin={0x300: 4})
        gb = graph({0x100: [0x600], 0x110: [0x600]}, fanin={0x600: 4})
        found = pp.propagate(ga, gb, {0x100: 0x100, 0x110: 0x110})
        self.assertEqual(found[0x300][0], 0x600)
        self.assertEqual(found[0x300][1], 2)

    def test_callset_climbs_to_callers(self):
        # 0x700 y 0x800 llaman a los mismos dos callees emparejados. Los
        # callers de ruido (0x750, 0x850) impiden que la regla de caller
        # único los resuelva antes, así que solo queda la vía 3.
        ga = graph({0x700: [0x100, 0x110], 0x750: [0x100]})
        gb = graph({0x800: [0x100, 0x110], 0x850: [0x100]})
        found = pp.propagate(ga, gb, {0x100: 0x100, 0x110: 0x110})
        self.assertEqual(found, {0x700: (0x800, 2, ["callset"])})

    def test_callset_requires_mutual_best(self):
        # Desde 0x700 el mejor MIPS es 0x800, pero desde 0x800 el mejor SH-4
        # es 0x710 (comparte 3 callees): el par correcto es (0x710, 0x800).
        ga = graph({0x700: [0x100, 0x110], 0x710: [0x100, 0x110, 0x120]})
        gb = graph({0x800: [0x100, 0x110, 0x120]})
        found = pp.propagate(ga, gb, {0x100: 0x100, 0x110: 0x110, 0x120: 0x120})
        self.assertEqual({a: b for a, (b, _, _) in found.items()}, {0x710: 0x800})

    def test_callset_refuses_tie(self):
        ga = graph({0x700: [0x100, 0x110]})
        gb = graph({0x800: [0x100, 0x110], 0x900: [0x100, 0x110]})
        self.assertEqual(pp.propagate(ga, gb, {0x100: 0x100, 0x110: 0x110}), {})


class Sh4Targets(unittest.TestCase):
    def _image(self, halfwords_at):
        image = bytearray(0x400)
        struct.pack_into("<II", image, 0x64, 0x8C010000, 0x200)
        for addr, hw in halfwords_at.items():
            struct.pack_into("<H", image, addr - ps.SH4_IMAGE_BASE, hw)
        return bytes(image)

    def test_credible_after_rts_and_padding(self):
        base = 0x8C010000
        # rts ; delay ; nop ; target
        image = self._image({base + 0x20: 0x000B, base + 0x22: 0x0009,
                             base + 0x24: 0x0009})
        calls = [(base, base + 0x26), (base + 2, base + 0x40)]
        self.assertEqual(pp.sh4_credible_targets(image, calls, set()), {base + 0x26})

    def test_two_call_sites_are_enough(self):
        base = 0x8C010000
        image = self._image({})
        calls = [(base, base + 0x40), (base + 4, base + 0x40)]
        self.assertEqual(pp.sh4_credible_targets(image, calls, set()), {base + 0x40})

    def test_bsr_and_pool_jsr(self):
        base = 0x8C010000
        image = bytearray(self._image({
            base: 0xB00E,                   # bsr +0x1C -> base+4+0x1C
            base + 2: 0xD102,               # mov.l @(2,PC),r1 -> base+0x0C
            base + 4: 0x410B,               # jsr @r1
            base + 6: 0x412B,               # jmp @r1: no cuenta
        }))
        struct.pack_into("<I", image, base + 0x0C - ps.SH4_IMAGE_BASE, base + 0x80)
        calls = pp.sh4_calls(bytes(image), base + 0x100)
        self.assertEqual(calls, [(base, base + 0x20), (base + 4, base + 0x80)])


class Metrics(unittest.TestCase):
    def test_local_order(self):
        self.assertEqual(pp.local_order({1: 0x100, 2: 0x200, 3: 0x50}), 0.5)


if __name__ == "__main__":
    unittest.main()
