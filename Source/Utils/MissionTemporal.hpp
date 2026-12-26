// GPL-3.0-or-later. Private temporal recomposition; no SDL or game-world access.
#pragma once
#include "MissionFrame.hpp"
#include <limits>
#include <array>
namespace openfodder {
class TemporalUnavailable : public std::runtime_error {
public: explicit TemporalUnavailable(const char* why):std::runtime_error(why){}
};
inline const MissionTemporalData& TemporalData(const MissionFrame& frame) {
    if(frame.temporalAllocationFailed)throw std::bad_alloc();
    if(!frame.temporal)throw TemporalUnavailable("no-temporal-capture");
    const auto& t=*frame.temporal;
    if(t.unavailable) {
        if(std::strcmp(t.unavailable,"temporal-map-allocation")==0 ||
           std::strcmp(t.unavailable,"temporal-sprite-allocation")==0)throw std::bad_alloc();
        if(std::strcmp(t.unavailable,"temporal-map-bounds")==0 ||
           std::strcmp(t.unavailable,"temporal-sprite-identity")==0)
            throw std::invalid_argument(t.unavailable);
        throw TemporalUnavailable(t.unavailable);
    }
    if(!t.hasTerrain || !t.map)throw TemporalUnavailable("no-retained-terrain-region");
    if(!t.stamp.scene || !t.stamp.producer || !t.stamp.captureNs ||
       !frame.interval || t.interval!=frame.interval)
        throw std::invalid_argument("temporal identity/interval");
    return t;
}
inline bool TemporalPairCompatible(const MissionFrame& a,const MissionFrame& b) {
    const auto& x=TemporalData(a);const auto& y=TemporalData(b);
    if(x.stamp.scene!=y.stamp.scene || x.stamp.producer==std::numeric_limits<uint64_t>::max() ||
       y.stamp.producer!=x.stamp.producer+1 || y.stamp.captureNs<=x.stamp.captureNs ||
       y.stamp.logic<x.stamp.logic || y.stamp.logic-x.stamp.logic>1 ||
       a.classic.destination!=b.classic.destination || a.classic.width!=b.classic.width ||
       a.classic.height!=b.classic.height || a.classic.stride!=b.classic.stride ||
       x.stamp.viewWidth!=y.stamp.viewWidth || x.stamp.viewHeight!=y.stamp.viewHeight)
        return false;
    if(a.orders.destinations.size()!=b.orders.destinations.size())return false;
    for(size_t i=0;i<a.orders.destinations.size();++i) {
        const auto& p=a.orders.destinations[i].initial;const auto& q=b.orders.destinations[i].initial;
        if(p.destination!=q.destination || p.indexed.width!=q.indexed.width || p.indexed.height!=q.indexed.height)
            return false;
    }
    return true; // Resource/ancla/actor compatibility is checked per command, not inferred here.
}

class MissionTemporalHistory {
    SealedMissionFrame previous,current;
public:
    void reset(){previous.reset();current.reset();}
    bool publish(const SealedMissionFrame& frame) {
        if(!frame){reset();return false;}
        try {
            const auto& next=TemporalData(*frame);
            if(current) {
                const auto& old=TemporalData(*current);
                if(next.stamp.scene==old.stamp.scene && next.stamp.producer==old.stamp.producer &&
                   next.interval==old.interval && frame->classic.destination==current->classic.destination) {
                    if(frame->temporal!=current->temporal)
                        throw std::invalid_argument("producer identity reused for another temporal input");
                    return bool(previous); // Same producer publication, not a new temporal sample.
                }
                if(TemporalPairCompatible(*current,*frame))previous=current;
                else previous.reset();
            }
            current=frame;
            return bool(previous);
        } catch(const TemporalUnavailable&) {reset();return false;}
        catch(...) {reset();throw;}
    }
    std::array<SealedMissionFrame,2> pair() const {return {{previous,current}};}
};

inline PreparedSpriteDraw ProjectMissionVisualSprite(const MissionFrame& frame,
        const MissionTemporalSprite& raw,int32_t mapX,int32_t mapY) {
    const auto& t=TemporalData(frame);
    auto prepared=raw.prepared;
    if(!prepared.soldier.valid || prepared.soldier.scene!=t.stamp.scene ||
       prepared.soldier.interval!=frame.interval || !prepared.resource ||
       prepared.soldier.geometry.source || prepared.draw.source)
        throw std::invalid_argument("temporal sprite resource/identity");
    auto& g=prepared.soldier.geometry;
    if(g.format!=SpriteDrawFormat::Amiga8)throw TemporalUnavailable("unqualified-temporal-sprite-format");
    const int64_t gx=int64_t(g.mapX)+mapX-t.stamp.mapX;
    const int64_t gy=int64_t(g.mapY)+mapY-t.stamp.mapY;
    if(gx<-32768 || gx>32767 || gy<-32768 || gy>32767)
        throw std::out_of_range("temporal sprite origin");
    g.mapX=static_cast<int16_t>(gx);g.mapY=static_cast<int16_t>(gy);
    prepared.draw=PrepareSpriteDraw(g);
    return prepared;
}

// Rebuild the ordered command sequence at an integer presentation origin.
// The full map/atlas and unclipped sprite inputs were retained at native points.
// The original commands are not translated as flat pixel offsets.
inline MissionLayerSequence PrepareTemporalMission(const MissionFrame& frame,int32_t mapX,int32_t mapY) {
    const auto& t=TemporalData(frame);
    if(!t.hasTerrain || !t.map)throw TemporalUnavailable("no-retained-terrain-region");
    if(!t.mapWidth || !t.mapHeight || t.mapWidth>4096 || t.mapHeight>4096 ||
       t.map->size()<96 || t.mapWidth*t.mapHeight>(t.map->size()-96)/2 ||
       t.rows<0 || t.rows>128 || t.columns<0 || t.columns>128 ||
       t.rowOffset>15 || t.columnOffset>15 || t.stamp.mapX<0 || t.stamp.mapY<0 ||
       t.stamp.viewWidth<=0 || t.stamp.viewHeight<=0)
        throw std::invalid_argument("temporal terrain geometry");
    if(mapX<16 || mapY<0 || mapX>32767 || mapY>32767 || int64_t(mapX)+t.stamp.viewWidth>int64_t(t.mapWidth-1)*16 ||
       int64_t(mapY)+t.stamp.viewHeight>int64_t(t.mapHeight)*16)
        throw TemporalUnavailable("visual-origin-outside-native-map");
    if(t.columnOffset!=uint16_t(t.stamp.mapX%16) || t.rowOffset!=uint16_t(t.stamp.mapY%16))
        throw TemporalUnavailable("native-scroll-offset-discontinuity");
    MissionLayerSequence out;out.destinations=frame.orders.destinations;
    out.classicEnemies=frame.orders.classicEnemies;
    size_t cursor=0,terrainCount=0;bool cleared=false;
    for(size_t index=0;index<=frame.orders.layers.size();++index) {
        bool replaced=false;
        while(cursor<t.sprites.size() && t.sprites[cursor].beforeLayer==index) {
            const auto& raw=t.sprites[cursor++];
            if(raw.nativeVisible) {
                if(replaced || index==frame.orders.layers.size())
                    throw std::invalid_argument("duplicate/missing native temporal sprite");
                const auto& native=frame.orders.layers[index];
                const auto& p=native.soldier.soldier;const auto& q=raw.prepared.soldier;
                if(native.operation!=MissionLayerOperation::Soldier || native.destination!=raw.destination ||
                   p.scene!=q.scene || p.slot!=q.slot || p.generation!=q.generation ||
                   native.soldier.resource.bytes!=raw.prepared.resource.bytes ||
                   native.soldier.resource.offset!=raw.prepared.resource.offset)
                    throw std::invalid_argument("temporal sprite lineage");
                replaced=true;
            }
            auto prepared=ProjectMissionVisualSprite(frame,raw,mapX,mapY);
            if(!prepared.draw.visible)continue;
            MissionLayer layer;layer.operation=MissionLayerOperation::Soldier;
            layer.role=MissionLayerRole::Sprite;layer.destination=raw.destination;layer.soldier=std::move(prepared);
            out.layers.push_back(std::move(layer));
        }
        if(cursor<t.sprites.size() && t.sprites[cursor].beforeLayer<index)
            throw std::invalid_argument("temporal producer order");
        if(index==frame.orders.layers.size())break;
        if(replaced)continue;
        auto layer=frame.orders.layers[index];
        if(layer.operation==MissionLayerOperation::Terrain) {
            if(!cleared || ++terrainCount!=1)throw TemporalUnavailable("unqualified-temporal-background");
            if(layer.terrain.format!=TerrainFormat::Amiga || !layer.terrain.base)
                throw TemporalUnavailable("unqualified-temporal-terrain-format");
            const int64_t offset=t.mapOffset+(int64_t(mapX/16)-t.stamp.mapX/16)*2+
                (int64_t(mapY/16)-t.stamp.mapY/16)*int64_t(t.mapWidth)*2;
            layer.terrain=PrepareTerrain(*t.map,offset,t.mapWidth,t.rows,t.columns,
                uint16_t(mapY%16),uint16_t(mapX%16),TerrainFormat::Amiga,layer.terrain.base,layer.terrain.sub);
            // Validate every native kernel write and atlas read before consumption.
            const MissionLayerDestination* target=nullptr;
            for(const auto& d:out.destinations)if(d.initial.destination==layer.destination)target=&d;
            if(!target || !target->initial.indexed.indices)throw std::invalid_argument("temporal terrain destination");
            const auto width=target->initial.indexed.width,size=target->initial.indexed.indices->size();
            const auto height=target->initial.indexed.height;
            if(!width || !height || width>4096 || height>4096 || size!=width*height)
                throw std::invalid_argument("temporal target allocation");
            for(const auto& tile:layer.terrain.tiles) {
                if(tile.startX>15 || tile.startY>15 ||
                   (tile.y+15-tile.startY)*width+tile.x+15>=size ||
                   (size_t(tile.id)<<7)+tile.startY*2+4*(16-tile.startY)*2>layer.terrain.base->size())
                    throw std::out_of_range("temporal terrain raster bounds");
            }
        } else if(layer.operation==MissionLayerOperation::Clear) {
            if(layer.destination==frame.classic.destination)cleared=true;
        } else if(layer.operation==MissionLayerOperation::Soldier) {
            if(!layer.soldier.isCursor)throw TemporalUnavailable("missing-unclipped-world-command");
        } else if(layer.operation==MissionLayerOperation::Pixels &&
                  layer.role!=MissionLayerRole::Cursor && layer.role!=MissionLayerRole::Sidebar) {
            throw TemporalUnavailable("unclassified-temporal-pixel-producer");
        }
        out.layers.push_back(std::move(layer));
    }
    if(cursor!=t.sprites.size() || terrainCount!=1)throw std::invalid_argument("incomplete temporal producer sequence");
    return out;
}

inline PresentationTarget RasterizeTemporalMission(const MissionFrame& frame,int32_t mapX,int32_t mapY) {
    return RasterizeMissionLayers(PrepareTemporalMission(frame,mapX,mapY),frame.classic.destination);
}
} // namespace openfodder
