"""Focused M1P2/M1P3 qualification of a private unchanged-art candidate."""
import argparse
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path
from ordered_soldier_coverage import report

ROOT=Path(__file__).resolve().parents[2]


def run(a):
    a.out.mkdir(parents=True,exist_ok=False);(a.out/'traces').mkdir()
    env={k:v for k,v in os.environ.items() if not k.startswith(('OPENFODDER_','SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    for k in ('PLAYER_CATALOG','ENEMY_CATALOG','BLOOD_CATALOG','BLOOD_DIRECTIONS',
              'PRESENT_MISSION_LAYERS','CAPTURE_SOLDIER','SOLDIER_ORDERED_HYBRID',
              'MISSION_SCREEN_TRANSFORM','MISSION_SCREEN_FIT','TEST_FIRST_PHASE',
              'IMPACT_CATALOG','ORDERED_COVERAGE','ORDERED_KEYS','HD_DIAGNOSTICS',
              'BLOOD_BIRTH_TRACE','BLOOD_DIRECTION_TRACE','IMPACT_BIRTH_TRACE'):
        env['OPENFODDER_'+k]='1'
    env.update(OPENFODDER_SOLDIER_HD=str(a.density),OPENFODDER_SOLDIER_ORDERED_CLASSIC_ENEMIES='0',
        OPENFODDER_SOLDIER_ORDERED_MANIFEST=str(a.candidate.resolve()/'candidate-manifest.json'),
        OPENFODDER_IMPACT_VARIANTS='0' if a.variants_off else '1',
        OPENFODDER_TRACE_DIR=str(a.out.resolve()/'traces'))
    if a.presentations is not None:env['OPENFODDER_TEST_MISSION_PRESENTATIONS']=str(a.presentations)
    if os.name=='nt':env['PATH']=str(a.data.resolve())+';'+env.get('PATH','')
    log=a.out/'engine.log'
    with log.open('w') as stream:
        subprocess.run([str(a.exe.resolve()),'--appveyor','--unit-test','--nosound','--window',
            '--alternate-mouse','--campaign','Amiga The One','--mission','1','--phase',str(a.phase),
            '--skipbriefing'],cwd=a.data.resolve(),env=env,stdout=stream,stderr=subprocess.STDOUT,check=True,timeout=600)
    baseline=json.loads((ROOT/'tools/modernization/reference-gameplay-v1.json').read_text())
    baseline['phases']=[p for p in baseline['phases'] if p['file']==f'Amiga_The_One_m1_p{a.phase}.jsonl']
    assert len(baseline['phases'])==1
    baseline['total_phases']=1;baseline['total_samples']=baseline['phases'][0]['samples']
    path=a.out/'baseline.json';path.write_text(json.dumps(baseline))
    result=subprocess.run([sys.executable,str(ROOT/'tools/modernization/check_gameplay_baseline.py'),
        '--baseline',str(path),'--traces',str(a.out/'traces')],check=True,capture_output=True,text=True)
    coverage=report([log]);(a.out/'coverage.json').write_text(json.dumps(coverage,indent=2)+'\n')
    if a.presentations==0:
        assert not coverage['attempts'] and not coverage['published_command_presentations']
    else:
        assert set(coverage['outcomes'])=={'published'},coverage['outcomes']
        assert not coverage['unresolved_commands']
        effects=[s for s in coverage['entity_states'] if s['type'] in (6,23) and s['sheet']==150]
        assert effects and all(not s.get('resolution_missing',0) and not s.get('resolution_keep',0) for s in effects)
        assert not any(s.get('resolution_missing',0) for s in coverage['entity_states'])
    records={p:[] for p in ('IMPACT_BIRTH','IMPACT_VARIANT','BLOOD_BIRTH','BLOOD_DIRECTION')}
    for line in log.open():
        for prefix,rows in records.items():
            if line.startswith(prefix+': '):rows.append({k:int(v) for k,v in (p.split('=') for p in line.split(': ',1)[1].split())})
    stable={}
    for row in records['IMPACT_VARIANT']:
        assert stable.setdefault((row['slot'],row['generation']),row['variant'])==row['variant']
    if a.variants_off:assert not records['IMPACT_VARIANT']
    output=dict(status='PASS technical; gameplay review pending',phase=a.phase,density=a.density,
        presentations=a.presentations,variants=not a.variants_off,h3=result.stdout.strip(),
        outcomes=coverage['outcomes'],unresolved=coverage['unresolved_commands'],
        published_commands=coverage['published_command_presentations'],
        manifest_sha256=hashlib.sha256((a.candidate/'candidate-manifest.json').read_bytes()).hexdigest(),
        executable_sha256=hashlib.sha256(a.exe.read_bytes()).hexdigest(),
        log_sha256=hashlib.sha256(log.read_bytes()).hexdigest(),
        record_counts={k:len(v) for k,v in records.items()},
        births_sha256={k:hashlib.sha256(json.dumps(v,sort_keys=True).encode()).hexdigest()
                       for k,v in records.items() if k.endswith('BIRTH')},stable_impact_effects=len(stable))
    (a.out/'result.json').write_text(json.dumps(output,indent=2)+'\n')
    print('PASS M1P'+str(a.phase),str(a.density)+'x',output['h3'],output['outcomes'])


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('exe','data','candidate','out'):p.add_argument('--'+k,type=Path,required=True)
    p.add_argument('--phase',type=int,choices=(2,3),required=True)
    p.add_argument('--density',type=int,choices=(8,12),default=12)
    p.add_argument('--presentations',type=int,choices=(0,1,5))
    p.add_argument('--variants-off',action='store_true')
    run(p.parse_args())
