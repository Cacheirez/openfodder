"""Bounded private CD32 runtime: exact classic states and effective HD publication.

Input exhaustion is expected to abort this fixture, never a mission PASS.
Only the OS platform label may differ across trace headers; logical rows do not.
"""
import argparse
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time

from compare_gameplay_traces import read_trace, diff_value, META_FIELDS
from ordered_soldier_coverage import report


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def check(a):
    exe, data, candidate, reference, out = (p.resolve() for p in
        (a.exe,a.data,a.candidate,a.reference,a.out))
    assert not out.exists(), 'Preserve every previous run'
    meta, expected = read_trace(reference)
    assert meta['campaign'] == 'Cannon Fodder' and meta['mission'] == meta['phase'] == 1
    assert meta['resource_platform'] == 'Amiga' and len(expected) > 0
    fixture = data/'Tests/Cannon Fodder/m1p1.ofd'
    assert sha(fixture) == meta['replay_sha256']
    manifest = json.loads((candidate/'candidate-manifest.json').read_text())
    assert manifest['density'] == a.density
    out.mkdir(parents=True)
    (out/'traces').mkdir()
    env = {k:v for k,v in os.environ.items() if not k.startswith(('OPENFODDER_','SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    for key in ('PLAYER_CATALOG','ENEMY_CATALOG','BLOOD_CATALOG','BLOOD_DIRECTIONS',
                'PRESENT_MISSION_LAYERS','CAPTURE_SOLDIER','SOLDIER_ORDERED_HYBRID',
                'MISSION_SCREEN_TRANSFORM','MISSION_SCREEN_FIT','TEST_FIRST_PHASE',
                'IMPACT_CATALOG','IMPACT_VARIANTS','ORDERED_COVERAGE','ORDERED_KEYS',
                'HD_DIAGNOSTICS','BLOOD_BIRTH_TRACE','BLOOD_DIRECTION_TRACE','IMPACT_BIRTH_TRACE'):
        env['OPENFODDER_'+key] = '1'
    env.update(OPENFODDER_SOLDIER_HD=str(a.density),
        OPENFODDER_SOLDIER_ORDERED_CLASSIC_ENEMIES='0',
        OPENFODDER_SOLDIER_ORDERED_MANIFEST=str(candidate/'candidate-manifest.json'),
        OPENFODDER_TEST_MISSION_PRESENTATIONS=str(a.presentations),
        OPENFODDER_TRACE_DIR=str(out/'traces'),
        OPENFODDER_TRACE_REPLAY_SHA256=meta['replay_sha256'],
        OPENFODDER_TRACE_SETTINGS_SHA256=meta['settings_sha256'])
    if a.terrain_snapshot:
        terrain_out = out/'terrain-native'
        terrain_out.mkdir()
        env['OPENFODDER_TERRAIN_NATIVE_OUT'] = str(terrain_out)
    if a.terrain_fragment:
        assert manifest['terrain_fragment']['version'] == 1
        env['OPENFODDER_CD32_TERRAIN_FRAGMENT'] = '1'
    if os.name == 'nt':
        env['PATH'] = str(exe.parent)+';'+env.get('PATH','')
        (out/'profile').mkdir()
        env['USERPROFILE'] = str(out/'profile')
    log = out/'engine.log'
    cmd = [str(exe),'--appveyor','--unit-test','--nosound','--window','--amiga',
           '--campaign','Cannon Fodder','--mission','1','--phase','1','--skipbriefing']
    if getattr(a,'audio',False):
        cmd.remove('--nosound')
    if a.alternate_mouse:
        cmd.append('--alternate-mouse')
    if getattr(a,'h4_metrics',False): env['OPENFODDER_H4_METRICS']='1'
    started=time.perf_counter()
    with log.open('w') as stream:
        proc = subprocess.run(cmd,cwd=data,env=env,stdout=stream,
            stderr=subprocess.STDOUT,check=False,timeout=180)
    elapsed=time.perf_counter()-started
    if getattr(a,'audio',False):
        assert 'Audio Device Initialization failed' not in log.read_text(), 'SDL audio stream failed'
    if getattr(a,'h4_metrics',False):
        rows=[json.loads(line.split(': ',1)[1]) for line in log.read_text().splitlines() if line.startswith('H4_SEALED_METRICS: ')]
        assert len(rows)==1,'Expected bounded H4 metrics'
        metrics=rows[0]
        assert not metrics['incomplete'] and metrics['sealed']>0
        assert metrics['retained_between_calls']==metrics['retained_at_exit']==0
        assert metrics['consume']['count']==metrics['seal']['count']*a.presentations
        assert all(metrics[k]['count']==metrics[k]['samples'] for k in ('seal','consume','compose')), 'Metrics sample cap reached'
        (out/'h4-metrics.json').write_text(json.dumps(metrics,indent=2)+'\n')
    (out/'execution.json').write_text(json.dumps(dict(exit_code=proc.returncode,elapsed_seconds=elapsed,
        executable_sha256=sha(exe),manifest_sha256=sha(candidate/'candidate-manifest.json')),indent=2)+'\n')
    trace = out/'traces'/reference.name
    actual_meta, actual = read_trace(trace)
    assert all(meta[k] == actual_meta[k] for k in META_FIELDS if k != 'platform')
    assert actual_meta['platform'] == ('Windows-x64' if os.name == 'nt' else 'Linux-x64')
    mismatch = diff_value(expected,actual,'records')
    assert mismatch is None, mismatch
    final = actual[-1]['state']['game']
    assert final['phase_aborted'] and not final['phase_won']
    assert proc.returncode == (4294967295 if os.name == 'nt' else 255)
    coverage = report([log])
    (out/'coverage.json').write_text(json.dumps(coverage,indent=2)+'\n')
    # A verified zero-command interval has no body to replace. This is not
    # permission to hide missing artwork, incomplete transactions or errors.
    empty_intervals = 0
    for line in log.read_text().splitlines():
        if line.startswith('SOLDIER_ORDERED_RESULT: ') and 'outcome=no-body ' in line:
            row = dict(part.split('=',1) for part in line.split(': ',1)[1].split())
            assert all(int(row[k]) == 0 for k in ('expected','observed','replace','keep','missing'))
            empty_intervals += 1
    assert empty_intervals == coverage['outcomes'].get('no-body',0)
    body = [r for r in coverage['entity_states'] if r['type'] in (0,5)
            and not (r['sheet'] == 0x7c and r['frame'] == 1)]
    if a.presentations == 0:
        assert not coverage['attempts'] and not coverage['published_command_presentations']
    else:
        assert coverage['attempts'] > 0 and coverage['published_command_presentations'] > 0
        assert set(coverage['outcomes']) <= {'published','no-body'}, coverage['outcomes']
        assert coverage['outcomes'].get('published',0) > 0
        assert coverage['unresolved_commands'] == 0
        assert {r['type'] for r in body} == {0,5}
        assert all(r.get('resolution_missing',0) == r.get('resolution_keep',0) == 0 for r in body)
        assert all(r.get('resolution_replace',0) > 0 for r in body)
    reasons = Counter()
    for line in log.read_text().splitlines():
        if line.startswith('SOLDIER_HD_REASON: '):
            reasons[line.split()[1]] += 1
    assert not any('manifest-invalid' in k or 'invalid-resource' in k for k in reasons), reasons
    terrain_rows=[]
    for line in log.read_text().splitlines():
        if line.startswith('TERRAIN_FRAGMENT_RESULT: '):
            terrain_rows.append({k:int(v) for k,v in
                (part.split('=',1) for part in line.split(': ',1)[1].split())})
    if a.terrain_fragment and a.presentations:
        assert len(terrain_rows) == coverage['outcomes']['published']
        assert all(r['applied'] == 1 and r['cropped_classic'] == 0 for r in terrain_rows), terrain_rows[:2]
        assert not any('terrain-' in k for k in reasons), reasons
    else:
        assert not terrain_rows
    summary = dict(schema=1,status='PASS bounded state equivalence/publication; no mission victory or visual acceptance',
        platform=actual_meta['platform'],density=a.density,presentations=a.presentations,
        alternate_mouse=a.alternate_mouse,
        audio_enabled=getattr(a,'audio',False),audio_driver='dummy',
        terrain_fragment=a.terrain_fragment,terrain_applied=sum(r['applied'] for r in terrain_rows),
        terrain_max_total_cells=max((r['cells_total'] for r in terrain_rows),default=0),
        samples=len(actual),exit_code=proc.returncode,outcomes=coverage['outcomes'],
        attempts=coverage['attempts'],published_commands=coverage['published_command_presentations'],
        verified_empty_intervals=empty_intervals,
        unresolved=coverage['unresolved_commands'],
        visible_body_states=len(body),body_replacements=sum(r.get('resolution_replace',0) for r in body),
        body_classic=sum(r.get('resolution_keep',0) for r in body),body_missing=sum(r.get('resolution_missing',0) for r in body),
        hd_reasons=dict(reasons),manifest_sha256=sha(candidate/'candidate-manifest.json'),
        executable_sha256=sha(exe),trace_sha256=sha(trace),reference_sha256=sha(reference),log_sha256=sha(log),
        limits=['Bounded private input probe ends without victory',
                'No water/airborne/independent-shadow gameplay observation inferred',
                'Ordered transaction publication does not erase separately recorded presentation fallback reasons'])
    (out/'result.json').write_text(json.dumps(summary,indent=2)+'\n')
    print('PASS CD32',summary['platform'],str(a.density)+'x','presentations',a.presentations,
          'states',len(actual),'outcomes',summary['outcomes'],'HD commands',summary['published_commands'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('exe','data','candidate','reference','out'):
        parser.add_argument('--'+key,type=Path,required=True)
    parser.add_argument('--density',type=int,choices=(8,12),required=True)
    parser.add_argument('--presentations',type=int,choices=(0,1,5),default=1)
    parser.add_argument('--alternate-mouse',action='store_true')
    parser.add_argument('--audio',action='store_true',help='Exercise native audio with the SDL dummy device; not an audible playback test')
    parser.add_argument('--h4-metrics',action='store_true',help='Require complete bounded seal/consume/composition metrics and no retained input')
    parser.add_argument('--terrain-snapshot',action='store_true',
        help='Export one private native terrain diagnostic when supported by the probe')
    parser.add_argument('--terrain-fragment',action='store_true',
        help='Enable and require effective publication of the single CD32 grass cell')
    check(parser.parse_args())
