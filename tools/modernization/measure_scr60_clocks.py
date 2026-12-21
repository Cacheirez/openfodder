"""SCR60 clock/runtime observation using private diagnostic copies, never Source edits.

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
from scr60_probe_host import windows_probe, run_measured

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
    if(std::getenv("SCR60_CLOCK_PAN") && (samples==20 || samples==80 || samples==120)){
        SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;
        const auto token=g_Fodder->mWindow->PresentedMissionInput();
        if(token && token->screen.valid){
            const auto point=token->screen.CanvasToWindow({token->screen.source.w*(samples==80?.35:.85),token->screen.source.h*(samples==120?.25:.75)});
            e.motion.x=float(point.x);e.motion.y=float(point.y);SDL_PushEvent(&e);
            if(samples==20 && std::getenv("SCR60_CLOCK_MOVE")){
                e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.button=SDL_BUTTON_LEFT;e.button.down=true;
                e.button.x=float(point.x);e.button.y=float(point.y);SDL_PushEvent(&e);
                std::fprintf(file,"input_push,%lld,0,0,0\n",(long long)ns);
            }
        }
    }
    if(samples==24 && std::getenv("SCR60_CLOCK_MOVE")){
        SDL_Event e{};e.type=SDL_EVENT_MOUSE_BUTTON_UP;e.button.button=SDL_BUTTON_LEFT;e.button.down=false;
        const auto token=g_Fodder->mWindow->PresentedMissionInput();
        if(token && token->screen.valid){const auto point=token->screen.CanvasToWindow({token->screen.source.w*.85,token->screen.source.h*.75});e.button.x=float(point.x);e.button.y=float(point.y);SDL_PushEvent(&e);}
    }
    if(std::getenv("SCR60_CLOCK_TRANSITIONS") && (samples==180 || samples==200)){
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=SDL_SCANCODE_F11;e.key.down=true;
        SDL_PushEvent(&e);e.type=SDL_EVENT_KEY_UP;e.key.down=false;SDL_PushEvent(&e);
        std::fprintf(file,"transition,%lld,0,0,0\n",(long long)ns);
    }
    const bool extended=std::getenv("SCR60_CLOCK_EXTENDED")!=nullptr;
    if(samples==(extended?100u:40u)){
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
    if(samples==(extended?320u:160u)){SDL_Event e{};e.type=SDL_EVENT_QUIT;SDL_PushEvent(&e);finished=true;}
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
    scope_enabled=bool(getattr(a,'visual_scope',False))
    runtime_enabled=bool(getattr(a,'candidate',None))
    if runtime_enabled and not (scope_enabled and a.retained):
        raise ValueError('runtime observation requires scope and retained capture')
    if scope_enabled and not a.retained:
        raise ValueError('visual scope observation requires retained inputs')
    if out.exists() or out.is_relative_to(data):
        raise ValueError('preserve previous runs and original data')
    out.mkdir(parents=True)
    if os.name!='nt' and not a.probe_exe:
        with (out/'base-build.log').open('w') as log:subprocess.run(['cmake','--build',str(build),'-j2'],check=True,stdout=log,stderr=subprocess.STDOUT)
    commands = [] if os.name=='nt' or a.probe_exe else subprocess.check_output(['ninja', '-C', str(build), '-t', 'commands', 'native_probe'], text=True).splitlines()
    fodder = (ROOT/'Source/Fodder.cpp').read_text()
    fodder = replace_once(fodder, '#include "stdafx.hpp"', '#include "stdafx.hpp"\n'+PROBE)
    if scope_enabled and not runtime_enabled:
        observer=r'''
#include "Utils/MissionVisualSpace.hpp"
static void Scr60ScopeObserve(const openfodder::SealedMissionFrame& frame,
        const std::shared_ptr<openfodder::MissionVisualGate>& gate) {
    if(!frame || !frame->temporal)return;
    const auto& t=*frame->temporal;
    static uint64_t previous=0;
    if(previous==t.stamp.producer)return;previous=t.stamp.producer;
    const auto scope=gate?gate->snapshot():nullptr;
    if(scope){
        const auto own=openfodder::VisualScopeFor(*frame);
        if(!openfodder::SameVisualScopeExtent(own,*scope)||own.interval!=scope->interval||
           openfodder::VisualStampKey(own.stamp)!=openfodder::VisualStampKey(scope->stamp))
            throw std::runtime_error("SCR60 native scope differs from sealed producer");
    }
    bool endpoint=false;
    try{
        const auto image=openfodder::ComposeMissionVisualImage(*frame,t.stamp.mapX,t.stamp.mapY,1,
            [](const openfodder::PreparedSpriteDraw&){openfodder::OrderedSoldierAsset a;
                a.decision=openfodder::SoldierArtDecision::KeepClassic;return a;});
        const auto pixels=openfodder::RasterizeMissionVisualImage(image,
            {0,0,double(frame->classic.width),double(frame->classic.height)},frame->classic.width,frame->classic.height);
        if(pixels.pixels!=frame->classic.pixels)throw std::runtime_error("visual world/screen native endpoint differs");
        endpoint=true;
    }catch(const openfodder::TemporalUnavailable&){} // Explicit unsupported grammar, not data corruption.
    static FILE* file=std::fopen(std::getenv("SCR60_SCOPE_INVENTORY"),"w");
    if(!file)throw std::runtime_error("scope inventory file");
    static openfodder::MissionVisualTimeline timeline;
    const bool paired=timeline.observe(frame);
    std::fprintf(file,"F,%llu,%llu,%d,%d,%d,%d,%d,%d,%zu,%zu,%zu,%zu,%d,%d,%zu,%zu,%zu,%d,%d,%d\n",
        (unsigned long long)t.stamp.producer,(unsigned long long)t.stamp.logic,
        int(t.stamp.cameraX),int(t.stamp.cameraY),int(t.stamp.mapX),int(t.stamp.mapY),
        int(t.stamp.viewWidth),int(t.stamp.viewHeight),t.mapWidth,t.mapHeight,
        frame->orders.layers.size(),t.sprites.size(),scope?1:0,endpoint?1:0,
        frame->classic.width,frame->classic.height,frame->classic.stride,t.columns,t.rows,paired?1:0);
    for(size_t i=0;i<frame->orders.layers.size();++i){const auto& layer=frame->orders.layers[i];
        std::fprintf(file,"L,%llu,%zu,%d,%d,%d,%d\n",(unsigned long long)t.stamp.producer,i,
            layer.destination==frame->classic.destination?1:0,int(layer.operation),int(layer.role),
            layer.operation==openfodder::MissionLayerOperation::Soldier&&layer.soldier.isCursor?1:0);
    }
    std::fflush(file);
}
'''
        fodder=replace_once(fodder,'#include "stdafx.hpp"','#include "stdafx.hpp"\n'+observer)
        anchor='    if (missionPresentation) openfodder::MissionFrameMetrics::get().recordSeal(missionFrame, hdInput, sealStart);'
        fodder=replace_once(fodder,anchor,anchor+'\n    if(missionPresentation)Scr60ScopeObserve(missionFrame,pSurface->MissionVisualGate());')
    fodder = replace_once(fodder, '    ++mMission_EngineTicks;',
        '    ++mMission_EngineTicks;\n    Scr60Observe("logic",mMission_EngineTicks,mInterruptTick,mPhase_Paused,mStartParams->mDemoPlayback);')
    fodder = replace_once(fodder, '        Phase_Loop_Interrupt();',
        '        Phase_Loop_Interrupt();\n        if(mPhase_In_Progress)Scr60Observe("interrupt",mMission_EngineTicks,mInterruptTick,mPhase_Paused,mStartParams->mDemoPlayback);')
    fodder = replace_once(fodder, '    while (mPhase_Paused)\n    {',
        '    while (mPhase_Paused)\n    {\n        Scr60Observe("pause",mMission_EngineTicks,mInterruptTick,true,mStartParams->mDemoPlayback);')
    fodder = replace_once(fodder, '        mWindow->FrameEnd();\n        if (missionPresentation)',
        '        mWindow->FrameEnd();\n        if(mPhase_In_Progress)Scr60Observe("present",mMission_EngineTicks,mInterruptTick,mPhase_Paused,mStartParams->mDemoPlayback);\n        if (missionPresentation)')
    fodder=replace_once(fodder,'    case eEvent_MouseLeftDown:', '    case eEvent_MouseLeftDown:\n        Scr60Observe("input_consume",0,0,false,true);')
    (out/'Fodder.cpp').write_text(fodder)
    start = (ROOT/'Source/Start.cpp').read_text()
    start = replace_once(start, 'g_ResourceMan = std::make_shared<cResourceMan>();',
        'g_ResourceMan = std::make_shared<cResourceMan>();\n    g_ResourceMan->addDir(std::getenv("SCR60_CLOCK_DATA"));')
    (out/'Start.cpp').write_text(start)
    if runtime_enabled:
        hd=(ROOT/'Source/WindowHD.cpp').read_text()
        # Observer owns its log, reads only captured/presentation metadata and
        # does not touch simulation, events, acknowledgement or deadlines.
        timing=r'''
static void Scr60Cost(const char* kind,uint64_t begin,double alpha=0,double x=0,double y=0) {
    static FILE* file=std::fopen(std::getenv("SCR60_COST_LOG"),"w");
    if(!file)return;
    const auto now=uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
    std::fprintf(file,"%s,%llu,%llu,%.9f,%.9f,%.9f\n",kind,
        (unsigned long long)now,(unsigned long long)(now-begin),alpha,x,y);
    std::fflush(file);
}
struct Scr60StageCost{uint64_t begin;~Scr60StageCost(){Scr60Cost("stage",begin);}};
'''
        hd=replace_once(hd,'#include "stdafx.hpp"','#include "stdafx.hpp"\n'+timing+'\n'+(ROOT/'tools/modernization/scr60_probe_gpu.inc').read_text())
        hd=replace_once(hd,'bool cWindow::StageMissionVisual(cSurface* surface){',
            'bool cWindow::StageMissionVisual(cSurface* surface){\n    Scr60StageCost measured{VisualNow()};')
        hd=replace_once(hd,'    ++r.published;if(visual)++r.visualPublished;if(extra)++r.extras;',
            '    Scr60Cost(visual?"visual":"native",now,plan.alpha,plan.mapX,plan.mapY);\n    Scr60Cost("visual_age",plan.visualNs);Scr60Cost("epoch",now,double(epoch),double(plan.delayNs));\n'
            '    ++r.published;if(visual)++r.visualPublished;if(extra)++r.extras;')
        hd=replace_once(hd,'    if(!eligible || mMissionNativeInputRequested.exchange(false)){ResetMissionVisual();return false;}',
            '    {const unsigned state=unsigned(!g_Fodder->mPhase_In_Progress)|unsigned(g_Fodder->mPhase_Paused)*2|unsigned(g_Fodder->mPhase_ShowMapOverview)*4|unsigned(bool(g_Fodder->mInterruptCallback))*8|unsigned(surface->isPaletteAdjusting())*16|unsigned(g_Fodder->mParams->mDemoRecord)*32|unsigned(window.scene!=1)*64|unsigned(!window.fit)*128|unsigned(!window.transform)*256|unsigned(!window.alternate)*512|unsigned(window.mouseLocked)*1024|unsigned(mMissionVisualFailed)*2048|unsigned(surface!=g_Fodder->mSurface)*4096|unsigned(surface->isLoadedImage())*8192|unsigned(g_Fodder->mPhase_Finished)*16384;static unsigned previous=~0u;if(state!=previous){previous=state;std::fprintf(stderr,"SCR60_ELIGIBILITY: state=%u\\n",state);}}\n'
            '    if(!eligible || mMissionNativeInputRequested.exchange(false)){ResetMissionVisual();return false;}')
        hd=replace_once(hd,'        auto next=std::make_shared<const openfodder::OrderedSoldierRegistry>(',
            '        const auto loadStart=uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());\n        auto next=std::make_shared<const openfodder::OrderedSoldierRegistry>(')
        hd=replace_once(hd,'        registry=std::move(next);loadedPath=path;',
            '        Scr60Cost("registry_load",loadStart);\n        registry=std::move(next);loadedPath=path;')
        hd=replace_once(hd,'        auto image=openfodder::ComposeMissionVisualImage(',
            '        const auto composeStart=VisualNow();\n        auto image=openfodder::ComposeMissionVisualImage(')
        hd=replace_once(hd,'        image.screen=r.screen;',
            '        Scr60Cost("compose",composeStart);\n        image.screen=r.screen;')
        hd=replace_once(hd,'            result=openfodder::DrawMissionVisualShader(',
            '            const auto shaderStart=VisualNow();\n            result=openfodder::DrawMissionVisualShader(')
        hd=replace_once(hd,'                permit,*r.gate,epoch,VisualNow,*mMissionVisualShader);',
            '                permit,*r.gate,epoch,VisualNow,*mMissionVisualShader);\n            Scr60Cost("shader_upload_draw",shaderStart);')
        hd=replace_once(hd,'            openfodder::RasterizeMissionVisualImageInto(',
            '            const auto rasterStart=VisualNow();\n            openfodder::RasterizeMissionVisualImageInto(')
        hd=replace_once(hd,'            result=openfodder::DrawMissionVisualSDL(',
            '            Scr60Cost("raster",rasterStart);\n            const auto uploadStart=VisualNow();\n            result=openfodder::DrawMissionVisualSDL(')
        hd=replace_once(hd,'epoch,VisualNow,&r.visualTexture);',
            'epoch,VisualNow,&r.visualTexture);\n            Scr60Cost("upload_draw",uploadStart);')
        hd=replace_once(hd,'        visual=result==openfodder::MissionVisualDraw::Visual;failed=!visual;',
            '        visual=result==openfodder::MissionVisualDraw::Visual;failed=!visual;\n'
            '        if(visual){Scr60GPUMemory(mRenderer);Scr60Cost("image_commands",now,double(image.world.replaced),double(image.world.kept),double(image.world.translated));\n'
            '            Scr60Cost("texture_payload",now,double((r.native.pixels.size()+(mMissionVisualShader?mMissionVisualShader->data.size():r.raster.pixels.size()))*4),double(image.world.cells.size()),double(image.world.cells.size()*art.density*art.density*4));}\n'
            '        static int previousW=-1,previousH=-1;if(ww!=previousW || wh!=previousH){previousW=ww;previousH=wh;std::fprintf(stderr,"SCR60_DISPLAY: renderer=%s window=%dx%d output=%dx%d source=%gx%g density=%u\\n",SDL_GetRendererName(mRenderer),ww,wh,pw,ph,crop.w,crop.h,art.density);}')
        hd=replace_once(hd,'    FrameEnd();\n    if(!mLastPresentOK',
            '    const auto presentStart=VisualNow();\n    FrameEnd();\n    Scr60Cost("present",presentStart);\n    if(!mLastPresentOK')
        (out/'WindowHD.cpp').write_text(hd)
    names=('Fodder','Start','WindowHD') if runtime_enabled else ('Fodder','Start')
    generated={name:sha(out/(name+'.cpp')) for name in names}
    generated['_canonical_source']=hashlib.sha256(json.dumps({str(p.relative_to(ROOT)):hashlib.sha256(p.read_text(encoding='utf-8').encode()).hexdigest() for p in (ROOT/'Source').rglob('*') if p.is_file() and p.suffix in ('.cpp','.hpp','.h')},sort_keys=True).encode()).hexdigest()
    if a.probe_exe:
        exe=a.probe_exe.resolve()
        if json.loads((exe.parent/'scr60-generated-sources.json').read_text())!=generated:
            raise ValueError('existing observer differs; do not reuse executable')
    elif os.name=='nt':
        exe=windows_probe(build,out,names)
    else:
        objects = {}
        with (out/'build.log').open('w') as log:
            for name in names:
                matches = [shlex.split(c) for c in commands if ' -c ' in c and
                           (c.endswith('/Source/'+name+'.cpp') or
                            (name=='WindowHD' and c.endswith('/project-linux/WindowHD.cpp')))]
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
        exe=out/'clock-probe'
    if not a.probe_exe:(exe.parent/'scr60-generated-sources.json').write_text(json.dumps(generated,sort_keys=True)+'\n')
    env={k:v for k,v in os.environ.items() if not k.startswith(('OPENFODDER_', 'SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',
               SCR60_CLOCK_DATA=str(data),SCR60_CLOCK_LOG=str(out/'events.csv'))
    if a.retained:
        env.update(OPENFODDER_PRESENT_MISSION_LAYERS='1',OPENFODDER_CAPTURE_SOLDIER='1',
                   OPENFODDER_SCR60_RETAIN='1',OPENFODDER_SCR60_VALIDATE='1',OPENFODDER_H4_METRICS='1')
    if scope_enabled:
        env.update(OPENFODDER_SCR60_VISUAL='1',SCR60_SCOPE_INVENTORY=str(out/'scope-inventory.csv'))
    if runtime_enabled:
        candidate=a.candidate.resolve();manifest=json.loads((candidate/'candidate-manifest.json').read_text())
        for key in ('PLAYER_CATALOG','ENEMY_CATALOG','BLOOD_CATALOG','BLOOD_DIRECTIONS','IMPACT_CATALOG','IMPACT_VARIANTS','SOLDIER_ORDERED_HYBRID'):
            env['OPENFODDER_'+key]='1'
        env.update(OPENFODDER_SOLDIER_HD=str(manifest['density']),
            OPENFODDER_SOLDIER_ORDERED_MANIFEST=str(candidate/'candidate-manifest.json'),
            OPENFODDER_MISSION_SCREEN_TRANSFORM='1',OPENFODDER_MISSION_SCREEN_FIT='1',
            SCR60_COST_LOG=str(out/'cost.csv'))
        if a.pan:env['SCR60_CLOCK_PAN']='1'
        if a.extended:env['SCR60_CLOCK_EXTENDED']='1'
        if a.move:env['SCR60_CLOCK_MOVE']='1'
        if a.transitions:env['SCR60_CLOCK_TRANSITIONS']='1'
        if a.gpu:env['SCR60_GPU_QUERY']='1'
    if a.display:
        env.pop('SDL_VIDEODRIVER',None);env.pop('SDL_RENDER_DRIVER',None)
    if getattr(a,'shader',None):
        if not a.display or not runtime_enabled:raise ValueError('shader comparison requires desktop and candidate')
        env['OPENFODDER_SCR60_SHADER']=a.shader
    if os.name=='nt':
        (out/'profile').mkdir();env['USERPROFILE']=str(out/'profile');env['PATH']=str(exe.parent)+';'+env.get('PATH','')
    cmd=[str(exe),'--window','--amiga','--campaign','Cannon Fodder',
         '--mission','2','--phase','1','--skipbriefing','--skipintro','--nosound','--alternate-mouse']
    if a.audio:cmd.remove('--nosound')
    begin=time.monotonic()
    proc,memory=run_measured(cmd,out,env)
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
                platform='Windows' if os.name=='nt' else 'Linux WSL2',backend='native desktop' if a.display else 'SDL dummy/software',mode='normal native CD32 M2P1; 20 ms interrupt',memory=memory,audio_enabled=a.audio,
                exit_code=proc.returncode,elapsed_s=time.monotonic()-begin,
                source_tree_at_head=subprocess.check_output(['git','rev-parse','HEAD:Source'],cwd=ROOT,text=True).strip(),
                working_source_files_sha256=hashlib.sha256(json.dumps(sources,sort_keys=True).encode()).hexdigest(),
                retained_native_endpoints=a.retained,
                production_source_edited=False,probe_injections=['clock observations','private resource search path','SDL P at interrupt 40, P 400 ms later, QUIT at 160'],
                clock='steady_clock',interrupt=stats('interrupt'),logic=stats('logic'),present=stats('present'),
                mission_interrupt_deltas=sorted(set(deltas)),paused_observations=len(paused),paused_counters_constant=True,
                event_log_sha256=sha(out/'events.csv'),executable_sha256=sha(exe),
                generated_sources={n:sha(out/n) for n in ('Fodder.cpp','Start.cpp')},
                limitations=['Diagnostic observer adds overhead; not final cadence/latency acceptance',
                             'Classic fixture only; HD density/cost and real display pending SCR60.3-4',
                             'No replay/logic equivalence claim for diagnostic executable',
                             'No mission victory or human gameplay acceptance'])
    if runtime_enabled:
        from collections import Counter
        costs=[line.split(',') for line in (out/'cost.csv').read_text().splitlines()]
        def percentiles(values):
            values=sorted(values)
            return dict(count=len(values),**{f'p{p}_ms':values[int((len(values)-1)*p/100)]
                for p in (50,95,99)},max_ms=max(values)) if values else dict(count=0)
        visual=[r for r in costs if r[0]=='visual']
        logs=(out/'engine.log').read_text()
        if not visual or 'SCR60_REJECT:' in logs:
            raise ValueError('runtime observation missing visual publication or rejected; inspect cost and engine logs')
        report['runtime']=dict(counts=dict(Counter(r[0] for r in costs)),
            stage=percentiles([int(r[2])/1e6 for r in costs if r[0]=='stage']),
            compose_upload_present=percentiles([int(r[2])/1e6 for r in visual]),
            intervals=percentiles([(int(b[1])-int(c[1]))/1e6 for c,b in zip(visual,visual[1:])]),
            interpolated=sum(0<float(r[3])<1 for r in visual),
            camera_positions=len({tuple(r[4:6]) for r in visual}),density=manifest['density'],
            cost_log_sha256=sha(out/'cost.csv'),no_mixer=True,
            phases={kind:percentiles([int(r[2])/1e6 for r in costs if r[0]==kind]) for kind in ('registry_load','compose','raster','upload_draw','shader_upload_draw','present')},
            effective_commands=dict(HD=sum(int(float(r[3])) for r in costs if r[0]=='image_commands'),classic=sum(int(float(r[4])) for r in costs if r[0]=='image_commands'),translated=sum(int(float(r[5])) for r in costs if r[0]=='image_commands')),
            texture_payload_peak_bytes=max([int(float(r[3])) for r in costs if r[0]=='texture_payload'] or [0]),
            visual_before_pause=sum(int(r[1])<paused[0]['ns'] for r in visual),visual_after_pause=sum(int(r[1])>paused[-1]['ns'] for r in visual),
            display=[line for line in logs.splitlines() if line.startswith('SCR60_DISPLAY: ')])
        gaps=[r['ns'] for r in rows if r['paused'] or r['kind']=='transition']
        active_intervals=[(int(b[1])-int(c[1]))/1e6 for c,b in zip(visual,visual[1:]) if not any(int(c[1])<t<int(b[1]) for t in gaps)]
        report['runtime']['active_intervals']=percentiles(active_intervals)
        report['runtime']['active_intervals_over_16_667ms']=sum(x>1000/60 for x in active_intervals)
        report['runtime']['visual_age']=percentiles([int(r[2])/1e6 for r in costs if r[0]=='visual_age'])
        report['runtime']['epochs']=sorted({int(float(r[3])) for r in costs if r[0]=='epoch'})
        gpu_rows=[r for r in costs if r[0]=='gpu_local']
        if a.gpu and not gpu_rows:raise ValueError('GPU process accounting unavailable; no VRAM PASS attributed')
        report['runtime']['gpu']=dict(local_samples=len(gpu_rows),local_peak_bytes=max([int(float(r[3])) for r in gpu_rows] or [0]),nonlocal_peak_bytes=max([int(float(r[3])) for r in costs if r[0]=='gpu_nonlocal'] or [0]),minimum_local_budget_bytes=min([int(float(r[4])) for r in gpu_rows] or [0]),scope='DXGI per-process usage/budget; read-only, no memory reservation')

        pushed=[r['ns'] for r in rows if r['kind']=='input_push'];consumed=[r['ns'] for r in rows if r['kind']=='input_consume']
        report['runtime']['physical_event_to_native_handler_ms']=(next((t for t in consumed if t>=pushed[0]),pushed[0])-pushed[0])/1e6 if pushed else None
        if a.transitions and (len(report['runtime']['epochs'])<3 or len(report['runtime']['display'])<3):
            raise ValueError('F11 transition/recovery not observed; inspect records, do not claim lifecycle PASS')
        report['limitations']=['Private observer overhead; no audible acceptance; DXGI usage is scoped to this process and does not reserve hardware memory',
            'No replay equivalence or human acceptance attributed to this diagnostic executable']
        report['probe_injections'].append('private Stage/consumer timing and captured camera metadata')
        if a.pan:report['probe_injections'].append('SDL pointer motions at interrupts 20/80/120; no world writes')
    elif scope_enabled:
        from collections import Counter
        inventory=[line.split(',') for line in (out/'scope-inventory.csv').read_text().splitlines()]
        frames=[row for row in inventory if row[0]=='F'];layers=[row for row in inventory if row[0]=='L']
        qualified=sum(int(row[13]) for row in frames)
        if not qualified:raise ValueError('no active visual scope matched a sealed native frame')
        report['native_visual_scope']=dict(validated_frames=qualified,observed_frames=len(frames),
            exact_visual_endpoints=sum(int(row[14]) for row in frames),
            paired_logical_frames=sum(int(row[20]) for row in frames),
            native_geometry=sorted({tuple(row[7:11]+row[15:20]) for row in frames}),
            camera_minus_draw_offsets=sorted({(int(row[3])//65536-int(row[5]),int(row[4])//65536-int(row[6])) for row in frames}),
            layer_counts=dict(Counter('primary='+row[3]+'/op='+row[4]+'/role='+row[5]+'/cursor='+row[6] for row in layers)),
            inventory_sha256=sha(out/'scope-inventory.csv'),visual_presentation_active=False)
        report['probe_injections'].append('native scope identity and operation inventory, no extra presentations')
    (out/'result.json').write_text(json.dumps(report,indent=2)+'\n')
    print(report['status'], 'interrupt_p50_ms=',report['interrupt'].get('p50_ms'),
          'logic_p50_ms=',report['logic'].get('p50_ms'),'paused=',len(paused))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('build','data','out'):p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--retained',action='store_true')
    p.add_argument('--visual-scope',action='store_true')
    p.add_argument('--candidate',type=Path,help='Observe runtime with existing qualified art, no new signatures')
    p.add_argument('--pan',action='store_true',help='Exercise native camera through three physical pointer events')
    p.add_argument('--display',action='store_true',help='Measure native desktop backend instead of dummy/software')
    p.add_argument('--shader',choices=('control','1'),help='Same SDL GPU renderer: CPU raster control or integer shader')
    p.add_argument('--audio',action='store_true',help='Enable native Amiga audio, still dummy device for measurement')
    p.add_argument('--move',action='store_true',help='One native left ground order at interrupt20, release at24; diagnostic input only')
    p.add_argument('--extended',action='store_true',help='Pause at interrupt100 and quit at320 for before/after coverage')
    p.add_argument('--transitions',action='store_true',help='Two native F11 transitions at180/200; use --extended')
    p.add_argument('--gpu',action='store_true',help='Read process-owned D3D11/DXGI usage with existing Windows SDK, no reservation')
    p.add_argument('--probe-exe',type=Path,help='Reuse byte-identical generated observer sources, verified by sidecar hashes')
    run(p.parse_args())
