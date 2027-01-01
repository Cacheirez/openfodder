// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeScene.hpp"
#include <stdexcept>
namespace openfodder {
// Native-resolution deltas between qualified bodies. Native bytes are always
// replayed (also under HD), so later OR/zero/same-color writes have their exact
// original meaning. Save/Restore snapshots the ordered draw list as well.
class NativeSceneLayers {
    NativeSceneComposition state;
    std::vector<uint8_t> saved;
    std::vector<uint32_t> pending;
public:
    struct Item {bool player;size_t index;};
    std::vector<Item> items;
    std::vector<std::vector<uint32_t>> native;
    size_t nativeCount=0;
    void compose(const NativeSceneFrame& f,const std::vector<uint8_t>& oracle) {
        if(!state.compose(f,0))throw std::invalid_argument("player layers terrain");
        const auto count=state.indices.size();pending.assign(count,0);saved=state.indices;
        items.clear();nativeCount=0;bool dirty=false;size_t savedItems=0,savedNative=0,player=0;
        auto flush=[&]{
            if(!dirty)return;
            if((nativeCount+1)*count*sizeof(uint32_t)>512u*1024u*1024u)throw std::length_error("player layers memory budget");
            if(nativeCount==native.size())native.emplace_back();
            native[nativeCount]=pending;items.push_back({false,nativeCount++});
            std::fill(pending.begin(),pending.end(),0);dirty=false;
        };
        auto write=[&](const NativeSceneWrite& w,bool paint){
            if(w.operation>1 || w.offset>=count)throw std::invalid_argument("player layers native write");
            auto& index=state.indices[w.offset];index=w.operation?uint8_t(index|w.value):w.value;
            if(paint){pending[w.offset]=NativeSceneColor(f.h,index);dirty=true;}
        };
        for(size_t i=0;i<=f.h.writeCount;){
            if(player<f.h.playerCount && f.players[player].begin==i){
                const auto& p=f.players[player];
                if(!f.h.playerArt || !p.generation || !p.scene || p.end<p.begin || p.end>f.h.writeCount ||
                   p.width<=0 || p.height<=0 || p.sourceX<0 || p.sourceY<0 ||
                   (p.type!=0 && p.type!=5 && p.type!=23) || p.variant<0 || p.variant>(p.type==23?1:0) ||
                   (p.type==23 && (p.drawShadow || p.sheet!=150 || p.frame<0 || p.frame>3 || p.clipX<=0 || p.clipY<=0 || p.clipX>int(f.h.width) || p.clipY>int(f.h.height))) || p.drawShadow>1 || (p.drawShadow && (p.clipX<=0 || p.clipY<=0 || p.clipX>int(f.h.width) || p.clipY>int(f.h.height))) ||
                   int64_t(p.y)*f.h.width+p.x<0 || int64_t(p.y+p.height-1)*f.h.width+p.x+p.width>int64_t(count) ||
                   (player && p.scene!=f.players[0].scene))
                    throw std::invalid_argument("player layers command");
                flush();items.push_back({true,player++});
                for(;i<p.end;++i)write(f.writes[i],false);
                continue;
            }
            if(i==f.h.writeCount)break;
            const auto& w=f.writes[i++];
            if(w.operation<=1)write(w,true);
            else if(w.operation==2){flush();saved=state.indices;savedItems=items.size();savedNative=nativeCount;}
            else if(w.operation==3){
                state.indices=saved;items.resize(savedItems);nativeCount=savedNative;
                std::fill(pending.begin(),pending.end(),0);dirty=false;
            }else if(w.operation==4){
                std::fill(state.indices.begin(),state.indices.end(),w.value);saved=state.indices;
                items.clear();nativeCount=0;std::fill(pending.begin(),pending.end(),NativeSceneColor(f.h,w.value));dirty=true;
                flush();savedItems=items.size();savedNative=nativeCount;
            }else throw std::invalid_argument("player layers operation");
        }
        if(player!=f.h.playerCount || state.indices!=oracle)throw std::invalid_argument("player layers order/oracle");
        flush();
    }
};
} // namespace openfodder
