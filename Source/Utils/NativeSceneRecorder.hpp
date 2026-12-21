// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeSceneFeed.hpp"
#include "IndexedProducer.hpp"
#include <cstdlib>
#include <memory>
namespace openfodder {
class NativeSceneRecorder;
inline NativeSceneRecorder*& ActiveNativeSceneRecorder() {static thread_local NativeSceneRecorder* r=nullptr;return r;}
class NativeSceneRecorder {
    NativeSceneFeed feed;
    std::unique_ptr<NativeSceneFrame> frame;
    NativeSceneComposition reference;
    bool ready=false, verify=false;
    uint64_t serial=0, verified=0, failures=0, actors=0, shadows=0, orWrites=0;
public:
    const void* target=nullptr;
    NativeSceneRecorder(const char* id):feed(id,false) {
        if(feed.valid())try{frame.reset(new NativeSceneFrame);}catch(const std::bad_alloc&){}
        const char* v=std::getenv("OPENFODDER_SCENE_VERIFY"); verify=v && std::string(v)=="1";
    }
    ~NativeSceneRecorder() {
        if(frame)std::fprintf(stderr,"NATIVE_SCENE: published=%llu busy=%llu verified=%llu failures=%llu actors=%llu shadows=%llu or_writes=%llu bytes=%zu\n",
            (unsigned long long)feed.transferred,(unsigned long long)feed.busy,(unsigned long long)verified,
            (unsigned long long)failures,(unsigned long long)actors,(unsigned long long)shadows,(unsigned long long)orWrites,sizeof(NativeSceneFrame));
    }
    bool valid()const{return bool(frame);}
    uint64_t publication()const{return frame?frame->h.serial:0;}
    bool worldValid()const{return frame && frame->h.valid && frame->h.camera.active;}
    void begin(const NativeCameraSample& camera,const void* surface,uint32_t w,uint32_t h,
               uint32_t mw,uint32_t mh,int32_t mapX,int32_t mapY,const uint32_t* palette) {
        ready=false;target=surface;
        frame->h=NativeSceneHeader{};auto& hdr=frame->h;
        hdr.serial=++serial;hdr.camera=camera;hdr.valid=camera.active;
        hdr.width=w;hdr.height=h;hdr.mapWidth=mw;hdr.mapHeight=mh;
        hdr.originX=mapX-64;hdr.originY=mapY-16;
        std::copy_n(palette,255,hdr.palette.begin());
        ActiveNativeSceneRecorder()=this;
    }
    void terrain(const TerrainDraw& draw,const std::vector<uint8_t>& map) {
        auto& h=frame->h;
        if(draw.format!=TerrainFormat::Amiga || !draw.base || draw.base->size()>frame->atlas.size() ||
           map.size()/2>frame->map.size() || map.size()<size_t(h.mapWidth)*h.mapHeight*2 || draw.tiles.size()>frame->tiles.size()) {h.valid=0;return;}
        h.atlasBytes=uint32_t(draw.base->size());h.tileCount=uint32_t(draw.tiles.size());
        h.mapEntries=uint32_t(map.size()/2);
        std::copy(draw.base->begin(),draw.base->end(),frame->atlas.begin());
        for(size_t i=0;i<h.mapEntries;++i)frame->map[i]=uint16_t(map[i*2])|(uint16_t(map[i*2+1])<<8);
        bool anchor=false;
        for(size_t i=0;i<draw.tiles.size();++i) {
            const auto& t=draw.tiles[i];if(t.mapByteOffset<0 || t.mapByteOffset>UINT32_MAX){h.valid=0;return;}
            frame->tiles[i]={uint32_t(t.mapByteOffset),t.id,uint16_t(t.x),uint16_t(t.y),t.startX,t.startY,0};
            // Anchor inside the visible world, beyond the native left/top
            // overscan. At the left map edge, an earlier full tile can be the
            // last entry of the previous packed row: using it would shift the
            // resident terrain sideways by a whole map width.
            if(!anchor && !t.startX && !t.startY && t.x>=64 && t.y>=16) {
                const int32_t tile=int32_t(t.mapByteOffset/2);
                h.mapBaseX=h.originX+int32_t(t.x)-(tile%int32_t(h.mapWidth))*16;
                h.mapBaseY=h.originY+int32_t(t.y)-(tile/int32_t(h.mapWidth))*16;anchor=true;
            }
        }
        ready=anchor && ValidNativeScene(h);if(!ready)h.valid=0;
    }
    void pixels(const IndexedProducerDraw& draw,const void* surface) {
        if(!ready || surface!=target)return;
        auto& h=frame->h;
        if(draw.writes.size()>frame->writes.size()-h.writeCount){h.valid=0;ready=false;return;}
        for(const auto& w:draw.writes) {
            if(w.offset<0 || size_t(w.offset)>=size_t(h.width)*h.height){h.valid=0;ready=false;return;}
            frame->writes[h.writeCount++]={uint32_t(w.offset),w.value,uint8_t(w.bitwiseOr?1:0),0};orWrites+=w.bitwiseOr;
        }
    }
    void sprite(const SpriteDrawState& draw,const SpriteRasterLayout& layout,const void* surface) {
        if(!ready || surface!=target)return;
        try{pixels(CaptureSprite8Producer(draw,layout,frame->h.width),surface);}
        catch(const std::bad_alloc&){frame->h.valid=0;ready=false;}
    }
    void operation(uint8_t kind,uint8_t color,const void* surface) {
        if(!ready || target!=surface)return;
        auto& h=frame->h;if(h.writeCount==frame->writes.size()){h.valid=0;ready=false;return;}
        frame->writes[h.writeCount++]={0,color,kind,0};
    }
    void actor(NativeSceneActor actor) {
        if(!ready)return;
        auto& h=frame->h;if(h.actorCount==frame->actors.size()){h.valid=0;ready=false;return;}
        actor.order=h.writeCount;frame->actors[h.actorCount++]=actor;
        ++actors;shadows+=actor.type==3 || actor.type==22 || actor.type==35;
    }
    void publish(){if(frame)feed.transfer(*frame,true);}
    void end(const uint8_t* oracle,size_t bytes,bool publication=true) {
        ActiveNativeSceneRecorder()=nullptr;
        if(!ready)frame->h.valid=0;
        if(verify && frame->h.valid) {
            try {
                const bool composed=reference.compose(*frame);
                if(!composed || bytes<reference.indices.size() ||
                   std::memcmp(oracle,reference.indices.data(),reference.indices.size())) {
                    if(!failures){
                        size_t pixel=0;if(composed)while(pixel<reference.indices.size() && pixel<bytes && oracle[pixel]==reference.indices[pixel])++pixel;
                        std::fprintf(stderr,"NATIVE_SCENE_ORACLE: composed=%d canvas=%ux%u map=%ux%u atlas=%u tiles=%u writes=%u first=%zu native=%u replay=%u\n",
                            int(composed),frame->h.width,frame->h.height,frame->h.mapWidth,frame->h.mapHeight,frame->h.atlasBytes,frame->h.tileCount,frame->h.writeCount,pixel,
                            pixel<bytes?unsigned(oracle[pixel]):0,pixel<reference.indices.size()?unsigned(reference.indices[pixel]):0);
                    }
                    ++failures;frame->h.valid=0;
                }else ++verified;
            }catch(const std::bad_alloc&){++failures;frame->h.valid=0;}
        }
        if(publication)publish();ready=false;target=nullptr;
    }
};
inline void RecordNativeScenePixels(const IndexedProducerDraw& draw,const void* surface) {
    if(auto* r=ActiveNativeSceneRecorder())r->pixels(draw,surface);
}
} // namespace openfodder
