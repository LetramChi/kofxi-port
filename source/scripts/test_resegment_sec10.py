"""Pruebas del segmentador runtime de la Seccion 10.

El segmentador replica ``uni_decode_animation`` (``decomp/kofxi/src/uni.c``).
Los casos sinteticos no dependen del corpus; los de corpus comprueban que el
sidecar mapeado (generado por ``parse_animation_table``, que ya camina los
registros como el runtime) coincide registro a registro con el segmentador, y
se saltan si falta ``fs_extracted``.
"""
import json
import struct
import unittest
from pathlib import Path

from resegment_sec10 import (
    LOW_NIBBLE_WIDTH,
    PRIMARY_WIDTH,
    parser_start_ok,
    runtime_records,
    section10_base,
)

ROOT = Path(__file__).resolve().parents[1]
UNI = ROOT / "fs_extracted/0034_000F.UNI"
MAPPED = ROOT / "docs/research/uni-mapped/0034_000F.UNI.mapped.json"


def record(duration, flags, body, descriptors, xflags, extra=b""):
    """Serializa un record con el layout del runtime (sin cajas)."""
    assert len(body) == 10 and len(descriptors) == 6
    return (bytes([duration, flags]) + bytes(body) + bytes(descriptors)
            + struct.pack("<H", xflags) + extra)


class SyntheticTests(unittest.TestCase):

    def test_xflags_8000_consumes_six_bytes(self):
        # Un record con xflags=0x8020 consume 2 (nibble 2) + 4 (0x8000).
        body = [0] * 10            # sin cajas; 1 descriptor
        desc = b"\xdf\x03\x70\x00\xe5\x00"
        head = record(1, 0x00, body, desc, 0x8020, extra=bytes(6))
        tail = record(1, 0x80, body, desc, 0x0000)
        # offset 4 del record (body[2]) no tiene bits 4/5 -> firma del parser OK
        records, stop = runtime_records(head + tail, 0, len(head + tail))
        self.assertEqual(len(records), 2)
        self.assertEqual(records[0]["length"], 26)   # 12 + 6 + 2 + 2 + 4
        self.assertEqual(records[1]["length"], 20)   # 12 + 6 + 2
        self.assertEqual(stop, len(head + tail))
        self.assertEqual(records[1]["flags"] & 0x80, 0x80)

    def test_boxes_consume_six_each(self):
        body = [0] * 10
        body[6] = 0x03             # dos cajas (bits 0 y 1)
        desc = b"\xdf\x03\x70\x00\xe5\x00"
        head = record(1, 0x00, body, desc, 0x0000, extra=bytes(12))
        # el segundo record tambien tiene 2 cajas y termina la animacion
        tail = record(1, 0x80, body, desc, 0x0000, extra=bytes(12))
        records, stop = runtime_records(head + tail, 0, len(head + tail))
        self.assertEqual([r["length"] for r in records], [20 + 12, 20 + 12])

    def test_widths_tables(self):
        self.assertEqual(len(LOW_NIBBLE_WIDTH), 16)
        self.assertEqual(len(PRIMARY_WIDTH), 16)
        self.assertEqual(LOW_NIBBLE_WIDTH[2], 2)
        self.assertEqual(LOW_NIBBLE_WIDTH[0], 0)


@unittest.skipUnless(UNI.exists() and MAPPED.exists(), "requiere fs_extracted")
class CorpusTests(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.data = UNI.read_bytes()
        cls.base = section10_base(cls.data)
        cls.side = json.loads(MAPPED.read_text())
        cls.anims = {a["anim_id"]: a
                     for a in cls.side["maps"]["sec10"]["animations"]}

    def _segment(self, anim_id):
        a = self.anims[anim_id]
        records, stop = runtime_records(self.data, self.base + a["offset"],
                                        self.base + a["offset"] + a["size"])
        return a, records, stop

    def _assert_matches_runtime(self, anim_id):
        a, records, stop = self._segment(anim_id)
        self.assertEqual(min(r["offset"] for r in a["records"]), a["offset"],
                         f"anim {anim_id}")
        self.assertEqual(len(a["records"]), len(records), f"anim {anim_id}")
        self.assertEqual([r["offset"] for r in a["records"]],
                         [r["offset"] - self.base for r in records],
                         f"anim {anim_id}")
        self.assertEqual([r["frame_id"] for r in a["records"]],
                         [r["fid"] for r in records], f"anim {anim_id}")
        # el barrido runtime cae exacto en el fin de la animacion
        self.assertEqual(stop - self.base, a["offset"] + a["size"],
                         f"anim {anim_id}")
        return a, records

    def test_ralf_sequence_sidecar_matches_runtime_with_fid_230(self):
        # El caso del usuario (Ralf 623+P): las cuatro animaciones de la
        # secuencia incluyen el sprite fid 230 que el parser viejo perdia.
        for anim_id in (150, 151, 153, 154):
            a, _ = self._assert_matches_runtime(anim_id)
            self.assertIn(230, [r["frame_id"] for r in a["records"]],
                          f"anim {anim_id} sin fid 230")

    def test_anim151_recovers_the_two_fid_230_records(self):
        a, records = self._assert_matches_runtime(151)
        self.assertEqual(len(a["records"]), 14)
        dropped = [(r["offset"] - self.base, r["fid"]) for r in records
                   if r["fid"] == 230]
        self.assertEqual(dropped, [(24012, 230), (24044, 230)])

    def test_old_signature_rejected_these_real_records(self):
        # Documental: la firma heuristica eliminada rechazaba los offsets
        # reales 24012 y 24044 (fid 230) y 23586 (fid 230 de anim 150); el
        # runtime los ejecuta igualmente.
        for offset in (24012, 24044, 23586):
            self.assertFalse(parser_start_ok(self.data, self.base + offset))

    def test_frame_id_230_is_a_real_descriptor(self):
        self.assertEqual(self.anims[151]["records"][8]["frame_id"], 229)
        # fid 230 existe en la Sec11 de Ralf y es mas alto que el idle.
        import sys
        sys.path.insert(0, str(ROOT / "src"))
        from pal_uni_parser import UNIFile
        uni = UNIFile.parse(self.data)
        desc = {d.index: d for d in uni.tile_descriptors}[230]
        self.assertEqual((desc.width_units, desc.height_units), (8, 16))


    def test_gato_anim92_sidecar_matches_runtime(self):
        # Gato act 94, anim 92: el registro fid 123 encadena dos unidades
        # 0x8000 (8 B) y el parser viejo se tragaba el fid 124 (4 cajas).
        uni = ROOT / "fs_extracted/0030_000D.UNI"
        side_p = ROOT / "docs/research/uni-mapped/0030_000D.UNI.mapped.json"
        if not (uni.exists() and side_p.exists()):
            self.skipTest("requiere fs_extracted/0030_000D.UNI")
        data = uni.read_bytes()
        base = section10_base(data)
        side = json.loads(side_p.read_text())
        a = {x["anim_id"]: x for x in side["maps"]["sec10"]["animations"]}[92]
        records, stop = runtime_records(data, base + a["offset"],
                                        base + a["offset"] + a["size"])
        self.assertEqual(len(a["records"]), 5)
        self.assertEqual([r["offset"] for r in a["records"]],
                         [r["offset"] - base for r in records])
        self.assertEqual(stop - base, a["offset"] + a["size"])
        self.assertIn((13108, 124),
                      [(r["offset"] - base, r["fid"]) for r in records])


if __name__ == "__main__":
    unittest.main()
