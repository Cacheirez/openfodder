// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeSceneSDL.hpp"
// Replay real accepted poses with a native fade reaching its settled black
// endpoint. No game state, artwork, fixed references or files are modified.
inline void TestNativeCelebrationFade(SDL_Renderer* renderer,const char* manifest){
    using namespace openfodder;
    const auto id="celebration_fade_"+std::to_string(GetCurrentProcessId());
    NativeSceneSDL gpu(renderer,id.c_str(),false,false,false,manifest,true);
    NativeSceneFeed writer(id.c_str(),false);NativeScenePlayerArt art(manifest,true);
    auto packet=std::make_unique<NativeSceneFrame>();auto& h=packet->h;
    h.valid=1;h.width=128;h.height=64;h.mapWidth=8;h.mapHeight=4;h.mapEntries=32;h.atlasBytes=128;h.playerArt=1;
    h.camera.active=1;h.camera.scene=1;h.camera.width=64;h.camera.height=32;
    for(unsigned y=0;y<16;++y){packet->atlas[y*2]=255;packet->atlas[y*2+1]=255;}
    for(unsigned y=0;y<4;++y)for(unsigned x=0;x<8;++x)
        packet->tiles[h.tileCount++]={uint32_t((y*8+x)*2),0,uint16_t(x*16),uint16_t(y*16),0,0,0};
    auto* target=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,h.width,h.height);
    if(!target)throw SDL_GetError();
    std::array<uint32_t,255> full{};full[1]=0xff123456;full[2]=0xff234567;
    unsigned poses=0,pairs=0,blackPixels=0;
    auto submit=[&](){++h.serial;if(!writer.transfer(*packet,true) || !gpu.consume())throw "Celebration fade publication";};
    auto read=[&](){
        if(!SDL_SetRenderTarget(renderer,target))throw SDL_GetError();
        SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);
        if(!gpu.draw(0,0,1,h.camera.scene))throw "Celebration fade draw";
        auto* raw=SDL_RenderReadPixels(renderer,nullptr);auto* image=raw?SDL_ConvertSurface(raw,SDL_PIXELFORMAT_ARGB8888):nullptr;
        SDL_DestroySurface(raw);if(!image)throw SDL_GetError();return image;
    };
    auto pixel=[](SDL_Surface* s,unsigned x,unsigned y){return reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(s->pixels)+y*s->pitch)[x];};
    for(const auto& pose:art.poses()){
        const auto [type,sheet,frame,variant]=pose.first;
        if(type!=0 || (sheet!=0x38 && sheet!=0x41 && sheet!=0x9f))continue;
        const auto& a=art.asset(sheet,frame,type,variant);
        auto& p=packet->players[0];p={};p.type=0;p.sheet=int16_t(sheet);p.frame=int16_t(frame);p.scene=1;p.generation=1;
        p.x=p.originX=30;p.y=p.originY=20;p.width=int16_t(a.width);p.height=int16_t(a.height);p.clipX=128;p.clipY=64;
        p.drawShadow=a.groundShadow.pixels?1:0; // Respect each accepted state, including airborne poses.
        if(p.y+p.height>=64)throw "Celebration fixture body extent";
        h.playerCount=1;h.writeCount=0;
        for(unsigned y=20;y<unsigned(20+p.height);++y)for(unsigned x=30;x<unsigned(30+p.width);++x)
            packet->writes[h.writeCount++]={y*h.width+x,2,0,0};
        p.end=h.writeCount;
        h.palette.fill(0);std::copy(full.begin(),full.end(),h.palette.begin());h.playerPaletteTarget=full;h.playerPaletteTransition=0;submit();
        auto* bright=read();unsigned brightBody=0;
        for(unsigned y=20;y<unsigned(20+p.height);++y)for(unsigned x=30;x<unsigned(30+p.width);++x)brightBody+=pixel(bright,x,y)!=0xff123456;
        SDL_DestroySurface(bright);if(!brightBody)throw "Celebration pose absent before fade";
        // The native target is black during fade-out, including its endpoint.
        h.playerPaletteTarget.fill(0xff000000);
        for(int level:{3,2,1,0}){
            for(unsigned i=0;i<255;++i){uint32_t color=0xff000000;
                for(unsigned shift=0;shift<24;shift+=8)color|=((((full[i]>>shift)&255)*level/4)<<shift);
                h.palette[i]=color;
            }
            h.playerPaletteTransition=level!=0;submit();
            auto* hd=read();gpu.togglePlayers();auto* classic=read();gpu.togglePlayers();
            NativeSceneComposition oracle;if(!oracle.compose(*packet))throw "Celebration native oracle";
            for(unsigned y=0;y<h.height;++y)for(unsigned x=0;x<h.width;++x){
                if(pixel(classic,x,y)!=NativeSceneColor(h,oracle.indices[y*h.width+x]))throw "Celebration A mode changed";
                if(!level){if(pixel(hd,x,y)!=0xff000000)throw "Settled black endpoint resurrected celebration body/shadow";++blackPixels;}
            }
            SDL_DestroySurface(hd);SDL_DestroySurface(classic);++pairs;
        }
        // Repeated presentation and A/B must keep the retained black frame.
        for(int repeat=0;repeat<2;++repeat){auto* image=read();
            for(unsigned y=0;y<h.height;++y)for(unsigned x=0;x<h.width;++x)
                if(pixel(image,x,y)!=0xff000000)throw "Retained celebration black frame changed";
            SDL_DestroySurface(image);
        }
        std::copy(full.begin(),full.end(),h.palette.begin());h.playerPaletteTarget=full;submit();
        auto* recovered=read();unsigned visible=0;
        for(unsigned y=20;y<unsigned(20+p.height);++y)for(unsigned x=30;x<unsigned(30+p.width);++x)visible+=pixel(recovered,x,y)!=0xff123456;
        SDL_DestroySurface(recovered);if(!visible)throw "Celebration fade recovery stayed black";++poses;
    }
    if(!poses || !blackPixels)throw "No accepted celebration coverage";
    // A black first publication in a fresh scene is also a valid endpoint.
    ++h.camera.scene;h.palette.fill(0xff000000);h.playerPaletteTarget.fill(0xff000000);h.playerPaletteTransition=1;submit();
    auto* black=read();for(unsigned y=0;y<h.height;++y)for(unsigned x=0;x<h.width;++x)
        if(pixel(black,x,y)!=0xff000000)throw "Fresh black scene resurrected HD";
    SDL_DestroySurface(black);
    // Non-black transitions without any valid reference still reject.
    ++h.camera.scene;h.palette[1]=0xff123456;bool rejected=false;
    try{submit();}catch(...){rejected=true;}if(!rejected)throw "Invalid non-black fade accepted";
    SDL_SetRenderTarget(renderer,nullptr);SDL_DestroyTexture(target);
    std::printf("PASS celebration fade: %u accepted poses, %u A/B pairs, %u settled-black pixels, retained endpoint, scene change, recovery and invalid-transfer rejection\n",poses,pairs,blackPixels);
}
