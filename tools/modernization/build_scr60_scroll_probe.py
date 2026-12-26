"""Build a private, interactive SCR60 logger using the existing canonical project.

No input injection, forced pause, replay, timeout, global installation or Source
edit. All SDL presents are recorded in a bounded buffer and dumped on clean
exit. Do not equate this diagnostic executable with the canonical review binary.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from check_final_timer_equivalence import function

ROOT=Path(__file__).resolve().parents[2]


def once(text, old, new):
    assert text.count(old)==1, 'Observer anchor drift; review before adapting'
    return text.replace(old,new,1)


def generated_sources():
    window=(ROOT/'Source/Window.cpp').read_text(encoding='utf-8')
    window=once(window,'const bool presented=SDL_RenderPresent(mRenderer);mLastPresentOK=presented;',
        'const auto traceBegin=scr60trace::now();\n    const bool presented=SDL_RenderPresent(mRenderer);mLastPresentOK=presented;\n    const auto traceEnd=scr60trace::now();')
    anchor='        mPendingScreenTransform={};mPendingScreenClassic=false;mPendingScreenScene=0;mPendingMissionInput.reset();'
    window=once(window,anchor,r'''
        {scr60trace::Entry e;e.kind=1;e.ns=traceEnd;e.duration=traceEnd-traceBegin;
         e.epoch=mScreenEpoch;e.scene=mPendingMissionScene;e.a=presented?1:0;e.b=double(mPresentedScreenScene*2);
         if(mPresentedMissionInput){const auto& input=*mPresentedMissionInput;e.scene=input.scene;
            e.publication=input.publication;e.x=input.visualMapX;e.y=input.visualMapY;e.b=double(input.inputScene*2+unsigned(input.visual));
            e.alpha=input.expiresNs?double(input.expiresNs):0;}
         scr60trace::add(e);}
'''+anchor)
    hd=(ROOT/'Source/WindowHD.cpp').read_text(encoding='utf-8')
    hd=once(hd,'void cWindow::ResetMissionVisual(){mMissionVisualRuntime.reset();}',r'''
void cWindow::ResetMissionVisual(){
    if(mMissionVisualRuntime){const auto& r=*mMissionVisualRuntime;scr60trace::Entry e;e.kind=3;e.ns=scr60trace::now();
        e.epoch=r.epoch;e.scene=r.parent.stamp.scene;e.producer=r.parent.stamp.producer;e.logic=r.parent.stamp.logic;scr60trace::add(e);}
    mMissionVisualRuntime.reset();}
'''.strip())
    hd=once(hd,'bool cWindow::StageMissionVisual(cSurface* surface){',
        'bool cWindow::StageMissionVisual(cSurface* surface){\n    scr60trace::Span trace{7,scr60trace::now()};')
    hd=once(hd,'    if(!eligible || mMissionNativeInputRequested.exchange(false)){ResetMissionVisual();return false;}',
        '    if(!eligible || mMissionNativeInputRequested.exchange(false)){scr60trace::Entry e;e.kind=4;e.ns=scr60trace::now();e.a=eligible?2:1;scr60trace::add(e);ResetMissionVisual();return false;}')
    hd=once(hd,'    ++r.published;if(visual)++r.visualPublished;if(extra)++r.extras;',r'''
    {scr60trace::Entry e;e.kind=2;e.ns=scr60trace::now();e.duration=e.ns-now;
     const auto& stamp=visual?(plan.alpha>=1?plan.second:plan.first)->temporal->stamp:r.parent.stamp;
     e.epoch=epoch;e.scene=stamp.scene;e.producer=stamp.producer;e.logic=stamp.logic;
     const auto shown=PresentedMissionInput();if(shown)e.publication=shown->publication;
     e.alpha=plan.alpha;e.x=input.visualMapX;e.y=input.visualMapY;e.a=visual?1:0;e.b=extra?1:0;scr60trace::add(e);
     if(visual){e.kind=9;e.duration=e.ns-plan.visualNs;e.alpha=double(plan.delayNs);scr60trace::add(e);}}
    ++r.published;if(visual)++r.visualPublished;if(extra)++r.extras;''')
    mouse=(ROOT/'Source/Mouse.cpp').read_text(encoding='utf-8')
    old=function(mouse,'bool cFodder::ReprojectMissionVisualMouse(',preserve_audit=True)
    body=old[old.index('{')+1:old.rfind('}')]
    new=old[:old.index('{')+1]+r'''
    const auto traceBegin=scr60trace::now();
    const auto traceInput=mMouse_HeldMissionInput?mMouse_HeldMissionInput:mMouse_EventMissionInput;
    const bool traceHeld=bool(mMouse_HeldMissionInput);
    const bool traceResult=[&]()->bool {
'''+body+r'''
    }();
    scr60trace::Entry e;e.kind=5;e.ns=scr60trace::now();e.duration=e.ns-traceBegin;
    if(traceInput){e.epoch=traceInput->epoch;e.scene=traceInput->scene;e.publication=traceInput->publication;}
    e.alpha=traceHeld?1:0;e.x=x;e.y=y;e.a=traceResult?1:0;e.b=mMouse_EventLastButtonsPressed;scr60trace::add(e);
    return traceResult;
}'''
    mouse=once(mouse,old,new)
    maps=(ROOT/'Source/Map/MapRuntime.cpp').read_text(encoding='utf-8')
    load=function(maps,'void cFodder::Map_Load(',preserve_audit=True)
    observed=once(load,'    Map_Load_Resources();',r'''
    Map_Load_Resources();
    if(mMap && !mMap->empty() && mGame_Data.mPhase_Current && mVersionCurrent)
        scr60trace::recorder().map(mPresentationScene,mVersionCurrent->mDataPath,
            mGame_Data.mPhase_Current->GetMapFilename(),openfodder::SoldierSHA256(*mMap));'''.strip())
    maps=once(maps,load,observed)
    sources={'Window':window,'WindowHD':hd,'Mouse':mouse,'MapRuntime':maps}
    return {name:once(text,'#include "stdafx.hpp"','#include "stdafx.hpp"\n#include "scr60_scroll_trace.hpp"\n#include "Utils/ContentSHA256.hpp"')
            for name,text in sources.items()}


def build(a):
    out=a.out.resolve()
    if out.exists():raise ValueError('Preserve previous output')
    subprocess.run(['git','diff','--quiet','HEAD','--','Source'],cwd=ROOT,check=True)
    cache={}
    for line in (a.base_build/'CMakeCache.txt').read_text(encoding='utf-8').splitlines():
        if '=' in line and ':' in line and not line.startswith(('#','//')):
            k,v=line.split('=',1);cache[k.split(':')[0]]=v
    project=Path(cache['CMAKE_HOME_DIRECTORY'])
    cmake=(project/'CMakeLists.txt').read_text(encoding='utf-8')
    sources=generated_sources()
    out.mkdir(parents=True)
    for name,text in sources.items():
        (out/(name+'.cpp')).write_text(text,encoding='utf-8')
        original=ROOT/'Source'/('Map/MapRuntime.cpp' if name=='MapRuntime' else name+'.cpp')
        cmake=once(cmake,original.as_posix(),(out/(name+'.cpp')).as_posix())
    shutil.copy2(ROOT/'tools/modernization/scr60_scroll_trace.hpp',out/'scr60_scroll_trace.hpp')
    (out/'project').mkdir();(out/'project/CMakeLists.txt').write_text(cmake,encoding='utf-8')
    with (out/'build.log').open('w') as log:
        subprocess.run([cache['CMAKE_COMMAND'],'-S',str(out/'project'),'-B',str(out/'build'),'-DSDL3_DIR='+cache['SDL3_DIR']],check=True,stdout=log,stderr=subprocess.STDOUT)
        subprocess.run([cache['CMAKE_COMMAND'],'--build',str(out/'build'),'--config','Release','--parallel','2'],check=True,stdout=log,stderr=subprocess.STDOUT)
    exe=out/'build/Release/native_probe.exe'
    if not exe.exists():exe=out/'build/native_probe'
    if exe.suffix=='.exe':shutil.copy2(a.base_build/'Release/SDL3.dll',exe.parent/'SDL3.dll')
    sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
    provenance=dict(schema=1,source_tree=subprocess.check_output(['git','rev-parse','HEAD:Source'],cwd=ROOT,text=True).strip(),
        observer_hooks=True,input_injection=False,automatic_exit=False,executable_sha256=sha(exe),
        generated_sources={name:sha(out/(name+'.cpp')) for name in sources},header_sha256=sha(out/'scr60_scroll_trace.hpp'),
        trace_schema=2,limitations=['Private diagnostic overhead; human smoothness acceptance pending','Bounded buffer; saturation or abnormal exit loses coverage',
            'Map marker is after native resource-loader return, not proof of mission or scene acceptance'])
    (out/'provenance.json').write_text(json.dumps(provenance,indent=2)+'\n')
    print('Private scroll probe built; qualification is a separate gate.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--base-build',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    build(p.parse_args())
