"""Exercise actual opt-in coordinator methods; no renderer or private data."""
import argparse, os, subprocess, tempfile
from pathlib import Path
from check_final_timer_equivalence import function

def build():
    root=Path(__file__).resolve().parents[2]
    source=(root/'Source/Fodder.cpp').read_text()
    code=r'''
#include <mutex>
#include <cassert>
#include <iostream>
struct Flag{bool value=false;int writes=0;operator bool()const{return value;}Flag& operator=(bool b){value=b;++writes;return *this;}};
struct cSurface{std::mutex* lock;int restores=0;void Restore(){assert(!lock->try_lock());++restores;}};
struct Params{bool mDisableVideo=false;};
struct Window{std::mutex* lock;Flag* tick;Flag* done;bool staged=true,replay=false;int stages=0,presents=0,images=0,repeats=1,cycles=0,resets=0;
 bool StageMissionVisual(cSurface*){assert(!lock->try_lock());assert(*done);++stages;return staged;}
 void ResetMissionVisual(){++resets;}
 void PresentMissionVisual(bool extra=false){assert(lock->try_lock());lock->unlock();++presents;images+=repeats;if(extra)*tick=true;}
 void Cycle(){bool unlocked=lock->try_lock();assert(unlocked!=replay);if(unlocked)lock->unlock();++cycles;}
};
static Window* activeWindow=nullptr;
void SDL_Delay(int){*activeWindow->tick=true;}
struct cUnitTesting{static int pauses;static void ProbeMissionPause(){++pauses;}};int cUnitTesting::pauses=0;
struct cFodder{std::mutex mSurfaceMtx;Flag mVideo_Ticked,mVideo_Done,mExit;Params params;Params* mStartParams=&params;cSurface surface{&mSurfaceMtx};cSurface* mSurface=&surface;
 Window window{&mSurfaceMtx,&mVideo_Ticked,&mVideo_Done};Window* mWindow=&window;int renders=0,events=0;
 void Video_SurfaceRender(bool,bool,cSurface* =nullptr,bool=true){assert(!mSurfaceMtx.try_lock());if(!params.mDisableVideo)++renders;}
 void eventsProcess(){++events;}
 void Video_Sleep_Visual(cSurface*,bool,bool);void Mission_VisualReplay();
};
'''
    for sig in ('void cFodder::Video_Sleep_Visual(', 'void cFodder::Mission_VisualReplay('):
        code+=function(source,sig,preserve_audit=True)+'\n'
    code+=r'''
int main(){int cases=0;
 for(bool replay:{false,true})for(bool staged:{false,true})for(bool disabled:{false,true})for(bool shrink:{false,true})for(bool vsync:{false,true})for(int repeats:{0,1,5,2}){
  cFodder e;e.params.mDisableVideo=disabled;e.window.staged=staged;e.window.replay=replay;e.window.repeats=repeats;activeWindow=&e.window;
  if(!replay){e.mVideo_Ticked=false;e.mVideo_Done=true;}
  if(replay)e.Mission_VisualReplay();else e.Video_Sleep_Visual(e.mSurface,shrink,vsync);
  assert(e.mVideo_Done.writes==1 && e.mVideo_Done);
  assert(e.events==1 && e.window.cycles==1 && e.surface.restores==int(replay||!disabled));
  const bool active=staged&&!disabled&&(replay||!shrink);
  assert((e.window.presents>0)==active);
  assert(e.renders==int(!active&&!disabled));
  assert(e.window.images==e.window.presents*repeats);
  ++cases;
 }
 std::cout<<"PASS actual runtime coordinator: "<<cases<<" schedules, mutex boundaries, one acknowledgement/event/Cycle/Restore, no extra logic calls\n";
}
'''
    return code

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--emit',type=Path);a=p.parse_args()
    if a.emit:a.emit.write_text(build())
    else:
        with tempfile.TemporaryDirectory() as d:
            src=Path(d)/'runtime.cpp';exe=Path(d)/'runtime';src.write_text(build())
            subprocess.run(['g++','-std=c++14','-O1','-g','-pthread','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(src),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=1'})
