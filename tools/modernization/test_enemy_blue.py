"""Pixel invariants for the reversible uniform-only enemy revision."""
import unittest
from PIL import Image
from prepare_enemy_blue import recolour, masks


class BlueUniformTests(unittest.TestCase):
    def setUp(self):
        self.source = Image.new('RGBA', (8, 8), (110, 108, 94, 173))
        self.config = dict(helmet=[[(0, 0), (7, 0), (7, 3), (0, 3)]],
            textile=[[(0, 2), (7, 2), (7, 7), (0, 7)]],
            protected_polygons=[[(3, 3), (4, 3), (4, 4), (3, 4)]])

    def test_exact_alpha_and_protection_even_for_uniform_coloured_control(self):
        revised, _, evidence = recolour(self.source, self.config)
        self.assertEqual(self.source.getchannel('A').tobytes(), revised.getchannel('A').tobytes())
        self.assertEqual(revised.getpixel((3, 3)), self.source.getpixel((3, 3)))
        self.assertNotEqual(revised.getpixel((1, 1)), self.source.getpixel((1, 1)))
        self.assertTrue(evidence['outside_mask_identical'])

    def test_overlapping_regions_do_not_repaint_helmet(self):
        selected, _ = masks(self.source, self.config)
        self.assertEqual(selected['textile'].getpixel((1, 2)), 0)
        self.assertGreater(selected['helmet'].getpixel((1, 2)), 0)

    def test_skin_leather_weapon_and_transparent_noise_remain_exact(self):
        colours = [(220, 150, 100, 255), (110, 65, 50, 255),
                   (100, 92, 96, 255), (110, 108, 94, 8)]
        for x, colour in enumerate(colours):
            self.source.putpixel((x, 6), colour)
        revised, _, _ = recolour(self.source, self.config)
        for x, colour in enumerate(colours):
            self.assertEqual(revised.getpixel((x, 6)), colour)

    def test_warm_olive_override_preserves_an_explicit_guard(self):
        self.source = Image.new('RGBA', (8, 8), (132, 118, 102, 253))
        self.config['hue_gate'] = [16, 20, 55, 68]
        selected, _ = masks(self.source, self.config)
        self.assertEqual(selected['textile'].getpixel((1, 6)), 255)
        revised, _, _ = recolour(self.source, self.config)
        self.assertEqual(revised.getpixel((3, 3)), self.source.getpixel((3, 3)))
        self.assertGreater(revised.getpixel((1, 6))[2], revised.getpixel((1, 6))[0])


if __name__ == '__main__':
    unittest.main()
