// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeSceneSDL.hpp"
#include "NativePlaySDL.hpp"
#include <cstdio>
// A native full-screen presentation owns the entire viewport. Its side
// bands are black, never retained terrain or the viewer background colour.
inline void DrawViewportNativeUI(SDL_Renderer* renderer,NativePlaySDL& play,float scale){
    if(!play.fullUI())throw "La presentacion requiere UI nativa completa.";
    if(!SDL_SetRenderDrawColor(renderer,0,0,0,255) || !SDL_RenderFillRect(renderer,nullptr))throw SDL_GetError();
    play.drawScreen(scale,40*scale);
}
// Small original maps cannot supply a wider world. Centre the untouched
// 320-pixel native view, keeping its HUD/input coordinates and all map bounds.
inline void DrawViewportCompact(SDL_Renderer* renderer,NativeSceneSDL& scene,NativePlaySDL& play,
        double x,double y,float scale,const SDL_Rect& viewport,uint32_t sceneId){
    const auto& h=scene.header();
    if(h.version!=2 || h.width!=352 || h.camera.width!=272 || h.camera.height!=225)
        throw "Vista nativa compacta incompatible.";
    SDL_Rect clip{int(88*scale),0,int(272*scale),viewport.h};
    if(!SDL_SetRenderClipRect(renderer,&clip))throw SDL_GetError();
    const bool drawn=scene.draw(x,y,scale,sceneId,88*scale);
    if(!SDL_SetRenderClipRect(renderer,nullptr))throw SDL_GetError();
    if(!drawn)throw "Vista nativa compacta sin escena coherente.";
    play.drawScreen(scale,40*scale);
}
inline bool ViewportFitCovered(const openfodder::NativeSceneHeader& h,bool ui,double x,double y){
    const double width=ui?400:352,vx=ViewportFitCamera(x,h.camera.minX,h.camera.maxX,width);
    return vx>=h.camera.minX && vx+width<=h.camera.maxX+h.camera.width+.00001 &&
        vx>=h.originX && vx+width<=double(h.originX)+h.width && y>=h.originY && y+225<=double(h.originY)+h.height;
}
inline bool AlignViewportFitCamera(const openfodder::NativeSceneHeader& h,bool ui,double& x,double& y){
    if(ViewportFitCovered(h,ui,x,y))return false;
    const double frameX=h.camera.x16/65536.0,frameY=h.camera.y16/65536.0;
    if(!ViewportFitCovered(h,ui,frameX,frameY))return false;
    // Independent non-blocking channels can deliver the new camera cut
    // before its scene. Present the retained frame with its own camera and
    // use exactly that camera for input. Never extrapolate or weaken coverage.
    x=frameX;y=frameY;return true;
}
inline double DrawViewportFit(SDL_Renderer* renderer,NativeSceneSDL& scene,NativePlaySDL& play,
        double x,double y,float scale,const SDL_Rect& viewport,uint32_t sceneId){
    auto need=[](bool ok){if(!ok)throw SDL_GetError();};
    const auto& h=scene.header();
    const double width=play.fullUI()?400:352,offset=play.fullUI()?0:48;
    const double vx=ViewportFitCamera(x,h.camera.minX,h.camera.maxX,width);
    const double shift=x-ViewportFitCamera(x,h.camera.minX,h.camera.maxX);
    if(!ViewportFitCovered(h,play.fullUI(),x,y))
    {
        std::fprintf(stderr,"VIEWPORT_COVERAGE_FAIL: ui=%d requested=%.6f,%.6f visual=%.6f width=%.0f map=%d..%d origin=%d,%d canvas=%ux%u scene=%u/%u serial=%llu\n",
            int(play.fullUI()),x,y,vx,width,h.camera.minX,h.camera.maxX+h.camera.width,h.originX,h.originY,h.width,h.height,sceneId,h.camera.scene,(unsigned long long)h.serial);
        throw "El encuadre panoramico no esta cubierto por la escena.";
    }
    SDL_Rect clip{int(offset*scale),0,viewport.w-int(offset*scale),viewport.h};need(SDL_SetRenderClipRect(renderer,&clip));
    const bool drawn=scene.draw(vx,y,scale,sceneId,float(offset)*scale);need(SDL_SetRenderClipRect(renderer,nullptr));
    if(!drawn)throw "El encuadre panoramico no tiene una escena coherente.";
    // Keep original UI pixels as a centred overlay over the real wide scene.
    // Neither the UI nor the world is stretched, duplicated or cropped to fit.
    play.drawScreen(scale,play.fullUI()?40*scale:0);
    if(!play.fullUI()){
        need(SDL_SetRenderDrawColor(renderer,180,180,180,255));
        const SDL_FRect a{float(48+shift)*scale,0,1,float(viewport.h)},b{float(320+shift)*scale,0,1,float(viewport.h)};
        need(SDL_RenderFillRect(renderer,&a));if(320+shift<400)need(SDL_RenderFillRect(renderer,&b));
    }
    return shift;
}
