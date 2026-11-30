"""Frontera de registro de la Seccion 10: el parser camina como el runtime.

`src/pal_uni_parser.py` dejo de delimitar registros con una firma de bytes
(``_is_anim_record_start``) y ahora recorre el record exactamente como
``uni_decode_animation`` (``decomp/kofxi/src/uni.c:3912-4040``).  Los casos
sinteticos fijan el layout; los de corpus comparan el parser contra el
segmentador independiente ``scripts/resegment_sec10.py``.
"""
import json
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "src"
if str(SRC) not in sys.path:
    sys.path.insert(0, str(SRC))

from pal_uni_parser import (  # noqa: E402
    UNIFile,
    _LOW_NIBBLE_WIDTH,
    _PRIMARY_WIDTH,
    parse_animation_table,
)
from resegment_sec10 import (  # noqa: E402
    LOW_NIBBLE_WIDTH,
    PRIMARY_WIDTH,
    runtime_records,
)

SIDECARS = sorted((ROOT / "docs/research/uni-mapped").glob("*.UNI.mapped.json"))
FS = ROOT / "fs_extracted"


def animation(records):
    """Seccion 10 minima con la animacion 0 y el resto de slots vacios."""
    data = bytearray(0x1004)
    struct.pack_into("<I", data, 0, 1024)
    end = 0x1004 + sum(len(r) for r in records)
    for i in range(1024):
        struct.pack_into("<I", data, 4 + 4 * i, 0x1004 if i == 0 else end)
    data.extend(b"".join(records))
    return bytes(data)


def record(duration, flags, body=None, descs=(b"\x00" * 6,), xflags=0,
           boxes=0, box_bytes=b"", desc_extras=b"", handlers=b"", units=b"",
           tail=b""):
    """Serializa un record con el layout del runtime."""
    body = list(body if body is not None else [0] * 10)
    raw = bytes([duration, flags]) + bytes(body)
    for desc in descs:
        raw += desc
    raw += struct.pack("<H", xflags)
    raw += box_bytes or b"\x00" * (6 * boxes)
    raw += desc_extras + handlers + units + tail
    return raw


def one(data):
    anims = parse_animation_table(data)
    return anims[0].records


def looks_like_old_signature(data):
    """Condicion de la heuristica eliminada (``_is_anim_record_start``)."""
    if len(data) < 20:
        return False
    if (data[4] & 0x07) != 0x07 or (data[4] & 0x30) != 0:
        return False
    fid = struct.unpack_from("<H", data, 16)[0]
    return (fid >> 12) in (0, 1) and (fid & 0xFFF) < 1024


