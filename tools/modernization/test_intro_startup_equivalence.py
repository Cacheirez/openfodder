"""The CD32 exception must never hide a changed classic palette caller."""
from pathlib import Path
import subprocess
import unittest
from check_surface_draw_equivalence import CD32_STARTUP, canonical_intro_startup


class IntroStartupEquivalenceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        root = Path(__file__).resolve().parents[2]
        cls.current = (root / 'Source/Intro.cpp').read_text(encoding='utf-8')
        cls.original = subprocess.check_output(
            ['git', 'show', '5e6a4f3834a0a491468ea659f45f8e5f4fb785a8:Source/Intro.cpp'],
            cwd=root, text=True, encoding='utf-8')

    def gate(self, source):
        self.assertEqual(canonical_intro_startup(source), self.original)

    def test_only_reviewed_startup_differs(self):
        self.gate(self.current)

    def test_guard_and_return_mutations_reject(self):
        for before, after in [('== "Amiga_CD"', '== "Amiga"'),
                              ('mOpenFodder_Intro_Done = true;', 'mOpenFodder_Intro_Done = false;'),
                              ('\t\treturn;\n', '\t\tMusic_Play(0);\n')]:
            with self.subTest(change=after), self.assertRaises(AssertionError):
                self.gate(self.current.replace(before, after, 1))

    def test_effect_inserted_in_exception_rejects(self):
        with self.assertRaises(AssertionError):
            self.gate(self.current.replace('\t\treturn;\n', '\t\tmSurface->Restore();\n\t\treturn;\n', 1))

    def test_duplicate_or_moved_exception_rejects(self):
        for mutated in [self.current.replace(CD32_STARTUP, CD32_STARTUP * 2, 1),
                        self.current.replace(CD32_STARTUP, '', 1) + CD32_STARTUP]:
            with self.subTest(source=mutated[-40:]), self.assertRaises(AssertionError):
                self.gate(mutated)

    def test_original_fade_and_title_mutations_reject(self):
        for before, after in [('->palette_FadeTowardNew();', '->palette_SetToBlack();'),
                              ('Music_Play(CANNON_BASED(16, 20));', 'Music_Play(0);'),
                              ('ShowImage_ForDuration("cftitle",', 'ShowImage_ForDuration("virgpres",')]:
            self.assertIn(before, self.current)
            with self.subTest(change=after), self.assertRaises(AssertionError):
                self.gate(self.current.replace(before, after, 1))


if __name__ == '__main__':
    unittest.main()
