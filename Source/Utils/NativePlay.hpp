// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeCamera.hpp"
#include "MissionVisualSelection.hpp"
#include <array>
#include <cmath>
namespace openfodder {
struct NativePlayPointer {
    uint64_t ns=0, publication=0, epoch=0;
    uint32_t scene=0, inside=0, world=0, focus=0;
    double x=0,y=0,cameraX=0,cameraY=0;
    MissionVisualRoster roster;
};
// Native cEvent type values, not SDL window coordinates. Mouse samples own
// immutable metadata from the image which admitted the event.
struct NativePlayEvent { uint32_t type=0,button=0;NativePlayPointer pointer; };
struct NativePlayScreen {
    uint64_t serial=0, frame=0,ns=0;
    uint32_t scene=0, mode=0,logicalW=320,logicalH=225,w=0,h=0;
    MissionVisualRoster roster;
    int32_t cursorW=0,cursorH=0,cursorX=0,cursorY=0;
    std::array<uint32_t,64*64> cursor{};
    std::array<uint32_t,512*512> pixels{};
};
struct NativePlayShared {
    uint32_t version=1,viewerPid=0;
    uint64_t head=0,tail=0,screenCount=0;
    NativePlayPointer latest;
    std::array<NativePlayEvent,64> events{};
    std::array<NativePlayScreen,4> screens{};
};
inline bool NativePlayFresh(const NativePlayPointer& p,uint32_t scene,uint64_t now) {
    return p.inside && p.focus && p.epoch && p.publication && p.scene==scene && p.ns && p.ns<=now && now-p.ns<=250000000ULL &&
        std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.cameraX) && std::isfinite(p.cameraY);
}
inline bool NativePlayMap(double px,double py,int ww,int wh,int pw,int ph,int lw,int lh,double& x,double& y) {
    if(ww<=0 || wh<=0 || pw<=0 || ph<=0 || lw<=0 || lh<=0 || !std::isfinite(px) || !std::isfinite(py))return false;
    const double scale=(std::min)(double(pw)/lw,double(ph)/lh);
    x=(px*pw/ww-std::floor((pw-lw*scale)/2))/scale;y=(py*ph/wh-std::floor((ph-lh*scale)/2))/scale;
    return x>=0 && y>=0 && x<lw && y<lh;
}
// World tag 2 is the explicitly enabled wide viewport. Tag 0 remains UI,
// tag 1 preserves the accepted native input contract and recorded intentions.
inline bool NativePlayWide(const NativePlayPointer& p){return p.world==2;}
inline bool NativePlayWorld(const NativePlayPointer& p,int camX,int camY,int16_t& x,int16_t& y) {
    if(NativePlayWide(p)){
        if(p.x< -32 || p.x>=400 || p.y<0 || p.y>=225)return false;
    }else if(p.world!=1 || p.x<48)return false;
    const double mx=std::floor(p.x+p.cameraX)-32-camX,my=std::floor(p.y+p.cameraY)+4-camY;
    if(!std::isfinite(mx) || !std::isfinite(my) || mx<-32768 || mx>32767 || my<-32768 || my>32767)return false;
    x=int16_t(mx);y=int16_t(my);return true;
}
inline void CopyNativePlayScreen(NativePlayScreen& dst,const NativePlayScreen& src) {
    // Keep copies proportional to the native HUD/UI, never to output size.
    dst.serial=src.serial;dst.frame=src.frame;dst.ns=src.ns;dst.scene=src.scene;dst.mode=src.mode;
    dst.logicalW=src.logicalW;dst.logicalH=src.logicalH;dst.w=src.w;dst.h=src.h;dst.roster=src.roster;
    dst.cursorW=src.cursorW;dst.cursorH=src.cursorH;dst.cursorX=src.cursorX;dst.cursorY=src.cursorY;dst.cursor=src.cursor;
    if(src.w<=512 && src.h<=512)std::copy_n(src.pixels.begin(),size_t(src.w)*src.h,dst.pixels.begin());
    else dst.w=dst.h=0;
}
} // namespace openfodder
