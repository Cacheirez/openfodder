"""Compile actual native allied selection and compare immutable image probes."""
import argparse, os, subprocess, tempfile
from pathlib import Path
from check_final_timer_equivalence import function

def build():
    root=Path(__file__).resolve().parents[2]
    native=function((root/'Source/Squad.cpp').read_text(), 'void cFodder::Squad_Member_Click_Check(')
    mouse=(root/'Source/Mouse.cpp').read_text()
    capture=function(mouse,'openfodder::MissionVisualRoster cFodder::CaptureMissionVisualRoster(',preserve_audit=True)
    inverse=function(mouse,'bool cFodder::ReprojectMissionVisualMouse(',preserve_audit=True)
    refresh=function(mouse,'void cFodder::RefreshMissionVisualRightHold(',preserve_audit=True)
    inputs=function(mouse,'void cFodder::Mouse_Inputs_Check(',preserve_audit=True)
    right=inputs[inputs.index('    // GUI priority was resolved'):inputs.index('loc_30814:;')]
    # This is the actual untouched native right-button dispatch. The caller
    # controls when the existing logical tick admits an input; no shot timer
    # or publication clock is introduced by this fixture.
    code=r'''
#include "Utils/MissionVisualSelection.hpp"
#include "Utils/MissionVisualInput.hpp"
#include "Utils/MissionTemporalData.hpp"
#include "Utils/NativePlaySource.hpp"
#include <chrono>
#include <cassert>
#include <iostream>
using int16=int16_t;using int8=int8_t;
struct sSprite{int16 mPosX=0,mPosY=0,mHeight=0,field_32=0;void* mMissionTroop=nullptr;uint64_t mPresentationGeneration=0;bool mInVehicle=false;};
static sSprite* INVALID_SPRITE_PTR=reinterpret_cast<sSprite*>(uintptr_t(1));
constexpr int16 MOUSE_POSITION_X_ADJUST=-32,MOUSE_POSITION_Y_ADJUST=4;
constexpr int eSprite_pStuff_Mouse_Target=1;
struct cWindow{
 std::shared_ptr<const openfodder::MissionVisualInput> input;bool requested=false;int requests=0;
 openfodder::MissionVisualPointerSample sample;auto SampledMissionVisualPointer(){return sample;}
 auto PresentedMissionInput(){return input;}void RequestMissionNativeInput(){requested=true;++requests;}
 struct Size{int getWidth()const{return 320;}int getHeight()const{return 225;}};
 Size GetScreenSize(){return {};}
};
struct cFodder{
 int16 word_3A3BF=0,mSquad_Selected=0,mMouseX=0,mMouseY=0;
 int32_t mCameraX=0,mCameraY=0;
 struct Troop{sSprite* mSprite=nullptr;};struct Data{Troop mSoldiers_Allocated[9];int16 mMission_Number=0,mMission_Phase=0;}mGame_Data;
 int8 mSquads_TroopCount[4]{};int mSquad_Member_Clicked_TroopInSameSquad=0;
 void* mSquad_Member_Clicked_TroopPtr=nullptr;sSprite* mSquad_Join_TargetSprite[4]{};
 int8 mSquad_Join_TargetSquad[4]{};int resets=0;
 cWindow window;cWindow* mWindow=&window;
 std::array<sSprite,9> mSprites{};sSprite* mSquads[4][9]{};sSprite* mSquad_CurrentVehicle=nullptr;
 uint64_t mPresentationScene=7;struct Params{bool mDemoPlayback=false,mDemoRecord=false;}params;Params* mParams=&params;
 std::shared_ptr<const openfodder::MissionVisualInput> mMouse_EventMissionInput;
 std::shared_ptr<const openfodder::MissionVisualInput> mMissionVisualRightOrigin,mMouse_HeldMissionInput;
 // This fixture exercises classic/SCR60 input with no remote session. Keep
 // the real extracted function intact; native_play covers the SDL3 channel.
 std::shared_ptr<const openfodder::NativePlayPointer> mNativePlayDown,mNativePlayCurrent,mNativePlayAdmittedDown;
 openfodder::NativePlayPointer mNativePlayLive;bool mNativePlayRightAdmitted=false;
 bool mPhase_In_Progress=false,mPhase_Paused=false,mPhase_ShowMapOverview=false;
 void (*mInterruptCallback)()=nullptr;
 struct cPosition{int mX=0,mY=0;cPosition()=default;cPosition(int x,int y):mX(x),mY(y){}};
 cPosition mMouse_EventLastPosition,mMouse_HeldMissionPosition;bool mWindow_Focus=true;
 int mMouse_EventLastButtonsPressed=1,mSidebar_SmallMode=0,mMouse_Button_Left_Toggle=-1;
 bool mMissionVisualBlockedPress=false,mButtonPressRight=false,mMouse_Button_LeftRight_Toggle2=false;
 int mMouseSpriteNew=-1,mMouseX_Offset=0,mMouseY_Offset=0,targetCalls=0;
 int16 targetX=0,targetY=0;
 void Squad_Member_Target_Set(){++targetCalls;targetX=mMouseX;targetY=mMouseY;}void NativeRightPath();
 openfodder::MissionVisualRoster CaptureMissionVisualRoster() const;bool ReprojectMissionVisualMouse(int16&,int16&);
 void RefreshMissionVisualRightHold();
 void Squad_Walk_Target_Reset(int){++resets;}void Squad_Member_Click_Check();
};
static uint64_t testNow=1000000000ull;
'''+native+'\n'+capture+'\n'+refresh+'\n'+inverse+'\nvoid cFodder::NativeRightPath(){\n'+right+'loc_30814:;\n}\n'+r'''
int main(){using namespace openfodder;size_t cases=0;
 for(int selected=-1;selected<4;++selected)for(int count:{2,7}){
  sSprite actors[9];MissionVisualRoster roster;roster.selected=selected;roster.counts={{int8_t(count),3,2,1}};
  cFodder seed;seed.mSquad_Selected=int16(selected);seed.mCameraX=64<<16;seed.mCameraY=32<<16;
  for(int n=0;n<4;++n)seed.mSquads_TroopCount[n]=roster.counts[n];
  for(size_t n=0;n<9;++n){actors[n]={int16(100+n*3),int16(100+n*2),int16(n%3),int16(n%4),&actors[n]};
   seed.mGame_Data.mSoldiers_Allocated[n].mSprite=&actors[n];
   roster.allies[n]={7,n+1,n,double(actors[n].mPosX),double(actors[n].mPosY),actors[n].mHeight,actors[n].field_32,true};}
  seed.mGame_Data.mSoldiers_Allocated[1].mSprite=nullptr;roster.allies[1].valid=false;
  seed.mGame_Data.mSoldiers_Allocated[3].mSprite=INVALID_SPRITE_PTR;roster.allies[3].valid=false;
  for(int x=95;x<145;++x)for(int y=75;y<130;++y){
   auto native=seed;native.mMouseX=int16(x-64+15);native.mMouseY=int16(y-32+3);native.Squad_Member_Click_Check();
   const auto hit=ProbeMissionVisualAlly(roster,x,y);
   if(hit.action==MissionVisualClick::Select)assert(native.mSquad_Member_Clicked_TroopPtr==actors[hit.allocation].mMissionTroop);
   else if(hit.action==MissionVisualClick::Join)assert(native.mSquad_Join_TargetSprite[selected]==&actors[hit.allocation] && native.resets==1);
   else assert(!native.mSquad_Member_Clicked_TroopPtr && !native.resets);
   auto live=roster;int16_t mx=int16(x-64+15),my=int16(y-32+3);
   assert(ReprojectMissionVisualSelection(roster,live,64,32,mx,my));
   if(hit.allocation<9){
    live.allies[hit.allocation].generation++;
    assert(!ReprojectMissionVisualSelection(roster,live,64,32,mx,my));
   }
   ++cases;
  }
 }
 MissionVisualRoster shown;shown.selected=0;shown.counts={{2,2,0,0}};
 shown.allies[0]={9,4,0,100,100,0,0,true};auto live=shown;live.allies[0].x+=20;live.allies[0].y+=7;
 int16_t x=105-64+15,y=94-32+3;assert(ReprojectMissionVisualSelection(shown,live,64,32,x,y));
 assert(x==125-64+15 && y==101-32+3);
 live.allies[1]={9,8,1,100,100,0,1,true}; // earlier allocation still wins after remapping.
 live.allies[0].valid=false;x=105-64+15;y=94-32+3;
 assert(!ReprojectMissionVisualSelection(shown,live,64,32,x,y));
#ifdef _WIN32
 _putenv_s("OPENFODDER_SCR60_VISUAL","1");
#else
 setenv("OPENFODDER_SCR60_VISUAL","1",1);
#endif
 cFodder engine;engine.mCameraX=64<<16;engine.mCameraY=32<<16;
 engine.mSprites[0]={120,107,0,0,&engine.mSprites[0],4,false};
 engine.mSquads[0][0]=&engine.mSprites[0];engine.mGame_Data.mSoldiers_Allocated[0].mSprite=&engine.mSprites[0];
 engine.mSquads_TroopCount[0]=2;
 auto token=std::make_shared<MissionVisualInput>();token->visual=true;token->scene=7;token->epoch=1;token->publication=1;token->inputScene=1;
 token->screen=ScreenTransform::FromDraw(640,450,640,450,{16,16,320,225},{0,0,640,450});
 token->cameraX=token->mapX=64;token->cameraY=token->mapY=32;token->visualMapX=64;token->visualMapY=32;
 token->expiresNs=testNow+1000000000ull;
 token->roster=engine.CaptureMissionVisualRoster();token->roster.allies[0].x=100;token->roster.allies[0].y=100;
 engine.mMouse_EventLastPosition={176,122};engine.mMouse_EventMissionInput=token;engine.window.input=token;
 int16_t px=0,py=0;assert(engine.ReprojectMissionVisualMouse(px,py)&&px==76&&py==72);
 assert(engine.mMouse_Button_Left_Toggle==-1); // Probe never consumes native transition.
 engine.mMouseX=px;engine.mMouseY=py;engine.Squad_Member_Click_Check();
 assert(engine.mSquad_Member_Clicked_TroopPtr==&engine.mSprites[0]);
 token->roster.allies[0].x=100.5;token->roster.allies[0].y=100.25;
 engine.mMouse_EventLastPosition={175,109};
 assert(engine.ReprojectMissionVisualMouse(px,py)&&px==75&&py==65); // Fractional shown hotspot, current native hit.
 token->roster.allies[0].x=100;token->roster.allies[0].y=100;engine.mMouse_EventLastPosition={176,122};
 engine.mSprites[0].mPresentationGeneration++;
 assert(!engine.ReprojectMissionVisualMouse(px,py)&&engine.window.requested&&engine.mMissionVisualBlockedPress);
 engine.mSprites[0].mPresentationGeneration--;engine.mMissionVisualBlockedPress=false;engine.mButtonPressRight=true; // Physical release before new fire intention.
 assert(engine.ReprojectMissionVisualMouse(px,py)&&px==56&&py==65); // Fire retains ground intention.
 engine.mButtonPressRight=false;auto newer=std::make_shared<MissionVisualInput>(*token);newer->epoch=2;engine.window.input=newer;
 assert(!engine.ReprojectMissionVisualMouse(px,py));
 engine.window.input=token;token->expiresNs=0;engine.mMissionVisualBlockedPress=false;
 assert(!engine.ReprojectMissionVisualMouse(px,py));
 const int rejectedRequests=engine.window.requests;
 for(int n=0;n<16;++n)assert(!engine.ReprojectMissionVisualMouse(px,py)&&engine.window.requests==rejectedRequests);
 engine.mMouse_EventLastButtonsPressed=0;engine.mMouse_Button_Left_Toggle=0;engine.mMissionVisualBlockedPress=false;engine.window.requested=false;
 px=23;py=44;
 for(int n=0;n<64;++n)assert(engine.ReprojectMissionVisualMouse(px,py)&&px==23&&py==44&&!engine.window.requested);
 engine.mMouse_EventLastButtonsPressed=1;engine.mMouse_Button_Left_Toggle=-1;
 assert(!engine.ReprojectMissionVisualMouse(px,py)&&engine.window.requested);
 // Admit the original right down once, then let that exact immutable event
 // expire. Only genuinely new physical samples continue the existing hold.
 engine.mMissionVisualBlockedPress=false;engine.mMouse_EventLastButtonsPressed=2;
 engine.mButtonPressRight=true;engine.mMouse_Button_Left_Toggle=0;
 auto down=std::make_shared<MissionVisualInput>(*token);down->expiresNs=testNow+1000;
 auto nativeDown=std::make_shared<MissionVisualInput>(*down);nativeDown->visual=false;
 engine.mMouse_EventMissionInput=nativeDown;engine.window.input=nativeDown;
 assert(engine.ReprojectMissionVisualMouse(px,py)&&engine.mMissionVisualRightOrigin==nativeDown);
 engine.window.sample={down,{176,122},testNow,true};engine.window.input=down;
 engine.RefreshMissionVisualRightHold();
 assert(engine.mMouse_HeldMissionInput==down&&engine.ReprojectMissionVisualMouse(px,py));
 assert(engine.mMouse_EventMissionInput==nativeDown&&!nativeDown->visual);
 engine.mMouseX=12;engine.mMouseY=34;
 engine.NativeRightPath();
 assert(engine.targetCalls==1&&engine.targetX==px&&engine.targetY==py);
 assert(engine.mMouseX==12&&engine.mMouseY==34); // Restore cursor after world dispatch.
 engine.targetCalls=0;
 engine.mMouse_HeldMissionInput.reset();engine.mMissionVisualRightOrigin.reset();
 engine.mMouse_EventMissionInput=down;engine.window.input=down;
 assert(engine.ReprojectMissionVisualMouse(px,py)&&engine.mMissionVisualRightOrigin==down);
 const auto originalExpiry=down->expiresNs;
 cFodder nativeRight;nativeRight.mButtonPressRight=true;
 for(const auto& origin:{down,nativeDown}){
 engine.mMouse_EventMissionInput=origin;engine.mMissionVisualRightOrigin=origin;
 engine.targetCalls=nativeRight.targetCalls=0;
 for(int n=0;n<180;++n){
   testNow+=60000000ull;
   auto shown=std::make_shared<MissionVisualInput>(*down);
   shown->publication=2+n;shown->expiresNs=testNow+10000000;
   shown->visualMapX=64+n*.25;shown->visualMapY=32+n*.125;
   engine.window.input=shown;
   engine.window.sample={shown,{176,122},testNow,true};
   engine.RefreshMissionVisualRightHold();
   assert(engine.mMouse_HeldMissionInput==shown&&engine.mMouse_EventMissionInput==origin);
   assert(engine.ReprojectMissionVisualMouse(px,py));
   engine.NativeRightPath();nativeRight.NativeRightPath();
   assert(engine.targetCalls==nativeRight.targetCalls&&engine.targetCalls==n+1);
   assert(px==int(std::floor(88+shown->visualMapX-64))-32);
   assert(py==int(std::floor(61+shown->visualMapY-32))+4);
   assert(engine.targetX==px&&engine.targetY==py);
   assert(engine.mMouseX==12&&engine.mMouseY==34);
   assert(down->expiresNs==originalExpiry&&testNow>down->expiresNs);
 }
 }
 engine.mMouse_EventMissionInput=down;engine.mMissionVisualRightOrigin=down;
 auto sample=engine.window.sample;
 for(int reject=0;reject<8;++reject){
   auto bad=sample;auto image=std::make_shared<MissionVisualInput>(*sample.input);bad.input=image;
   if(reject==0)bad.rightOnly=false;
   if(reject==1)image->epoch++;
   if(reject==2)image->scene++;
   if(reject==3)image->expiresNs=testNow-1;
   if(reject==4)bad.sampledNs=testNow+1;
   if(reject==5)image->publication=0;
   if(reject==6)bad.window.x=-1;
   if(reject==7)bad.window.y=1e40;
   engine.window.sample=bad;engine.RefreshMissionVisualRightHold();
   assert(!engine.mMouse_HeldMissionInput);
 }
 engine.window.sample=sample;engine.mWindow_Focus=false;engine.RefreshMissionVisualRightHold();
 assert(!engine.mMissionVisualRightOrigin&&!engine.mMouse_HeldMissionInput);
 engine.mWindow_Focus=true;engine.RefreshMissionVisualRightHold();
 assert(!engine.mMouse_HeldMissionInput); // A physical sample cannot admit a rejected down.
 engine.mMissionVisualBlockedPress=false;
 assert(!engine.ReprojectMissionVisualMouse(px,py)); // Original expired down remains rejected.
 engine.mMouse_EventLastButtonsPressed=0;engine.mButtonPressRight=false;
 engine.RefreshMissionVisualRightHold();
 assert(!engine.mMissionVisualRightOrigin&&!engine.mMouse_HeldMissionInput);
 engine.NativeRightPath();assert(engine.targetCalls==180); // Up ends firing.
 std::cout<<"PASS right hold: 360 native/visual-down target polls with effective coordinates, restored cursor, unchanged expired down, 8 rejects, focus loss and release\n";
 std::cout<<"PASS idle/held input: 64 expired idle observations request no native frame, 16 held observations request no repeat recovery, new expired click rejected\n";
 std::cout<<"PASS actual physical inverse: moving identity, native action, no consumed toggle, no right autoaim, stale epoch/age rejection\n";
 std::cout<<"PASS actual native selection: "<<cases<<" hotspot/action/allocation cases, stale identity and moving actor\n";
}
'''
    clock='uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count())'
    assert code.count(clock)==1
    code=code.replace(clock,'testNow')
    clock2='uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(\n        std::chrono::steady_clock::now().time_since_epoch()).count())'
    assert code.count(clock2)==1
    return code.replace(clock2,'testNow')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--emit',type=Path);args=parser.parse_args()
    if args.emit:args.emit.write_text(build())
    else:
        root=Path(__file__).resolve().parents[2]
        with tempfile.TemporaryDirectory() as d:
            src=Path(d)/'selection.cpp';exe=Path(d)/'selection';src.write_text(build())
            subprocess.run(['g++','-std=c++14','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I'+str(root/'Source'),str(src),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=1'})