class SyntheticTests(unittest.TestCase):

    def test_fid_bits_10_11_no_longer_drop_the_record(self):
        # La firma antigua exigia ((byte+4) & 0x30) == 0 y fid < 1024; un fid
        # con el bit 10 puesto (flag del runtime) descartaba el registro.
        rec = record(2, 0x80, descs=(b"\xdf\x03\x70\x00\x05\x04",))
        records = one(animation([rec]))
        self.assertEqual(len(records), 1)
        self.assertEqual(records[0].frame_id, 5)
        self.assertEqual(records[0].fid_flags, 1)
        self.assertEqual(records[0].descriptor_index, 0)
        self.assertEqual(records[0].length, 20)

    def test_second_descriptor_shifts_xflags_and_keeps_bytes(self):
        body = [0] * 10
        body[8] = 0x30            # slots 1 y 2 activos -> 3 descriptores
        rec = record(1, 0x80, body=body,
                     descs=(b"\x00" * 6, b"\x00" * 6, b"\x00" * 6),
                     xflags=0x0020, handlers=b"\xaa\xbb")
        records = one(animation([rec]))
        self.assertEqual(len(records), 1)
        self.assertEqual(records[0].length, 12 + 18 + 2 + 2)
        self.assertEqual(records[0].xflags, 0x0020)
        self.assertEqual(records[0].extra, b"\xaa\xbb")

    def test_descriptor_extra_uses_the_primary_table(self):
        # bits 12-15 del 3er u16 del descriptor 0 = indice 6 de la tabla
        # primaria -> 2 bytes de second_extras antes de los handlers.
        desc = struct.pack("<HHH", 0x03DF, 0x0070, 0x6605)
        rec = record(1, 0x80, descs=(desc,), xflags=0x0020,
                     desc_extras=b"\x11\x22", handlers=b"\x33\x44")
        records = one(animation([rec]))
        self.assertEqual(records[0].descriptor_index, 6)
        self.assertEqual(records[0].descriptor_extras, b"\x11\x22")
        self.assertEqual(records[0].extra, b"\x33\x44")

    def test_boxes_use_two_bytes_of_handler_index_each(self):
        body = [0] * 10
        body[6] = 0x03            # cajas en los slots 0 y 1
        rec = record(1, 0x80, body=body, xflags=0x0000, boxes=2)
        records = one(animation([rec]))
        self.assertEqual([hb.slot for hb in records[0].hitboxes], [0, 1])
        self.assertEqual(records[0].length, 12 + 6 + 2 + 12)

    def test_box_id_folds_the_high_bit_in_slots_0_to_3_only(self):
        # El runtime comparte el byte del id con flags en las cajas 0-3 y lo
        # lee enmascarado (`(word >> 8) & 0x7F`); en 4-5 usa el byte entero.
        body = [0] * 10
        body[6] = 0x3F            # las seis cajas
        ids = [0xCC, 0xDD, 0xEE, 0xFF, 0xCC, 0x80]
        box_bytes = b"".join(bytes([0, box_id, 0, 0, 0, 0]) for box_id in ids)
        records = one(animation([record(1, 0x80, body=body,
                                        box_bytes=box_bytes)]))
        self.assertEqual({hb.slot: hb.box_id for hb in records[0].hitboxes},
                         {0: 0x4C, 1: 0x5D, 2: 0x6E, 3: 0x7F,
                          4: 0xCC, 5: 0x80})

    def test_4000_and_8000_units_chain(self):
        # 0x4000 encadena mientras la 2a u16 de la unidad tenga 0x2000;
        # 0x8000 mientras tenga 0x8000.
        units = (struct.pack("<HH", 0x0001, 0x2000)     # 1a: sigue
                 + struct.pack("<HH", 0x0002, 0x0000)   # 2a: corta
                 + struct.pack("<HH", 0x0003, 0x8000)   # 0x8000: sigue
                 + struct.pack("<HH", 0x0004, 0x0000))  # corta
        rec = record(1, 0x80, xflags=0xC000, units=units)
        records = one(animation([rec]))
        self.assertEqual(records[0].length, 12 + 6 + 2 + len(units))
        records = one(animation([rec]))
        self.assertEqual(len(records), 1)

    def test_payload_that_looks_like_a_record_is_not_a_record(self):
        # La heuristica vieja cortaba el payload en la primera "firma"; el
        # runtime consume las unidades 0x8000 encadenadas (20 B) y sigue.
        units = (struct.pack("<HH", 0x0000, 0x8000)
                 + struct.pack("<HH", 0x0007, 0x8000)    # payload[4] = 0x07
                 + struct.pack("<HH", 0x0000, 0x8000)
                 + struct.pack("<HH", 0x0000, 0x8000)
                 + struct.pack("<HH", 0x0005, 0x0000))  # fid 5 en payload[16]
        self.assertTrue(looks_like_old_signature(units))
        rec = record(1, 0x80, xflags=0x8000, units=units)
        records = one(animation([rec]))
        self.assertEqual(len(records), 1)
        self.assertEqual(records[0].extra, units)
        self.assertEqual(records[0].length, 20 + len(units))

    def test_short_final_tail_is_not_a_record_nor_handler_payload(self):
        # Una cola de menos de 20 B al final de la animacion no cabe como
        # registro y no pertenece a ningun handler: queda fuera de `extra`.
        records = one(animation([record(1, 0x80) + b"\x11\x22"]))
        self.assertEqual(len(records), 1)
        self.assertEqual(records[0].extra, b"")
        self.assertEqual(records[0].length, 20)

    def test_width_tables_match_the_recovered_tool(self):
        from describe_runtime_extra_handlers import HANDLER_WIDTH
        self.assertEqual(tuple(_LOW_NIBBLE_WIDTH),
                         tuple(HANDLER_WIDTH[i] for i in range(16)))
        self.assertEqual(tuple(_LOW_NIBBLE_WIDTH), tuple(LOW_NIBBLE_WIDTH))
        self.assertEqual(tuple(_PRIMARY_WIDTH), tuple(PRIMARY_WIDTH))
        self.assertEqual(len(_PRIMARY_WIDTH), 16)


