"""The end-of-phase observer must not hide a change to native game logic."""
import unittest
import subprocess
from pathlib import Path
from native_viewer_contract import CHANGES, without_native_viewer


class RetailCapture(unittest.TestCase):
    def test_existing_reference_and_current_observer_have_same_native_body(self):
        source = (Path(__file__).resolve().parents[2] / 'Source/Fodder.cpp').read_text(encoding='utf-8')
        reviewed, prior = next((r, p) for path, r, p, _ in CHANGES
                               if path == 'Source/Fodder.cpp' and 'sample.active =' in r)
        # Extract the real current function segment, not a second implementation.
        start = source.index('\n        Phase_Loop_Interrupt();')
        tail = reviewed[-128:]
        end = source.index(tail, start) + len(tail)
        current = source[start:end]
        self.assertEqual(without_native_viewer(current), without_native_viewer(reviewed))
        self.assertEqual(without_native_viewer(current), prior)
        self.assertNotEqual(without_native_viewer(current.replace('Phase_Loop_Interrupt();',
                            'Phase_Loop_Interrupt(); tool_RandomGet();')), prior)


    def test_wide_mouse_adapter_preserves_the_previous_native_body(self):
        root = Path(__file__).resolve().parents[2]
        current = (root / 'Source/Mouse.cpp').read_text(encoding='utf-8')
        previous = subprocess.check_output(['git', 'show', '23c31089:Source/Mouse.cpp'], cwd=root).decode('utf-8')
        self.assertEqual(without_native_viewer(current), without_native_viewer(previous))
        changed = current.replace('    const bool wideWorld=', '    tool_RandomGet(); const bool wideWorld=')
        self.assertNotEqual(without_native_viewer(changed), without_native_viewer(previous))


if __name__ == '__main__':
    unittest.main()
