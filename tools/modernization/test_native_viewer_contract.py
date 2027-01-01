"""Keep the isolated classic fixtures strict about reviewed viewer additions."""
import unittest
from native_viewer_contract import CHANGES, without_native_viewer


class NativeViewerContractTests(unittest.TestCase):
    def test_exact_reviewed_blocks_and_classic_idempotence(self):
        for path, reviewed, prior, count in CHANGES:
            with self.subTest(path=path, block=reviewed[:60]):
                self.assertEqual(without_native_viewer(reviewed * count), prior * count)
                self.assertEqual(without_native_viewer(prior * count), prior * count)

    def test_changed_block_is_not_silently_removed(self):
        for path, reviewed, prior, count in CHANGES:
            with self.subTest(path=path, block=reviewed[:60]):
                changed = '/* unreviewed change */' + reviewed[1:]
                self.assertNotEqual(without_native_viewer(changed * count), prior * count)

    def test_extra_publication_is_rejected(self):
        for path, reviewed, prior, count in CHANGES:
            with self.subTest(path=path, block=reviewed[:60]):
                with self.assertRaisesRegex(AssertionError, 'count changed'):
                    without_native_viewer(reviewed * (count + 1))
