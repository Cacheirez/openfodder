"""Measure the qualified blue candidate using the existing Source-a192 native probe."""
import argparse
import hashlib
import json
import os
import re
import subprocess
from pathlib import Path
from ordered_soldier_coverage import report


def run(workspace, platform, candidate_name='enemy-blue-technical-v1'):
    repo = Path(__file__).resolve().parents[2]
    linux = platform == 'linux'
    prefix = '/mnt/c' if linux else 'C:'
    data = Path(prefix+'/Users/migue/.codex/visualizations/2026/11/14/01a1d961-42c0-7db0-bad9-4e57f50d84bc/replay-data')
    exe = workspace/('enemy-leader-probe-linux-build/native_probe' if linux else 'enemy-leader-probe-build/Release/native_probe.exe')
    assert Path(candidate_name).name==candidate_name
    out = workspace/candidate_name/f'replay-{platform}'
    out.mkdir(); trace = out/'traces'; trace.mkdir(); snap = out/'snapshots'; snap.mkdir()
    env = {k:v for k,v in os.environ.items() if not k.startswith(('OPENFODDER_', 'SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', SDL_RENDER_DRIVER='software')
    if linux: env['LD_LIBRARY_PATH'] = '/root/openfodder-d3-linux/sdl-build'
    else: env['PATH'] = str(data)+';'+env['PATH']
    env.update(OPENFODDER_PLAYER_CATALOG='1', OPENFODDER_ENEMY_CATALOG='1', OPENFODDER_TRACE_DIR=str(trace),
        OPENFODDER_TEST_FIRST_PHASE='1', OPENFODDER_PRESENT_MISSION_LAYERS='1', OPENFODDER_CAPTURE_SOLDIER='1',
        OPENFODDER_SOLDIER_HD='12', OPENFODDER_SOLDIER_ORDERED_HYBRID='1', OPENFODDER_SOLDIER_ORDERED_CLASSIC_ENEMIES='0',
        OPENFODDER_MISSION_SCREEN_TRANSFORM='1', OPENFODDER_MISSION_SCREEN_FIT='1',
        OPENFODDER_SOLDIER_ORDERED_MANIFEST=str(workspace/candidate_name/'12x/candidate-manifest.json'),
        OPENFODDER_ORDERED_COVERAGE='1', OPENFODDER_ORDERED_KEYS='1', OPENFODDER_HD_DIAGNOSTICS='1',
        OPENFODDER_NATIVE_WALK_OUT=str(snap))
    with (out/'engine.log').open('w') as log:
        subprocess.run([str(exe), '--appveyor', '--unit-test', '--nosound', '--window', '--alternate-mouse',
            '--campaign', 'Amiga The One', '--mission', '1', '--phase', '2', '--skipbriefing'],
            cwd=data, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=240, check=True)
    entry = next(x for x in json.loads((repo/'tools/modernization/reference-gameplay-v1.json').read_text())['phases']
                 if x['file'] == 'Amiga_The_One_m1_p2.jsonl')
    payload = (trace/entry['file']).read_bytes().replace(b'\r\n', b'\n').split(b'\n', 1)[1]
    assert payload.count(b'\n') == entry['samples'] and hashlib.sha256(payload).hexdigest() == entry['logical_sha256']
    coverage = report([out/'engine.log'])
    (out/'coverage.json').write_text(json.dumps(coverage, indent=2)+'\n')
    assert coverage['outcomes'] == {'published': 4635}
    assert not any(x.get('resolution_missing', 0) for x in coverage['entity_states'])
    keeps = [x for x in coverage['entity_states'] if x['type'] == 5 and x.get('resolution_keep', 0)]
    assert sum(x['resolution_keep'] for x in keeps) == 171
    native = json.loads((workspace/candidate_name/'12x/native-evidence.json').read_text())
    assert all(x['sheet'] == 0x7c and x['frame'] == 1 and any(n['type'] == 5 and n['sheet'] == x['sheet']
        and n['frame'] == x['frame'] and n['no_write'] for n in native) for x in keeps)
    reasons = re.findall(r'^SOLDIER_HD_REASON: (\S+) density=(8|12)$', (out/'engine.log').read_text(), re.M)
    assert len(reasons) == 3 and {r for r,d in reasons} == {'missing-audit-interval', 'black-palette', 'ordered-published'}
    metrics = {}
    for actor in (0, 5, 22, 36, 106):
        rows = [x for x in coverage['entity_states'] if x['type'] == actor]
        metrics[str(actor)] = dict(states=len(rows), modern=sum(x.get('published_presentations', 0) for x in rows),
            classic=sum(x.get('resolution_keep', 0) for x in rows), missing=sum(x.get('resolution_missing', 0) for x in rows))
    assert metrics == json.loads((workspace/f'enemy-leader-replay-{platform}/actor-metrics.json').read_text())
    result = dict(platform=platform, logical_states=entry['samples'], hd_publications=4635,
        actor_metrics=metrics, empty_marker_keeps=171, visible_classic_enemy_bodies=0,
        limitations=['GuardDC, rocket36 and leader106 not observed; composition qualification is separate',
                     'Technical replay, not visual/gameplay acceptance'],
        executable_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
        coverage_sha256=hashlib.sha256((out/'coverage.json').read_bytes()).hexdigest(),
        engine_log_sha256=hashlib.sha256((out/'engine.log').read_bytes()).hexdigest())
    swims=[x for x in coverage['entity_states'] if (x['type']==0 and 0x18<=x['sheet']<=0x1f) or (x['type']==5 and 0x5a<=x['sheet']<=0x61)]
    result['swimming']=dict(observed_states=len(swims),published_presentations=sum(x.get('published_presentations',0) for x in swims),
        classic=sum(x.get('resolution_keep',0) for x in swims),missing=sum(x.get('resolution_missing',0) for x in swims),
        slots=sorted({(x['type'],x['sheet'],x['frame']) for x in swims}))
    (out/'result.json').write_text(json.dumps(result, indent=2)+'\n')
    return result


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--workspace', type=Path, required=True)
    p.add_argument('--platform', choices=('win', 'linux'), required=True)
    p.add_argument('--candidate', default='enemy-blue-technical-v1')
    a = p.parse_args()
    print(json.dumps(run(a.workspace, a.platform, a.candidate)))
