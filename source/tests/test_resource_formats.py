import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from kofxi_formats import (  # noqa: E402
    decode_dmx_entry, find_pvr_blocks, pack_dmx, parse_dmx, parse_dmo_directory,
    argb1555_palette_bank, pvr_index_plane, replace_argb1555_palette_bank,
    replace_pvr_index_plane,
    maz_argb1555_frame, parse_maz, replace_dmx_entry, replace_maz_argb1555_frame,
    replace_maz_payload,
)
from lz_tool import compress_lzss, decompress_lzss  # noqa: E402


def test_lz_roundtrip_repetitive_and_literals():
    original = bytes(range(256)) + (b"KOFXI" * 100) + bytes(range(64))
    assert decompress_lzss(compress_lzss(original)) == original


def test_real_maz_and_dmx():
    dmx = (ROOT / "fs_extracted/0546_dmoLogo.dmx").read_bytes()
    decoded_maz = decode_dmx_entry(dmx, 0)
    info = parse_maz(decoded_maz)
    assert (info.width, info.height, info.name) == (64, 64, "dlogo_01_adx")
    assert replace_maz_payload(decoded_maz, decoded_maz[info.data_offset:]) == decoded_maz

    entries = parse_dmx(dmx)
    assert len(entries) == 3
    decoded = [decode_dmx_entry(dmx, i) for i in range(3)]
    assert all(decoded)
    changed = replace_dmx_entry(dmx, 0, decoded[0])
    assert len(changed) == len(dmx)
    assert decode_dmx_entry(changed, 0) == decoded[0]


def test_dmx_pack_directory_and_pvr():
    dmx = (ROOT / "fs_extracted/0546_dmoLogo.dmx").read_bytes()
    decoded = [decode_dmx_entry(dmx, i) for i in range(3)]
    rebuilt = pack_dmx([(i, value) for i, value in enumerate(decoded)])
    assert [len(decode_dmx_entry(rebuilt, i)) for i in range(3)] == [len(v) for v in decoded]

    dmo = decompress_lzss((ROOT / "fs_extracted/0547_dmoLogo.lz").read_bytes())
    assert parse_dmo_directory(dmo)[0].name == "dlogo_01_adx.lz"

    pvr = decompress_lzss((ROOT / "fs_extracted/0906_ST_00_GP.lz").read_bytes())
    assert find_pvr_blocks(pvr)


def test_ps_c_index_plane_roundtrip():
    raw = decompress_lzss((ROOT / "fs_extracted/0668_ps_c_00.lz").read_bytes())
    indexes = pvr_index_plane(raw)
    assert len(indexes) == 256 * 256
    assert replace_pvr_index_plane(raw, indexes) == raw


def test_face_palette_banks_roundtrip():
    pal = (ROOT / "fs_extracted/0580_FACE.PAL").read_bytes()
    assert len(pal) == 40 * 256 * 2
    for bank in (0, 6, 39):
        colors = argb1555_palette_bank(pal, bank)
        assert replace_argb1555_palette_bank(pal, bank, colors) == pal


def test_maz_argb1555_twiddle_roundtrip():
    packed = (ROOT / "fs_extracted/0940_win_c_l_00.lz").read_bytes()
    from lz_tool import decompress_lzss
    maz = decompress_lzss(packed)
    linear = maz_argb1555_frame(maz, 0)
    rebuilt = replace_maz_argb1555_frame(maz, 0, linear)
    assert rebuilt == maz
    assert parse_maz(rebuilt).payload_size == parse_maz(maz).payload_size
