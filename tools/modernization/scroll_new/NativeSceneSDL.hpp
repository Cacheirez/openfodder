// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../../Source/Utils/NativeSceneFeed.hpp"
#include <SDL3/SDL.h>
#include <memory>
class NativeSceneSDL {
    SDL_Renderer* renderer;
    openfodder::NativeSceneFeed feed;
    std::unique_ptr<openfodder::NativeSceneFrame> frame{new openfodder::NativeSceneFrame};
    openfodder::NativeSceneComposition composition;
    SDL_Texture *atlas=nullptr,*world=nullptr,*overlay=nullptr;
    std::vector<uint16_t> previousMap;
    std::vector<uint8_t> previousAtlas;
    std::array<uint32_t,256> previousPalette{};
    std::vector<uint32_t> atlasPixels;
    unsigned mapW=0,mapH=0,canvasW=0,canvasH=0;
    bool healthy=false;
    bool verification=false;
    bool observer=false;
    bool wideVerification=false;
    unsigned shadowVerifications=0;
    static void require(bool ok){if(!ok)throw SDL_GetError();}
public:
    const openfodder::NativeSceneHeader& header()const{return frame->h;}
    uint64_t frames=0, terrainTiles=0, atlasUploads=0, overlayBytes=0, rejected=0, actors=0, shadows=0, verifiedPixels=0, inactive=0;
    NativeSceneSDL(SDL_Renderer* r,const char* id,bool verify=false,bool observe=false,bool wide=false):renderer(r),feed(id,!observe),verification(verify),observer(observe),wideVerification(wide) {
        if(!feed.valid())throw "No se pudo crear el canal de escena.";
        atlasPixels.resize(512*256);
    }
    ~NativeSceneSDL(){SDL_DestroyTexture(overlay);SDL_DestroyTexture(world);SDL_DestroyTexture(atlas);}
    bool consume() {
        const auto previous=frame->h;
        if(!feed.transfer(*frame,false))return healthy;
        const auto& h=frame->h;
        if(h.version==2 && !h.valid && !h.camera.active){
            // Pause/overview is a native state, not a corrupt scene. Retain the
            // last coherent resources; draw() still rejects a different scene.
            frame->h=previous;++inactive;return healthy;
        }
        if(!openfodder::ValidNativeScene(h) || !composition.compose(*frame)){healthy=false;++rejected;return false;}
        const unsigned packedRows=(h.mapEntries+h.mapWidth-1)/h.mapWidth;
        const bool resized=mapW!=h.mapWidth || mapH!=packedRows;
        const bool recolor=!atlas || previousPalette!=h.palette || previousAtlas.size()!=h.atlasBytes ||
            !std::equal(previousAtlas.begin(),previousAtlas.end(),frame->atlas.begin());
        if(!atlas) {
            atlas=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,512,256);require(atlas!=nullptr);
            require(SDL_SetTextureScaleMode(atlas,SDL_SCALEMODE_NEAREST));require(SDL_SetTextureBlendMode(atlas,SDL_BLENDMODE_NONE));
        }
        if(recolor) {
            for(unsigned id=0;id<512;++id)for(int y=0;y<16;++y)for(int x=0;x<16;++x)
                atlasPixels[((id/32)*16+y)*512+(id%32)*16+x]=openfodder::NativeSceneColor(h,openfodder::NativeSceneTilePixel(*frame,uint16_t(id),x,y));
            require(SDL_UpdateTexture(atlas,nullptr,atlasPixels.data(),512*4));++atlasUploads;
            previousPalette=h.palette;previousAtlas.assign(frame->atlas.begin(),frame->atlas.begin()+h.atlasBytes);
        }
        if(resized) {
            SDL_DestroyTexture(world);world=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,int((h.mapWidth+2)*16),int((packedRows+2)*16));require(world!=nullptr);
            require(SDL_SetTextureBlendMode(world,SDL_BLENDMODE_NONE));require(SDL_SetTextureScaleMode(world,SDL_SCALEMODE_LINEAR));
            mapW=h.mapWidth;mapH=packedRows;previousMap.assign(size_t(mapW+2)*(mapH+2),0xfffe);
        }
        require(SDL_SetRenderTarget(renderer,world));
        // Keep native packed-map overscan: right-edge entries continue into
        // the next map row, while an exhausted map leaves the canvas zero.
        for(unsigned y=0;y<mapH+2;++y)for(unsigned x=0;x<mapW+2;++x) {
            const size_t i=size_t(y)*(mapW+2)+x, source=size_t(y)*mapW+x;
            const uint16_t id=source<h.mapEntries?frame->map[source]&0x1ff:0xffff;
            if(recolor || previousMap[i]!=id) {
                const unsigned safe=id<=0x1c0?id:0;
                SDL_FRect src{float((safe%32)*16),float((safe/32)*16),16,16},dst{float(x*16),float(y*16),16,16};
                if(id==0xffff){require(SDL_SetRenderDrawColor(renderer,0,0,0,255));require(SDL_RenderFillRect(renderer,&dst));}
                else require(SDL_RenderTexture(renderer,atlas,&src,&dst));
                previousMap[i]=id;++terrainTiles;
            }
        }
        require(SDL_SetRenderTarget(renderer,nullptr));
        if(canvasW!=h.width || canvasH!=h.height) {
            SDL_DestroyTexture(overlay);overlay=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,int(h.width),int(h.height));require(overlay!=nullptr);
            require(SDL_SetTextureScaleMode(overlay,SDL_SCALEMODE_LINEAR));
            const SDL_BlendMode premultiplied=SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE,SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ONE,SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,SDL_BLENDOPERATION_ADD);
            require(SDL_SetTextureBlendMode(overlay,premultiplied));canvasW=h.width;canvasH=h.height;
        }
        require(SDL_UpdateTexture(overlay,nullptr,composition.overlay.data(),int(h.width*4)));
        overlayBytes+=uint64_t(h.width)*h.height*4;++frames;actors+=h.actorCount;
        bool hasShadow=false;
        for(unsigned i=0;i<h.actorCount;++i){const auto type=frame->actors[i].type;const bool shadow=type==3 || type==22 || type==35;shadows+=shadow;hasShadow|=shadow;}
        healthy=true;
        if(verification && (frames<=30 || frames%50==0 || (hasShadow && shadowVerifications<8))){verifyPixels(h.version==3?48:observer||wideVerification?32:64,h.version==3?432:observer||wideVerification?int(h.width)-32:0,h.version==3?16+openfodder::NativeSceneWideOffsetY:16);if(hasShadow)++shadowVerifications;}
        return true;
    }
    void verifyPixels(int left=64,int width=0,int top=16) {
        const auto& h=frame->h;
        if(!width)width=h.camera.width;
        if(left<0 || top<0 || width<=0 || h.camera.height<=0 || width+left>int(h.width) || h.camera.height+top>int(h.height))throw "Recorte nativo fuera del lienzo.";
        SDL_Texture* target=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,width,h.camera.height);require(target!=nullptr);
        require(SDL_SetRenderTarget(renderer,target));require(SDL_SetRenderDrawColor(renderer,0,0,0,255));require(SDL_RenderClear(renderer));
        draw(h.originX+left,h.originY+top,1,h.camera.scene);
        SDL_Surface* read=SDL_RenderReadPixels(renderer,nullptr);require(read!=nullptr);
        SDL_Surface* rgb=SDL_ConvertSurface(read,SDL_PIXELFORMAT_ARGB8888);SDL_DestroySurface(read);require(rgb!=nullptr);
        bool equal=true;unsigned badX=0,badY=0;uint32_t expected=0,actual=0;
        for(unsigned y=0;y<unsigned(h.camera.height) && equal;++y)for(unsigned x=0;x<unsigned(width);++x) {
            actual=reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(rgb->pixels)+y*rgb->pitch)[x];
            expected=openfodder::NativeSceneColor(h,composition.indices[(y+top)*h.width+x+left]);
            if(actual!=expected){equal=false;badX=x;badY=y;break;}++verifiedPixels;
        }
        SDL_DestroySurface(rgb);require(SDL_SetRenderTarget(renderer,nullptr));SDL_DestroyTexture(target);
        if(!equal){std::fprintf(stderr,"NATIVE_SCENE_GPU_MISMATCH: x=%u y=%u expected=%08x actual=%08x base=%d,%d origin=%d,%d\n",badX,badY,expected,actual,h.mapBaseX,h.mapBaseY,h.originX,h.originY);throw "La escena GPU no coincide con su extremo nativo.";}
    }
    bool draw(double x,double y,float scale,uint32_t scene,float offsetX=0) {
        if(!healthy || frame->h.camera.scene!=scene || !frame->h.camera.active)return false;
        const auto& h=frame->h;
        SDL_FRect terrain{offsetX+float((h.mapBaseX-x)*scale),float((h.mapBaseY-y)*scale),float((mapW+2)*16)*scale,float((mapH+2)*16)*scale};
        require(SDL_RenderTexture(renderer,world,nullptr,&terrain));
        SDL_FRect sprites{offsetX+float((h.originX-x)*scale),float((h.originY-y)*scale),float(h.width)*scale,float(h.height)*scale};
        require(SDL_RenderTexture(renderer,overlay,nullptr,&sprites));return true;
    }
    void report() const {
        std::printf("NATIVE_SCENE_GPU: frames=%llu actors=%llu shadows=%llu atlas_uploads=%llu terrain_tiles=%llu overlay_bytes=%llu rejected=%llu inactive=%llu verified_pixels=%llu map_base=%d,%d canvas=%ux%u\n",
            (unsigned long long)frames,(unsigned long long)actors,(unsigned long long)shadows,(unsigned long long)atlasUploads,
            (unsigned long long)terrainTiles,(unsigned long long)overlayBytes,(unsigned long long)rejected,(unsigned long long)inactive,(unsigned long long)verifiedPixels,frame->h.mapBaseX,frame->h.mapBaseY,canvasW,canvasH);
    }
};
