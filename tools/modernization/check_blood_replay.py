"""Run both H3 campaigns with opt-in blood and measure actual ordered publications."""
import argparse
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path
from ordered_soldier_coverage import report

ROOT = Path(__file__).resolve().parents[2]


def run(exe, data, candidate, out):
    out.mkdir(parents=True, exist_ok=False)
    results = []
    traces, logs = [], []
    env = {k: v for k, v in os.environ.items() if not k.startswith(('OPENFODDER_', 'SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', SDL_RENDER_DRIVER='software',
               OPENFODDER_PLAYER_CATALOG='1', OPENFODDER_ENEMY_CATALOG='1', OPENFODDER_BLOOD_CATALOG='1',
               OPENFODDER_PRESENT_MISSION_LAYERS='1', OPENFODDER_CAPTURE_SOLDIER='1',
               OPENFODDER_SOLDIER_HD='12', OPENFODDER_SOLDIER_ORDERED_HYBRID='1',
               OPENFODDER_SOLDIER_ORDERED_CLASSIC_ENEMIES='0', OPENFODDER_MISSION_SCREEN_TRANSFORM='1',
               OPENFODDER_MISSION_SCREEN_FIT='1', OPENFODDER_SOLDIER_ORDERED_MANIFEST=str(candidate/'candidate-manifest.json'),
               OPENFODDER_ORDERED_COVERAGE='1', OPENFODDER_ORDERED_KEYS='1', OPENFODDER_HD_DIAGNOSTICS='1')
    if os.name == 'nt':
        env['PATH'] = str(data)+';'+env.get('PATH', '')
    for campaign, name in (('PC Format', 'pc'), ('Amiga The One', 'amiga')):
        folder = out/name
        folder.mkdir()
        trace = folder/'traces'
        trace.mkdir()
        traces.append(trace)
        log = folder/'engine.log'
        logs.append(log)
        env['OPENFODDER_TRACE_DIR'] = str(trace)
        with log.open('w') as stream:
            subprocess.run([str(exe), '--appveyor', '--unit-test', '--nosound', '--window',
                            '--alternate-mouse', '--campaign', campaign], cwd=data, env=env,
                           stdout=stream, stderr=subprocess.STDOUT, timeout=600, check=True)
    baseline = subprocess.run([sys.executable, str(ROOT/'tools/modernization/check_gameplay_baseline.py'),
        '--baseline', str(ROOT/'tools/modernization/reference-gameplay-v1.json'), '--traces', *map(str, traces)],
        check=True, capture_output=True, text=True)
    coverage = report(logs)
    (out/'coverage.json').write_text(json.dumps(coverage, indent=2)+'\n')
    blood = [s for s in coverage['entity_states'] if s['type'] == 23]
    if not blood or any(s.get('resolution_missing', 0) or s.get('resolution_keep', 0) for s in blood):
        raise AssertionError('Blood absent or not fully modern in observed replay')
    if {s['frame'] for s in blood} != {0, 1, 2, 3}:
        raise AssertionError('Not all four blood frames observed')
    outcomes = coverage['outcomes']
    if set(outcomes) != {'published'}:
        raise AssertionError(f'Unexpected publication outcomes: {outcomes}')
    result = dict(status='PASS technical; gameplay acceptance pending', h3=baseline.stdout.strip(),
        blood_presentations=sum(s.get('published_presentations', 0) for s in blood),
        blood_states=blood, outcomes=outcomes, executable_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
        logs=[dict(file=str(p), sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in logs])
    (out/'result.json').write_text(json.dumps(result, indent=2)+'\n')
    print(json.dumps({k: v for k, v in result.items() if k not in ('blood_states', 'logs')}))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'candidate', 'out'):
        p.add_argument('--'+key, type=Path, required=True)
    a = p.parse_args()
    run(a.exe.resolve(), a.data.resolve(), a.candidate.resolve(), a.out.resolve())
