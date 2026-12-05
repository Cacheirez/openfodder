"""Reject conflation of PC/Amiga layouts and same-density replacements."""
import unittest
from export_enemy_blue import placement_for_asset
from register_enemy_blue import replacement_for_asset


class NativeBlueExportTests(unittest.TestCase):
    def setUp(self):
        self.plan = dict(placements_by_format={'0': dict(x=3, y=0, width=9, height=14),
                                               '1': dict(x=3, y=1, width=7, height=11)})
        self.pc = dict(id='pc', density=12, width=16, height=14, native_formats=[0])
        self.amiga = dict(id='amiga', density=12, width=16, height=14, native_formats=[1])

    def test_native_boxes_remain_distinct(self):
        self.assertEqual(placement_for_asset(self.plan, self.pc)['height'], 14)
        self.assertEqual(placement_for_asset(self.plan, self.amiga)['height'], 11)
        self.assertEqual(placement_for_asset(self.plan, self.amiga)['y'], 1)

    def test_missing_or_shared_native_tag_rejected(self):
        for formats in (None, [], [0, 1], [2]):
            with self.assertRaises(AssertionError):
                placement_for_asset(self.plan, {**self.pc, 'native_formats': formats})

    def test_same_density_does_not_select_other_format(self):
        self.assertEqual(replacement_for_asset(self.amiga, [self.pc, self.amiga]), self.amiga)
        with self.assertRaises(AssertionError):
            replacement_for_asset(self.amiga, [self.pc])

    def test_ambiguous_preview_ids_rejected(self):
        old = dict(id='original', density=12, width=16, height=14)
        with self.assertRaises(AssertionError):
            replacement_for_asset(old, [{**old, 'id': 'a'}, {**old, 'id': 'b'}])


if __name__ == '__main__':
    unittest.main()
