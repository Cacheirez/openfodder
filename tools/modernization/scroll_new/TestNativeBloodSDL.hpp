// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeSceneSDL.hpp"
#include "../../../Source/Utils/NativeSceneRecorder.hpp"
#include <fstream>
// Uses the effective manifest and an already authorised native bank read-only.
// Never writes artwork, references or game data.
inline void TestNativeBloodSDL(SDL_Renderer* renderer,const char* manifest,const char* bankPath){
    using namespace openfodder;
    std::ifstream stream(bankPath,std::ios::binary|std::ios::ate);if(!stream || stream.tellg()!=53920)throw "Blood native bank extent";
    auto bank=std::make_shared<std::vector<uint8_t>>(53920);stream.seekg(0);stream.read(reinterpret_cast<char*>(bank->data()),bank->size());
    NativeScenePlayerArt art(manifest,true,true);
    const auto id="blood_gpu_"+std::to_string(GetCurrentProcessId());
    NativeSceneSDL gpu(renderer,id.c_str(),false,false,false,manifest,true,true);NativeSceneFeed writer(id.c_str(),false);
    auto f=std::make_unique<NativeSceneFrame>();auto& h=f->h;
    h.serial=1;h.valid=1;h.width=64;h.height=48;h.mapWidth=4;h.mapHeight=3;h.mapEntries=12;h.atlasBytes=128;h.playerArt=1;
    h.camera.active=1;h.camera.scene=1;h.camera.width=64;h.camera.height=48;
    for(int i=1;i<16;++i)h.palette[i]=0x223344+i*0x080808;h.palette[1]=0x112233;
    for(unsigned y=0;y<16;++y){f->atlas[y*2]=255;f->atlas[y*2+1]=255;}
    for(unsigned y=0;y<3;++y)for(unsigned x=0;x<4;++x)f->tiles[h.tileCount++]={uint32_t((y*4+x)*2),0,uint16_t(x*16),uint16_t(y*16),0,0,0};
    const int scale=1;auto* target=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,64*scale,48*scale);
    if(!target)throw SDL_GetError();unsigned cases=0,changed=0,occlusion=0,negative=0;
    for(int direction=0;direction<2;++direction)for(int frame=0;frame<4;++frame)for(int position:{30,3,51}){
        PreparedSpriteDraw p;auto& s=p.soldier;auto& g=p.presentationGeometry;auto& r=p.resource;
        s.valid=true;s.scene=1;s.generation=3;s.slot=4;s.type=23;s.sheet=150;s.frame=int16_t(frame);s.segment=1;
        g.format=SpriteDrawFormat::Amiga8;g.columns=2;g.rows=6;g.viewWidth=32;g.viewHeight=17;g.xBias=0;
        g.spriteX=int16_t(position);g.spriteY=18;g.height=position==3?7:0;
        r.bytes=bank;r.offset=2272+frame*2;r.layout={SpriteDrawFormat::Amiga8,320,337,4};r.generation=1;
        for(unsigned tick=0;tick<256;++tick){s.blood=blood_direction::create({uint16_t(tick),1,4,30,30});if(int(s.blood.direction)==direction)break;}
        p.draw=PrepareSpriteDraw(g);if(!p.draw.visible)continue;
        NativeScenePlayer command;
        if(!art.qualify(p,g,p.draw,h,command) || command.type!=23 || command.variant!=direction || command.frame!=frame || command.drawShadow)
            throw "Blood qualification/direction/native frame";
        auto native=p.draw;native.source=r.source();const auto capture=CaptureSprite8Producer(native,r.layout,h.width);
        command.begin=0;command.end=uint32_t(capture.writes.size());f->players[0]=command;h.playerCount=1;
        for(unsigned mode=0;mode<3;++mode){
            h.writeCount=0;for(const auto& w:capture.writes)f->writes[h.writeCount++]={uint32_t(w.offset),w.value,uint8_t(w.bitwiseOr?1:0),0};
            // A whole row after the effect must mask even its shifted HD paint.
            const int row=command.originY+2;
            if(mode==2)f->writes[h.writeCount++]={0,0,2,0};
            if(mode)for(unsigned x=0;x<h.width;++x)f->writes[h.writeCount++]={uint32_t(row*h.width+x),uint8_t(x&1?0:1),uint8_t(x&1?0:1),0};
            if(mode==2)f->writes[h.writeCount++]={0,0,3,0};
            ++h.serial;if(!writer.transfer(*f,true) || !gpu.consume())throw "Blood GPU publication";
            if(!SDL_SetRenderTarget(renderer,target))throw SDL_GetError();
            if(!gpu.draw(0,0,float(scale),1))throw "Blood HD draw";
            auto* read=SDL_RenderReadPixels(renderer,nullptr);auto* hd=read?SDL_ConvertSurface(read,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(read);
            gpu.togglePlayers();if(!gpu.draw(0,0,float(scale),1))throw "Blood classic draw";
            read=SDL_RenderReadPixels(renderer,nullptr);auto* classic=read?SDL_ConvertSurface(read,SDL_PIXELFORMAT_ARGB8888):nullptr;SDL_DestroySurface(read);gpu.togglePlayers();
            if(!hd || !classic)throw SDL_GetError();
            NativeSceneComposition oracle;if(!oracle.compose(*f))throw "Blood native oracle";
            unsigned different=0;
            for(int y=0;y<int(h.height)*scale;++y){
                const auto* a=reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(hd->pixels)+y*hd->pitch);
                const auto* b=reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(classic->pixels)+y*classic->pitch);
                for(int x=0;x<int(h.width)*scale;++x){
                    const auto expected=NativeSceneColor(h,oracle.indices[(y/scale)*h.width+x/scale]);
                    if(x%scale==scale/2 && y%scale==scale/2 && b[x]!=expected){std::fprintf(stderr,"BLOOD_TEST_A: direction=%d frame=%d position=%d mode=%u at=%d,%d expected=%08x actual=%08x\n",direction,frame,position,mode,x/scale,y/scale,expected,b[x]);throw "Blood A mode changed native pixels";}
                    if(mode==1 && y/scale==row && x%scale==scale/2 && y%scale==scale/2){if(a[x]!=expected)throw "Later native zero/OR did not cover shifted blood";++occlusion;}
                    different+=a[x]!=b[x];
                }
            }
            if(mode!=1 && position==30 && !different)throw "Blood B mode has no visible modern effect";
            changed+=different;negative+=direction==1 && position==3;SDL_DestroySurface(hd);SDL_DestroySurface(classic);SDL_SetRenderTarget(renderer,nullptr);++cases;
        }
        // Metadata and provenance failures must still reject the candidate.
        auto bad=p;bad.soldier.blood.valid=false;bool rejected=false;
        try{art.qualify(bad,g,p.draw,h,command);}catch(const std::exception&){rejected=true;}
        if(!rejected)throw "Blood missing birth accepted";
    }
    unsigned captured=0;
    _putenv_s("OPENFODDER_SCENE_WIDE","1");_putenv_s("OPENFODDER_SCENE_VERIFY","1");
    _putenv_s("OPENFODDER_SCENE_PLAYER_ART",manifest);_putenv_s("OPENFODDER_SCENE_ENEMY5_ART","1");_putenv_s("OPENFODDER_SCENE_BLOOD_ART","1");
    for(bool wide:{false,true}){
        const auto channel=id+(wide?"_wide":"_native");NativeSceneFeed receiver(channel.c_str(),true);NativeSceneRecorder recorder(channel.c_str());
        NativeCameraSample camera;camera.active=1;camera.scene=wide?131073:65537;camera.width=272;camera.height=225;camera.minX=16;camera.maxX=wide?448:16;
        const unsigned mw=wide?46:19,mh=wide?36:15;std::vector<uint8_t> map(84+mw*mh*2),pixels(352*364);
        auto tiles=std::make_shared<const std::vector<uint8_t>>(128,0);const auto terrain=PrepareTerrain(map,88-int64_t(mw)*2,mw,16,21,0,0,TerrainFormat::Amiga,tiles);
        auto packet=std::make_unique<NativeSceneFrame>();int surface=0;
        for(int direction=0;direction<2;++direction)for(int frame=0;frame<4;++frame)for(bool bottom:{false,true}){
            if(bottom && !wide)continue;
            PreparedSpriteDraw p;auto& state=p.soldier;auto& g=p.presentationGeometry;auto& r=p.resource;
            state.valid=true;state.scene=1;state.slot=4;state.generation=3;state.type=23;state.sheet=150;state.frame=int16_t(frame);state.segment=1;
            for(unsigned tick=0;tick<256;++tick){state.blood=blood_direction::create({uint16_t(tick),1,4,30,30});if(int(state.blood.direction)==direction)break;}
            g.format=SpriteDrawFormat::Amiga8;g.columns=2;g.rows=6;g.viewWidth=320;g.viewHeight=333;g.xBias=64;g.spriteX=30;g.spriteY=bottom?420:100;g.height=7;
            r.bytes=bank;r.offset=2272+frame*2;r.layout={SpriteDrawFormat::Amiga8,320,337,4};r.generation=1;
            p.draw=PrepareSpriteDraw(g);auto draw=p.draw;draw.source=r.source();
            const auto writes=draw.visible?CaptureSprite8Producer(draw,r.layout,352):IndexedProducerDraw{};
            recorder.begin(camera,&surface,352,364,mw,mh,16,0,h.palette.data());recorder.terrain(terrain,map);
            RasterizeTerrain(terrain,pixels.data(),352,pixels.size());
            recorder.wideSprite(p,&surface);if(draw.visible)recorder.sprite(draw,r.layout,&surface);
            for(const auto& w:writes.writes){auto& index=pixels[size_t(w.offset)];index=w.bitwiseOr?uint8_t(index|w.value):w.value;}
            recorder.end(pixels.data(),pixels.size());
            if(!receiver.transfer(*packet,false) || !packet->h.valid || packet->h.version!=(wide?3u:2u) || packet->h.playerCount!=1 ||
               packet->players[0].type!=23 || packet->players[0].frame!=frame || packet->players[0].variant!=direction)
                throw "Blood native/wide producer or qualification coverage";
            if(bottom && packet->players[0].y+packet->players[0].height!=int(packet->h.height))throw "Last valid canvas row not exercised";
            NativeSceneComposition native;NativeSceneLayers ordered;if(!native.compose(*packet))throw "Blood captured native composition";
            ordered.compose(*packet,native.indices);if(ordered.items.empty())throw "Blood captured command order";++captured;
            if(direction==1 && frame==3 && !bottom){
                state.blood.valid=false;
                recorder.begin(camera,&surface,352,364,mw,mh,16,0,h.palette.data());recorder.terrain(terrain,map);
                recorder.wideSprite(p,&surface);recorder.end(pixels.data(),pixels.size());
                if(!receiver.transfer(*packet,false) || packet->h.valid || recorder.worldValid())throw "Blood invalid birth no longer signals classic fallback";
            }

        }
    }
    _putenv_s("OPENFODDER_SCENE_WIDE","");_putenv_s("OPENFODDER_SCENE_VERIFY","");_putenv_s("OPENFODDER_SCENE_PLAYER_ART","");_putenv_s("OPENFODDER_SCENE_ENEMY5_ART","");_putenv_s("OPENFODDER_SCENE_BLOOD_ART","");
    std::printf("PASS blood capture: %u native/compact and wide packets including last canvas row, source oracle, ordered composition and invalid-birth fallback unchanged\n",captured);
    SDL_DestroyTexture(target);gpu.report();
    if(cases<48 || !changed || !occlusion || !negative || gpu.rejected)throw "Blood GPU coverage";
    std::printf("PASS blood scene: %u A/B pairs, 8 frame/direction bindings, %u changed pixels, %u native zero/OR occlusions, %u negative-paint-origin cases, Save/Restore and missing-birth rejection\n",cases,changed,occlusion,negative);
}

