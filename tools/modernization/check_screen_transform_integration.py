"""Actual Window render/present/inverse and alternate Mouse block, with SDL doubles.
No real GPU/input claim. GPL-3.0-or-later.
"""
from pathlib import Path
import os, subprocess, tempfile, re
from check_final_timer_equivalence import function
from screen_mouse_contract import without_screen_mouse
from screen_window_contract import verify_window_integration

ROOT=Path(__file__).resolve().parents[2]


def build(shader_resize_only=False):
    # Audit all desktop texture/present sinks, so a future bypass cannot silently
    # omit the common policy. Browser callers use Window; native input remains separate.
    sinks={}
    for path in list((ROOT/'Source').rglob('*.cpp'))+list((ROOT/'Source').rglob('*.hpp')):
        for api in re.findall(r'\b(SDL_Render(?:Texture\w*|Geometry\w*|Present))\s*\(',path.read_text()):
            key=(path.relative_to(ROOT).as_posix(),api)
            sinks[key]=sinks.get(key,0)+1
    assert sinks=={('Source/WindowHD.cpp','SDL_RenderTexture'):1,
                   ('Source/Utils/MissionVisualShaderSDL.hpp','SDL_RenderTexture'):1,
                   ('Source/Utils/MissionVisualSDL.hpp','SDL_RenderTexture'):2,
                   ('Source/Utils/SoldierArtSDL.hpp','SDL_RenderTexture'):4,
                   ('Source/Utils/OrderedSoldierSDL.hpp','SDL_RenderTexture'):4,
                   ('Source/Window.cpp','SDL_RenderTexture'):2,
                   ('Source/Window.cpp','SDL_RenderPresent'):1,
                   ('Source/VideoMPEG.cpp','SDL_RenderTexture'):1}, sinks
    window=(ROOT/'Source/Window.cpp').read_text()
    classic_window=subprocess.check_output(['git','show','ff15219680b289abf207fdc23fc436a9f390e649:Source/Window.cpp'],cwd=ROOT,text=True)
    verify_window_integration(window,classic_window)
    mouse=(ROOT/'Source/Mouse.cpp').read_text()
    old=subprocess.check_output(['git','show','7eeb6f777cc2ddfd9c615a2a94eef69bd3625c41:Source/Mouse.cpp'],cwd=ROOT,text=True)
    signature='if (mStartParams->mMouseAlternative)'
    block=function(mouse,signature)
    assert without_screen_mouse(mouse)==old, 'Other mouse effects changed'
    prefix=r'''
#include <cassert>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <mutex>
#include <atomic>
#include <stdexcept>
#ifdef _WIN32
int setenv(const char*k,const char*v,int){return _putenv_s(k,v);}
int unsetenv(const char*k){return _putenv_s(k,"");}
#endif
#include "Utils/ScreenTransform.hpp"
#include "Utils/MissionVisualInput.hpp"
#include "Utils/MissionTemporalData.hpp"
#include "Utils/MissionHDInput.hpp"
#include "Utils/PresentationOptions.hpp"
#include "Utils/ResolvedSpriteResource.hpp"
#include "Utils/NativePlay.hpp"
using int16=int16_t;
struct SDL_Window{};struct SDL_Renderer{};struct SDL_Texture{};
constexpr unsigned SDL_WINDOW_HIDDEN=1,SDL_WINDOW_MINIMIZED=2;
unsigned shaderWindowFlags=0;unsigned SDL_GetWindowFlags(SDL_Window*){return shaderWindowFlags;}
struct SDL_FRect{float x,y,w,h;};struct SDL_Rect{int x,y,w,h;};
enum SDL_RendererLogicalPresentation{SDL_LOGICAL_PRESENTATION_DISABLED,SDL_LOGICAL_PRESENTATION_LETTERBOX};
struct SDL_DisplayMode{int w=1920,h=1080;};using SDL_DisplayID=int;
int ww=640,wh=400,pw=640,ph=400;bool drawOK=true,presentOK=true,target=false,clip=false,sizeOK=true;
float rendererScale=1;int viewportX=0;bool logical=false;
SDL_FRect drawnSource{},drawnDestination{};int draws=0,sizeQueries=0;
bool SDL_GetWindowSize(SDL_Window*,int*w,int*h){++sizeQueries;*w=ww;*h=wh;return sizeOK;}
bool SDL_GetRenderOutputSize(SDL_Renderer*,int*w,int*h){++sizeQueries;*w=pw;*h=ph;return sizeOK;}
SDL_Texture* SDL_GetRenderTarget(SDL_Renderer*){static SDL_Texture t;return target?&t:nullptr;}
bool SDL_GetRenderScale(SDL_Renderer*,float*x,float*y){*x=*y=rendererScale;return true;}
bool SDL_GetRenderViewport(SDL_Renderer*,SDL_Rect*r){*r={viewportX,0,pw,ph};return true;}
bool SDL_RenderClipEnabled(SDL_Renderer*){return clip;}
bool SDL_GetRenderLogicalPresentation(SDL_Renderer*,int*w,int*h,SDL_RendererLogicalPresentation*m){*w=*h=0;*m=logical?SDL_LOGICAL_PRESENTATION_LETTERBOX:SDL_LOGICAL_PRESENTATION_DISABLED;return true;}
bool SDL_RenderTexture(SDL_Renderer*,SDL_Texture*,SDL_FRect*s,SDL_FRect*d){drawnSource=s?*s:SDL_FRect{};drawnDestination=*d;++draws;return drawOK;}
bool SDL_RenderPresent(SDL_Renderer*){return presentOK;}
bool systemCursor=false;
float sampledX=100,sampledY=100;unsigned sampledButtons=4;
constexpr unsigned SDL_BUTTON_RMASK=4;
unsigned SDL_GetMouseState(float*x,float*y){*x=sampledX;*y=sampledY;return sampledButtons;}
bool SDL_ShowCursor(){systemCursor=true;return true;}
bool SDL_HideCursor(){systemCursor=false;return true;}
void SDL_SetRenderDrawColor(SDL_Renderer*,int,int,int,int){}bool SDL_RenderClear(SDL_Renderer*){return true;}
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window*){return 1;}SDL_DisplayID SDL_GetPrimaryDisplay(){return 1;}
const SDL_DisplayMode* SDL_GetCurrentDisplayMode(SDL_DisplayID){static SDL_DisplayMode m;return &m;}
struct cDimension{int mWidth=320,mHeight=200;int getWidth()const{return mWidth;}int getHeight()const{return mHeight;}};
struct cSurface{bool loaded=false;bool isLoadedImage()const{return loaded;}int width=352,height=232;SDL_Texture* GetTexture(){return nullptr;}int GetWidth(){return width;}int GetHeight(){return height;}};
struct Position{int mX=0,mY=0;};
enum eEventType{eEvent_None,eEvent_Focus,eEvent_MouseEnter,eEvent_MouseLeave,eEvent_KeyDown,eEvent_KeyUp,
 eEvent_MouseLeftDown,eEvent_MouseRightDown,eEvent_MouseLeftUp,eEvent_MouseRightUp,eEvent_MouseMove,eEvent_MouseWheel,eEvent_Quit};
struct cEvent{eEventType mType=eEvent_None;bool mHasFocus=false;int mButton=0;
 Position mPosition,mPositionRelative;std::shared_ptr<const openfodder::MissionVisualInput> mMissionInput;
 std::shared_ptr<const openfodder::NativePlayPointer> mPlayInput;};
struct cWindow{
 SDL_Window*mWindow=nullptr;SDL_Renderer*mRenderer=nullptr;bool mWindowMode=true;
 cDimension mScreenSize;std::mutex mScreenTransformMutex;
 openfodder::ScreenTransform mPendingScreenTransform,mPresentedScreenTransform;
 bool mPendingScreenClassic=false,mPresentedScreenClassic=false;
 unsigned mPendingScreenScene=0,mPresentedScreenScene=0;
 uint64_t mScreenEpoch=1,mScreenPublication=0,mPendingMissionScene=0;
 std::shared_ptr<const openfodder::MissionVisualInput> mPresentedMissionInput,mPendingMissionInput;
 openfodder::MissionVisualPointerSample mMissionVisualPointerSample;bool mHasFocus=true;
 void SampleMissionVisualPointer();openfodder::MissionVisualPointerSample SampledMissionVisualPointer();
 std::atomic<bool> mMissionCursorInBand{false};bool mSystemMissionCursorShown=false;bool mLastPresentOK=false,mLastClearOK=false;
 bool mShaderRenderer=false;int mShaderOutputWidth=0,mShaderOutputHeight=0;
 void SetMissionCursorInBand(bool v){mMissionCursorInBand.store(v);}
 bool IsMissionCursorInBand() const;unsigned FittedInputScene() const;
 openfodder::MissionWindowInput CaptureMissionWindowInput() const;
 SDL_Renderer* GetRenderer(){return mRenderer;}
 cDimension GetWindowSize(){return {640,mScreenSize.mHeight*2};}
 int hdCalls=0;
 int TryRenderMissionHD(cSurface*,const SDL_FRect&,const SDL_FRect&){++hdCalls;return -1;}
 int RenderSealedMissionHD(cSurface*,const SDL_FRect&,const SDL_FRect&,const openfodder::MissionHDInput&){++hdCalls;return -1;}
 void BeginVideoPresentation();void RenderAt(cSurface*,bool=false,const openfodder::MissionHDInput* =nullptr);void RenderShrunk(cSurface*);void FrameEnd();void InvalidateScreenTransform();
 std::shared_ptr<const openfodder::MissionVisualInput> PresentedMissionInput();
 openfodder::ScreenMouseResult MapMissionMouse(int,int,int16&,int16&,const std::shared_ptr<const openfodder::MissionVisualInput>& = {});
};
struct Params{
 bool mFitPresentation=false;
 bool ScreenTransformEnabled() const{return openfodder::PresentationFlag(std::getenv("OPENFODDER_MISSION_SCREEN_TRANSFORM"),mFitPresentation);}
 bool ScreenFitEnabled() const{return openfodder::PresentationFlag(std::getenv("OPENFODDER_MISSION_SCREEN_FIT"),mFitPresentation);}
 bool mUnitTesting=true,mMouseAlternative=true,mMouseLocked=false,mIntegerScaling=false,mDemoPlayback=false;};
struct cFodder{
 Params params;Params*mParams=&params,*mStartParams=&params;cWindow*mWindow=nullptr;
 bool mBriefing_Screen_Active=false,mRecruit_Screen_Active=false;
 cSurface* mSurfaceRecruit=nullptr;
 cSurface* mSurfaceMapOverview=nullptr; cSurface* mSurface=nullptr;
 bool mPhase_In_Progress=true,mPhase_Paused=false,mPhase_ShowMapOverview=false,mInterruptCallback=false,mWindow_Focus=true;
 uint64_t mPresentationScene=1;
 std::shared_ptr<const openfodder::MissionVisualInput> mMouse_EventMissionInput;
 std::shared_ptr<const openfodder::MissionVisualInput> mMissionVisualRightOrigin,mMouse_HeldMissionInput;
 std::shared_ptr<const openfodder::NativePlayPointer> mNativePlayCurrent,mNativePlayDown;
 Position mMouse_HeldMissionPosition;
 Position mMouse_EventLastPosition,mMouse_EventLastPositionRelative,mMouse_EventLastWheel;
 int16 mInputMouseX=0,mInputMouseY=0;int mMouse_EventLastButtonsPressed=0,mMouseButtonStatus=0;
 bool mWindow_MouseInside=false;int keyCalls=0,exitCalls=0;
 void keyProcess(int,bool){++keyCalls;}void Exit(int){++exitCalls;}
 void eventProcess(const cEvent&);void eventProcessClassic(const cEvent&);
 void HandleAlternate();
};cFodder fodder; cFodder*g_Fodder=&fodder;
const int16 MOUSE_POSITION_X_ADJUST=-32,MOUSE_POSITION_Y_ADJUST=4;
'''
    code=prefix
    for sig in ['openfodder::MissionWindowInput cWindow::CaptureMissionWindowInput(', 'void cWindow::RenderAt(', 'void cWindow::RenderShrunk(', 'void cWindow::FrameEnd(',
                'std::shared_ptr<const openfodder::MissionVisualInput> cWindow::PresentedMissionInput(', 'void cWindow::BeginVideoPresentation(', 'bool cWindow::IsMissionCursorInBand(', 'unsigned cWindow::FittedInputScene(', 'void cWindow::InvalidateScreenTransform(', 'openfodder::ScreenMouseResult cWindow::MapMissionMouse(']:
        code+=function(window,sig)+'\n'
    events=(ROOT/'Source/Fodder.cpp').read_text()
    for sig in ('void cWindow::SampleMissionVisualPointer(', 'openfodder::MissionVisualPointerSample cWindow::SampledMissionVisualPointer('):
        code+=function(window,sig,preserve_audit=True)+'\n'
    classic_events=subprocess.check_output(['git','show','7eeb6f777cc2ddfd9c615a2a94eef69bd3625c41:Source/Fodder.cpp'],cwd=ROOT,text=True)
    code+=function(events,'void cFodder::eventProcess(',preserve_audit=True)+'\n'
    code+=function(classic_events,'void cFodder::eventProcess(',preserve_audit=True).replace('::eventProcess(', '::eventProcessClassic(',1)+'\n'
    code+='cWindow*g_Window=nullptr; struct cVideoMPEG{SDL_Texture*mTexture=nullptr;int mVideoWidth=640,mVideoHeight=480;void Render();};\n'
    code+=function((ROOT/'Source/VideoMPEG.cpp').read_text(),'void cVideoMPEG::Render(')+'\n'
    code+='void cFodder::HandleAlternate(){const cDimension scale{2,2};mMouseButtonStatus=mMouse_EventLastButtonsPressed;'+block+'}\n'
    code+=r'''
int main(){
 setenv("OPENFODDER_MISSION_SCREEN_TRANSFORM","1",1);
 cWindow win;cSurface image;fodder.mWindow=&win;
 using R=openfodder::ScreenMouseResult;int16 x=123,y=456;
 assert(win.MapMissionMouse(100,100,x,y)==R::Blocked);
 win.RenderAt(&image,true);
 assert(win.MapMissionMouse(100,100,x,y)==R::Blocked); // pending is not presented
 win.FrameEnd();
 assert(drawnSource.x==16 && drawnSource.y==16 && drawnDestination.w==640);
 // The active mission sink consumes captured options even with no live world.
 openfodder::MissionHDInput sealed;sealed.window=win.CaptureMissionWindowInput();
 const auto priorSource=drawnSource,priorDestination=drawnDestination;
 auto* savedFodder=g_Fodder;g_Fodder=nullptr;
 for(int i=0;i<5;++i){
  win.RenderAt(&image,true,&sealed);
  assert(drawnSource.x==priorSource.x && drawnSource.y==priorSource.y && drawnSource.w==priorSource.w && drawnSource.h==priorSource.h);
  assert(drawnDestination.x==priorDestination.x && drawnDestination.y==priorDestination.y && drawnDestination.w==priorDestination.w && drawnDestination.h==priorDestination.h);
 }
 g_Fodder=savedFodder;win.FrameEnd();
 printf("PASS sealed window: five real RenderAt calls without live world; source crop and output transform unchanged\n");

 // Exhaustive legacy quantization at every window coordinate, PC and Amiga.
 int points=0;
 for(int h:{200,225}){
   wh=ph=h*2;win.mScreenSize.mHeight=h;win.RenderAt(&image,true);win.FrameEnd();
   for(int py=0;py<wh;++py)for(int px=0;px<ww;++px){
     assert(win.MapMissionMouse(px,py,x,y)==R::Mapped);
     assert(x==px/2-32 && y==py/2+4);++points;
   }
 }
 assert(points==544000);
 wh=ph=400;win.mScreenSize.mHeight=200;
 // Actual destination remains 640x400; enlarged window leaves uncovered bands.
 ww=pw=1001;wh=ph=777;win.RenderAt(&image,true);win.FrameEnd();
 assert(win.MapMissionMouse(640,200,x,y)==R::Blocked);
 assert(win.MapMissionMouse(300,400,x,y)==R::Blocked);
 assert(win.MapMissionMouse(-1,20,x,y)==R::Blocked);
 // Held band press cannot become a world order on re-entry.
 fodder.mMouse_EventLastPosition={800,200};fodder.mMouse_EventLastButtonsPressed=1;
 fodder.HandleAlternate();assert(fodder.mMouseButtonStatus==0);
 fodder.mMouse_EventLastPosition={200,200};fodder.HandleAlternate();
 assert(fodder.mMouseButtonStatus==0 && fodder.mInputMouseX==68 && fodder.mInputMouseY==104);
 fodder.mMouse_EventLastButtonsPressed=0;fodder.HandleAlternate();
 fodder.mMouse_EventLastButtonsPressed=1;fodder.HandleAlternate();assert(fodder.mMouseButtonStatus==1);
 // DPI inverse must track what was actually drawn, not multiply the canvas again.
 ww=320;wh=200;pw=640;ph=400;win.RenderAt(&image,true);win.FrameEnd();
 assert(win.MapMissionMouse(160,100,x,y)==R::Mapped && x==128 && y==104);
 auto origin=win.mPresentedScreenTransform.StorageToOutput({16,16});assert(origin.x==0 && origin.y==0);
 ++ww;assert(win.MapMissionMouse(160,100,x,y)==R::Blocked);--ww;
 win.InvalidateScreenTransform();assert(win.MapMissionMouse(100,100,x,y)==R::Blocked);
 win.RenderAt(&image,true);presentOK=false;win.FrameEnd();assert(win.MapMissionMouse(100,100,x,y)==R::Blocked);presentOK=true;
 drawOK=false;win.RenderAt(&image,true);win.FrameEnd();assert(win.MapMissionMouse(100,100,x,y)==R::Blocked);drawOK=true;

 // Fit: independent expected rect and inverse, all target modes and DPI ratios.
 setenv("OPENFODDER_MISSION_SCREEN_FIT","1",1);
 int fitCases=0;
 for(auto size : {cDimension{640,480},{800,600},{1024,768},{1152,864},
    {1280,960},{1400,1050},{1600,1200},{1920,1440},{2048,1536},{2880,2160},
    {1280,720},{1600,900},{1920,1080},{2560,1440},{3200,1800},{3840,2160},
    {1366,768},{2560,1920},{1001,777}}) {
  for(int dpi : {100,125,150,175,200,300})for(int h : {200,225}) {
   pw=size.mWidth;ph=size.mHeight;ww=pw*100/dpi;wh=ph*100/dpi;
   win.mScreenSize.mHeight=h;
   win.InvalidateScreenTransform();
   assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Blocked);
   win.RenderAt(&image,true);win.FrameEnd();
   assert(win.mPresentedScreenTransform.valid);
   const double scale=std::min(double(pw)/320,double(ph)/h);
   assert(std::abs(drawnDestination.w-320*scale)<0.001);
   assert(std::abs(drawnDestination.h-h*scale)<0.001);
   assert(std::abs(drawnDestination.x-(pw-320*scale)/2)<0.001);
   assert(std::abs(drawnDestination.y-(ph-h*scale)/2)<0.001);
   for(int cy=0;cy<wh;cy+=7)for(int cx=0;cx<ww;cx+=7) {
    const double ox=double(cx)*pw/ww,oy=double(cy)*ph/wh;
    const auto d=drawnDestination;
    const bool inside=ox>=d.x && oy>=d.y && ox<double(d.x)+d.w && oy<double(d.y)+d.h;
    const auto result=win.MapMissionMouse(cx,cy,x,y);
    assert(result==(inside?R::Mapped:R::Band));
    if(inside) {
     assert(x==int(std::floor((ox-d.x)*320/d.w))-32);
     assert(y==int(std::floor((oy-d.y)*h/d.h))+4);
    }
   }
   ++fitCases;
  }
 }
 assert(fitCases==228);

 // User report: UHD desktop at 300%. Sweep into/out of both bands with no
 // click, using actual Mouse adapter. In-band position retention is explicit;
 // the first in-image sample must update immediately (no delayed recapture).
 pw=3840;ph=2160;ww=1280;wh=720;
 for(int h : {200,225}) {
  win.mScreenSize.mHeight=h;win.RenderAt(&image,true);win.FrameEnd();
  fodder.mMouse_EventLastButtonsPressed=0;
  for(int direction : {-1,1})for(int i=0;i<ww;++i) {
   const int cx=direction>0?i:ww-1-i;
   const int16 beforeX=fodder.mInputMouseX,beforeY=fodder.mInputMouseY;
   const auto result=win.MapMissionMouse(cx,wh/2,x,y);
   fodder.mMouse_EventLastPosition={cx,wh/2};fodder.HandleAlternate();
   if(result==R::Mapped) {
    assert(fodder.mInputMouseX==x && fodder.mInputMouseY==y);
   } else {
    assert(result==R::Band);
    assert(fodder.mInputMouseX==beforeX && fodder.mInputMouseY==beforeY);
   }
   assert(fodder.mMouseButtonStatus==0);
   assert(win.IsMissionCursorInBand()==(result==R::Band));
   win.RenderAt(&image,true);win.FrameEnd();
   assert(systemCursor==(result==R::Band));
  }
 }
 // Suppression is presentation-only; scope changes restore the native cursor policy.
 win.SetMissionCursorInBand(true);
 fodder.mPhase_Paused=true;assert(!win.IsMissionCursorInBand());fodder.mPhase_Paused=false;
 fodder.params.mDemoPlayback=true;assert(!win.IsMissionCursorInBand());fodder.params.mDemoPlayback=false;
 win.RenderAt(&image,false);win.FrameEnd();assert(!systemCursor);
 win.SetMissionCursorInBand(false);
 // New bands also suppress a held press on re-entry.
 pw=ww=1920;ph=wh=1080;win.mScreenSize.mHeight=200;
 win.RenderAt(&image,true);win.FrameEnd();
 fodder.mMouse_EventLastPosition={0,540};fodder.mMouse_EventLastButtonsPressed=1;
 fodder.HandleAlternate();assert(fodder.mMouseButtonStatus==0);
 fodder.mMouse_EventLastPosition={960,540};fodder.HandleAlternate();
 assert(fodder.mMouseButtonStatus==0 && fodder.mInputMouseX==128 && fodder.mInputMouseY==104);
 fodder.mMouse_EventLastButtonsPressed=0;fodder.HandleAlternate();
 fodder.mMouse_EventLastButtonsPressed=1;fodder.HandleAlternate();assert(fodder.mMouseButtonStatus==1);
 unsetenv("OPENFODDER_MISSION_SCREEN_FIT");
 win.RenderAt(&image,true);win.FrameEnd();
 assert(drawnDestination.x==0 && drawnDestination.w==640 && drawnDestination.h==400);
 ww=320;wh=200;pw=640;ph=400;
 setenv("OPENFODDER_MISSION_SCREEN_FIT","1",1);
 // Unsupported SDL state falls back as a pair: original draw and classic mouse.
 for(int mode=0;mode<5;++mode){
   target=mode==0;clip=mode==1;logical=mode==2;rendererScale=mode==3?2:1;viewportX=mode==4?1:0;
   win.RenderAt(&image,true);win.FrameEnd();assert(win.MapMissionMouse(100,100,x,y)==R::Classic);
   assert(drawnDestination.x==0 && drawnDestination.w==640 && drawnDestination.h==400);
 }
 target=clip=logical=false;rendererScale=1;viewportX=0;
 win.RenderAt(&image,true);win.FrameEnd();fodder.mWindow_Focus=false;
 assert(win.MapMissionMouse(100,100,x,y)==R::Blocked);fodder.mWindow_Focus=true;
 fodder.mPhase_Paused=true;assert(win.MapMissionMouse(100,100,x,y)==R::Classic);fodder.mPhase_Paused=false;
 fodder.mPhase_ShowMapOverview=true;assert(win.MapMissionMouse(100,100,x,y)==R::Classic);fodder.mPhase_ShowMapOverview=false;
 win.RenderAt(&image,false);win.FrameEnd();assert(win.MapMissionMouse(100,100,x,y)==R::Blocked);
 win.RenderAt(&image,true);win.FrameEnd();win.RenderShrunk(&image);win.FrameEnd();assert(!win.mPresentedScreenTransform.valid);
 win.mWindowMode=false;assert(win.MapMissionMouse(100,100,x,y)==R::Blocked);
 setenv("OPENFODDER_MISSION_SCREEN_FIT","0",1);assert(win.MapMissionMouse(100,100,x,y)==R::Classic);
 setenv("OPENFODDER_MISSION_SCREEN_FIT","1",1);win.mWindowMode=true;
 fodder.params.mMouseLocked=true;assert(win.MapMissionMouse(100,100,x,y)==R::Classic);fodder.params.mMouseLocked=false;
 unsetenv("OPENFODDER_MISSION_SCREEN_TRANSFORM");win.RenderAt(&image,true);win.FrameEnd();assert(win.MapMissionMouse(100,100,x,y)==R::Classic);

 // Overview regression: full source, legacy aspect, fitted physical output;
 // it never publishes a mission input transform (overview exits on a click).
 setenv("OPENFODDER_MISSION_SCREEN_TRANSFORM","1",1);
 setenv("OPENFODDER_MISSION_SCREEN_FIT","1",1);
 cSurface overview;fodder.mSurfaceMapOverview=&overview;
 fodder.mPhase_ShowMapOverview=true;fodder.mPhase_Paused=true;
 int overviewCases=0;
 for(auto output : {cDimension{640,480},{1280,720},{1920,1080},{2560,1440},
                    {3840,2160},{1001,777}})
 for(int dpi : {100,125,150,175,200,300})for(int h : {200,225})
 for(int mapSize : {256,1024,2048}) {
  pw=output.mWidth;ph=output.mHeight;ww=pw*100/dpi;wh=ph*100/dpi;
  win.mScreenSize.mHeight=h;overview.width=overview.height=mapSize;
  win.RenderShrunk(&overview);win.FrameEnd();
  const double scale=std::min(double(pw)/320,double(ph)/h);
  assert(std::abs(drawnDestination.w-320*scale)<0.001);
  assert(std::abs(drawnDestination.h-h*scale)<0.001);
  assert(std::abs(drawnDestination.x-(pw-320*scale)/2)<0.001);
  assert(std::abs(drawnDestination.y-(ph-h*scale)/2)<0.001);
  assert(drawnSource.x==0 && drawnSource.y==0);
  assert(drawnSource.w==mapSize && drawnSource.h==mapSize);
  assert(!win.mPresentedScreenTransform.valid && !systemCursor);
  assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Classic);
  ++overviewCases;
 }
 assert(overviewCases==216);
 pw=3840;ph=2160;ww=1280;wh=720;win.mScreenSize.mHeight=200;
 // All shrink sources fit; incompatible renderer/mouse/flags retain classic rectangles.
 for(int mode=0;mode<13;++mode) {
  fodder.mPhase_ShowMapOverview=mode!=0;fodder.mPhase_In_Progress=mode!=1;
  fodder.params.mMouseAlternative=mode!=2;fodder.params.mMouseLocked=mode==3;
  target=mode==4;clip=mode==5;logical=mode==6;rendererScale=mode==7?2:1;
  viewportX=mode==8?1:0;sizeOK=mode!=9;
  setenv("OPENFODDER_MISSION_SCREEN_FIT",mode==10?"0":"1",1);
  setenv("OPENFODDER_MISSION_SCREEN_TRANSFORM",mode==12?"0":"1",1);
  win.RenderShrunk(mode==11?&image:&overview);win.FrameEnd();
  if(mode==0 || mode==1 || mode==11) {
    assert(drawnDestination.x==192 && drawnDestination.y==0 && drawnDestination.w==3456 && drawnDestination.h==2160);
  } else {
    assert(drawnDestination.x==0 && drawnDestination.y==0);
    assert(drawnDestination.w==640 && drawnDestination.h==400);
  }
 }
 fodder.mPhase_ShowMapOverview=fodder.mPhase_In_Progress=true;
 fodder.params.mMouseAlternative=true;fodder.params.mMouseLocked=false;
 target=clip=logical=false;rendererScale=1;viewportX=0;sizeOK=true;
 setenv("OPENFODDER_MISSION_SCREEN_TRANSFORM","1",1);
 win.mWindowMode=false;win.RenderShrunk(&overview);win.FrameEnd();
 assert(drawnDestination.x==192 && drawnDestination.y==0);
 assert(drawnDestination.w==3456 && drawnDestination.h==2160);
 win.mWindowMode=true;fodder.mPhase_ShowMapOverview=fodder.mPhase_Paused=false;
 win.RenderAt(&image,true);win.FrameEnd();
 assert(win.mPresentedScreenTransform.valid);
 assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Mapped && x==128 && y==104);

 // Pause keeps the fitted mission rectangle, including resize/DPI changes.
 // Resume cannot consume coordinates from a paused/old presentation.
 fodder.mSurface=&image;int pauseCases=0;
 for(auto output : {cDimension{640,480},{1280,720},{1920,1080},{2560,1440},
                    {3840,2160},{1001,777}})
 for(int dpi : {100,125,150,175,200,300})for(int h : {200,225}) {
  pw=output.mWidth;ph=output.mHeight;ww=pw*100/dpi;wh=ph*100/dpi;
  win.mScreenSize.mHeight=h;fodder.mPhase_Paused=false;
  win.RenderAt(&image,true);win.FrameEnd();const auto mission=drawnDestination;
  fodder.mPhase_Paused=true;win.RenderAt(&image);win.FrameEnd();
  assert(drawnDestination.x==mission.x && drawnDestination.y==mission.y &&
         drawnDestination.w==mission.w && drawnDestination.h==mission.h);
  assert(!win.mPresentedScreenTransform.valid && !win.mPresentedScreenClassic);
  assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Classic); // paused input scope
  ++pw; ++ww;win.InvalidateScreenTransform();win.RenderAt(&image);win.FrameEnd();
  const double scale=std::min(double(pw)/320,double(ph)/h);
  assert(std::abs(drawnDestination.w-320*scale)<0.001);
  assert(std::abs(drawnDestination.x-(pw-320*scale)/2)<0.001);
  fodder.mPhase_Paused=false;
  assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Blocked);
  win.RenderAt(&image,true);assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Blocked);
  win.FrameEnd();assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Mapped);
  ++pauseCases;
 }
 assert(pauseCases==72);
 // Frozen protagonist publication must not grant a world-input transform.
 fodder.mPhase_Paused=true;setenv("OPENFODDER_PLAYER_CATALOG","1",1);
 {const int before=win.hdCalls;win.RenderAt(&image);win.FrameEnd();assert(win.hdCalls==before+1);
  assert(!win.mPresentedScreenTransform.valid && win.MapMissionMouse(ww/2,wh/2,x,y)==R::Classic);
  fodder.mInterruptCallback=true;win.RenderAt(&image);win.FrameEnd();assert(win.hdCalls==before+1);
  fodder.mInterruptCallback=false;}
 unsetenv("OPENFODDER_PLAYER_CATALOG");fodder.mPhase_Paused=false;
 pw=3840;ph=2160;ww=1280;wh=720;win.mScreenSize.mHeight=200;
 fodder.mPhase_Paused=true;
 for(int mode=0;mode<9;++mode) {
  fodder.mPhase_In_Progress=mode!=0;fodder.mPhase_ShowMapOverview=mode==1;
  fodder.mInterruptCallback=mode==2;image.loaded=mode==3;
  fodder.params.mMouseAlternative=mode!=4;fodder.params.mMouseLocked=mode==5;
  setenv("OPENFODDER_MISSION_SCREEN_FIT",mode==6?"0":"1",1);
  setenv("OPENFODDER_MISSION_SCREEN_TRANSFORM",mode==7?"0":"1",1);
  win.RenderAt(mode==8?&overview:&image);win.FrameEnd();
  if(mode<=3 || mode==8)
    assert(drawnDestination.x==192 && drawnDestination.y==0 && drawnDestination.w==3456 && drawnDestination.h==2160);
  else
    assert(drawnDestination.x==0 && drawnDestination.y==0 && drawnDestination.w==640 && drawnDestination.h==400);
 }
 fodder.mPhase_In_Progress=true;fodder.mPhase_ShowMapOverview=false;
 fodder.mInterruptCallback=false;image.loaded=false;
 fodder.params.mMouseAlternative=true;fodder.params.mMouseLocked=false;
 win.mWindowMode=false;fodder.params.mIntegerScaling=true;win.RenderAt(&image);win.FrameEnd();
 assert(drawnDestination.x==192 && drawnDestination.y==0 && drawnDestination.w==3456 && drawnDestination.h==2160);
 win.mWindowMode=true;fodder.params.mIntegerScaling=false;
 for(int mode=0;mode<6;++mode) {
  target=mode==0;clip=mode==1;logical=mode==2;rendererScale=mode==3?2:1;viewportX=mode==4?1:0;sizeOK=mode!=5;
  win.RenderAt(&image);win.FrameEnd();
  assert(drawnDestination.x==0 && drawnDestination.w==640 && drawnDestination.h==400);
 }
 target=clip=logical=false;rendererScale=1;viewportX=0;sizeOK=true;
 drawOK=false;win.RenderAt(&image);win.FrameEnd();fodder.mPhase_Paused=false;
 assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Blocked);drawOK=true;
 fodder.mPhase_Paused=true;win.RenderAt(&image);presentOK=false;win.FrameEnd();fodder.mPhase_Paused=false;
 assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Blocked);presentOK=true;
 // Persisted preference follows exactly the same draw/inverse path without launcher flags.
 unsetenv("OPENFODDER_MISSION_SCREEN_TRANSFORM");unsetenv("OPENFODDER_MISSION_SCREEN_FIT");
 fodder.params.mFitPresentation=true;fodder.params.mMouseAlternative=true;fodder.params.mMouseLocked=false;
 fodder.mPhase_Paused=false;fodder.mPhase_ShowMapOverview=false;fodder.mInterruptCallback=false;
 win.mWindowMode=true;ww=1280;wh=720;pw=3840;ph=2160;
 win.InvalidateScreenTransform();assert(win.MapMissionMouse(640,360,x,y)==R::Blocked);
 win.RenderAt(&image,true);win.FrameEnd();assert(win.MapMissionMouse(640,360,x,y)==R::Mapped);
 assert(drawnDestination.w>3000 && drawnDestination.w<3840); // PC/Amiga aspect, never stretched
 fodder.params.mFitPresentation=false;win.InvalidateScreenTransform();
 win.RenderAt(&image,true);win.FrameEnd();assert(win.MapMissionMouse(640,360,x,y)==R::Classic);
 // Briefing/recruitment: same inverse, explicit surface, scene transition and GUI hotspots.
 fodder.params.mFitPresentation=true;fodder.mPhase_In_Progress=false;
 fodder.mSurface=&image;fodder.mSurfaceRecruit=&image;
 int introCases=0;
 for(int scene:{2,3})for(int h:{200,225})for(int dpi:{100,125,150,175,200,300})
 for(auto output:{std::pair<int,int>{640,480},{1280,720},{1920,1080},{2560,1440},{3840,2160},{1001,777}}){
   fodder.mBriefing_Screen_Active=scene==2;fodder.mRecruit_Screen_Active=scene==3;
   fodder.mInterruptCallback=scene==3;win.mScreenSize.mHeight=h;
   pw=output.first;ph=output.second;ww=pw*100/dpi;wh=ph*100/dpi;
   win.InvalidateScreenTransform();win.RenderAt(&image);assert(!win.mPresentedScreenTransform.valid);
   win.FrameEnd();assert(win.mPresentedScreenScene==unsigned(scene));
   const auto t=win.mPresentedScreenTransform;assert(t.valid);
   assert(std::abs(t.destination.w/t.destination.h-320.0/h)<1e-5);
   // Recruitment load/save/sidebar targets span left, right and lower edges.
   for(auto point:{openfodder::ScreenPoint{8,12},{312,12},{16,150},{160,100},{300,190}}){
     const auto w=t.CanvasToWindow(point);
     assert(win.MapMissionMouse(int(w.x),int(w.y),x,y)==R::Mapped);
     openfodder::ScreenPoint actual;assert(t.WindowToCanvas({double(int(w.x)),double(int(w.y))},actual));
     assert(x==int(std::floor(actual.x))-32 && y==int(std::floor(actual.y))+4);
   }
   // A different scene cannot consume the last scene's inverse.
   fodder.mPhase_In_Progress=true;fodder.mInterruptCallback=false;
   assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Blocked);
   fodder.mPhase_In_Progress=false;fodder.mInterruptCallback=scene==3;
   ++introCases;
 }
 // Other surfaces/dialogs and F11 use the same FIT policy; FIT=0 retains classic.
 cSurface unrelated;win.RenderAt(&unrelated);win.FrameEnd();assert(win.mPresentedScreenTransform.valid);
 assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Mapped);
 win.mWindowMode=false;win.RenderAt(&image);win.FrameEnd();assert(win.mPresentedScreenTransform.valid);
 assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Mapped);
 setenv("OPENFODDER_MISSION_SCREEN_FIT","0",1);win.RenderAt(&image);win.FrameEnd();
 assert(!win.mPresentedScreenTransform.valid && win.MapMissionMouse(10,10,x,y)==R::Classic);
 unsetenv("OPENFODDER_MISSION_SCREEN_FIT");
 printf("PASS: %d briefing/recruitment fit cases with GUI coordinates and scene identity\n",introCases);
 // Common GUI policy: service/victory, menus/dialogs, credits/endings and
 // image-backed views, in window and F11. No named-screen opt-in is required.
 fodder.mBriefing_Screen_Active=fodder.mRecruit_Screen_Active=false;
 fodder.mPhase_In_Progress=fodder.mPhase_Paused=fodder.mPhase_ShowMapOverview=false;
 int commonCases=0;
 for(bool fullscreen:{false,true})for(bool callback:{false,true})for(bool loaded:{false,true})
 for(int h:{200,225,260})for(int dpi:{100,125,150,175,200,300})
 for(auto output:{cDimension{640,480},{1280,720},{1920,1080},{2560,1440},{3840,2160},{1001,777}}){
  win.mWindowMode=!fullscreen;fodder.mInterruptCallback=callback;image.loaded=loaded;
  win.mScreenSize.mHeight=h;pw=output.mWidth;ph=output.mHeight;ww=pw*100/dpi;wh=ph*100/dpi;
  win.InvalidateScreenTransform();win.RenderAt(&image);win.FrameEnd();
  assert(win.mPresentedScreenScene==4 && win.mPresentedScreenTransform.valid);
  const auto t=win.mPresentedScreenTransform;
  const double expected=std::min(double(pw)/320,double(ph)/h);
  assert(std::abs(drawnDestination.w-320*expected)<0.001);
  assert(std::abs(drawnDestination.h-h*expected)<0.001);
  assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Mapped);
  assert(x>=127 && x<=128 && y>=h/2+3 && y<=h/2+4);
  // Full-texture/background path retains logical GUI input and source extent.
  win.RenderShrunk(&image);win.FrameEnd();
  assert(drawnSource.x==0 && drawnSource.w==image.width && win.mPresentedScreenScene==4);
  assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Mapped);
  ++commonCases;
 }
 assert(commonCases==864);
 // GUI bands in both modes retain system-cursor handoff and held-click suppression.
 fodder.mInterruptCallback=true;image.loaded=false;win.mScreenSize.mHeight=200;
 ww=1280;wh=720;pw=3840;ph=2160;
 for(bool fullscreen:{false,true}) {
  win.mWindowMode=!fullscreen;win.RenderAt(&image);win.FrameEnd();
  fodder.mMouse_EventLastPosition={0,360};fodder.mMouse_EventLastButtonsPressed=1;
  fodder.HandleAlternate();assert(fodder.mMouseButtonStatus==0 && win.IsMissionCursorInBand());
  win.RenderAt(&image);win.FrameEnd();assert(systemCursor);
  fodder.mMouse_EventLastPosition={640,360};fodder.HandleAlternate();assert(fodder.mMouseButtonStatus==0);
  fodder.mMouse_EventLastButtonsPressed=0;fodder.HandleAlternate();
  fodder.mMouse_EventLastButtonsPressed=1;fodder.HandleAlternate();assert(fodder.mMouseButtonStatus==1);
  fodder.mMouse_EventLastButtonsPressed=0;fodder.HandleAlternate();
  win.RenderAt(&image);win.FrameEnd();assert(!systemCursor);
  drawOK=false;win.RenderShrunk(&image);win.FrameEnd();assert(win.MapMissionMouse(640,360,x,y)==R::Blocked);drawOK=true;
  presentOK=false;win.RenderShrunk(&image);win.FrameEnd();assert(win.MapMissionMouse(640,360,x,y)==R::Blocked);presentOK=true;
  // Unsupported SDL state returns drawing and input to classic together.
  target=true;win.RenderShrunk(&image);win.FrameEnd();assert(win.MapMissionMouse(640,360,x,y)==R::Classic);target=false;
 }
 // Mission dialogs are GUI; a paused mission has no world inverse.
 image.loaded=false;fodder.mPhase_In_Progress=true;fodder.mPhase_Paused=true;
 fodder.mInterruptCallback=true;win.RenderAt(&image);win.FrameEnd();assert(win.mPresentedScreenScene==4);
 fodder.mInterruptCallback=false;assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Classic);
 fodder.mPhase_Paused=false;assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Blocked);
 // Real MPEG presentation uses output pixels and preserves click-to-skip.
 SDL_Renderer renderer;SDL_Texture texture;win.mRenderer=&renderer;g_Window=&win;
 cVideoMPEG video;video.mTexture=&texture;fodder.mPhase_In_Progress=false;
 pw=3840;ph=2160;ww=1280;wh=720;
 video.Render();assert(drawnDestination.x==480 && drawnDestination.y==0 && drawnDestination.w==2880 && drawnDestination.h==2160);
 assert(win.MapMissionMouse(10,10,x,y)==R::Classic);
 sizeOK=false;video.Render();assert(drawnDestination.w>0 && drawnDestination.w<=640);sizeOK=true;
 // Video invalidates old inverse but keeps its historical click-to-skip path.
 fodder.mPhase_In_Progress=false;win.BeginVideoPresentation();win.FrameEnd();
 assert(!win.mPresentedScreenTransform.valid && win.MapMissionMouse(10,10,x,y)==R::Classic);
 win.RenderAt(&image);win.FrameEnd();assert(win.MapMissionMouse(ww/2,wh/2,x,y)==R::Mapped);
 // SCR60 uses the event's confirmed image, without worker-side SDL geometry.
 setenv("OPENFODDER_SCR60_VISUAL","1",1);
 fodder.mPhase_In_Progress=true;fodder.mInterruptCallback=false;
 fodder.mPhase_Paused=false;fodder.mPhase_ShowMapOverview=false;
 win.mWindowMode=true;presentOK=drawOK=sizeOK=true;
 ww=640;wh=450;pw=1280;ph=900;
 win.RenderAt(&image,true);win.FrameEnd();
 auto confirmed=win.PresentedMissionInput();assert(confirmed && confirmed->scene==fodder.mPresentationScene);
 assert(confirmed->epoch && confirmed->publication && !confirmed->visual);
 auto point=confirmed->screen.CanvasToWindow({100.5,50.5});
 const int px=int(point.x),py=int(point.y);
 openfodder::ScreenPoint expected;assert(confirmed->screen.WindowToCanvas({double(px),double(py)},expected));
 sizeOK=false;const int beforeQueries=sizeQueries;
 assert(win.MapMissionMouse(px,py,x,y,confirmed)==R::Mapped && sizeQueries==beforeQueries);
 assert(x==std::floor(expected.x)-32 && y==std::floor(expected.y)+4);
 assert(win.MapMissionMouse(px,py,x,y)==R::Blocked); // No invented token.
 sizeOK=true;win.RenderAt(&image,true);win.FrameEnd();
 assert(win.PresentedMissionInput()->publication>confirmed->publication);
 assert(win.MapMissionMouse(px,py,x,y,confirmed)==R::Mapped); // Earlier event remains tied to its image.
 ++fodder.mPresentationScene;
 assert(win.MapMissionMouse(px,py,x,y,confirmed)==R::Blocked);
 --fodder.mPresentationScene;win.InvalidateScreenTransform();
 assert(win.MapMissionMouse(px,py,x,y,confirmed)==R::Blocked);
 win.RenderAt(&image,true);win.FrameEnd();confirmed=win.PresentedMissionInput();
 presentOK=false;win.RenderAt(&image,true);win.FrameEnd();
 assert(!win.PresentedMissionInput() && win.MapMissionMouse(px,py,x,y,confirmed)==R::Blocked);
 presentOK=true;
 int eventCases=0;
 for(auto type:{eEvent_MouseLeftDown,eEvent_MouseRightDown,eEvent_MouseLeftUp,eEvent_MouseRightUp,eEvent_MouseMove})
  for(int buttons=0;buttons<4;++buttons)for(bool hasToken:{false,true}){
    cFodder actual,classic;actual.mMouse_EventLastButtonsPressed=classic.mMouse_EventLastButtonsPressed=buttons;
    cEvent event;event.mType=type;event.mPosition={137,81};event.mPositionRelative={-3,7};
    if(hasToken)event.mMissionInput=confirmed;
    actual.eventProcess(event);classic.eventProcessClassic(event);
    assert(actual.mMouse_EventMissionInput==event.mMissionInput);
    assert(actual.mMouse_EventLastButtonsPressed==classic.mMouse_EventLastButtonsPressed);
    assert(actual.mMouse_EventLastPosition.mX==classic.mMouse_EventLastPosition.mX &&
      actual.mMouse_EventLastPosition.mY==classic.mMouse_EventLastPosition.mY);
    assert(actual.mMouse_EventLastPositionRelative.mX==classic.mMouse_EventLastPositionRelative.mX &&
      actual.mMouse_EventLastPositionRelative.mY==classic.mMouse_EventLastPositionRelative.mY);
    ++eventCases;
  }
 printf("PASS SCR60 actual eventProcess: %d event/token/button cases equal classic, token retained\n",eventCases);
 auto held=std::make_shared<openfodder::MissionVisualInput>();held->visual=true;
 held->epoch=win.mScreenEpoch;held->publication=1000;held->inputScene=1;held->scene=fodder.mPresentationScene;
 held->screen=openfodder::ScreenTransform::FromDraw(640,450,640,450,{16,16,320,225},{0,0,640,450});
 held->expiresNs=uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count())+1000000000ull;
 win.mPresentedMissionInput=held;win.mHasFocus=true;sampledButtons=SDL_BUTTON_RMASK;
 win.SampleMissionVisualPointer();auto physical=win.SampledMissionVisualPointer();
 assert(physical.rightOnly&&physical.input==held&&physical.sampledNs&&physical.window.x==100);
 sampledButtons|=1;win.SampleMissionVisualPointer();assert(!win.SampledMissionVisualPointer().rightOnly);
 sampledButtons=0;win.SampleMissionVisualPointer();assert(!win.SampledMissionVisualPointer().rightOnly);
 sampledButtons=SDL_BUTTON_RMASK;win.mHasFocus=false;win.SampleMissionVisualPointer();assert(!win.SampledMissionVisualPointer().input);
 win.mHasFocus=true;held->expiresNs=0;win.SampleMissionVisualPointer();assert(!win.SampledMissionVisualPointer().input);
 held->expiresNs=UINT64_MAX;held->epoch++;win.SampleMissionVisualPointer();assert(!win.SampledMissionVisualPointer().input);
 held->epoch=win.mScreenEpoch;held->visual=false;win.SampleMissionVisualPointer();assert(!win.SampledMissionVisualPointer().input);
 held->visual=true;win.SampleMissionVisualPointer();win.InvalidateScreenTransform();assert(!win.SampledMissionVisualPointer().input);
 puts("PASS actual SDL physical hold sample: buttons, chord, release, focus, expiry, epoch, native image and invalidation");
 puts("PASS SCR60 actual input: confirmed event token, no worker SDL geometry, scene/epoch/present failure rejection");
 printf("PASS: %d common GUI/window/F11/image cases and video-input transition\n",commonCases);
 puts("PASS: actual render/present/mouse methods; 544000 PC/Amiga coordinates; 228 mission fit + 216 overview + 72 pause transitions up to UHD, DPI, bands, held press, fallback and lifecycle");
}
'''
    resize_test = '\nstatic void verifyShaderResizeInput(){\n setenv("OPENFODDER_MISSION_SCREEN_TRANSFORM","1",1);setenv("OPENFODDER_MISSION_SCREEN_FIT","1",1);setenv("OPENFODDER_SCR60_VISUAL","1",1);\n cFodder model;auto previous=g_Fodder;g_Fodder=&model;cWindow window;cSurface image;model.mWindow=&window;model.mSurface=&image;\n ww=pw=640;wh=ph=450;rendererScale=1;viewportX=0;logical=target=clip=false;drawOK=presentOK=sizeOK=true;\n window.mShaderRenderer=true;window.mShaderOutputWidth=pw;window.mShaderOutputHeight=ph;shaderWindowFlags=0;\n window.RenderAt(&image,true);window.FrameEnd();assert(window.PresentedMissionInput());\n const auto epoch=window.mScreenEpoch;ww=pw=960;wh=ph=675;\n window.RenderAt(&image,true);window.FrameEnd();\n assert(window.mScreenEpoch>epoch&&!window.PresentedMissionInput()&&!window.mPresentedScreenTransform.valid);\n window.RenderAt(&image,true);window.FrameEnd();assert(window.PresentedMissionInput());\n shaderWindowFlags=SDL_WINDOW_HIDDEN;ww=pw=1280;wh=ph=720;\n window.RenderAt(&image,true);window.FrameEnd();assert(!window.PresentedMissionInput()&&window.mShaderOutputWidth==960);\n shaderWindowFlags=0;window.FrameEnd();window.RenderAt(&image,true);window.FrameEnd();assert(window.PresentedMissionInput());\n presentOK=false;ww=pw=1920;wh=ph=1080;window.RenderAt(&image,true);window.FrameEnd();assert(!window.PresentedMissionInput()&&window.mShaderOutputWidth==1280);\n presentOK=true;g_Fodder=previous;puts("PASS GPU resize input: transitional, hidden and failed presents never admit world input; fresh frame recovers");\n}\n'
    code=code.replace("int main(){",resize_test+"\nint main(){",1)
    if shader_resize_only:
        body=function(code,"int main(",preserve_audit=True)
        return code.replace(body,"int main(){verifyShaderResizeInput();return 0;}",1)
    code=code.replace(' puts("PASS actual SDL physical hold sample',' verifyShaderResizeInput();\n puts("PASS actual SDL physical hold sample',1)
    return code


def main():
    with tempfile.TemporaryDirectory(prefix='screen-transform-') as td:
        src=Path(td)/'test.cpp';exe=Path(td)/'test';src.write_text(build())
        subprocess.run(['g++','-std=c++14','-O1','-g','-pthread','-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all','-I',str(ROOT/'Source'),str(src),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})

if __name__=='__main__':main()
