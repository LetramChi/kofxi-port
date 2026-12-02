import unittest
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from pal_uni_parser import PALFile, UNIFile, render_sprite


class AshSpriteRenderTests(unittest.TestCase):
    def test_first_descriptor_renders_nonempty_sprite(self):
        root = Path(__file__).resolve().parents[1]
        uni = UNIFile.parse((root / "fs_extracted/0004_0000.UNI").read_bytes())
        pal = PALFile.parse((root / "fs_extracted/0003_0000.PAL").read_bytes())
        image = render_sprite(uni.tile_descriptors[0], uni.sections[22].data,
                              pal.palettes[0])
        self.assertEqual(image.size, (80, 112))
        self.assertGreater(sum(1 for pixel in image.getdata() if pixel[3]), 2000)


if __name__ == "__main__":
    unittest.main()
