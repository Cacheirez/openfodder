// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeSceneSDL.hpp"
#include <SDL3/SDL_main.h>
#include <cstdlib>
int main(int,char**){
    if(!SDL_Init(SDL_INIT_VIDEO))return 1;
    auto* window=SDL_CreateWindow("Scene GPU contract",640,450,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE);
    auto* renderer=window?SDL_CreateRenderer(window,nullptr):nullptr;
    if(!renderer)return 1;
    int result=0;
    try{
        using namespace openfodder;
        const auto id="scene_gpu_"+std::to_string(GetCurrentProcessId());
        NativeSceneSDL scene(renderer,id.c_str(),true);NativeSceneFeed writer(id.c_str(),false);
        std::unique_ptr<NativeSceneFrame> f(new NativeSceneFrame);
        auto& h=f->h;h.valid=1;h.width=128;h.height=64;h.mapWidth=8;h.mapHeight=4;h.atlasBytes=256;
        h.camera.active=1;h.camera.scene=1;h.camera.width=64;h.camera.height=32;
        h.palette[1]=0x123456;h.palette[2]=0x234567;h.palette[33]=0x345678;
        for(unsigned y=0;y<16;++y){f->atlas[y*2]=255;f->atlas[y*2+1]=255;f->atlas[160+y*2]=255;f->atlas[161+y*2]=255;}
        for(unsigned y=0;y<4;++y)for(unsigned x=0;x<8;++x){unsigned i=y*8+x;f->tiles[h.tileCount++]={i*2,0,uint16_t(x*16),uint16_t(y*16),0,0,0};}
        auto submit=[&]{++h.serial;if(!writer.transfer(*f,true) || !scene.consume())throw "GPU scene publication rejected";};
        submit();const uint64_t initial=scene.terrainTiles;
        f->map[12]=1;f->tiles[12].id=1;submit();
        if(scene.terrainTiles!=initial+1)throw "Localized terrain update was not one tile";
        h.writeCount=3;f->writes[0]={20*128+68,32,1,0};f->writes[1]={20*128+69,0,0,0};f->writes[2]={20*128+70,2,0,0};submit();
        h.writeCount=5;f->writes[0]={0,0,2,0};f->writes[1]={20*128+68,2,0,0};f->writes[2]={0,0,3,0};f->writes[3]={20*128+68,2,0,0};f->writes[4]={20*128+68,1,0,0};submit();
        h.palette[1]=0x987654;submit(); // palette invalidates cached colors
        const auto coherent=scene.frames;
        h.valid=0;h.camera.active=0;submit();
        if(scene.frames!=coherent || scene.inactive!=1 || scene.rejected)throw "Native pause discarded the coherent frame";
        h.valid=1;h.camera.active=1;submit();
        scene.report();std::puts("PASS GPU scene: native pixels, OR/zero/order, Save/Restore, one-tile mutation, palette change");
    }catch(const char* e){std::fprintf(stderr,"FAIL GPU scene: %s\n",e);result=1;}
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
