// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeSceneSDL.hpp"
#include "NativePlaySDL.hpp"
#include "ViewportFitSDL.hpp"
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
        NativeCameraSample camera;camera.active=1;camera.scene=1;camera.width=272;camera.height=225;camera.minX=16;camera.maxX=448;camera.maxY=351;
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
        // Wide presentation repeats pure preparation from the uncut input.
        // Its map and operations must cover both map edges and sprites which
        // the logical/native clip rejects; no entity/register is modified.
        const auto wideId=id+"_wide";
        NativeSceneSDL wideScene(renderer,wideId.c_str(),false);
        const char* oldWide=std::getenv("OPENFODDER_SCENE_WIDE");const std::string savedWide=oldWide?oldWide:"";
        _putenv_s("OPENFODDER_SCENE_WIDE","1");NativeSceneRecorder wideRecorder(wideId.c_str());
        _putenv_s("OPENFODDER_SCENE_WIDE",savedWide.c_str());
        NativeSceneFeed wideReader(wideId.c_str(),false);std::unique_ptr<NativeSceneFrame> wideFrame(new NativeSceneFrame);
        std::vector<uint8_t> spriteBytes(40*16*4,0);for(int row=0;row<16;++row)for(int col=0;col<3;++col)spriteBytes[row*40+col]=255;
        SpriteRasterLayout layout;layout.format=SpriteDrawFormat::Amiga8;layout.width=320;layout.height=16;layout.planes=4;
        for(int edge:{16,48,200,432,448}){
            const auto draw=PrepareTerrain(map,88-92+(edge/16)*2,46,16,21,0,uint16_t(edge%16),TerrainFormat::Amiga,bank);
            wideRecorder.begin(camera,nullptr,352,364,46,36,edge,0,h.palette.data());wideRecorder.terrain(draw,map);
            SpriteDrawInput input;input.source=spriteBytes.data();input.columns=3;input.rows=16;input.format=SpriteDrawFormat::Amiga8;
            input.mapX=int16_t(edge);input.spriteX=int16_t(edge+330);input.spriteY=80;input.viewHeight=333;input.palette=32;
            if(PrepareSpriteDraw(input).visible)throw "Wide fixture was visible to the native clip";
            wideRecorder.wideSprite(input,layout,nullptr);
            wideRecorder.operation(2,0,nullptr);
            IndexedProducerDraw mutation;mutation.put(60*352+100,0);wideRecorder.pixels(mutation,nullptr);
            wideRecorder.operation(3,0,nullptr);
            RasterizeTerrain(draw,oracle.data(),352,oracle.size());wideRecorder.end(oracle.data(),oracle.size());
            if(!wideScene.consume() || !wideReader.transfer(*wideFrame,false))throw "Wide publication missed";
            wideScene.verifyPixels(48,432,16+NativeSceneWideOffsetY);
            NativeSceneComposition wideComposition;if(!wideComposition.compose(*wideFrame))throw "Wide composition invalid";
            if(wideComposition.indices[(80+NativeSceneWideOffsetY)*NativeSceneWideWidth+458]!=33)throw "Wide sprite lost outside native clip";
            for(unsigned row=16;row<241;++row)for(unsigned col=64;col<336;++col)
                if(wideComposition.indices[(row+NativeSceneWideOffsetY)*NativeSceneWideWidth+col+64]!=oracle[row*352+col])throw "Wide capture changed native terrain/Restore";
        }
        wideScene.report();std::puts("PASS wide capture: five edge positions, off-native sprite, original crop, Save/Restore");
        const auto uiId=id+"_ui";NativePlaySDL fitPlay(renderer,window,uiId.c_str());NativePlayFeed uiSource(uiId.c_str(),false);
        std::unique_ptr<NativePlayScreen> ui(new NativePlayScreen);ui->h=225;ui->logicalH=225;ui->logicalW=320;ui->scene=1;ui->frame=wideFrame->h.serial;
        SDL_Texture* uiTarget=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,400,225);
        if(!uiTarget)throw SDL_GetError();
        for(unsigned mode:{0u,1u,0u}){
            ui->mode=mode;ui->w=mode?320:48;std::fill_n(ui->pixels.begin(),ui->w*ui->h,0xffabcdefu);
            if(!uiSource.screen(*ui,true) || !fitPlay.consume(ui->frame))throw "UI publication failed";
            SDL_SetRenderTarget(renderer,uiTarget);SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);
            DrawViewportFit(renderer,wideScene,fitPlay,448,0,1,SDL_Rect{0,0,400,225},1);
            auto* pixels=SDL_RenderReadPixels(renderer,nullptr);if(!pixels)throw SDL_GetError();
            auto* rgb=SDL_ConvertSurface(pixels,SDL_PIXELFORMAT_ARGB8888);SDL_DestroySurface(pixels);if(!rgb)throw SDL_GetError();
            const auto* row=reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(rgb->pixels)+200*rgb->pitch);
            if(mode?(row[0]==0xff000000 || row[399]==0xff000000 || row[200]!=0xffabcdefu):
                    (row[0]!=0xffabcdefu || row[48]==0xff000000 || row[79]==0xff000000 || row[399]==0xff000000))throw "Wide HUD/UI has an empty band";
            SDL_DestroySurface(rgb);SDL_SetRenderTarget(renderer,nullptr);
        }
        SDL_DestroyTexture(uiTarget);std::puts("PASS full viewport: HUD/world and UI/world/HUD transitions without empty bands");
        NativeCameraBatch fast;fast.count=3;
        for(unsigned i=0;i<3;++i){auto& s=fast.samples[i];s=camera;s.ns=1000000000ULL+i*20000000ULL;s.irq=i+1;s.y16=int32_t(68+i*16)*65536;}
        const auto buffered=SampleNativeCamera(fast,fast.samples[2].ns);
        if(!buffered.interpolated || buffered.y>=100-16)throw "Fast-scroll fixture did not exceed the old top margin";
        const auto fastTerrain=PrepareTerrain(map,88-92+(448/16)*2+(100/16)*92,46,16,21,100%16,0,TerrainFormat::Amiga,bank);
        wideRecorder.begin(fast.samples[2],nullptr,352,364,46,36,448,100,h.palette.data());wideRecorder.terrain(fastTerrain,map);
        RasterizeTerrain(fastTerrain,oracle.data(),352,oracle.size());wideRecorder.end(oracle.data(),oracle.size());
        if(!wideScene.consume())throw "Fast scroll scene rejected";
        wideScene.verifyPixels(48,432,16+NativeSceneWideOffsetY);
        uiTarget=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,400,225);if(!uiTarget)throw SDL_GetError();
        SDL_SetRenderTarget(renderer,uiTarget);
        DrawViewportFit(renderer,wideScene,fitPlay,448,buffered.y,1,SDL_Rect{0,0,400,225},1);
        SDL_SetRenderTarget(renderer,nullptr);SDL_DestroyTexture(uiTarget);
        std::puts("PASS buffered fast scroll: 25 ms camera at 16 pixels/sample stays inside retained world");
        camera.x16=20*65536;camera.y16=4*65536;
        const auto cutTerrain=PrepareTerrain(map,88-92+2,46,16,21,4,4,TerrainFormat::Amiga,bank);
        wideRecorder.begin(camera,nullptr,352,364,46,36,20,4,h.palette.data());wideRecorder.terrain(cutTerrain,map);
        RasterizeTerrain(cutTerrain,oracle.data(),352,oracle.size());wideRecorder.end(oracle.data(),oracle.size());
        if(!wideScene.consume())throw "Cut scene rejected";
        double cutX=448,cutY=260;
        if(ViewportFitCovered(wideScene.header(),false,cutX,cutY) ||
            !AlignViewportFitCamera(wideScene.header(),false,cutX,cutY) || cutX!=20 || cutY!=4 ||
            !ViewportFitCovered(wideScene.header(),false,cutX,cutY))throw "Camera cut did not retain coherent scene/input coordinates";
        auto corrupt=wideScene.header();corrupt.width=100;cutX=448;cutY=260;
        if(AlignViewportFitCamera(corrupt,false,cutX,cutY) || ViewportFitCovered(corrupt,false,cutX,cutY) || cutX!=448 || cutY!=260)
            throw "Coherence recovery concealed invalid coverage";
        std::puts("PASS independent camera cut: retained scene camera, unchanged rejection of corrupt coverage");
        camera.maxX=16;
        const auto narrowDraw=PrepareTerrain(map,88-92,46,16,21,0,0,TerrainFormat::Amiga,bank);
        wideRecorder.begin(camera,nullptr,352,364,46,36,16,0,h.palette.data());wideRecorder.terrain(narrowDraw,map);
        RasterizeTerrain(narrowDraw,oracle.data(),352,oracle.size());wideRecorder.end(oracle.data(),oracle.size());
        if(!wideReader.transfer(*wideFrame,false) || wideFrame->h.version!=2 || wideFrame->h.width!=352 || wideFrame->h.camera.maxX!=16)
            throw "Narrow map changed bounds instead of retaining the native channel";
        std::puts("PASS narrow-map recovery: original channel and bounds retained");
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
