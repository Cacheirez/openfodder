"""Linux SCR60.1 clock observation using private diagnostic copies, never Source edits.

Reuses an existing Ninja engine build; replaces only Fodder/Start object files in
a separate executable. SDL events exercise pause/resume and bounded normal exit.
Run outside the original resource directory. No data or absolute paths in report.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]
PROBE = r'''
#include <chrono>
#include <cstdio>
#include <mutex>
#include <thread>
static void Scr60Observe(const char* kind,int logic,int interrupt,bool paused,bool replay) {
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock(mutex);
    static FILE* file=std::fopen(std::getenv("SCR60_CLOCK_LOG"),"w");
    static unsigned samples=0;static bool finished=false;
    if(!file || finished)return;
    const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    std::fprintf(file,"%s,%lld,%d,%d,%d\n",kind,(long long)ns,logic,interrupt,int(paused));
    std::fflush(file);
    if(std::strcmp(kind,"interrupt")!=0 || replay)return;
    ++samples;
    if(samples==40){
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=SDL_SCANCODE_P;e.key.down=true;
        SDL_PushEvent(&e);e.type=SDL_EVENT_KEY_UP;e.key.down=false;SDL_PushEvent(&e);
        // Native pause may stop the interrupt worker at mVideo_Done. Resume is
        // an independent input event, never conditional on another interrupt.
        std::thread([]{
            std::this_thread::sleep_for(std::chrono::milliseconds(400));
            SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=SDL_SCANCODE_P;e.key.down=true;
            SDL_PushEvent(&e);e.type=SDL_EVENT_KEY_UP;e.key.down=false;SDL_PushEvent(&e);
        }).detach();
    }
    if(samples==160){SDL_Event e{};e.type=SDL_EVENT_QUIT;SDL_PushEvent(&e);finished=true;}
}
'''


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def replace_once(text, old, new):
    if text.count(old) != 1:
        raise ValueError('diagnostic anchor changed: '+old[:60])
    return text.replace(old, new)


def run(a):
    out, build, data = a.out.resolve(), a.build.resolve(), a.data.resolve()
    if out.exists() or out.is_relative_to(data):
        raise ValueError('preserve previous runs and original data')
    out.mkdir(parents=True)
    commands = subprocess.check_output(['ninja', '-C', str(build), '-t', 'commands', 'native_probe'], text=True).splitlines()
    fodder = (ROOT/'Source/Fodder.cpp').read_text()
    fodder = replace_once(fodder, '#include "stdafx.hpp"', '#include "stdafx.hpp"\n'+PROBE)
    fodder = replace_once(fodder, '    ++mMission_EngineTicks;',
        '    ++mMission_EngineTicks;\n    Scr60Observe("logic",mMission_EngineTicks,mInterruptTick,mPhase_Paused,mStartParams->mDemoPlayback);')
    fodder = replace_once(fodder, '        Phase_Loop_Interrupt();',
        '        Phase_Loop_Interrupt();\n        if(mPhase_In_Progress)Scr60Observe("interrupt",mMission_EngineTicks,mInterruptTick,mPhase_Paused,mStartParams->mDemoPlayback);')
    fodder = replace_once(fodder, '    while (mPhase_Paused)\n    {',
        '    while (mPhase_Paused)\n    {\n        Scr60Observe("pause",mMission_EngineTicks,mInterruptTick,true,mStartParams->mDemoPlayback);')
    fodder = replace_once(fodder, '        mWindow->FrameEnd();\n        if (missionPresentation)',
        '        mWindow->FrameEnd();\n        if(mPhase_In_Progress)Scr60Observe("present",mMission_EngineTicks,mInterruptTick,mPhase_Paused,mStartParams->mDemoPlayback);\n        if (missionPresentation)')
    (out/'Fodder.cpp').write_text(fodder)
    start = (ROOT/'Source/Start.cpp').read_text()
    start = replace_once(start, 'g_ResourceMan = std::make_shared<cResourceMan>();',
        'g_ResourceMan = std::make_shared<cResourceMan>();\n    g_ResourceMan->addDir(std::getenv("SCR60_CLOCK_DATA"));')
    (out/'Start.cpp').write_text(start)
    objects = {}
    with (out/'build.log').open('w') as log:
        for name in ('Fodder', 'Start'):
            matches = [shlex.split(c) for c in commands if ' -c ' in c and c.endswith('/Source/'+name+'.cpp')]
            if len(matches) != 1:
                raise ValueError('existing compile command '+name)
            args = matches[0]
            old_object = args[args.index('-o')+1]
            obj = out/(name+'.o')
            objects[old_object] = str(obj)
            args[args.index('-o')+1] = str(obj)
            args[args.index('-c')+1] = str(out/(name+'.cpp'))
            if '-MF' in args:
                args[args.index('-MF')+1] = str(out/(name+'.d'))
            subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
        link = [shlex.split(c) for c in commands if ' -o native_probe ' in c and ' -c ' not in c]
        if len(link) != 1:
            raise ValueError('existing link command')
        args=link[0]
        # Ninja uses shell ':' wrappers for linking, not part of compiler argv.
        if args[:2]==[':', '&&']:
            args=args[2:]
        if args[-2:]==['&&', ':']:
            args=args[:-2]
        args=[objects.get(v,v) for v in args]
        args[args.index('-o')+1]=str(out/'clock-probe')
        subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
    env={k:v for k,v in os.environ.items() if not k.startswith(('OPENFODDER_', 'SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',
               SCR60_CLOCK_DATA=str(data),SCR60_CLOCK_LOG=str(out/'events.csv'))
    if a.retained:
        env.update(OPENFODDER_PRESENT_MISSION_LAYERS='1',OPENFODDER_CAPTURE_SOLDIER='1',
                   OPENFODDER_SCR60_RETAIN='1',OPENFODDER_SCR60_VALIDATE='1',OPENFODDER_H4_METRICS='1')
    cmd=[str(out/'clock-probe'),'--window','--amiga','--campaign','Cannon Fodder',
         '--mission','2','--phase','1','--skipbriefing','--skipintro','--nosound','--alternate-mouse']
    begin=time.monotonic()
    with (out/'engine.log').open('w') as log:
        proc=subprocess.run(cmd,cwd=out,env=env,stdout=log,stderr=subprocess.STDOUT,timeout=45)
    rows=[]
    for line in (out/'events.csv').read_text().splitlines():
        k,t,l,i,p=line.split(',');rows.append(dict(kind=k,ns=int(t),logic=int(l),interrupt=int(i),paused=bool(int(p))))
    def stats(kind):
        series=[r for r in rows if r['kind']==kind and not r['paused']]
        intervals=sorted((b['ns']-a['ns'])/1e6 for a,b in zip(series,series[1:])
                         if b['interrupt']-a['interrupt']<=4 and
                         not any(r['paused'] for r in rows if a['ns']<r['ns']<b['ns']))
        if not intervals:return dict(count=len(series))
        return dict(count=len(series),interval_count=len(intervals),p50_ms=intervals[len(intervals)//2],
                    p95_ms=intervals[int((len(intervals)-1)*.95)],max_ms=max(intervals))
    paused=[r for r in rows if r['kind']=='pause']
    if proc.returncode!=0 or len(paused)<5 or len({r['logic'] for r in paused})!=1 or len({r['interrupt'] for r in paused})!=1:
        raise ValueError('normal exit / frozen pause observation')
    active=[r for r in rows if r['kind']=='logic']
    deltas=[b['interrupt']-a['interrupt'] for a,b in zip(active,active[1:])]
    if not deltas or set(deltas)!={3}:
        raise ValueError('native mission/interrupt cadence')
    if a.retained and 'SCR60_RETAIN_VALIDATE: native endpoint verified' not in (out/'engine.log').read_text():
        raise ValueError('no retained endpoint validation in mapm2')
    sources={str(p.relative_to(ROOT)).replace('\\','/'):sha(p)
             for p in (ROOT/'Source').rglob('*') if p.is_file() and p.suffix in ('.cpp','.hpp','.h')}
    report=dict(schema=1,status='PASS native clock observation; diagnostic executable only',
                platform='Linux WSL2',backend='SDL dummy/software',mode='normal native CD32 M2P1 classic; 20 ms interrupt',
                exit_code=proc.returncode,elapsed_s=time.monotonic()-begin,
                source_tree_at_head=subprocess.check_output(['git','rev-parse','HEAD:Source'],cwd=ROOT,text=True).strip(),
                working_source_files_sha256=hashlib.sha256(json.dumps(sources,sort_keys=True).encode()).hexdigest(),
                retained_native_endpoints=a.retained,
                production_source_edited=False,probe_injections=['clock observations','private resource search path','SDL P at interrupt 40, P 400 ms later, QUIT at 160'],
                clock='steady_clock',interrupt=stats('interrupt'),logic=stats('logic'),present=stats('present'),
                mission_interrupt_deltas=sorted(set(deltas)),paused_observations=len(paused),paused_counters_constant=True,
                event_log_sha256=sha(out/'events.csv'),executable_sha256=sha(out/'clock-probe'),
                generated_sources={n:sha(out/n) for n in ('Fodder.cpp','Start.cpp')},
                limitations=['Diagnostic observer adds overhead; not final cadence/latency acceptance',
                             'Classic fixture only; HD density/cost and real display pending SCR60.3-4',
                             'No replay/logic equivalence claim for diagnostic executable',
                             'No mission victory or human gameplay acceptance'])
    (out/'result.json').write_text(json.dumps(report,indent=2)+'\n')
    print(report['status'], 'interrupt_p50_ms=',report['interrupt'].get('p50_ms'),
          'logic_p50_ms=',report['logic'].get('p50_ms'),'paused=',len(paused))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('build','data','out'):p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--retained',action='store_true')
    run(p.parse_args())
