"""Correlate actual presentation, lifecycle, loaded identity and input traces."""
import csv,json,tempfile,unittest
from pathlib import Path
from analyze_scr60_trace import analyze

HEADER='kind,ns,duration_ns,epoch,scene,publication,producer,logic,alpha,x,y,a,b'.split(',')
def row(kind,ns,publication=0,epoch=1,scene=7,x=0,a=1,b=None,alpha=.5):
    if b is None:b=3 if kind==1 else 1
    return [kind,ns,1000,epoch,scene,publication,1,1,alpha,x,0,a,b]

class TraceEvidence(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup);self.root=Path(self.tmp.name)
    def fixture(self,rows,dropped=0,closed=True):
        with (self.root/'scroll.csv').open('w',newline='') as f:
            writer=csv.writer(f);writer.writerow(HEADER);writer.writerows(rows)
        with (self.root/'maps.csv').open('w',newline='') as f:
            writer=csv.writer(f);writer.writerow(['ns','scene','edition','map','decoded_map_sha256'])
            writer.writerow([1,7,'Amiga_CD','mapm2','a'*64])
        (self.root/'trace-summary.json').write_text(json.dumps(dict(schema=2,records=len(rows),maps=1,
            dropped=dropped,maps_dropped=0,files_closed_ok=closed)))
    def test_all_presents_not_just_consumer(self):
        rows=[row(1,10_000_000,1),row(2,11_000_000,1),row(1,30_000_000,2,b=2),
              row(1,100_000_000,3,x=1),row(2,101_000_000,3,x=1)]
        self.fixture(rows);r=analyze(self.root)
        self.assertEqual(r['successful_presents'],3)
        self.assertEqual(r['temporal_consumer_presents'],2)
        self.assertEqual(r['all_present_intervals_ms']['maximum'],70)
        self.assertEqual(r['camera_comparable_intervals'],0)
        self.assertIsNone(r['smoothness_pass'])
        self.assertTrue(r['loaded_maps_cd32_only'])
    def test_resets_are_correlated_not_removed_from_global_stats(self):
        self.fixture([row(1,1_000_000,1),row(3,10_000_000),row(5,20_000_000,1,a=0,b=2),row(1,101_000_000,2)])
        r=analyze(self.root)
        self.assertEqual(r['all_present_intervals_ms']['maximum'],100)
        self.assertEqual(r['same_scene_epoch_unmarked_intervals_ms']['count'],0)
        self.assertEqual(r['largest_gaps'][0]['resets'],1)
        self.assertEqual(r['largest_gaps'][0]['input_rejections'],1)
    def test_saturated_buffer_never_complete(self):
        self.fixture([row(1,10,1)],dropped=50)
        self.assertEqual(analyze(self.root)['coverage'],'TRUNCATED_BUFFER')
    def test_orphan_consumer_rejected(self):
        self.fixture([row(2,10,1)])
        with self.assertRaisesRegex(ValueError,'no confirmed'):analyze(self.root)
    def test_partial_flush_rejected(self):
        self.fixture([row(1,10,1)],closed=False)
        with self.assertRaisesRegex(ValueError,'incomplete'):analyze(self.root)
    def test_duplicate_publication_rejected(self):
        self.fixture([row(1,10,1),row(1,20,1)])
        with self.assertRaisesRegex(ValueError,'Duplicate'):analyze(self.root)
    def test_expiry_is_linked_to_real_presented_token(self):
        self.fixture([row(1,10_000_000,1,alpha=20_000_000),row(5,30_000_000,1,a=0,b=2)])
        self.assertEqual(analyze(self.root)['right_input']['expired_token_rejections'],1)
    def test_pause_has_context_even_after_runtime_reset(self):
        self.fixture([row(1,1_000_000,1),row(1,21_000_000,2,b=6),row(1,121_000_000,3,b=6)])
        r=analyze(self.root)
        self.assertEqual(r['all_present_intervals_ms']['maximum'],100)
        self.assertEqual(r['same_scene_epoch_world_intervals_ms']['count'],0)
        self.assertEqual(r['largest_gaps'][0]['input_scene'],3)

if __name__=='__main__':unittest.main()
