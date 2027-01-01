// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeSceneSDL.hpp"
#include "NativePlaySDL.hpp"
#include "ViewportFitSDL.hpp"
#include "TestNativeBloodSDL.hpp"
#include "TestNativeCelebrationFade.hpp"
#include "../../../Source/Utils/NativeSceneRecorder.hpp"
#include <SDL3/SDL_main.h>
#include <cstdlib>
int main(int argc,char** argv){
    if(!SDL_Init(SDL_INIT_VIDEO))return 1;
    auto* window=SDL_CreateWindow("Scene GPU contract",640,450,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE);
    auto* renderer=window?SDL_CreateRenderer(window,nullptr):nullptr;
    if(!renderer)return 1;
    int result=0;
    try{
        using namespace openfodder;
        if(argc==3 && std::string(argv[1])=="--fade"){
            TestNativeCelebrationFade(renderer,argv[2]);
        }else if(argc==4 && std::string(argv[1])=="--corner"){
            TestNativeEnemyCorner(renderer,argv[2],argv[3]);
        }else if(argc==4 && std::string(argv[1])=="--blood"){
            TestNativeBloodSDL(renderer,argv[2],argv[3]);
        }else if(argc==5 && std::string(argv[3])=="--live"){
            // Observe an already created IPC channel. Both renderings use the
            // same retained frame; never send input, quit or expose a window.
            NativeSceneSDL hd(renderer,argv[4],true,true,true,argv[1],true);
            auto* target=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,576,492);
            if(!target)throw "Live GPU target";
            uint64_t serial=0;unsigned pairs=0;bool different=false;
            const auto deadline=SDL_GetTicks()+14000;
            while(SDL_GetTicks()<deadline){
                const bool ready=hd.consume();const auto& h=hd.header();
                if(ready && h.camera.active && h.serial!=serial){
                    serial=h.serial;
                    if(!SDL_SetRenderTarget(renderer,target) || !hd.draw(h.originX,h.originY,1,h.camera.scene))throw "Live HD draw";
                    auto* b=SDL_RenderReadPixels(renderer,nullptr);
                    hd.togglePlayers();
                    if(!hd.draw(h.originX,h.originY,1,h.camera.scene))throw "Live classic draw";
                    auto* a=SDL_RenderReadPixels(renderer,nullptr);hd.togglePlayers();
                    auto* aa=a?SDL_ConvertSurface(a,SDL_PIXELFORMAT_ARGB8888):nullptr;
                    auto* bb=b?SDL_ConvertSurface(b,SDL_PIXELFORMAT_ARGB8888):nullptr;
                    SDL_DestroySurface(a);SDL_DestroySurface(b);
                    if(!aa || !bb)throw "Live A/B readback";
                    for(int y=0;y<aa->h;++y)different|=std::memcmp(static_cast<const uint8_t*>(aa->pixels)+y*aa->pitch,
                        static_cast<const uint8_t*>(bb->pixels)+y*bb->pitch,size_t(aa->w)*4)!=0;
                    SDL_DestroySurface(aa);SDL_DestroySurface(bb);++pairs;
                    if(!SDL_SetRenderTarget(renderer,nullptr))throw "Live target reset";
                }
                SDL_Delay(4);
            }
            SDL_DestroyTexture(target);hd.report();
            if(pairs<50 || !different || hd.rejected || !hd.verifiedPixels)throw "Live A/B coverage";
            std::printf("PASS live hidden M2P1 GPU: %u same-frame A/B pairs, distinct HD, native pixel oracle, no rejected scenes\n",pairs);
        }else if(argc==2 || argc==3){
            const bool enemy=argc==3;const int actor=enemy?5:0,firstSheet=enemy?0x42:0;
            const auto id="player_gpu_"+std::to_string(GetCurrentProcessId());
            NativeSceneSDL hd(renderer,id.c_str(),false,false,true,argv[1],enemy);NativeSceneFeed writer(id.c_str(),false);
            NativeScenePlayerArt art(argv[1],enemy);const auto& a=art.asset(firstSheet,0,actor);
            for(int direction=0;direction<8;++direction)for(int frameIndex=0;frameIndex<3;++frameIndex)
                if(!art.asset(firstSheet+direction,frameIndex,actor).groundShadow.pixels)throw "Accepted walking body lost its linked shadow";
            std::unique_ptr<NativeSceneFrame> f(new NativeSceneFrame);auto& h=f->h;
            h.valid=1;h.width=128;h.height=64;h.mapWidth=8;h.mapHeight=4;h.mapEntries=32;h.atlasBytes=128;
            h.camera.active=1;h.camera.scene=1;h.camera.width=64;h.camera.height=32;h.playerArt=1;
            h.palette[1]=0x123456;h.palette[2]=0x234567;
            for(unsigned y=0;y<16;++y){f->atlas[y*2]=255;f->atlas[y*2+1]=255;}
            for(unsigned y=0;y<4;++y)for(unsigned x=0;x<8;++x){unsigned i=y*8+x;f->tiles[h.tileCount++]={i*2,0,uint16_t(x*16),uint16_t(y*16),0,0,0};}
            for(unsigned x=33;x<37;++x)f->writes[h.writeCount++]={36*128+x,2,0,0}; // Native shadow stays in its own turn.
            auto& p=f->players[h.playerCount++];p.type=int16_t(actor);p.sheet=int16_t(firstSheet);p.begin=h.writeCount;p.generation=1;p.scene=1;p.x=30;p.y=20;p.width=16;p.height=14;
            for(unsigned y=20;y<34;++y)for(unsigned x=30;x<46;++x)f->writes[h.writeCount++]={y*128+x,2,0,0};
            p.end=h.writeCount;
            for(unsigned x=30;x<46;++x){
                f->writes[h.writeCount++]={26*128+x,0,0,0};
                f->writes[h.writeCount++]={27*128+x,0,1,0};
                f->writes[h.writeCount++]={28*128+x,2,0,0};
            }
            ++h.serial;if(!writer.transfer(*f,true) || !hd.consume())throw "HD integration publication";
            const int scale=13;auto* target=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,128*scale,64*scale);
            if(!target || !SDL_SetRenderTarget(renderer,target))throw "HD integration target";
            if(!hd.draw(0,0,float(scale),1))throw "HD integration draw";
            auto* raw=SDL_RenderReadPixels(renderer,nullptr);auto* pixels=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(raw);
            if(!pixels)throw "HD integration readback";
            auto pixel=[&](int x,int y){return reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(pixels->pixels)+(y*scale+scale/2)*pixels->pitch)[x*scale+scale/2];};
            unsigned checked=0,different=0,transparent=0;
            for(int y=20;y<34;++y)for(int x=30;x<46;++x){
                const auto color=pixel(x,y);
                if(y>=26 && y<=28){if(color!=(y==26?0xff000000u:0xff234567u))throw "Native occlusion after HD body changed";++checked;}
                else {
                    different+=color!=0xff234567u;bool clear=true;
                    for(int sy=0;sy<12;++sy)for(int sx=0;sx<12;++sx)
                        clear&=((*a.pixels)[size_t((y-20)*12+sy)*a.width*12+(x-30)*12+sx]>>24)==0;
                    if(clear){if(color!=0xff123456u)throw "Classic body ghost behind transparent HD";++transparent;}
                }
            }
            for(int x=33;x<37;++x){if(pixel(x,36)!=0xff234567u)throw "Native shadow changed";++checked;}
            if(!different || !transparent)throw "HD integration did not test visible and transparent body pixels";
            SDL_DestroySurface(pixels);hd.togglePlayers();if(!hd.draw(0,0,float(scale),1))throw "A/B classic draw";
            raw=SDL_RenderReadPixels(renderer,nullptr);pixels=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(raw);
            if(!pixels || pixel(32,23)!=0xff234567u)throw "A/B classic reference changed";
            SDL_DestroySurface(pixels);hd.togglePlayers();
            p.drawShadow=1;p.originX=p.x;p.originY=p.y;p.clipX=128;p.clipY=64;++h.serial;
            if(!writer.transfer(*f,true) || !hd.consume() || !SDL_SetRenderTarget(renderer,target) || !hd.draw(0,0,float(scale),1))throw "Linked shadow publication";
            raw=SDL_RenderReadPixels(renderer,nullptr);pixels=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(raw);
            if(!pixels)throw "Linked shadow readback";
            unsigned linkedPixels=0;
            for(int y=34;y<36;++y)for(int x=35;x<44;++x)linkedPixels+=pixel(x,y)!=0xff123456u;
            if(!linkedPixels || pixel(34,35)!=0xff123456u || pixel(45,35)!=0xff123456u)throw "Accepted linked shadow missing or misplaced";
            SDL_DestroySurface(pixels);
            const auto priorWrites=h.writeCount;
            for(unsigned x=35;x<44;++x)f->writes[h.writeCount++]={35*128+x,0,0,0};++h.serial;
            if(!writer.transfer(*f,true) || !hd.consume() || !SDL_SetRenderTarget(renderer,target) || !hd.draw(0,0,float(scale),1))throw "Linked shadow occlusion publication";
            raw=SDL_RenderReadPixels(renderer,nullptr);pixels=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(raw);
            if(!pixels)throw "Linked shadow occlusion readback";
            for(int x=35;x<44;++x){if(pixel(x,35)!=0xff000000u)throw "Later native write did not occlude linked shadow";++checked;}
            SDL_DestroySurface(pixels);h.writeCount=priorWrites;
            h.ownedShadowCount=1;f->ownedShadows[0].slot=p.slot;f->ownedShadows[0].generation=p.generation;f->ownedShadows[0].scene=p.scene;++h.serial;
            if(!writer.transfer(*f,true) || !hd.consume() || !SDL_SetRenderTarget(renderer,target) || !hd.draw(0,0,float(scale),1))throw "Native shadow owner publication";
            raw=SDL_RenderReadPixels(renderer,nullptr);pixels=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(raw);
            if(!pixels)throw "Native shadow owner readback";
            for(int y=34;y<36;++y)for(int x=35;x<44;++x){if(pixel(x,y)!=0xff123456u)throw "Linked and native owned shadows were duplicated";++checked;}
            SDL_DestroySurface(pixels);h.ownedShadowCount=0;p.clipY=34;++h.serial;
            if(!writer.transfer(*f,true) || !hd.consume() || !SDL_SetRenderTarget(renderer,target) || !hd.draw(0,0,float(scale),1))throw "Linked shadow crop publication";
            raw=SDL_RenderReadPixels(renderer,nullptr);pixels=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(raw);
            if(!pixels)throw "Linked shadow crop readback";
            for(int x=35;x<44;++x){if(pixel(x,35)!=0xff123456u)throw "Linked shadow escaped original crop";++checked;}
            SDL_DestroySurface(pixels);p.clipY=64;
            std::copy_n(h.palette.begin(),255,h.playerPaletteTarget.begin());h.palette.fill(0);h.playerPaletteTransition=1;++h.serial;
            if(!writer.transfer(*f,true) || !hd.consume() || !SDL_SetRenderTarget(renderer,target) || !hd.draw(0,0,float(scale),1))throw "HD fade publication";
            raw=SDL_RenderReadPixels(renderer,nullptr);pixels=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(raw);
            if(!pixels)throw "HD fade readback";
            for(int y=20;y<34;++y)for(int x=30;x<46;++x){if(pixel(x,y)!=0xff000000u)throw "HD body did not follow native black fade";++checked;}
            SDL_DestroySurface(pixels);h.palette[1]=0x123456;h.palette[2]=0x234567;h.playerPaletteTransition=0;++h.serial;
            if(!writer.transfer(*f,true) || !hd.consume() || !SDL_SetRenderTarget(renderer,target) || !hd.draw(0,0,float(scale),1))throw "HD fade recovery";
            raw=SDL_RenderReadPixels(renderer,nullptr);pixels=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(raw);
            if(!pixels || pixel(32,23)==0xff000000u)throw "HD texture remained dark after fade";
            SDL_DestroySurface(pixels);SDL_SetRenderTarget(renderer,nullptr);SDL_DestroyTexture(target);hd.report();
            std::printf("PASS HD GPU integration: %u exact native occlusions/shadows, %u transparent cells without classic ghost, %u changed body cells, A/B classic retained\n",checked,transparent,different);
            std::printf("PASS accepted body/shadow kit: 24 walking bindings, %u linked shadow cells outside body, original anchor/crop/order, no duplicate native owner shadow, fade/recovery\n",linkedPixels);
        }else{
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

        ui->mode=1;ui->w=320;std::fill_n(ui->pixels.begin(),ui->w*ui->h,0xffabcdefu);
        if(!uiSource.screen(*ui,true) || !fitPlay.consume(ui->frame))throw "Retail UI publication failed";
        SDL_SetRenderTarget(renderer,uiTarget);SDL_SetRenderDrawColor(renderer,12,17,20,255);SDL_RenderClear(renderer);
        DrawViewportNativeUI(renderer,fitPlay,1);
        auto* uiRead=SDL_RenderReadPixels(renderer,nullptr);auto* uiRgb=uiRead?SDL_ConvertSurface(uiRead,SDL_PIXELFORMAT_ARGB8888):nullptr;
        SDL_DestroySurface(uiRead);if(!uiRgb)throw SDL_GetError();
        for(int y=0;y<225;++y){const auto* row=reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(uiRgb->pixels)+y*uiRgb->pitch);
            for(int x=0;x<400;++x)if(row[x]!=(x<40 || x>=360?0xff000000u:0xffabcdefu))throw "Retail UI band or native pixels changed";}
        SDL_DestroySurface(uiRgb);SDL_SetRenderTarget(renderer,nullptr);
        ui->mode=0;ui->w=48;if(!uiSource.screen(*ui,true) || !fitPlay.consume(ui->frame))throw "Retail UI return failed";
        std::puts("PASS retail UI: 90000 exact pixels, black sides replace retained world, native image unchanged");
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
        if(!wideScene.consume())throw "Compact native publication missed";
        fitPlay.compact(true);ui->mode=0;ui->w=48;ui->frame=wideFrame->h.serial;
        std::fill_n(ui->pixels.begin(),ui->w*ui->h,0xffabcdefu);
        if(!uiSource.screen(*ui,true) || !fitPlay.consume(ui->frame))throw "Compact HUD publication failed";
        uiTarget=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,400,225);
        if(!uiTarget)throw SDL_GetError();
        SDL_SetRenderTarget(renderer,uiTarget);SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);
        DrawViewportCompact(renderer,wideScene,fitPlay,16,0,1,SDL_Rect{0,0,400,225},1);
        auto* compactRead=SDL_RenderReadPixels(renderer,nullptr);if(!compactRead)throw SDL_GetError();
        auto* compactRgb=SDL_ConvertSurface(compactRead,SDL_PIXELFORMAT_ARGB8888);SDL_DestroySurface(compactRead);
        if(!compactRgb)throw SDL_GetError();
        for(int y=0;y<225;++y){
            const auto* row=reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(compactRgb->pixels)+y*compactRgb->pitch);
            for(int x=0;x<400;++x){
                const uint32_t expected=x<40 || x>=360?0xff000000u:x<88?0xffabcdefu:
                    NativeSceneColor(wideFrame->h,oracle[(y+16)*352+x-88+64]);
                if(row[x]!=expected)throw "Compact native view changed pixels, HUD anchor or map crop";
            }
        }
        SDL_DestroySurface(compactRgb);SDL_SetRenderTarget(renderer,nullptr);SDL_DestroyTexture(uiTarget);
        fitPlay.compact(false);
        std::puts("PASS compact retail: 90000 exact pixels, native 272-world/HUD, centred 320 view, black margins");

        // Retail M1P1 is 19 tiles wide. Its packed header puts the first
        // visible tile well into a row; the native draw continues across the
        // row boundary for more than the old two resident overscan columns.
        std::vector<uint8_t> smallMap(84+19*15*2);
        for(size_t i=0;i<smallMap.size()/2;++i)smallMap[i*2]=uint8_t(i%2);
        const auto smallDraw=PrepareTerrain(smallMap,88-19*2,19,16,21,0,0,TerrainFormat::Amiga,bank);
        wideRecorder.begin(camera,nullptr,352,364,19,15,16,0,h.palette.data());wideRecorder.terrain(smallDraw,smallMap);
        RasterizeTerrain(smallDraw,oracle.data(),352,oracle.size());wideRecorder.end(oracle.data(),oracle.size());
        if(!wideScene.consume())throw "Retail narrow map publication missed";
        wideScene.verifyPixels();
        std::puts("PASS retail 19-tile packed map: full native visible width and row continuation match oracle");
        const auto playId=id+"_play";NativePlayFeed owner(playId.c_str(),true);
        NativePlaySDL reader(renderer,window,playId.c_str(),true);
        NativePlayPointer marker;marker.publication=99;marker.scene=1;marker.focus=1;owner.pointer(marker,true);
        SDL_Event event{};event.type=SDL_EVENT_WINDOW_FOCUS_LOST;reader.event(event);
        reader.invalidate();reader.quit();reader.presented(1,100,0,0,true);reader.flush();
        NativePlayPointer after;NativePlayEvent queued;
        if(!owner.pointer(after) || after.publication!=99 || after.focus!=1 || owner.event(queued,false) || reader.events)throw "Observer wrote to input channel";
        std::puts("PASS read-only observer: pointer, event queue and quit unchanged");
        scene.report();std::puts("PASS GPU scene: native pixels, OR/zero/order, Save/Restore, one-tile mutation, palette change, 99 packed-edge/header-tail positions");
        }
    }catch(const char* e){std::fprintf(stderr,"FAIL GPU scene: %s\n",e);result=1;}
    catch(const std::exception& e){std::fprintf(stderr,"FAIL GPU scene: %s\n",e.what());result=1;}
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
