"""Evidence boundaries for SCR60 offline cadence analysis."""
import tempfile
from pathlib import Path
import unittest
from analyze_scr60_scroll import analyze


class CadenceEvidence(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)

    def probe(self, frames, events=""):
        rows = []
        for t, epoch, x in frames:
            rows.extend([f"visual,{t},2000000,0.5,{x},0", f"epoch,{t},0,{epoch},0,0"])
        (self.root/"cost.csv").write_text("\n".join(rows)+"\n")
        (self.root/"events.csv").write_text(events)
        return analyze(probe=self.root)

    def test_epoch_and_pause_gaps_are_separate(self):
        r = self.probe([(0,1,0),(20_000_000,1,1),(200_000_000,2,2),
                        (400_000_000,2,2),(420_000_000,2,3)],
                       "pause,300000000,1,3,1\n")['cadence']
        self.assertEqual(r['temporal_stream_intervals']['count'], 2)
        self.assertEqual(r['temporal_stream_intervals']['maximum'], 20)
        self.assertEqual(r['lifecycle_crossing_intervals']['count'], 2)
        self.assertEqual(r['planned_camera_changes'], 2)

    def test_repeated_camera_and_long_gap_not_smoothness_pass(self):
        r = self.probe([(0,1,3),(20_000_000,1,3),(100_000_000,1,4)])
        self.assertEqual(r['cadence']['planned_camera_equal'], 1)
        self.assertEqual(r['cadence']['temporal_gaps_over_50_ms'], 1)
        self.assertIsNone(r['smoothness_pass'])

    def test_counters_cannot_reconstruct_cadence(self):
        log = self.root/'engine.log'
        log.write_text('SCR60_RUNTIME: observed=4 published=12 visual=10 failures=0\n')
        r = analyze(engine_log=log)
        self.assertFalse(r['cadence']['measured'])
        self.assertEqual(r['review_log']['totals']['published'], 12)

    def test_missing_epoch_rejected(self):
        (self.root/'cost.csv').write_text('visual,10,1,0.5,0,0\n')
        (self.root/'events.csv').write_text('')
        with self.assertRaisesRegex(ValueError, 'Truncated'):
            analyze(probe=self.root)

    def test_time_reversal_rejected(self):
        with self.assertRaisesRegex(ValueError, 'Non-increasing'):
            self.probe([(20,1,0),(10,1,1)])

    def test_nonfinite_rejected(self):
        (self.root/'cost.csv').write_text('visual,10,1,0.5,nan,0\n')
        (self.root/'events.csv').write_text('')
        with self.assertRaisesRegex(ValueError, 'Non-finite'):
            analyze(probe=self.root)


if __name__ == '__main__':
    unittest.main()
