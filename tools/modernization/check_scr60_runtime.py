"""Bounded SCR60 retained-capture control against an existing private CD32 trace.

No new reference, art or signatures. Exit from exhausted input is not a victory.
"""
import argparse
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess
import time
from compare_gameplay_traces import read_trace, diff_value, META_FIELDS


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def check(a):
    exe,data,reference,out=(p.resolve() for p in (a.exe,a.data,a.reference,a.out))
    analyse=getattr(a,'analyse_existing',False)
    if (out.exists() and not analyse) or out.is_relative_to(data):
        raise ValueError('preserve old runs and private data')
    meta,expected=read_trace(reference)
    replay=data/'Tests/Cannon Fodder/m1p1.ofd'
    if sha(replay)!=meta['replay_sha256']:
        raise ValueError('private replay identity')
    if not analyse:
        out.mkdir(parents=True);(out/'traces').mkdir();(out/'profile').mkdir()
    env={k:v for k,v in os.environ.items() if not k.startswith(('OPENFODDER_','SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',
               OPENFODDER_PRESENT_MISSION_LAYERS='1',OPENFODDER_CAPTURE_SOLDIER='1',
               OPENFODDER_TEST_FIRST_PHASE='1',OPENFODDER_H4_METRICS='1',
               OPENFODDER_TEST_MISSION_PRESENTATIONS=str(a.presentations),
               OPENFODDER_MISSION_SCREEN_TRANSFORM='1',OPENFODDER_MISSION_SCREEN_FIT='1',
               OPENFODDER_TRACE_DIR=str(out/'traces'),
               OPENFODDER_TRACE_REPLAY_SHA256=meta['replay_sha256'],
               OPENFODDER_TRACE_SETTINGS_SHA256=meta['settings_sha256'])
    if not a.off:
        env.update(OPENFODDER_SCR60_RETAIN='1',OPENFODDER_SCR60_VALIDATE='1')
    if getattr(a,'classic',False):
        if not a.off or a.candidate:raise ValueError('independent classic requires OFF without HD candidate')
        env.pop('OPENFODDER_PRESENT_MISSION_LAYERS',None);env.pop('OPENFODDER_CAPTURE_SOLDIER',None)
    scope_enabled=bool(getattr(a,'visual_scope',False))
    if scope_enabled:
        if a.off:raise ValueError('scope control requires retained capture')
        env['OPENFODDER_SCR60_VISUAL']='1'
    if getattr(a,'shader',None):
        if not scope_enabled:raise ValueError('shader control requires visual scope')
        env.pop('SDL_VIDEODRIVER',None);env.pop('SDL_RENDER_DRIVER',None)
        env['OPENFODDER_SCR60_SHADER']=a.shader
    if getattr(a,'candidate',None):
        candidate=a.candidate.resolve();manifest=json.loads((candidate/'candidate-manifest.json').read_text())
        for key in ('PLAYER_CATALOG','ENEMY_CATALOG','BLOOD_CATALOG','BLOOD_DIRECTIONS','IMPACT_CATALOG','IMPACT_VARIANTS','SOLDIER_ORDERED_HYBRID'):
            env['OPENFODDER_'+key]='1'
        env.update(OPENFODDER_SOLDIER_HD=str(manifest['density']),
            OPENFODDER_SOLDIER_ORDERED_MANIFEST=str(candidate/'candidate-manifest.json'))
    fault=getattr(a,'fault',None)
    if fault:
        if a.off or not scope_enabled or not a.candidate:raise ValueError('fault requires temporal candidate')
        if fault=='manifest':
            broken=out/'broken-manifest.json';broken.write_text('{')
            env['OPENFODDER_SOLDIER_ORDERED_MANIFEST']=str(broken)
        else:env['SCR60_TEST_FAULT']=fault # Private SDL observer only, never production Source.
    if os.name=='nt':
        env['USERPROFILE']=str(out/'profile');env['PATH']=str(exe.parent)+';'+env.get('PATH','')
    cmd=[str(exe),'--appveyor','--unit-test','--nosound','--window','--amiga',
         '--campaign','Cannon Fodder','--mission','1','--phase','1','--skipbriefing','--alternate-mouse']
    if getattr(a,'audio',False):cmd.remove('--nosound')
    if analyse:
        execution=json.loads((out/'execution.json').read_text())
        if execution['executable_sha256']!=sha(exe) or execution['reference_sha256']!=sha(reference):
            raise ValueError('existing execution identity changed')
    else:
        started=time.monotonic()
        with (out/'engine.log').open('w') as stream:
            proc=subprocess.run(cmd,cwd=data,env=env,stdout=stream,stderr=subprocess.STDOUT,timeout=240)
        execution=dict(exit_code=proc.returncode,elapsed_s=time.monotonic()-started,
                       executable_sha256=sha(exe),reference_sha256=sha(reference))
        (out/'execution.json').write_text(json.dumps(execution,indent=2)+'\n')
    logs=(out/'engine.log').read_text(errors='replace')
    # A fail gets its own execution record before any assertion, not a PASS report.
    actual_meta,actual=read_trace(out/'traces'/reference.name)
    if any(actual_meta[k]!=meta[k] for k in META_FIELDS if k!='platform'):
        raise ValueError('trace metadata')
    difference=diff_value(expected,actual,'records')
    if difference is not None:
        raise ValueError(str(difference)[:600])
    final=actual[-1]['state']['game']
    if not final['phase_aborted'] or final['phase_won']:
        raise ValueError('bounded input-exhaustion control changed')
    if not a.off and 'SCR60_RETAIN_VALIDATE: native endpoint verified' not in logs:
        raise ValueError('no retained endpoint validation')
    if 'SCR60 retained native endpoint differs' in logs:
        raise ValueError('native endpoint mismatch')
    metrics=[json.loads(line.split(': ',1)[1]) for line in logs.splitlines() if line.startswith('H4_SEALED_METRICS: ')]
    if len(metrics)!=1 or metrics[0]['incomplete'] or metrics[0]['retained_at_exit'] or metrics[0]['retained_between_calls']:
        raise ValueError('incomplete metrics or unexpected retention')
    visual_runs=[{k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',line)}
                 for line in logs.splitlines() if line.startswith('SCR60_RUNTIME: ')]
    visual_draws=sum(row.get('visual',0) for row in visual_runs)
    shader_frames=sum(int(n) for n in re.findall(r'SCR60_SHADER: frames=(\d+)',logs))
    # The native unit-test shutdown can retain cWindow until process exit, so
    # the shader destructor summary is optional. Device creation plus effective
    # visual publications and zero recoveries proves the selected shader path.
    shader_active=('SCR60_SHADER: device=' in logs and visual_draws>0 and
                   not any(row.get('failures',0) for row in visual_runs))
    if getattr(a,'shader',None)=='1' and a.presentations and not shader_active:
        raise ValueError('requested GPU shader was not exercised')
    if scope_enabled and getattr(a,'candidate',None):
        if fault=='manifest':
            if 'SCR60_REJECT: HD preparation ordered-manifest-invalid' not in logs:raise ValueError('broken manifest not rejected')
        elif fault:
            if 'SCR60_FAULT: '+fault not in logs or sum(row.get('failures',0) for row in visual_runs)!=1 or visual_draws:
                raise ValueError('SDL fault not exercised/recovered exactly once')
        else:
            if 'SCR60_REJECT:' in logs:raise ValueError('real temporal preparation/publication rejection; inspect engine log')
            if not visual_runs:raise ValueError('visual runtime not exercised')
            if a.presentations and not visual_draws:raise ValueError('no effective temporal publication')
        if not a.presentations and sum(row.get('published',0) for row in visual_runs):raise ValueError('N0 presented a temporal image')
        if any(row.get('retained_at_exit')!=0 for row in visual_runs):raise ValueError('visual runtime retained captures')
    r=dict(schema=1,status='PASS bounded state equivalence and retained native endpoints',
           platform=actual_meta['platform'],retained_capture=not a.off,presentations=a.presentations,
           visual_scope=scope_enabled,visual_presentation_active=visual_draws>0,visual_runtime=visual_runs,
           shader_mode=getattr(a,'shader',None),shader_active=shader_active,shader_frames=shader_frames,
           states=len(actual),execution=execution,metrics=metrics[0],
           limitations=['Classic presentation control; no new HD catalogue claim',
                        'M1P1 is regression only; mapm2 retained-region/occlusion controls separate',
                        'Temporal image counts are not real 60 Hz cadence, mission victory or human acceptance'])
    audio_calls=[line for line in logs.splitlines() if line.startswith('SCR60_AUDIO_CALL: ')]
    r['audio_enabled']=bool(getattr(a,'audio',False))
    r['expected_fault']=fault
    r['independent_classic']=bool(getattr(a,'classic',False))
    if audio_calls:r['audio_calls']=dict(count=len(audio_calls),sha256=hashlib.sha256('\n'.join(audio_calls).encode()).hexdigest())
    (out/'result.json').write_text(json.dumps(r,indent=2)+'\n')
    print(r['status'],'platform=',r['platform'],'retained=',not a.off,'N=',a.presentations,'states=',len(actual))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('exe','data','reference','out'):p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--presentations',type=lambda value:value if value=='irregular' else int(value),choices=(0,1,5,'irregular'),default=1)
    p.add_argument('--off',action='store_true')
    p.add_argument('--classic',action='store_true',help='Independent classic producer without retained publication or HD; requires --off')
    p.add_argument('--visual-scope',action='store_true')
    p.add_argument('--shader',choices=('control','1'),help='Native desktop GPU renderer; verify actual shader publications')
    p.add_argument('--analyse-existing',action='store_true',help='Reanalyse preserved logs/traces after an analyser fix; no game execution')
    p.add_argument('--candidate',type=Path,help='Existing qualified private art; never add signatures here')
    p.add_argument('--audio',action='store_true',help='Use native Amiga SDL audio with dummy device, not audible acceptance')
    p.add_argument('--fault',choices=('manifest','upload','texture','draw'),help='Controlled failure; SDL cases require private observer binary')
    check(p.parse_args())
