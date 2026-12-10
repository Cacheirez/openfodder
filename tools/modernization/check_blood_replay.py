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


def run(exe, data, candidate, out, first_phase=False, control=False, directions=False, presentations=None, impacts=False, impact_variants=False):
    out.mkdir(parents=True, exist_ok=False)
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
    if directions:
        env.update(OPENFODDER_BLOOD_DIRECTIONS='1', OPENFODDER_BLOOD_BIRTH_TRACE='1')
    if impacts:
        env['OPENFODDER_IMPACT_CATALOG'] = '1'
        env['OPENFODDER_IMPACT_BIRTH_TRACE'] = '1'
    if impact_variants:
        if not impacts:
            raise ValueError('Impact variants require --impacts')
        env['OPENFODDER_IMPACT_VARIANTS'] = '1'
    if presentations is not None:
        env['OPENFODDER_TEST_MISSION_PRESENTATIONS'] = str(presentations)
    campaigns = [('Amiga The One', 'amiga')] if first_phase else [('PC Format', 'pc'), ('Amiga The One', 'amiga')]
    if first_phase:
        env['OPENFODDER_TEST_FIRST_PHASE'] = '1'
    for campaign, name in campaigns:
        folder = out/name
        folder.mkdir()
        trace = folder/'traces'
        trace.mkdir()
        traces.append(trace)
        log = folder/'engine.log'
        logs.append(log)
        env['OPENFODDER_TRACE_DIR'] = str(trace)
        with log.open('w') as stream:
            command = [str(exe), '--appveyor', '--unit-test', '--nosound', '--window', '--alternate-mouse', '--campaign', campaign]
            if first_phase:
                command += ['--mission', '1', '--phase', '2', '--skipbriefing']
            subprocess.run(command, cwd=data, env=env,
                           stdout=stream, stderr=subprocess.STDOUT, timeout=600, check=True)
    baseline_path = ROOT/'tools/modernization/reference-gameplay-v1.json'
    if first_phase:
        reference = json.loads(baseline_path.read_text())
        reference['phases'] = [p for p in reference['phases'] if p['file'] == 'Amiga_The_One_m1_p2.jsonl']
        reference['total_phases'] = 1
        reference['total_samples'] = reference['phases'][0]['samples']
        baseline_path = out/'baseline.json'
        baseline_path.write_text(json.dumps(reference))
    baseline = subprocess.run([sys.executable, str(ROOT/'tools/modernization/check_gameplay_baseline.py'),
        '--baseline', str(baseline_path), '--traces', *map(str, traces)],
        check=True, capture_output=True, text=True)
    coverage = report(logs)
    (out/'coverage.json').write_text(json.dumps(coverage, indent=2)+'\n')
    blood = [s for s in coverage['entity_states'] if s['type'] == 23]
    no_presentations=presentations==0
    if no_presentations and coverage['attempts']:
        raise AssertionError('Zero-presentation run produced a transaction')
    if not no_presentations and (not blood or any(s.get('resolution_missing', 0) or (not control and s.get('resolution_keep', 0)) for s in blood)):
        raise AssertionError('Blood absent or not fully modern in observed replay')
    if not no_presentations and {s['frame'] for s in blood} != {0, 1, 2, 3}:
        raise AssertionError('Not all four blood frames observed')
    outcomes = coverage['outcomes']
    if not control and not no_presentations and set(outcomes) != {'published'}:
        raise AssertionError(f'Unexpected publication outcomes: {outcomes}')
    result = dict(status='CONTROL only; publication limits retained' if control else 'PASS technical; gameplay acceptance pending', h3=baseline.stdout.strip(),
        blood_presentations=sum(s.get('published_presentations', 0) for s in blood),
        blood_states=blood, outcomes=outcomes, executable_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
        logs=[dict(file=str(p), sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in logs])
    impact_states = [s for s in coverage['entity_states'] if s['type'] == 6 and s['sheet'] == 0x96]
    if impacts and not no_presentations:
        assert impact_states and {s['frame'] for s in impact_states} == {0, 1, 2, 3}, 'All impact frames required'
        assert all(not s.get('resolution_keep', 0) and not s.get('resolution_missing', 0) for s in impact_states), 'Impact is not fully HD'
    result['impacts'] = dict(enabled=impacts, states=impact_states,
        published=sum(s.get('published_presentations', 0) for s in impact_states),
        classic=sum(s.get('resolution_keep', 0) for s in impact_states),
        missing=sum(s.get('resolution_missing', 0) for s in impact_states))
    if impacts:
        births, draws = [], []
        for log in logs:
            for line in log.open():
                for prefix, rows in (('IMPACT_BIRTH: ', births), ('IMPACT_VARIANT: ', draws)):
                    if line.startswith(prefix):
                        rows.append({k:int(v) for k,v in (part.split('=') for part in line[len(prefix):].split())})
        if impact_variants:
            assert births and {b['variant'] for b in births} == {0, 1}, 'Both logical impact choices required'
        stable = {}
        for draw in draws:
            assert stable.setdefault((draw['slot'], draw['generation']), draw['variant']) == draw['variant'], 'Impact cycle changed within effect'
        if impact_variants and not no_presentations:
            assert all(any(d['variant'] == v and d['frame'] == f for d in draws) for v in (0,1) for f in range(4)), 'Every frame of both impact cycles required'
        if not impact_variants or no_presentations:
            assert not draws, 'Unexpected impact variant publications'
        (out/'impact-births.json').write_text(json.dumps(births, indent=2)+'\n')
        result['impact_variants'] = dict(enabled=impact_variants, births=len(births),
            A=sum(b['variant'] == 0 for b in births), B=sum(b['variant'] == 1 for b in births),
            draws=len(draws), stable_effects=len(stable),
            births_sha256=hashlib.sha256(json.dumps(births, sort_keys=True).encode()).hexdigest())
    if directions:
        births, draws = [], []
        for log in logs:
            for line in log.open():
                for prefix, rows in (('BLOOD_BIRTH: ', births), ('BLOOD_DIRECTION: ', draws)):
                    if line.startswith(prefix):
                        rows.append({k:int(v) for k,v in (part.split('=') for part in line[len(prefix):].split())})
        assert births and {r['direction'] for r in births}=={0,1}, 'Both birth directions required'
        stable={}
        for row in draws:
            key=(row['slot'],row['generation'])
            assert stable.setdefault(key,row['direction'])==row['direction'], 'Direction changed within an effect'
        if not no_presentations:
            assert draws and {r['direction'] for r in draws}=={0,1}, 'Both drawn directions required'
            assert all(any(r['direction']==d and r['frame']==f for r in draws) for d in (0,1) for f in range(4))
        (out/'births.json').write_text(json.dumps(births,indent=2)+'\n')
        result['directions']=dict(births=len(births),right=sum(r['direction']==0 for r in births),left=sum(r['direction']==1 for r in births),
            draw_records=len(draws),stable_drawn_effects=len(stable),births_sha256=hashlib.sha256(json.dumps(births,sort_keys=True).encode()).hexdigest(),presentations=presentations)
        if no_presentations:result['status']='PASS logical baseline and birth stability only; no HD publication exercised'
    (out/'result.json').write_text(json.dumps(result, indent=2)+'\n')
    summary = {k: v for k, v in result.items() if k not in ('blood_states', 'logs', 'impacts')}
    summary['impacts'] = {k: v for k, v in result['impacts'].items() if k != 'states'}
    print(json.dumps(summary))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'candidate', 'out'):
        p.add_argument('--'+key, type=Path, required=True)
    p.add_argument('--first-phase', action='store_true', help='Qualified review scene M1P2 only')
    p.add_argument('--control', action='store_true', help='Unmodified previous executable; preserve all outcomes without claiming modern blood')
    p.add_argument('--directions', action='store_true')
    p.add_argument('--impacts', action='store_true')
    p.add_argument('--impact-variants', action='store_true')
    p.add_argument('--presentations', type=int, choices=(0,1,5))
    a = p.parse_args()
    run(a.exe.resolve(), a.data.resolve(), a.candidate.resolve(), a.out.resolve(), a.first_phase, a.control, a.directions, a.presentations, a.impacts, a.impact_variants)
