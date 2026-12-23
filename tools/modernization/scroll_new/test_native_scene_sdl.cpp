// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeSceneSDL.hpp"
#include "NativePlaySDL.hpp"
#include "../../../Source/Utils/NativeSceneRecorder.hpp"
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
        h.camera.active=1;h.camera.scene=1;h.camera.width=64;h.camera.height=32;h.mapEntries=32;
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
        // CD32's packed overscan starts two entries before a map row at the
        // left camera edge. Its first full tile belongs to the previous row;
        // it must not move the entire resident map one row-width sideways.
        NativeSceneRecorder recorder(id.c_str());
        NativeSceneSDL observer(renderer,id.c_str(),false,true);
        std::vector<uint8_t> map(96+46*36*2),oracle(352*364);
        for(size_t i=0;i<map.size()/2;++i)map[i*2]=uint8_t(i%2);
        auto bank=std::make_shared<std::vector<uint8_t>>(256,0);
        for(unsigned row=0;row<16;++row){
            (*bank)[row*2]=(*bank)[row*2+1]=255;
            (*bank)[160+row*2]=(*bank)[161+row*2]=255;
        }
        NativeCameraSample camera;camera.active=1;camera.scene=1;camera.width=272;camera.height=225;
        for(int y:{0,1,15,16,31,32,336,337,351})for(int x:{0,1,15,16,17,31,32,48,128,309,432}) {
            const auto draw=PrepareTerrain(map,88-92+(x/16)*2+(y/16)*92,46,16,21,
                uint16_t(y%16),uint16_t(x%16),TerrainFormat::Amiga,bank);
            recorder.begin(camera,nullptr,352,364,46,36,x,y,h.palette.data());
            recorder.terrain(draw,map);
            RasterizeTerrain(draw,oracle.data(),352,oracle.size());
            recorder.end(oracle.data(),oracle.size());
            if(!scene.consume())throw "Packed-edge scene rejected";
            scene.verifyPixels();
            if(!observer.consume())throw "Observer missed publication";
            observer.verifyPixels(32,320);
        }
        observer.report();
        const auto playId=id+"_play";NativePlayFeed owner(playId.c_str(),true);
        NativePlaySDL reader(renderer,window,playId.c_str(),true);
        NativePlayPointer marker;marker.publication=99;marker.scene=1;marker.focus=1;owner.pointer(marker,true);
        SDL_Event event{};event.type=SDL_EVENT_WINDOW_FOCUS_LOST;reader.event(event);
        reader.invalidate();reader.quit();reader.presented(1,100,0,0,true);reader.flush();
        NativePlayPointer after;NativePlayEvent queued;
        if(!owner.pointer(after) || after.publication!=99 || after.focus!=1 || owner.event(queued,false) || reader.events)throw "Observer wrote to input channel";
        std::puts("PASS read-only observer: pointer, event queue and quit unchanged");
        scene.report();std::puts("PASS GPU scene: native pixels, OR/zero/order, Save/Restore, one-tile mutation, palette change, 99 packed-edge/header-tail positions");
    }catch(const char* e){std::fprintf(stderr,"FAIL GPU scene: %s\n",e);result=1;}
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