// Exact presentation geometry retained in sesion-20261229-202923.
inline void TestNativeEnemyCorner(SDL_Renderer* renderer,const char* manifest,const char* bankPath){
    using namespace openfodder;
    std::ifstream stream(bankPath,std::ios::binary|std::ios::ate);if(!stream || stream.tellg()!=53760)throw "Enemy corner bank extent";
    auto bank=std::make_shared<std::vector<uint8_t>>(53760);stream.seekg(0);stream.read(reinterpret_cast<char*>(bank->data()),bank->size());
    const auto id="enemy_corner_"+std::to_string(GetCurrentProcessId());NativeSceneFeed receiver(id.c_str(),true);
    _putenv_s("OPENFODDER_SCENE_WIDE","1");_putenv_s("OPENFODDER_SCENE_VERIFY","1");_putenv_s("OPENFODDER_SCENE_PLAYER_ART",manifest);_putenv_s("OPENFODDER_SCENE_ENEMY5_ART","1");
    NativeSceneRecorder recorder(id.c_str());
    NativeCameraSample camera;camera.active=1;camera.scene=131073;camera.width=272;camera.height=225;camera.minX=16;camera.maxX=448;
    camera.x16=26716397;camera.y16=17413728;
    std::vector<uint8_t> map(84+46*36*2),pixels(352*364);auto tiles=std::make_shared<const std::vector<uint8_t>>(128,0);
    const auto terrain=PrepareTerrain(map,-4,46,16,21,0,0,TerrainFormat::Amiga,tiles);
    uint32_t palette[255]{};for(unsigned i=1;i<16;++i)palette[i]=0x223344+i*0x080808;
    auto packet=std::make_unique<NativeSceneFrame>();int surface=0;
    PreparedSpriteDraw p;auto& state=p.soldier;auto& g=p.presentationGeometry;auto& r=p.resource;
    state.valid=true;state.scene=1;state.slot=19;state.generation=3;state.type=5;state.personType=1;state.sheet=0x59;state.frame=0;
    const auto* slot=FindCF1EnemyNativeSlot(1,5,0x59,0);if(!slot)throw "Corner source table";
    state.segment=slot->segment;g.format=SpriteDrawFormat::Amiga8;g.columns=slot->columns;g.rows=14;g.spriteX=277;g.spriteY=199;g.mapX=407;g.mapY=265;g.xBias=64;g.viewWidth=320;g.viewHeight=225;
    r.bytes=bank;r.offset=6750;r.layout={SpriteDrawFormat::Amiga8,320,336,4};r.generation=1;
    p.draw=PrepareSpriteDraw(g);
    recorder.begin(camera,&surface,352,364,46,36,407,265,palette);recorder.terrain(terrain,map);RasterizeTerrain(terrain,pixels.data(),352,pixels.size());
    recorder.wideSprite(p,&surface);if(p.draw.visible)throw "Regression was visible in the native camera";
    recorder.end(pixels.data(),pixels.size());
    if(!receiver.transfer(*packet,false) || !packet->h.valid || !packet->h.playerCount)throw "Observed enemy corner still rejects panoramic scene";
    NativeSceneComposition native;NativeSceneLayers ordered;if(!native.compose(*packet))throw "Corner native composition";ordered.compose(*packet,native.indices);
    auto& h=packet->h;
    if(h.playerCount!=2 || packet->players[0].x!=0 || packet->players[0].height!=1 ||
       packet->players[1].x!=-2 || packet->players[1].y!=1 || packet->players[1].drawShadow ||
       !packet->players[0].drawShadow || packet->players[0].originX!=-2)
        throw "Corner slices changed body anchor or duplicated shadow";
    const auto channel=id+"_gpu";NativeSceneSDL gpu(renderer,channel.c_str(),false,false,false,manifest,true);
    NativeSceneFeed writer(channel.c_str(),false);
    auto* target=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,h.width,h.height);
    if(!target)throw SDL_GetError();
    auto render=[&](){
        ++h.serial;if(!writer.transfer(*packet,true) || !gpu.consume())throw "Corner GPU publication";
        SDL_SetRenderTarget(renderer,target);SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);
        if(!gpu.draw(h.originX,h.originY,1,h.camera.scene))throw "Corner GPU draw";
        auto* raw=SDL_RenderReadPixels(renderer,nullptr);auto* image=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;
        SDL_DestroySurface(raw);if(!image)throw SDL_GetError();return image;
    };
    auto* hd=render();gpu.togglePlayers();auto* classic=render();gpu.togglePlayers();unsigned changed=0;
    for(unsigned y=0;y<h.height;++y)for(unsigned x=0;x<h.width;++x){
        auto pixel=[&](SDL_Surface* s){return reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(s->pixels)+y*s->pitch)[x];};
        if(pixel(classic)!=NativeSceneColor(h,native.indices[y*h.width+x]))throw "Corner classic differs from native oracle";
        changed+=pixel(hd)!=pixel(classic);
    }
    SDL_DestroySurface(hd);SDL_DestroySurface(classic);if(!changed)throw "Corner HD invisible";
    // Compare the split body against the same source raster at a safe origin.
    // Shadows were exercised above; omit them only for this pixel translation.
    packet->players[0].drawShadow=0;auto* split=render();
    auto full=packet->players[1];full.x=6;full.y=0;full.sourceY=0;full.height=14;
    full.begin=packet->players[0].begin;packet->players[0]=full;h.playerCount=1;
    auto* safe=render();unsigned compared=0;
    for(int y=0;y<14;++y)for(int x=0;x<16;++x){
        const int address=y*int(h.width)-2+x;if(address<0)continue;
        auto at=[](SDL_Surface* s,int x,int y){return reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(s->pixels)+y*s->pitch)[x];};
        if(at(split,address%h.width,address/h.width)!=at(safe,6+x,y))throw "Corner body crop/wrap changed source pixels";
        ++compared;
    }
    SDL_DestroySurface(split);SDL_DestroySurface(safe);SDL_SetRenderTarget(renderer,nullptr);SDL_DestroyTexture(target);
    if(gpu.rejected)throw "Corner GPU rejected";
    std::printf("PASS corner GPU: classic oracle, HD/shadow A/B, %u translated body pixels with first-row crop and packed wrap\n",compared);
    std::puts("PASS exact enemy corner: 2 bounded commands, native oracle/order and classic writes preserved");
}
