// GPL-3.0-or-later. Ordered world image and explicit fixed-screen writes.
#pragma once
#include "MissionTemporal.hpp"
#include "OrderedSoldierArt.hpp"
#include <cmath>
namespace openfodder {
struct MissionScreenWrite {
    // Composition of native overwrite/OR operations, including zero and OR 0.
    uint8_t keep=255,value=0;
    void append(const IndexedWrite& w){if(!w.bitwiseOr){keep=0;value=w.value;}else value|=w.value;}
    uint8_t apply(uint8_t before) const{return uint8_t((before&keep)|value);}
};
struct MissionVisualLayers {
    MissionLayerSequence world;
    std::map<size_t,MissionScreenWrite> screen;
};
inline bool MissionScreenLayer(const MissionLayer& l) {
    return l.operation==MissionLayerOperation::Sidebar ||
        (l.operation==MissionLayerOperation::Pixels &&
         (l.role==MissionLayerRole::Sidebar || l.role==MissionLayerRole::Cursor)) ||
        (l.operation==MissionLayerOperation::Soldier && l.soldier.isCursor);
}
inline MissionVisualLayers PrepareMissionVisualLayers(const MissionFrame& frame,int mapX,int mapY) {
    MissionVisualLayers out;out.world=PrepareTemporalMission(frame,mapX,mapY);
    const auto id=frame.classic.destination;
    // Validate all source reads/writes before turning typed HUD/cursor commands
    // into an overlay. This is operation provenance, never an image difference.
    ComposeMissionLayers(out.world);
    size_t terrain=out.world.layers.size(),lastWorld=terrain;
    for(size_t i=0;i<out.world.layers.size();++i){const auto& l=out.world.layers[i];
        if(l.destination!=id)throw TemporalUnavailable("visual-multiple-destinations");
        if(l.operation==MissionLayerOperation::Terrain)terrain=i;
        if(l.operation==MissionLayerOperation::Terrain ||
           (l.operation==MissionLayerOperation::Soldier && !l.soldier.isCursor))lastWorld=i;
    }
    if(terrain==out.world.layers.size())throw TemporalUnavailable("visual-no-world-background");
    const size_t width=frame.classic.width,height=frame.classic.height;
    auto write=[&](const IndexedWrite& v){
        if(v.offset<0 || size_t(v.offset)>=width*height)throw std::out_of_range("visual-screen-write");
        out.screen[size_t(v.offset)].append(v);
    };
    std::vector<MissionLayer> world;world.reserve(out.world.layers.size());
    bool screenStarted=false;
    for(size_t i=0;i<out.world.layers.size();++i){const auto& l=out.world.layers[i];
        if(i<=terrain){world.push_back(l);continue;} // Amiga terrain clears the early cursor.
        if(!MissionScreenLayer(l)){
            if(screenStarted)throw TemporalUnavailable("visual-control-after-screen-writes");
            world.push_back(l);continue;
        }
        // Moving UI across later world/Save/Restore operations would change
        // occlusion or backing. Unsupported grammar returns to native rendering.
        if(i<lastWorld)throw TemporalUnavailable("visual-screen-before-world-complete");
        screenStarted=true;
        if(l.operation==MissionLayerOperation::Pixels)for(const auto& v:l.pixels.writes)write(v);
        else if(l.operation==MissionLayerOperation::Sidebar){
            for(size_t y=0;y<l.sidebar.rows;++y)for(size_t x=0;x<48;++x)
                write({ptrdiff_t(l.sidebar.destinationOffset+y*l.sidebar.destinationStride+x),(*l.sidebar.pixels)[y*48+x],false});
        }else {
            if(l.soldier.suppressCursorPixels)throw std::invalid_argument("suppressed cursor in recorded pixel commands");
            auto draw=l.soldier.draw;draw.source=l.soldier.resource.source();
            for(const auto& v:CaptureSprite8Producer(draw,l.soldier.resource.layout,width).writes)write(v);
        }
    }
    out.world.layers=std::move(world);return out;
}
struct MissionVisualImage {
    OrderedSoldierFrame world;
    std::shared_ptr<const std::vector<uint8_t>> indices;
    std::array<uint32_t,255> colors{};
    std::map<size_t,MissionScreenWrite> screen;
    double fractionX=0,fractionY=0;
    int16_t skipX=16,skipY=16;
    // Coordinates are native surface coordinates, sampled at the output pixel
    // centre. HUD/cursor writes remain at that coordinate; only world lookup
    // uses the fractional camera. No game state, SDL call or frame capture.
    uint32_t sample(double x,double y) const {
        const auto w=world.background.width,h=world.background.height;
        const auto d=world.density;
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(fractionX)||!std::isfinite(fractionY)||
           fractionX<0||fractionX>=1||fractionY<0||fractionY>=1||x<0||y<0||x>=w||y>=h||
           x+fractionX>=w||y+fractionY>=h || !indices || indices->size()!=w*h)
            throw std::out_of_range("visual sampling extent");
        if(x<skipX || y<skipY)return 0;
        const double sx=x+fractionX,sy=y+fractionY;
        const auto source=size_t(sy)*w+size_t(sx),target=size_t(y)*w+size_t(x);
        const auto ui=screen.find(target);
        if(ui!=screen.end()){
            const auto v=ui->second.apply((*indices)[source]);
            return v && v<colors.size()?colors[v]:0u;
        }
        const auto cell=world.cells.find(source);
        if(cell==world.cells.end())return world.background.pixels.at(source);
        if(cell->second.size()!=size_t(d)*d)throw std::invalid_argument("visual cell extent");
        const size_t px=std::min(size_t((sx-std::floor(sx))*d),size_t(d-1));
        const size_t py=std::min(size_t((sy-std::floor(sy))*d),size_t(d-1));
        return cell->second[py*d+px];
    }
};
inline MissionVisualImage ComposeMissionVisualImage(const MissionFrame& frame,double mapX,double mapY,unsigned density,
        const std::function<OrderedSoldierAsset(const PreparedSpriteDraw&)>& resolve,
        size_t maxCellBytes=64u*1024u*1024u) {
    if(!std::isfinite(mapX)||!std::isfinite(mapY)||mapX<16||mapY<0||mapX>32767||mapY>32767)
        throw std::invalid_argument("visual camera coordinate");
    const auto& temporal=TemporalData(frame);
    if(!temporal.mapWidth || !temporal.mapHeight ||
       mapX+temporal.stamp.viewWidth>double(temporal.mapWidth-1)*16 ||
       mapY+temporal.stamp.viewHeight>double(temporal.mapHeight)*16)
        throw TemporalUnavailable("fractional-visual-origin-outside-native-map");
    auto layers=PrepareMissionVisualLayers(frame,int(std::floor(mapX)),int(std::floor(mapY)));
    MissionVisualImage image;image.fractionX=mapX-std::floor(mapX);image.fractionY=mapY-std::floor(mapY);
    image.screen=std::move(layers.screen);
    for(const auto& dest:layers.world.destinations)if(dest.initial.destination==frame.classic.destination){
        image.colors=dest.initial.indexed.colors;image.skipX=dest.initial.indexed.skipX;image.skipY=dest.initial.indexed.skipY;
    }
    image.world=ComposeOrderedSoldierArt(layers.world,frame.classic.destination,density,resolve,maxCellBytes,nullptr,&image.indices);
    return image;
}
} // namespace openfodder
