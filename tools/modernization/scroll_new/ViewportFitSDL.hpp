// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeSceneSDL.hpp"
#include "NativePlaySDL.hpp"
inline double DrawViewportFit(SDL_Renderer* renderer,NativeSceneSDL& scene,NativePlaySDL& play,
        double x,double y,float scale,const SDL_Rect& viewport,uint32_t sceneId){
    auto need=[](bool ok){if(!ok)throw SDL_GetError();};
    const auto& h=scene.header();
    const double width=play.fullUI()?400:352,offset=play.fullUI()?0:48;
    const double vx=ViewportFitCamera(x,h.camera.minX,h.camera.maxX,width);
    const double shift=x-ViewportFitCamera(x,h.camera.minX,h.camera.maxX);
    if(vx<h.camera.minX || vx+width>h.camera.maxX+h.camera.width+.00001 ||
       vx<h.originX || vx+width>h.originX+h.width || y<h.originY || y+225>h.originY+h.height)
        throw "El encuadre panoramico no esta cubierto por la escena.";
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
