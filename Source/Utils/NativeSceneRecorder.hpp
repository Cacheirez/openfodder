// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeSceneFeed.hpp"
#include "NativeScenePlayerArt.hpp"
#include "IndexedProducer.hpp"
#include <cstdlib>
#include <memory>
namespace openfodder {
class NativeSceneRecorder;
inline NativeSceneRecorder*& ActiveNativeSceneRecorder() {static thread_local NativeSceneRecorder* r=nullptr;return r;}
class NativeSceneRecorder {
    NativeSceneFeed feed;
    std::unique_ptr<NativeSceneFrame> frame;
    std::unique_ptr<NativeSceneFrame> wide;
    bool wideActive=false,compactArt=false;
    std::unique_ptr<NativeScenePlayerArt> playerArt;
    uint64_t playerFailures=0,playerDraws=0;
    bool playerUnavailable=false;
    bool reportedInvalid=false;
    NativeSceneComposition reference;
    bool ready=false, verify=false;
    uint64_t serial=0, verified=0, failures=0, actors=0, shadows=0, orWrites=0;
    void invalidate(const char* reason,size_t requested=0){
        if(!reportedInvalid && frame->h.camera.active){
            reportedInvalid=true;const auto& h=frame->h;
            std::fprintf(stderr,"NATIVE_SCENE_INVALID: reason=%s serial=%llu requested=%zu canvas=%ux%u tiles=%u writes=%u/%zu wide_writes=%u actors=%u players=%u camera=%d,%d\n",
                reason,(unsigned long long)h.serial,requested,h.width,h.height,h.tileCount,h.writeCount,
                frame->writes.size(),wide?wide->h.writeCount:0,h.actorCount,wide?wide->h.playerCount:0,h.camera.x16,h.camera.y16);
        }
        frame->h.valid=0;ready=false;
    }
public:
    const void* target=nullptr;
    NativeSceneRecorder(const char* id):feed(id,false) {
        if(feed.valid())try{frame.reset(new NativeSceneFrame);}catch(const std::bad_alloc&){}
        const char* w=std::getenv("OPENFODDER_SCENE_WIDE");
        if(frame && w && std::string(w)=="1")try{wide.reset(new NativeSceneFrame);}catch(const std::bad_alloc&){}
        const char* compact=std::getenv("OPENFODDER_SCENE_COMPACT_ART");compactArt=compact && std::string(compact)=="1";
        const char* v=std::getenv("OPENFODDER_SCENE_VERIFY"); verify=v && std::string(v)=="1";
        if(const char* art=std::getenv("OPENFODDER_SCENE_PLAYER_ART"))try{
            const char* enemy=std::getenv("OPENFODDER_SCENE_ENEMY5_ART");
            const char* blood=std::getenv("OPENFODDER_SCENE_BLOOD_ART");
            playerArt.reset(new NativeScenePlayerArt(art,enemy && std::string(enemy)=="1",blood && std::string(blood)=="1"));
        }catch(const std::exception& e){playerUnavailable=true;std::fprintf(stderr,"NATIVE_PLAYER_ART_FAILURE: %s\n",e.what());}
    }
    ~NativeSceneRecorder() {
        if(playerArt || playerUnavailable)std::fprintf(stderr,"NATIVE_PLAYER_ART: draws=%llu failures=%llu unavailable=%u\n",
            (unsigned long long)playerDraws,(unsigned long long)playerFailures,unsigned(playerUnavailable));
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
        wideActive=false;
        if(wide)wide->h=NativeSceneHeader{};
        frame->h=NativeSceneHeader{};auto& hdr=frame->h;
        hdr.serial=++serial;hdr.camera=camera;hdr.valid=camera.active && !playerUnavailable;
        hdr.playerArt=playerArt?1:0;
        hdr.width=w;hdr.height=h;hdr.mapWidth=mw;hdr.mapHeight=mh;
        hdr.originX=mapX-64;hdr.originY=mapY-16;
        std::copy_n(palette,255,hdr.palette.begin());
        ActiveNativeSceneRecorder()=this;
    }
    void terrain(const TerrainDraw& draw,const std::vector<uint8_t>& map) {
        auto& h=frame->h;
        if(draw.format!=TerrainFormat::Amiga || !draw.base || draw.base->size()>frame->atlas.size() ||
           map.size()/2>frame->map.size() || map.size()<size_t(h.mapWidth)*h.mapHeight*2 || draw.tiles.size()>frame->tiles.size()) {invalidate("terrain_extent");return;}
        h.atlasBytes=uint32_t(draw.base->size());h.tileCount=uint32_t(draw.tiles.size());
        h.mapEntries=uint32_t(map.size()/2);
        std::copy(draw.base->begin(),draw.base->end(),frame->atlas.begin());
        for(size_t i=0;i<h.mapEntries;++i)frame->map[i]=uint16_t(map[i*2])|(uint16_t(map[i*2+1])<<8);
        bool anchor=false;
        for(size_t i=0;i<draw.tiles.size();++i) {
            const auto& t=draw.tiles[i];if(t.mapByteOffset<0 || t.mapByteOffset>UINT32_MAX){invalidate("terrain_offset");return;}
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
        ready=anchor && ValidNativeScene(h);if(!ready)invalidate(anchor?"terrain_header":"terrain_anchor");
        // A smaller map cannot cover the wide world/UI without invention.
        // Keep its complete native channel; the pilot viewer rejects it and
        // the existing loss-of-viewer path restores the classical window.
        if(ready && wide && h.camera.maxX-h.camera.minX+h.camera.width>=400){
            wideActive=true;
            CopyNativeScene(*wide,*frame);wide->h.version=3;wide->h.width=NativeSceneWideWidth;
            wide->h.originX-=64;wide->h.originY-=int32_t(NativeSceneWideOffsetY);
            wide->h.height+=2*NativeSceneWideOffsetY;wide->h.tileCount=0;wide->h.writeCount=0;
        }
    }
    void pixels(const IndexedProducerDraw& draw,const void* surface,bool includeWide=true) {
        if(!ready || surface!=target)return;
        auto& h=frame->h;
        if(draw.writes.size()>frame->writes.size()-h.writeCount){invalidate("native_write_budget",draw.writes.size());return;}
        for(const auto& w:draw.writes) {
            if(w.offset<0 || size_t(w.offset)>=size_t(h.width)*h.height){invalidate("native_write_bounds",size_t(w.offset));return;}
            frame->writes[h.writeCount++]={uint32_t(w.offset),w.value,uint8_t(w.bitwiseOr?1:0),0};orWrites+=w.bitwiseOr;
            if(wideActive && includeWide){
                const auto offset=uint32_t((size_t(w.offset)/h.width+NativeSceneWideOffsetY)*NativeSceneWideWidth+size_t(w.offset)%h.width+64);
                if(wide->h.writeCount==wide->writes.size()){invalidate("wide_write_budget");return;}
                wide->writes[wide->h.writeCount++]={offset,w.value,uint8_t(w.bitwiseOr?1:0),0};
            }
        }
    }
    void wideSprite(const SpriteDrawInput& input,const SpriteRasterLayout& layout,const void* surface){
        PreparedSpriteDraw prepared;prepared.presentationGeometry=input;prepared.resource.layout=layout;
        wideSprite(prepared,surface);
    }
    template<class Sprite,class Surface,class Sprites> void wideSprite(const PreparedSpriteDraw& prepared,Surface* surface,const Sprite& sprite,
                                         size_t slot,int16_t sheet,int16_t frameIndex,uint64_t scene,const Sprites& sprites){
        if(!playerArt){wideSprite(prepared,surface);return;}
        if(ready && (wideActive || compactArt) && surface==target && surface){
            auto& paletteHeader=wideActive?wide->h:frame->h;
            paletteHeader.playerPaletteTarget=surface->missionPaletteTarget();
            paletteHeader.playerPaletteTransition=surface->isPaletteAdjusting() && !surface->paletteMatchesTarget();
        }
        auto value=prepared;auto& s=value.soldier;
        // Capture at this original producer point, including bodies clipped by
        // the classic viewport. No SCR60 retention, visibility write or world
        // lookup by a consumer; all values are read-only and own their resource.
        s.valid=true;s.scene=scene;s.slot=slot;s.generation=sprite.mPresentationGeneration;
        s.type=sprite.mSpriteType;s.sheet=sheet;s.frame=frameIndex;s.animation=sprite.mAnimState;
        s.blood=sprite.mBloodPresentation;
        if(s.type==23)s.segment=1;
        s.direction=sprite.mDirection;s.personType=sprite.mPersonType;s.inVehicle=sprite.mInVehicle;
        s.geometry=prepared.presentationGeometry;s.geometry.source=nullptr;
        if(const auto* row=FindCF1PlayerNativeSlot(1,s.type,sheet,frameIndex))s.segment=uint16_t(row->segment);
        if(playerArt->hasEnemies() && s.type==5)
            if(const auto* row=FindCF1EnemyNativeSlot(1,s.type,sheet,frameIndex))s.segment=uint16_t(row->segment);
        if(s.type==22)for(size_t ownerSlot=0;ownerSlot<sprites.size();++ownerSlot){
            const auto& owner=sprites[ownerSlot];if(&owner!=sprite.mOwnerSprite)continue;
            const bool allied=sprite.mAIAggression==0 && owner.mPersonType==0;
            // The native shadow retains its owner's type at creation, even
            // if a later destruction in this tick changes the owner's type.
            const bool enemy=playerArt->hasEnemies() && sprite.mAIAggression==5 && owner.mPersonType>=0 && !s.geometry.height;
            if(ownerSlot!=slot && sprite.mCurrentVehicle==&owner && owner.mPresentationGeneration && (allied || enemy)){
                auto& n=value.nativeAmiga8;n.role=enemy?4:3;n.ownerSlot=ownerSlot;n.ownerGeneration=owner.mPresentationGeneration;n.scene=scene;
            }
            break;
        }
        wideSprite(value,surface);
    }
    void wideSprite(const PreparedSpriteDraw& prepared,const void* surface){
        if(!ready || surface!=target)return;
        try{
        if(!wideActive){
            // Native/small maps keep the exact original draw and its turn.
            // The producer immediately following this hook writes this span.
            if(!playerArt)return;
            const auto& s=prepared.soldier;auto& h=frame->h;
            if(compactArt && s.type==22 && (prepared.nativeAmiga8.role==3 || prepared.nativeAmiga8.role==4)){
                if(h.ownedShadowCount==frame->ownedShadows.size())throw std::length_error("native owned shadow budget");
                const auto& n=prepared.nativeAmiga8;auto& owner=frame->ownedShadows[h.ownedShadowCount++];
                owner.slot=uint32_t(n.ownerSlot);owner.generation=n.ownerGeneration;owner.scene=n.scene;
            }
            if(s.type==23){if(!playerArt->hasBlood())return;}
            else if(!compactArt || (s.type!=0 && s.type!=5))return;
            auto input=prepared.presentationGeometry;input.source=prepared.resource.source();
            const auto draw=PrepareSpriteDraw(input);if(!draw.visible)return;
            NativeScenePlayer player,continuation;
            if(playerArt->qualify(prepared,prepared.presentationGeometry,draw,h,player,&continuation)){
                if(h.playerCount+(continuation.height?2u:1u)>frame->players.size())throw std::length_error("native blood command budget");
                const auto capture=CaptureSprite8Producer(draw,prepared.resource.layout,h.width);
                player.begin=h.writeCount;player.end=uint32_t(h.writeCount+capture.writes.size());
                if(player.end>frame->writes.size())throw std::length_error("native blood write budget");
                if(continuation.height){
                    continuation.begin=player.begin;continuation.end=player.end;player.end=player.begin;
                    frame->players[h.playerCount++]=player;frame->players[h.playerCount++]=continuation;
                }else frame->players[h.playerCount++]=player;
                ++playerDraws;
            }
            return;
        }
        auto input=prepared.presentationGeometry;const auto& layout=prepared.resource.layout;
        if(prepared.resource)input.source=prepared.resource.source();
        input.xBias+=64;input.viewWidth=int16_t(NativeSceneWideWidth-32);
        input.mapY=int16_t(int(input.mapY)-int(NativeSceneWideOffsetY));
        // ClipBottom uses an inclusive last row (viewHeight + 31), while
        // the retained canvas height is a count. Never admit row height.
        input.viewHeight=int16_t(std::min<int>(int(input.viewHeight)+2*int(NativeSceneWideOffsetY),int(wide->h.height)-32));
        const auto draw=PrepareSpriteDraw(input);
        if(!draw.visible)return;
        const auto capture=CaptureSprite8Producer(draw,layout,NativeSceneWideWidth);
        auto& h=wide->h;
        if(playerArt && prepared.soldier.type==22 && (prepared.nativeAmiga8.role==3 || prepared.nativeAmiga8.role==4)){
            if(h.ownedShadowCount==wide->ownedShadows.size())throw std::length_error("player native shadow budget");
            const auto& n=prepared.nativeAmiga8;auto& owner=wide->ownedShadows[h.ownedShadowCount++];
            owner.slot=uint32_t(n.ownerSlot);owner.generation=n.ownerGeneration;owner.scene=n.scene;
        }
        NativeScenePlayer player,continuation;const bool replace=playerArt && playerArt->qualify(prepared,input,draw,h,player,&continuation);
        player.begin=h.writeCount;
        if(capture.writes.size()>wide->writes.size()-h.writeCount){invalidate("wide_sprite_budget",capture.writes.size());return;}
        for(const auto& w:capture.writes){
            if(w.offset<0 || size_t(w.offset)>=size_t(h.width)*h.height){invalidate("wide_sprite_bounds",size_t(w.offset));return;}
            wide->writes[h.writeCount++]={uint32_t(w.offset),w.value,uint8_t(w.bitwiseOr?1:0),0};
        }
        if(replace){
            if(h.playerCount+(continuation.height?2u:1u)>wide->players.size())throw std::length_error("player art command budget");
            if(h.playerCount && player.scene!=wide->players[0].scene)throw std::invalid_argument("player art mixed semantic scenes");
            player.end=h.writeCount;
            if(continuation.height){
                continuation.begin=player.begin;continuation.end=player.end;player.end=player.begin;
                wide->players[h.playerCount++]=player;wide->players[h.playerCount++]=continuation;
            }else wide->players[h.playerCount++]=player;
            ++playerDraws;
        }
        }catch(const std::bad_alloc&){invalidate("wide_allocation");}
        catch(const std::exception& e){if(!playerFailures){
            const auto& g=prepared.presentationGeometry;const auto& s=prepared.soldier;
            std::fprintf(stderr,"NATIVE_PLAYER_ART_FAILURE: %s type=%d sheet=%02x frame=%d slot=%zu xy=%d,%d height=%d map=%d,%d bias=%d rows=%d skip=%d view=%d,%d source=%zu available=%zu layout=%u,%u\n",
                e.what(),int(s.type),unsigned(uint16_t(s.sheet)),int(s.frame),size_t(s.slot),int(g.spriteX),int(g.spriteY),int(g.height),int(g.mapX),int(g.mapY),int(g.xBias),int(g.rows),int(g.rowsToSkip),int(g.viewWidth),int(g.viewHeight),prepared.resource.offset,prepared.resource.available(),unsigned(prepared.resource.layout.width),unsigned(prepared.resource.layout.height));
            }++playerFailures;invalidate("soldier_qualification");}
    }
    void sprite(const SpriteDrawState& draw,const SpriteRasterLayout& layout,const void* surface) {
        if(!ready || surface!=target)return;
        try{pixels(CaptureSprite8Producer(draw,layout,frame->h.width),surface,false);}
        catch(const std::bad_alloc&){invalidate("native_allocation");}
    }
    void operation(uint8_t kind,uint8_t color,const void* surface) {
        if(!ready || target!=surface)return;
        auto& h=frame->h;if(h.writeCount==frame->writes.size()){invalidate("native_operation_budget");return;}
        frame->writes[h.writeCount++]={0,color,kind,0};
        if(wideActive){
            if(wide->h.writeCount==wide->writes.size()){invalidate("wide_operation_budget");return;}
            wide->writes[wide->h.writeCount++]={0,color,kind,0};
        }
    }
    void actor(NativeSceneActor actor) {
        if(!ready)return;
        auto& h=frame->h;if(h.actorCount==frame->actors.size()){invalidate("actor_budget");return;}
        actor.order=h.writeCount;frame->actors[h.actorCount++]=actor;
        ++actors;shadows+=actor.type==3 || actor.type==22 || actor.type==35;
    }
    void publish(){if(frame){
        if(wideActive){wide->h.valid=frame->h.valid;wide->h.actorCount=frame->h.actorCount;
            std::copy_n(frame->actors.begin(),frame->h.actorCount,wide->actors.begin());}
        feed.transfer(wideActive?*wide:*frame,true);
    }}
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
                if(wideActive && frame->h.valid){
                    bool equal=reference.compose(*wide);
                    size_t bad=0;
                    for(unsigned y=16;y<unsigned(frame->h.camera.height)+16 && equal;++y)
                        for(unsigned x=64;x<unsigned(frame->h.camera.width)+64;++x)
                            if(reference.indices[size_t(y+NativeSceneWideOffsetY)*NativeSceneWideWidth+x+64]!=oracle[size_t(y)*frame->h.width+x]){equal=false;bad=size_t(y)*frame->h.width+x;break;}
                    if(!equal){
                        if(!failures)std::fprintf(stderr,"NATIVE_WIDE_ORACLE: mismatch=%zu expected=%u actual=%u map=%ux%u base=%d,%d origin=%d,%d camera=%dx%d bounds=%d..%d writes=%u/%u\n",bad,
                            unsigned(oracle[bad]),unsigned(reference.indices[(bad/frame->h.width+NativeSceneWideOffsetY)*NativeSceneWideWidth+bad%frame->h.width+64]),
                            frame->h.mapWidth,frame->h.mapHeight,frame->h.mapBaseX,frame->h.mapBaseY,frame->h.originX,frame->h.originY,
                            frame->h.camera.width,frame->h.camera.height,frame->h.camera.minX,frame->h.camera.maxX,frame->h.writeCount,wide->h.writeCount);
                        ++failures;frame->h.valid=0;
                    }
                }
            }catch(const std::bad_alloc&){++failures;frame->h.valid=0;}
        }
        if(publication)publish();ready=false;target=nullptr;
    }
};
inline void RecordNativeScenePixels(const IndexedProducerDraw& draw,const void* surface) {
    if(auto* r=ActiveNativeSceneRecorder())r->pixels(draw,surface);
}
} // namespace openfodder
