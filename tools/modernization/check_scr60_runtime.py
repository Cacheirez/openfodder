"""Bounded SCR60 retained-capture control against an existing private CD32 trace.

No new reference, art or signatures. Exit from exhausted input is not a victory.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time
from compare_gameplay_traces import read_trace, diff_value, META_FIELDS


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def check(a):
    exe,data,reference,out=(p.resolve() for p in (a.exe,a.data,a.reference,a.out))
    if out.exists() or out.is_relative_to(data):
        raise ValueError('preserve old runs and private data')
    meta,expected=read_trace(reference)
    replay=data/'Tests/Cannon Fodder/m1p1.ofd'
    if sha(replay)!=meta['replay_sha256']:
        raise ValueError('private replay identity')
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
    scope_enabled=bool(getattr(a,'visual_scope',False))
    if scope_enabled:
        if a.off:raise ValueError('scope control requires retained capture')
        env['OPENFODDER_SCR60_VISUAL']='1'
    if os.name=='nt':
        env['USERPROFILE']=str(out/'profile');env['PATH']=str(exe.parent)+';'+env.get('PATH','')
    cmd=[str(exe),'--appveyor','--unit-test','--nosound','--window','--amiga',
         '--campaign','Cannon Fodder','--mission','1','--phase','1','--skipbriefing','--alternate-mouse']
    started=time.monotonic()
    with (out/'engine.log').open('w') as stream:
        proc=subprocess.run(cmd,cwd=data,env=env,stdout=stream,stderr=subprocess.STDOUT,timeout=240)
    logs=(out/'engine.log').read_text(errors='replace')
    # A fail gets its own execution record before any assertion, not a PASS report.
    execution=dict(exit_code=proc.returncode,elapsed_s=time.monotonic()-started,
                   executable_sha256=sha(exe),reference_sha256=sha(reference))
    (out/'execution.json').write_text(json.dumps(execution,indent=2)+'\n')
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
    r=dict(schema=1,status='PASS bounded state equivalence and retained native endpoints',
           platform=actual_meta['platform'],retained_capture=not a.off,presentations=a.presentations,
           visual_scope=scope_enabled,visual_presentation_active=False,
           states=len(actual),execution=execution,metrics=metrics[0],
           limitations=['Classic presentation control; no new HD catalogue claim',
                        'M1P1 is regression only; mapm2 retained-region/occlusion controls separate',
                        'No temporal publication/60 Hz activated, mission victory or human acceptance'])
    (out/'result.json').write_text(json.dumps(r,indent=2)+'\n')
    print(r['status'],'platform=',r['platform'],'retained=',not a.off,'N=',a.presentations,'states=',len(actual))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('exe','data','reference','out'):p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--presentations',type=int,choices=(0,1,5),default=1)
    p.add_argument('--off',action='store_true')
    p.add_argument('--visual-scope',action='store_true')
    check(p.parse_args())