@unittest.skipUnless(FS.exists() and SIDECARS, "requiere fs_extracted")
class CorpusTests(unittest.TestCase):

    def test_parser_matches_the_runtime_segmenter_in_the_corpus(self):
        """Los offsets y longitudes del parser caen en la tabla de la Sec10."""
        exact = 0
        for sidecar in SIDECARS:
            uni_path = FS / sidecar.name.replace(".mapped.json", "")
            if not uni_path.exists():
                continue
            section = UNIFile.parse(uni_path.read_bytes()).sections[10].data
            parsed = {a.anim_id: a for a in parse_animation_table(section)}
            capacity = struct.unpack_from("<I", section, 0)[0]
            table = [struct.unpack_from("<I", section, 4 * i)[0]
                     for i in range(capacity + 1)]
            limit = len(section)
            for k in range(capacity):
                off = table[k + 1]
                end = table[k + 2] if k + 2 < len(table) else limit
                if end <= off or off < 0x1004 or off >= limit:
                    continue
                end = min(end, limit)
                expected, stop = runtime_records(section, off, end)
                anim = parsed.get(k)
                got = [] if anim is None else anim.records
                self.assertEqual(len(got), len(expected),
                                 f"{uni_path.name} anim {k}")
                for rec, exp in zip(got, expected):
                    self.assertEqual(rec.offset, exp["offset"])
                    self.assertEqual(rec.length, exp["length"])
                    self.assertEqual(rec.duration, exp["duration"])
                    self.assertEqual(rec.flags, exp["flags"])
                    self.assertEqual(rec.frame_id, exp["fid"])
                    self.assertEqual(rec.xflags, exp["xflags"])
                if got:
                    # El ultimo slot de la tabla apunta a veces a datos
                    # truncados por el tamano declarado de la seccion; en ese
                    # caso el ultimo registro declarado sobresale del fin.
                    self.assertGreaterEqual(stop, end,
                                            f"{uni_path.name} anim {k}")
                    if stop == end:
                        exact += 1
        self.assertGreater(exact, 20000)

    def test_mapped_sidecars_stay_in_sync_with_the_parser(self):
        """El sidecar mapeado es el volcado del parser.

        Si el parser cambia sin regenerar `docs/research/uni-mapped/*`, este
        test lo delata (aqui en 3 ficheros representativos; el contraste
        completo contra el runtime lo hace `scripts/audit_sec10_segmentation.py`).
        """
        for name in ("0034_000F.UNI", "0004_0000.UNI", "0030_000D.UNI"):
            sidecar = ROOT / f"docs/research/uni-mapped/{name}.mapped.json"
            uni_path = FS / name
            if not (sidecar.exists() and uni_path.exists()):
                continue
            rows = {a["anim_id"]: a
                    for a in json.loads(sidecar.read_text())["maps"]["sec10"]["animations"]}
            section = UNIFile.parse(uni_path.read_bytes()).sections[10].data
            parsed = {a.anim_id: a for a in parse_animation_table(section)}
            self.assertEqual(sorted(rows), sorted(parsed), name)
            for anim_id, anim in parsed.items():
                row = rows[anim_id]
                self.assertEqual(row["offset"], anim.offset,
                                 f"{name} anim {anim_id}")
                self.assertEqual(row["size"], anim.size,
                                 f"{name} anim {anim_id}")
                self.assertEqual([r["offset"] for r in row["records"]],
                                 [r.offset for r in anim.records],
                                 f"{name} anim {anim_id}")
                self.assertEqual([r["length"] for r in row["records"]],
                                 [r.length for r in anim.records],
                                 f"{name} anim {anim_id}")

    def test_high_box_ids_in_the_file_fold_like_the_runtime(self):
        """Las 49 cajas con id >= 0x80 de los slots 0-1 se leen enmascaradas.

        El fichero guarda el byte crudo (p. ej. 0xCC); el runtime lo enmascara
        al decodificar las cajas 0-3, asi que el parser debe devolver 0x4C.
        """
        cases = [
            ("0012_0004.UNI", 174, 27828, 0x4C),
            ("0020_0008.UNI", 149, 19708, 0x5D),
            ("0020_0008.UNI", 162, 21060, 0x28),
            ("0020_0008.UNI", 170, 24436, 0x32),
            ("0034_000F.UNI", 139, 21148, 0x3C),
            ("0038_0011.UNI", 168, 40260, 0x3E),
        ]
        for name, anim_id, offset, expected in cases:
            path = FS / name
            if not path.exists():
                continue
            section = UNIFile.parse(path.read_bytes()).sections[10].data
            anims = {a.anim_id: a for a in parse_animation_table(section)}
            row = next(r for r in anims[anim_id].records
                       if r.offset == offset)
            self.assertEqual(row.hitboxes[0].box_id, expected,
                             f"{name} anim {anim_id} offset {offset}")

    def test_ralf_anim151_and_150_keep_fid_230(self):
        uni_path = FS / "0034_000F.UNI"
        if not uni_path.exists():
            self.skipTest("requiere fs_extracted/0034_000F.UNI")
        section = UNIFile.parse(uni_path.read_bytes()).sections[10].data
        anims = {a.anim_id: a for a in parse_animation_table(section)}
        self.assertEqual([r.frame_id for r in anims[151].records].count(230), 2)
        self.assertEqual([r.length for r in anims[151].records
                          if r.frame_id == 230], [32, 24])
        self.assertEqual([r.frame_id for r in anims[150].records].count(230), 1)


if __name__ == "__main__":
    unittest.main()
