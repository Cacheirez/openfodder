// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../../Source/Utils/NativePlayFeed.hpp"
#include "Viewport16_9.hpp"
#include <SDL3/SDL.h>
#include <deque>
#include <memory>
class NativePlaySDL {
    SDL_Renderer* renderer;SDL_Window* window;
    openfodder::NativePlayFeed feed;
    std::unique_ptr<openfodder::NativePlayScreen> screen{new openfodder::NativePlayScreen};
    SDL_Texture *pixels=nullptr,*cursor=nullptr;
    unsigned texW=0,texH=0;
    std::deque<openfodder::NativePlayEvent> pending;
    std::array<bool,256> keys{};
    openfodder::NativePlayPointer shown;
    uint64_t epoch=1;
    unsigned buttons=0;
    bool blocked=false,inside=false;
    bool freshImage=false;
    bool observer=false;
    bool widePlay=false;
    bool fitViewport=false;
    bool compactWorld=false,fullWorldInput=false;
    double worldShift=40;
    int ww=0,wh=0,pw=0,ph=0;
    static void need(bool ok){if(!ok)throw SDL_GetError();}
    void queue(unsigned type,unsigned button,const openfodder::NativePlayPointer& p){
        if(pending.size()>=128)throw "La entrada no pudo entregarse al motor; volver al modo clasico.";
        pending.push_back({type,button,p});
    }
    openfodder::NativePlayPointer mouse(double x,double y)const{
        auto p=shown;p.focus=(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)!=0;
        if(fullWorldInput && fitViewport && !fullUI() && !compactWorld){
            bool world=false;
            p.inside=shown.publication && freshImage && ViewportFitWorldMap(x,y,ww,wh,pw,ph,worldShift,p.x,p.y,world);
            p.world=world?2:0;return p;
        }
        p.inside=shown.publication && freshImage && (fitViewport?
            ViewportFitMap(x,y,ww,wh,pw,ph,fullUI()||compactWorld,worldShift,p.x,p.y):widePlay?
            Viewport16_9Map(x,y,ww,wh,pw,ph,fullUI(),p.x,p.y):
            openfodder::NativePlayMap(x,y,ww,wh,pw,ph,int(screen->logicalW),int(screen->logicalH),p.x,p.y));
        return p;
    }
public:
    uint64_t screens=0,events=0;
    NativePlaySDL(SDL_Renderer* r,SDL_Window* w,const char* id,bool observe=false,bool wide=false,bool fit=false,bool fullWorld=false):renderer(r),window(w),feed(id,!observe),observer(observe),widePlay(wide),fitViewport(fit),fullWorldInput(fullWorld){if(!feed.valid())throw "No se pudo crear el canal de juego.";}
    ~NativePlaySDL(){SDL_ShowCursor();SDL_DestroyTexture(cursor);SDL_DestroyTexture(pixels);}
    void flush(){if(observer)return;while(!pending.empty() && feed.event(pending.front(),true)){pending.pop_front();++events;}}
    void invalidate(){
        if(observer)return;
        ++epoch;auto p=shown;p.focus=0;p.inside=0;p.epoch=epoch;
        queue(5,1,p);queue(7,3,p);
        for(unsigned i=0;i<keys.size();++i)if(keys[i]){queue(2,i,p);keys[i]=false;}
        queue(11,0,p);blocked=buttons!=0;inside=false;shown={};feed.pointer(p,true);flush();SDL_ShowCursor();
    }
    void quit(){if(observer)return;auto p=shown;queue(10,0,p);flush();}
    void event(const SDL_Event& e){
        if(observer)return;
        if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST || e.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || e.type==SDL_EVENT_WINDOW_DISPLAY_CHANGED){invalidate();return;}
        if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN || e.type==SDL_EVENT_MOUSE_BUTTON_UP){
            const unsigned b=e.button.button==SDL_BUTTON_LEFT?1:e.button.button==SDL_BUTTON_RIGHT?2:0;if(!b)return;
            auto p=mouse(e.button.x,e.button.y);
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN){buttons|=b;if(!p.inside || !p.focus)blocked=true;
                if(!blocked)queue(b==1?4:6,b==1?1:3,p);
            }else{buttons&=~b;queue(b==1?5:7,b==1?1:3,p);if(!buttons)blocked=false;}
        }
        if(e.type==SDL_EVENT_KEY_DOWN || e.type==SDL_EVENT_KEY_UP){
            const unsigned code=unsigned(e.key.scancode);if(code>=256 || code==SDL_SCANCODE_F11 || e.key.repeat)return;
            const bool down=e.type==SDL_EVENT_KEY_DOWN;if(keys[code]==down)return;keys[code]=down;
            queue(down?1:2,code,shown);
        }
        if(e.type==SDL_EVENT_MOUSE_WHEEL){auto p=shown;p.x=e.wheel.x;p.y=e.wheel.y;queue(8,0,p);}
        flush();
    }
    bool consume(uint64_t frame){
        const auto mode=screen->mode,scene=screen->scene;
        if(!feed.screen(*screen,false,frame))return screen->w!=0;
        if(mode!=screen->mode || scene!=screen->scene)invalidate();
        if(!screen->w || !screen->h || screen->w>512 || screen->h>512)throw "Capa de pantalla invalida.";
        if(texW!=screen->w || texH!=screen->h){SDL_DestroyTexture(pixels);pixels=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,int(screen->w),int(screen->h));need(pixels!=nullptr);
            need(SDL_SetTextureBlendMode(pixels,SDL_BLENDMODE_NONE));need(SDL_SetTextureScaleMode(pixels,SDL_SCALEMODE_NEAREST));texW=screen->w;texH=screen->h;}
        need(SDL_UpdateTexture(pixels,nullptr,screen->pixels.data(),int(screen->w*4)));
        if(!cursor){cursor=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,64,64);need(cursor!=nullptr);
            need(SDL_SetTextureBlendMode(cursor,SDL_BLENDMODE_BLEND));need(SDL_SetTextureScaleMode(cursor,SDL_SCALEMODE_NEAREST));}
        need(SDL_UpdateTexture(cursor,nullptr,screen->cursor.data(),64*4));++screens;return true;
    }
    bool fullUI()const{return screen->mode==1;}
    void compact(bool enabled){if(compactWorld!=enabled){invalidate();compactWorld=enabled;}}
    int width()const{return int(screen->logicalW);}
    int height()const{return int(screen->logicalH);}
    bool valid()const{return pixels!=nullptr;}
    bool matches(uint64_t frame)const{return fullUI() || screen->frame==frame;}
    void drawScreen(float scale,float offsetX=0){if(!pixels)return;SDL_FRect dst{offsetX,0,float(fullUI()?screen->logicalW:48)*scale,float(screen->logicalH)*scale};need(SDL_RenderTexture(renderer,pixels,nullptr,&dst));}
    void drawObservedCursor(float scale,bool wide,double cameraX,double cameraY){
        openfodder::NativePlayPointer p;
        if(!observer || !cursor || !feed.pointer(p) || !p.inside || !p.focus || p.scene!=screen->scene)return;
        const auto now=openfodder::NativeCameraFeed::nowNs();
        if(now<p.ns || now-p.ns>100000000)return;
        double x=p.x,y=p.y;
        if(fullUI()){if(wide)x+=40;}
        else if(p.x>=48){x+=p.cameraX-cameraX+(wide?64:0);y+=p.cameraY-cameraY;}
        SDL_FRect src{0,0,float(screen->cursorW),float(screen->cursorH)};
        SDL_FRect dst{float(x+screen->cursorX)*scale,float(y+screen->cursorY)*scale,src.w*scale,src.h*scale};
        if(src.w>0 && src.h>0)need(SDL_RenderTexture(renderer,cursor,&src,&dst));
    }
    void drawCursor(float scale){
        float mx=0,my=0;SDL_GetMouseState(&mx,&my);auto p=mouse(mx,my);
        if(!cursor || !p.inside || !p.focus){SDL_ShowCursor();return;}SDL_HideCursor();
        const double cursorX=fullWorldInput && fitViewport && !fullUI() && !compactWorld?p.x+(openfodder::NativePlayWide(p)?worldShift:0):fitViewport?ViewportFitDisplayX(p.x,fullUI()||compactWorld,worldShift):widePlay?Viewport16_9DisplayX(p.x,fullUI()):p.x;
        SDL_FRect src{0,0,float(screen->cursorW),float(screen->cursorH)},dst{float(cursorX+screen->cursorX)*scale,float(p.y+screen->cursorY)*scale,src.w*scale,src.h*scale};
        if(src.w>0 && src.h>0)need(SDL_RenderTexture(renderer,cursor,&src,&dst));
    }
    void presented(uint32_t scene,uint64_t publication,double cameraX,double cameraY,bool fresh,double shift=40){
        if(observer)return;
        worldShift=shift;
        need(SDL_GetWindowSize(window,&ww,&wh));need(SDL_GetRenderOutputSize(renderer,&pw,&ph));
        const bool refocused=!shown.focus && (SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS);
        if(fullUI()){scene=screen->scene;publication=screen->serial;}
        shown.ns=openfodder::NativeCameraFeed::nowNs();shown.publication=publication;shown.epoch=epoch;shown.scene=scene;
        shown.cameraX=cameraX;shown.cameraY=cameraY;shown.world=!fullUI();shown.roster=screen->roster;
        shown.focus=(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)!=0;
        freshImage=(fresh || fullUI()) && screen->w!=0;
        float mx=0,my=0;SDL_GetMouseState(&mx,&my);auto p=mouse(mx,my);p.inside&=fresh || fullUI();
        if(inside && !p.inside && buttons){queue(5,1,p);queue(7,3,p);blocked=true;}
        inside=p.inside!=0;if(blocked)p.inside=0;
        if(refocused)queue(11,0,p);
        feed.pointer(p,true);flush();
    }
    void report()const{std::printf("NATIVE_PLAY_VIEWER: screens=%llu events=%llu resizable=%d\n",(unsigned long long)screens,(unsigned long long)events,int((SDL_GetWindowFlags(window)&SDL_WINDOW_RESIZABLE)!=0));}
};
